#pragma once

#include "../types.h"
#include "parse_util.h"
#include <rapidjson/document.h>

/// Parses Binance trade stream messages.
inline bool parse_binance(const char* data, size_t len, PriceUpdate& out) {
    rapidjson::Document doc;
    doc.Parse(data, len);
    if (doc.HasParseError()) return false;

    if (!doc.HasMember("p") || !doc.HasMember("q")) return false;

    out.exchange = Exchange::BINANCE;
    out.price    = json_to_double(doc["p"]);
    out.quantity = json_to_double(doc["q"]);

    if (doc.HasMember("T")) {
        out.timestamp_us = json_to_uint64(doc["T"]) * 1000;
    } else {
        out.timestamp_us = now_us();
    }

    out.local_ts_us = now_us();
    return out.price > 0.0;
}
