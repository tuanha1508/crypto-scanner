#pragma once

#include "types.h"
#include <hiredis/hiredis.h>
#include <cinttypes>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>

class RedisPublisher {
public:
    RedisPublisher() : ctx_(nullptr) {}

    ~RedisPublisher() {
        if (ctx_) redisFree(ctx_);
    }

    bool connect(const std::string& host = "127.0.0.1", int port = 6379) {
        ctx_ = redisConnect(host.c_str(), port);
        if (!ctx_ || ctx_->err) {
            if (ctx_) {
                fprintf(stderr, "[Redis] Connection error: %s\n", ctx_->errstr);
                redisFree(ctx_);
                ctx_ = nullptr;
            }
            return false;
        }
        printf("[Redis] Connected to %s:%d\n", host.c_str(), port);
        return true;
    }

    void publish_price(const PriceUpdate& update) {
        if (!ctx_) return;
        char msg[512];
        snprintf(msg, sizeof(msg),
            "{\"type\":\"price\",\"exchange\":\"%s\",\"symbol\":\"%s\","
            "\"price\":%.2f,\"quantity\":%.8f,\"timestamp\":%" PRIu64 ",\"latency_us\":%" PRIu64 "}",
            exchange_name(update.exchange),
            symbol_name(update.symbol),
            update.price,
            update.quantity,
            update.timestamp_us,
            update.local_ts_us - update.timestamp_us
        );
        std::lock_guard<std::mutex> lock(mtx_);
        redisReply* reply = static_cast<redisReply*>(
            redisCommand(ctx_, "PUBLISH prices:%s %s", symbol_name(update.symbol), msg)
        );
        if (reply) freeReplyObject(reply);
    }

    void publish_alert(const ArbitrageAlert& alert) {
        if (!ctx_) return;
        char msg[512];
        snprintf(msg, sizeof(msg),
            "{\"type\":\"alert\",\"buy_exchange\":\"%s\",\"sell_exchange\":\"%s\","
            "\"symbol\":\"%s\",\"buy_price\":%.2f,\"sell_price\":%.2f,"
            "\"spread\":%.2f,\"profit_pct\":%.4f,\"timestamp\":%" PRIu64 "}",
            exchange_name(alert.buy_exchange),
            exchange_name(alert.sell_exchange),
            symbol_name(alert.symbol),
            alert.buy_price,
            alert.sell_price,
            alert.spread,
            alert.profit_pct,
            alert.timestamp_us
        );
        std::lock_guard<std::mutex> lock(mtx_);

        // Publish to alert channel
        redisReply* reply = static_cast<redisReply*>(
            redisCommand(ctx_, "PUBLISH arbitrage:alerts %s", msg)
        );
        if (reply) freeReplyObject(reply);

        // Store in alert history (keep last 1000)
        reply = static_cast<redisReply*>(
            redisCommand(ctx_, "LPUSH alerts:history %s", msg)
        );
        if (reply) freeReplyObject(reply);

        reply = static_cast<redisReply*>(
            redisCommand(ctx_, "LTRIM alerts:history 0 999")
        );
        if (reply) freeReplyObject(reply);

        // Store spread in sorted set for historical charts
        char key[128];
        snprintf(key, sizeof(key), "spreads:%s:%s:%s",
            symbol_name(alert.symbol),
            exchange_name(alert.buy_exchange),
            exchange_name(alert.sell_exchange)
        );
        reply = static_cast<redisReply*>(
            redisCommand(ctx_, "ZADD %s %" PRIu64 " %s", key, alert.timestamp_us, msg)
        );
        if (reply) freeReplyObject(reply);
    }

    void publish_spread(Symbol symbol, Exchange buy_ex, Exchange sell_ex,
                        double buy_price, double sell_price, double spread_pct) {
        if (!ctx_) return;
        char msg[256];
        snprintf(msg, sizeof(msg),
            "{\"type\":\"spread\",\"symbol\":\"%s\",\"buy_exchange\":\"%s\","
            "\"sell_exchange\":\"%s\",\"buy_price\":%.2f,\"sell_price\":%.2f,"
            "\"spread_pct\":%.4f,\"timestamp\":%" PRIu64 "}",
            symbol_name(symbol),
            exchange_name(buy_ex), exchange_name(sell_ex),
            buy_price, sell_price, spread_pct, now_us()
        );
        std::lock_guard<std::mutex> lock(mtx_);
        redisReply* reply = static_cast<redisReply*>(
            redisCommand(ctx_, "PUBLISH spreads:%s %s", symbol_name(symbol), msg)
        );
        if (reply) freeReplyObject(reply);
    }

    void publish_latency(Exchange exchange, uint64_t latency_us) {
        if (!ctx_) return;
        char msg[128];
        snprintf(msg, sizeof(msg),
            "{\"exchange\":\"%s\",\"latency_us\":%" PRIu64 ",\"timestamp\":%" PRIu64 "}",
            exchange_name(exchange), latency_us, now_us()
        );
        std::lock_guard<std::mutex> lock(mtx_);
        redisReply* reply = static_cast<redisReply*>(
            redisCommand(ctx_, "PUBLISH latency:%s %s", exchange_name(exchange), msg)
        );
        if (reply) freeReplyObject(reply);
    }

private:
    redisContext* ctx_;
    std::mutex mtx_;
};
