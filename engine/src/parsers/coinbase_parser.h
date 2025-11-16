#pragma once

#include "../types.h"
#include "parse_util.h"
#include <rapidjson/document.h>
#include <cstring>

/// Parses Coinbase Advanced Trade WebSocket messages.
/// New format (2025+): {"channel":"ticker","events":[{"tickers":[{"price":"67450.00",...}]}]}
/// Legacy format:      {"type":"ticker","price":"67450.00",...}
inline bool parse_coinbase(const char* data, size_t len, PriceUpdate& out) {
    rapidjson::Document doc;
    doc.Parse(data, len);
    if (doc.HasParseError()) return false;

    out.exchange = Exchange::COINBASE;

    // --- New format: channel + events[] + tickers[] ---
    if (doc.HasMember("channel") && doc["channel"].IsString()) {
        const char* ch = doc["channel"].GetString();
        if (std::strcmp(ch, "ticker") != 0 && std::strcmp(ch, "ticker_batch") != 0)
            return false;

        if (!doc.HasMember("events") || !doc["events"].IsArray() || doc["events"].Empty())
            return false;

        const auto& event = doc["events"][0];
        if (!event.HasMember("tickers") || !event["tickers"].IsArray() || event["tickers"].Empty())
            return false;

        const auto& tick = event["tickers"][0];
        if (!tick.HasMember("price")) return false;

        out.price = json_to_double(tick["price"]);

        if (tick.HasMember("best_bid") && tick.HasMember("best_ask")) {
            out.bid = json_to_double(tick["best_bid"]);
            out.ask = json_to_double(tick["best_ask"]);
            if (out.bid > 0 && out.ask > 0) {
                out.price = (out.bid + out.ask) / 2.0;
            }
        }

        out.quantity = 0.0;
        if (tick.HasMember("volume_24_h"))
            out.quantity = json_to_double(tick["volume_24_h"]);

        // Parse exchange timestamp (ISO 8601)
        if (doc.HasMember("timestamp") && doc["timestamp"].IsString()) {
            out.timestamp_us = parse_iso_timestamp_us(doc["timestamp"].GetString());
        }
        if (out.timestamp_us == 0) out.timestamp_us = now_us();
        out.local_ts_us = now_us();
        return out.price > 0.0;
    }

    // --- Legacy format: type + price at top level ---
    if (doc.HasMember("type") && doc["type"].IsString()) {
        const char* type = doc["type"].GetString();
        if (std::strcmp(type, "ticker") != 0 && std::strcmp(type, "match") != 0)
            return false;

        if (!doc.HasMember("price")) return false;

        out.price = json_to_double(doc["price"]);

        if (doc.HasMember("last_size"))
            out.quantity = json_to_double(doc["last_size"]);
        else
            out.quantity = 0.0;

        out.timestamp_us = now_us();
        out.local_ts_us  = now_us();
        return out.price > 0.0;
    }

    return false;
}
