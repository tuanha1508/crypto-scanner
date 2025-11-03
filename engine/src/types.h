#pragma once

#include <cstdint>
#include <string>
#include <chrono>

enum class Exchange : uint8_t {
    BINANCE  = 0,
    OKX      = 1,
    COINBASE = 2,
    KRAKEN   = 3,
    COUNT    = 4
};

enum class Symbol : uint8_t {
    BTC_USDT = 0,
    ETH_USDT = 1,
    COUNT    = 2
};

static constexpr size_t NUM_EXCHANGES = static_cast<size_t>(Exchange::COUNT);
static constexpr size_t NUM_SYMBOLS   = static_cast<size_t>(Symbol::COUNT);

struct PriceUpdate {
    uint64_t  timestamp_us;   // microsecond precision (exchange timestamp)
    uint64_t  local_ts_us;    // local receive timestamp for latency calc
    Exchange  exchange;
    Symbol    symbol;
    double    price;
    double    bid;            // 0 = use price
    double    ask;            // 0 = use price
    double    quantity;
};

struct ExchangePrice {
    double   bid;
    double   ask;
    uint64_t last_update_us;

    void update(const PriceUpdate& u) {
        bid = (u.bid > 0) ? u.bid : u.price;
        ask = (u.ask > 0) ? u.ask : u.price;
        last_update_us = u.timestamp_us;
    }
};

struct ArbitrageAlert {
    Exchange buy_exchange;
    Exchange sell_exchange;
    Symbol   symbol;
    double   buy_price;
    double   sell_price;
    double   spread;
    double   profit_pct;
    uint64_t timestamp_us;
};

inline uint64_t now_us() {
    return static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::system_clock::now().time_since_epoch()
        ).count()
    );
}

inline const char* exchange_name(Exchange ex) {
    switch (ex) {
        case Exchange::BINANCE:  return "binance";
        case Exchange::OKX:      return "okx";
        case Exchange::COINBASE: return "coinbase";
        case Exchange::KRAKEN:   return "kraken";
        default:                 return "unknown";
    }
}

inline const char* symbol_name(Symbol sym) {
    switch (sym) {
        case Symbol::BTC_USDT: return "BTC_USDT";
        case Symbol::ETH_USDT: return "ETH_USDT";
        default:               return "UNKNOWN";
    }
}
