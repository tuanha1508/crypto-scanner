#pragma once

#include "../types.h"
#include "parse_util.h"
#include <rapidjson/document.h>

/// Parses OKX trade stream messages.
inline bool parse_okx(const char* data, size_t len, PriceUpdate& out) {
    rapidjson::Document doc;
    doc.Parse(data, len);
    if (doc.HasParseError()) return false;

    if (!doc.HasMember("data") || !doc["data"].IsArray() || doc["data"].Empty())
        return false;

    const auto& tick = doc["data"][0];
    if (!tick.HasMember("px") && !tick.HasMember("last")) return false;

    out.exchange = Exchange::OKX;

    if (tick.HasMember("px"))
        out.price = json_to_double(tick["px"]);
    else
        out.price = json_to_double(tick["last"]);

    if (tick.HasMember("sz"))
        out.quantity = json_to_double(tick["sz"]);
    else
        out.quantity = 0.0;

    if (tick.HasMember("ts")) {
        out.timestamp_us = json_to_uint64(tick["ts"]) * 1000;
    } else {
        out.timestamp_us = now_us();
    }

    out.local_ts_us = now_us();
    return out.price > 0.0;
}
