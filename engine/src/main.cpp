#include "types.h"
#include "ring_buffer.h"
#include "feed_handler.h"
#include "arbitrage_detector.h"
#include "redis_publisher.h"
#include "parsers/binance_parser.h"
#include "parsers/okx_parser.h"
#include "parsers/coinbase_parser.h"
#include "parsers/kraken_parser.h"

#include <cinttypes>
#include <csignal>
#include <cstdio>
#include <atomic>
#include <thread>
#include <chrono>
#include <vector>
#include <memory>

static std::atomic<bool> g_running{true};

void signal_handler(int) {
    g_running.store(false, std::memory_order_relaxed);
}

int main() {
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    printf("=== Crypto Arbitrage Scanner Engine ===\n");
    printf("Connecting to Redis...\n");

    // --- Redis ---
    RedisPublisher redis;
    if (!redis.connect("127.0.0.1", 6379)) {
        fprintf(stderr, "Failed to connect to Redis. Is it running?\n");
        return 1;
    }

    // --- Arbitrage Detector ---
    ArbitrageDetector detector(redis);

    // --- Feed Handlers (BTC) ---
    std::vector<std::unique_ptr<FeedHandler>> feeds;

    // Binance BTC (global endpoint; data-stream.binance.vision as alt)
    feeds.push_back(std::make_unique<FeedHandler>(
        Exchange::BINANCE,
        "data-stream.binance.vision", "443",
        "/ws/btcusdt@trade",
        Symbol::BTC_USDT,
        parse_binance
    ));

    // OKX BTC
    feeds.push_back(std::make_unique<FeedHandler>(
        Exchange::OKX,
        "ws.okx.com", "8443",
        "/ws/v5/public",
        Symbol::BTC_USDT,
        parse_okx,
        R"({"op":"subscribe","args":[{"channel":"trades","instId":"BTC-USDT"}]})"
    ));

    // Coinbase BTC
    feeds.push_back(std::make_unique<FeedHandler>(
        Exchange::COINBASE,
        "advanced-trade-ws.coinbase.com", "443",
        "/",
        Symbol::BTC_USDT,
        parse_coinbase,
        "{\"type\":\"subscribe\",\"product_ids\":[\"BTC-USD\"],\"channel\":\"ticker\"}\n"
        "{\"type\":\"subscribe\",\"product_ids\":[\"BTC-USD\"],\"channel\":\"heartbeats\"}"
    ));

    // Kraken BTC
    feeds.push_back(std::make_unique<FeedHandler>(
        Exchange::KRAKEN,
        "ws.kraken.com", "443",
        "/v2",
        Symbol::BTC_USDT,
        parse_kraken,
        R"({"method":"subscribe","params":{"channel":"ticker","symbol":["BTC/USD"]}})"
    ));

    // --- Feed Handlers (ETH) ---
    // Binance ETH (global endpoint; data-stream.binance.vision as alt)
    feeds.push_back(std::make_unique<FeedHandler>(
        Exchange::BINANCE,
        "data-stream.binance.vision", "443",
        "/ws/ethusdt@trade",
        Symbol::ETH_USDT,
        parse_binance
    ));

    feeds.push_back(std::make_unique<FeedHandler>(
        Exchange::OKX,
        "ws.okx.com", "8443",
        "/ws/v5/public",
        Symbol::ETH_USDT,
        parse_okx,
        R"({"op":"subscribe","args":[{"channel":"trades","instId":"ETH-USDT"}]})"
    ));

    feeds.push_back(std::make_unique<FeedHandler>(
        Exchange::COINBASE,
        "advanced-trade-ws.coinbase.com", "443",
        "/",
        Symbol::ETH_USDT,
        parse_coinbase,
        "{\"type\":\"subscribe\",\"product_ids\":[\"ETH-USD\"],\"channel\":\"ticker\"}\n"
        "{\"type\":\"subscribe\",\"product_ids\":[\"ETH-USD\"],\"channel\":\"heartbeats\"}"
    ));

    feeds.push_back(std::make_unique<FeedHandler>(
        Exchange::KRAKEN,
        "ws.kraken.com", "443",
        "/v2",
        Symbol::ETH_USDT,
        parse_kraken,
        R"({"method":"subscribe","params":{"channel":"ticker","symbol":["ETH/USD"]}})"
    ));

    // --- Start all feeds ---
    printf("Starting %zu feed handlers...\n", feeds.size());
    for (auto& feed : feeds) {
        feed->start();
    }

    // --- Detection loop (consumer thread polls all ring buffers) ---
    printf("Starting arbitrage detection loop...\n");
    PriceUpdate update;
    while (g_running.load(std::memory_order_relaxed)) {
        bool got_any = false;
        for (auto& feed : feeds) {
            while (feed->ring_buffer().try_pop(update)) {
                detector.on_price_update(update);
                got_any = true;
            }
        }
        if (!got_any) {
            // Avoid busy-spinning when no data
            std::this_thread::sleep_for(std::chrono::microseconds(10));
        }
    }

    // --- Shutdown ---
    printf("\nShutting down...\n");
    for (auto& feed : feeds) {
        feed->stop();
    }

    printf("Total updates processed: %" PRIu64 "\n", detector.total_updates());
    printf("Total arbitrage alerts:  %" PRIu64 "\n", detector.total_alerts());
    return 0;
}
