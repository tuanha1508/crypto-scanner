#include "../src/arbitrage_detector.h"
#include "../src/redis_publisher.h"
#include <cassert>
#include <cstdio>
#include <cmath>

// Stub RedisPublisher that doesn't actually connect
class MockRedisPublisher : public RedisPublisher {
    // Inherits from RedisPublisher but connect() is never called,
    // so publish methods become no-ops (ctx_ is null).
};

void test_no_arbitrage_same_price() {
    MockRedisPublisher redis;
    ArbitrageDetector detector(redis);

    PriceUpdate u1{};
    u1.exchange     = Exchange::BINANCE;
    u1.symbol       = Symbol::BTC_USDT;
    u1.price        = 67450.0;
    u1.quantity     = 1.0;
    u1.timestamp_us = 1000000;
    u1.local_ts_us  = 1000010;
    detector.on_price_update(u1);

    PriceUpdate u2{};
    u2.exchange     = Exchange::COINBASE;
    u2.symbol       = Symbol::BTC_USDT;
    u2.price        = 67450.0;
    u2.quantity     = 1.0;
    u2.timestamp_us = 1000000;
    u2.local_ts_us  = 1000010;
    detector.on_price_update(u2);

    // Same price + fees means no arbitrage
    assert(detector.total_alerts() == 0);
    printf("  [PASS] no arbitrage on same price\n");
}

void test_detects_large_spread() {
    MockRedisPublisher redis;
    ArbitrageDetector detector(redis);

    // Binance at $67,000
    PriceUpdate u1{};
    u1.exchange     = Exchange::BINANCE;
    u1.symbol       = Symbol::BTC_USDT;
    u1.price        = 67000.0;
    u1.quantity     = 1.0;
    u1.timestamp_us = 1000000;
    u1.local_ts_us  = 1000010;
    detector.on_price_update(u1);

    // Coinbase at $68,000 (big spread)
    PriceUpdate u2{};
    u2.exchange     = Exchange::COINBASE;
    u2.symbol       = Symbol::BTC_USDT;
    u2.price        = 68000.0;
    u2.quantity     = 1.0;
    u2.timestamp_us = 1000000;
    u2.local_ts_us  = 1000010;
    detector.on_price_update(u2);

    // $1000 spread should trigger alert (buy Binance, sell Coinbase)
    assert(detector.total_alerts() > 0);
    printf("  [PASS] detects large spread arbitrage\n");
}

void test_fees_eliminate_small_spread() {
    MockRedisPublisher redis;
    ArbitrageDetector detector(redis);

    // Binance at $67,450
    PriceUpdate u1{};
    u1.exchange     = Exchange::BINANCE;
    u1.symbol       = Symbol::BTC_USDT;
    u1.price        = 67450.0;
    u1.quantity     = 1.0;
    u1.timestamp_us = 1000000;
    u1.local_ts_us  = 1000010;
    detector.on_price_update(u1);

    // OKX at $67,460 (only $10 spread, fees are ~0.2% = ~$135)
    PriceUpdate u2{};
    u2.exchange     = Exchange::OKX;
    u2.symbol       = Symbol::BTC_USDT;
    u2.price        = 67460.0;
    u2.quantity     = 1.0;
    u2.timestamp_us = 1000000;
    u2.local_ts_us  = 1000010;
    detector.on_price_update(u2);

    assert(detector.total_alerts() == 0);
    printf("  [PASS] fees eliminate small spread\n");
}

void test_multiple_symbols() {
    MockRedisPublisher redis;
    ArbitrageDetector detector(redis);

    // BTC on Binance
    PriceUpdate u1{};
    u1.exchange     = Exchange::BINANCE;
    u1.symbol       = Symbol::BTC_USDT;
    u1.price        = 67000.0;
    u1.quantity     = 1.0;
    u1.timestamp_us = 1000000;
    u1.local_ts_us  = 1000010;
    detector.on_price_update(u1);

    // ETH on Binance (should not trigger BTC arbitrage)
    PriceUpdate u2{};
    u2.exchange     = Exchange::COINBASE;
    u2.symbol       = Symbol::ETH_USDT;
    u2.price        = 3500.0;
    u2.quantity     = 1.0;
    u2.timestamp_us = 1000000;
    u2.local_ts_us  = 1000010;
    detector.on_price_update(u2);

    // No cross-symbol false positives
    assert(detector.total_alerts() == 0);
    assert(detector.total_updates() == 2);
    printf("  [PASS] multiple symbols independent\n");
}

int main() {
    printf("=== Arbitrage Detector Tests ===\n");
    test_no_arbitrage_same_price();
    test_detects_large_spread();
    test_fees_eliminate_small_spread();
    test_multiple_symbols();
    printf("All detector tests passed!\n\n");
    return 0;
}
