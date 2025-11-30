#pragma once

#include "types.h"
#include "redis_publisher.h"
#include <cinttypes>
#include <cstdio>
#include <cmath>
#include <functional>

class ArbitrageDetector {
public:
    // Profit threshold for profitable alerts (in %)
    static constexpr double MIN_PROFIT_THRESHOLD = 0.01;   // 0.01% = 1 basis point
    // Threshold for near-miss alerts (shows close opportunities)
    static constexpr double NEAR_MISS_THRESHOLD  = -0.25;  // -0.25%

    explicit ArbitrageDetector(RedisPublisher& redis) : redis_(redis) {
        // Initialize exchange fees (maker/taker approximate)
        // Binance: 0.1%, OKX: 0.1%, Coinbase: 0.6%, Kraken: 0.26%
        fees_[static_cast<size_t>(Exchange::BINANCE)]  = 0.001;
        fees_[static_cast<size_t>(Exchange::OKX)]      = 0.001;
        fees_[static_cast<size_t>(Exchange::COINBASE)] = 0.006;
        fees_[static_cast<size_t>(Exchange::KRAKEN)]   = 0.0026;

        // Zero-initialize prices
        for (size_t i = 0; i < NUM_EXCHANGES; ++i) {
            for (size_t j = 0; j < NUM_SYMBOLS; ++j) {
                prices_[i][j] = {0.0, 0.0, 0};
            }
        }
    }

    void on_price_update(const PriceUpdate& update) {
        size_t ex_idx  = static_cast<size_t>(update.exchange);
        size_t sym_idx = static_cast<size_t>(update.symbol);

        prices_[ex_idx][sym_idx].update(update);

        // Publish raw price to Redis
        redis_.publish_price(update);

        // Publish latency (always publish; clamp to 0 if timestamps are equal/reversed)
        uint64_t latency = (update.local_ts_us >= update.timestamp_us)
            ? (update.local_ts_us - update.timestamp_us)
            : 0;
        redis_.publish_latency(update.exchange, latency);

        // Check for arbitrage on this symbol
        check_arbitrage(update.symbol);

        ++total_updates_;
        if (total_updates_ % 10000 == 0) {
            printf("[Detector] Processed %" PRIu64 " updates, %" PRIu64 " alerts emitted\n",
                   total_updates_, total_alerts_);
        }
    }

    uint64_t total_updates() const { return total_updates_; }
    uint64_t total_alerts()  const { return total_alerts_; }

private:
    void check_arbitrage(Symbol symbol) {
        size_t sym_idx = static_cast<size_t>(symbol);

        double best_profit = -999.0;
        size_t best_buy = 0, best_sell = 0;
        double best_buy_price = 0, best_sell_price = 0;

        for (size_t buy_ex = 0; buy_ex < NUM_EXCHANGES; ++buy_ex) {
            if (prices_[buy_ex][sym_idx].ask <= 0.0) continue;

            for (size_t sell_ex = 0; sell_ex < NUM_EXCHANGES; ++sell_ex) {
                if (buy_ex == sell_ex) continue;
                if (prices_[sell_ex][sym_idx].bid <= 0.0) continue;

                double buy_price  = prices_[buy_ex][sym_idx].ask;
                double sell_price = prices_[sell_ex][sym_idx].bid;

                // Fee-adjusted profit calculation
                double cost    = buy_price * (1.0 + fees_[buy_ex]);
                double revenue = sell_price * (1.0 - fees_[sell_ex]);
                double profit_pct = (revenue - cost) / cost * 100.0;

                // Track best spread for this symbol
                if (profit_pct > best_profit) {
                    best_profit = profit_pct;
                    best_buy = buy_ex;
                    best_sell = sell_ex;
                    best_buy_price = buy_price;
                    best_sell_price = sell_price;
                }

                // Always emit profitable alerts immediately
                if (profit_pct > MIN_PROFIT_THRESHOLD) {
                    ArbitrageAlert alert;
                    alert.buy_exchange  = static_cast<Exchange>(buy_ex);
                    alert.sell_exchange = static_cast<Exchange>(sell_ex);
                    alert.symbol        = symbol;
                    alert.buy_price     = buy_price;
                    alert.sell_price    = sell_price;
                    alert.spread        = sell_price - buy_price;
                    alert.profit_pct    = profit_pct;
                    alert.timestamp_us  = now_us();

                    redis_.publish_alert(alert);
                    ++total_alerts_;

                    printf("[ARBITRAGE] BUY %s on %s @ $%.2f -> SELL on %s @ $%.2f | "
                           "Spread: $%.2f (%.4f%%)\n",
                           symbol_name(symbol),
                           exchange_name(alert.buy_exchange), buy_price,
                           exchange_name(alert.sell_exchange), sell_price,
                           alert.spread, profit_pct);
                }
            }
        }

        // Publish best spread (throttle to ~2/sec per symbol)
        ++spread_counter_[sym_idx];
        bool throttle_tick = (spread_counter_[sym_idx] % 50 == 0);

        if (best_profit > -999.0 && throttle_tick) {
            redis_.publish_spread(
                symbol,
                static_cast<Exchange>(best_buy),
                static_cast<Exchange>(best_sell),
                best_buy_price, best_sell_price,
                best_profit
            );

            // Also emit near-miss alert for best spread (throttled)
            if (best_profit > NEAR_MISS_THRESHOLD && best_profit <= MIN_PROFIT_THRESHOLD) {
                ArbitrageAlert alert;
                alert.buy_exchange  = static_cast<Exchange>(best_buy);
                alert.sell_exchange = static_cast<Exchange>(best_sell);
                alert.symbol        = symbol;
                alert.buy_price     = best_buy_price;
                alert.sell_price    = best_sell_price;
                alert.spread        = best_sell_price - best_buy_price;
                alert.profit_pct    = best_profit;
                alert.timestamp_us  = now_us();

                redis_.publish_alert(alert);
                ++total_alerts_;
            }
        }
    }

    ExchangePrice prices_[NUM_EXCHANGES][NUM_SYMBOLS];
    double fees_[NUM_EXCHANGES];
    RedisPublisher& redis_;
    uint64_t total_updates_ = 0;
    uint64_t total_alerts_  = 0;
    uint64_t spread_counter_[NUM_SYMBOLS] = {};
};
