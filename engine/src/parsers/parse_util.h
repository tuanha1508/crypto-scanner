#pragma once

#include <rapidjson/document.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>

/// Safely extract a double from a JSON value that may be a string or number.
inline double json_to_double(const rapidjson::Value& v) {
    if (v.IsString()) return std::stod(v.GetString());
    if (v.IsDouble()) return v.GetDouble();
    if (v.IsInt64())  return static_cast<double>(v.GetInt64());
    if (v.IsUint64()) return static_cast<double>(v.GetUint64());
    if (v.IsInt())    return static_cast<double>(v.GetInt());
    if (v.IsUint())   return static_cast<double>(v.GetUint());
    return 0.0;
}

/// Safely extract a uint64 from a JSON value that may be a string or number.
inline uint64_t json_to_uint64(const rapidjson::Value& v) {
    if (v.IsString()) return std::stoull(v.GetString());
    if (v.IsUint64()) return v.GetUint64();
    if (v.IsInt64())  return static_cast<uint64_t>(v.GetInt64());
    if (v.IsDouble()) return static_cast<uint64_t>(v.GetDouble());
    return 0;
}

/// Parse ISO 8601 / RFC 3339 timestamp to microseconds since epoch.
/// Handles: "2024-01-15T20:30:37.167359Z" or "2024-01-15T20:30:37Z"
inline uint64_t parse_iso_timestamp_us(const char* s) {
    int y, M, d, h, m;
    double sec = 0.0;
    if (std::sscanf(s, "%d-%d-%dT%d:%d:%lf", &y, &M, &d, &h, &m, &sec) < 5)
        return 0;

    struct tm t = {};
    t.tm_year = y - 1900;
    t.tm_mon  = M - 1;
    t.tm_mday = d;
    t.tm_hour = h;
    t.tm_min  = m;
    t.tm_sec  = static_cast<int>(sec);

    time_t epoch = timegm(&t);
    if (epoch < 0) return 0;

    // Add fractional seconds as microseconds
    double frac = sec - static_cast<int>(sec);
    return static_cast<uint64_t>(epoch) * 1000000ULL +
           static_cast<uint64_t>(frac * 1000000.0);
}
