#pragma once

#include "../types.h"
#include "parse_util.h"
#include <rapidjson/document.h>
#include <cstring>

/// Parses Kraken WebSocket v2 ticker messages.
/// Values can be strings or numbers depending on the field.
inline bool parse_kraken(const char* data, size_t len, PriceUpdate& out) {
    rapidjson::Document doc;
    doc.Parse(data, len);
    if (doc.HasParseError()) return false;

    // Filter: must have "channel" == "ticker"
    if (!doc.HasMember("channel") || !doc["channel"].IsString())
        return false;
    if (std::strcmp(doc["channel"].GetString(), "ticker") != 0)
        return false;

    if (!doc.HasMember("data") || !doc["data"].IsArray() || doc["data"].Empty())
        return false;

    const auto& tick = doc["data"][0];
    if (!tick.HasMember("last")) return false;

    out.exchange = Exchange::KRAKEN;
    out.price    = json_to_double(tick["last"]);

    // Use real bid/ask from ticker for better arbitrage detection
    if (tick.HasMember("bid") && tick.HasMember("ask")) {
        out.bid = json_to_double(tick["bid"]);
        out.ask = json_to_double(tick["ask"]);
    }

    if (tick.HasMember("volume"))
        out.quantity = json_to_double(tick["volume"]);
    else
        out.quantity = 0.0;

    // Parse exchange timestamp (RFC 3339)
    if (tick.HasMember("timestamp") && tick["timestamp"].IsString()) {
        out.timestamp_us = parse_iso_timestamp_us(tick["timestamp"].GetString());
    }
    if (out.timestamp_us == 0) out.timestamp_us = now_us();
    out.local_ts_us = now_us();
    return out.price > 0.0;
}
