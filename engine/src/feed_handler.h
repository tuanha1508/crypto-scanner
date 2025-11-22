#pragma once

#include "types.h"
#include "ring_buffer.h"
#include <boost/beast/core.hpp>
#include <boost/beast/ssl.hpp>
#include <boost/beast/websocket.hpp>
#include <boost/beast/websocket/ssl.hpp>
#include <boost/asio/connect.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/ssl/stream.hpp>
// SSL cert verification via OpenSSL defaults (no boost::certify needed)
#include <functional>
#include <string>
#include <thread>
#include <atomic>
#include <cstdio>

namespace beast     = boost::beast;
namespace http      = beast::http;
namespace websocket = beast::websocket;
namespace net       = boost::asio;
namespace ssl       = net::ssl;
using tcp           = net::ip::tcp;

/// Per-exchange feed handler.
/// Runs its own thread, connects via WebSocket, parses messages, and pushes
/// normalized PriceUpdate structs into a lock-free SPSC ring buffer.
class FeedHandler {
public:
    using RingBuffer = SPSCRingBuffer<PriceUpdate, 65536>;
    using ParseFn    = std::function<bool(const char*, size_t, PriceUpdate&)>;

    FeedHandler(Exchange exchange, const std::string& host, const std::string& port,
                const std::string& path, Symbol symbol, ParseFn parser,
                const std::string& subscribe_msg = "")
        : exchange_(exchange), host_(host), port_(port), path_(path),
          symbol_(symbol), parser_(std::move(parser)),
          subscribe_msg_(subscribe_msg) {}

    ~FeedHandler() { stop(); }

    RingBuffer& ring_buffer() { return ring_buffer_; }

    void start() {
        running_.store(true, std::memory_order_release);
        thread_ = std::thread([this]() { run(); });
    }

    void stop() {
        running_.store(false, std::memory_order_release);
        if (thread_.joinable()) thread_.join();
    }

    bool is_connected() const { return connected_.load(std::memory_order_relaxed); }

private:
    void run() {
        while (running_.load(std::memory_order_relaxed)) {
            try {
                connect_and_read();
            } catch (const std::exception& e) {
                fprintf(stderr, "[%s] Error: %s. Reconnecting in 3s...\n",
                        exchange_name(exchange_), e.what());
                connected_.store(false, std::memory_order_relaxed);
                std::this_thread::sleep_for(std::chrono::seconds(3));
            }
        }
    }

    void connect_and_read() {
        net::io_context ioc;
        ssl::context ssl_ctx{ssl::context::tlsv12_client};
        ssl_ctx.set_default_verify_paths();
        ssl_ctx.set_verify_mode(ssl::verify_peer);

        tcp::resolver resolver{ioc};
        websocket::stream<beast::ssl_stream<tcp::socket>> ws{ioc, ssl_ctx};

        // Resolve and connect
        auto const results = resolver.resolve(host_, port_);
        auto ep = net::connect(beast::get_lowest_layer(ws), results);

        // SNI hostname
        if (!SSL_set_tlsext_host_name(ws.next_layer().native_handle(), host_.c_str())) {
            throw beast::system_error(
                beast::error_code(static_cast<int>(::ERR_get_error()),
                                  net::error::get_ssl_category()),
                "Failed to set SNI hostname");
        }

        // SSL handshake
        ws.next_layer().handshake(ssl::stream_base::client);

        // Disable permessage-deflate (Binance rejects it)
        websocket::permessage_deflate pmd;
        pmd.client_enable = false;
        pmd.server_enable = false;
        ws.set_option(pmd);

        // Set User-Agent (required by some exchanges)
        ws.set_option(websocket::stream_base::decorator(
            [](websocket::request_type& req) {
                req.set(http::field::user_agent, "CryptoArbitrageScanner/1.0");
            }));

        // WebSocket handshake (omit port for default 443)
        std::string ws_host = host_;
        auto port_num = ep.port();
        if (port_num != 443) {
            ws_host += ":" + std::to_string(port_num);
        }
        ws.handshake(ws_host, path_);

        connected_.store(true, std::memory_order_relaxed);
        printf("[%s] Connected to %s%s\n", exchange_name(exchange_), host_.c_str(), path_.c_str());

        // Send subscription messages (separated by \n if multiple)
        if (!subscribe_msg_.empty()) {
            size_t pos = 0;
            std::string msgs = subscribe_msg_;
            while ((pos = msgs.find('\n')) != std::string::npos) {
                std::string msg = msgs.substr(0, pos);
                if (!msg.empty()) {
                    ws.write(net::buffer(msg));
                    printf("[%s] Sent subscribe: %s\n", exchange_name(exchange_), msg.c_str());
                }
                msgs.erase(0, pos + 1);
            }
            if (!msgs.empty()) {
                ws.write(net::buffer(msgs));
                printf("[%s] Sent subscribe: %s\n", exchange_name(exchange_), msgs.c_str());
            }
        }

        // Read loop
        beast::flat_buffer buffer;
        while (running_.load(std::memory_order_relaxed)) {
            buffer.clear();
            ws.read(buffer);

            auto data = static_cast<const char*>(buffer.data().data());
            auto size = buffer.data().size();

            PriceUpdate update{};
            update.symbol = symbol_;

            if (parser_(data, size, update)) {
                if (!ring_buffer_.try_push(update)) {
                    // Buffer full - drop oldest by consuming one
                    PriceUpdate discard;
                    ring_buffer_.try_pop(discard);
                    ring_buffer_.try_push(update);
                }
            }
        }

        // Clean disconnect
        ws.close(websocket::close_code::normal);
        connected_.store(false, std::memory_order_relaxed);
    }

    Exchange    exchange_;
    std::string host_;
    std::string port_;
    std::string path_;
    Symbol      symbol_;
    ParseFn     parser_;
    std::string subscribe_msg_;

    RingBuffer       ring_buffer_;
    std::thread      thread_;
    std::atomic<bool> running_{false};
    std::atomic<bool> connected_{false};
};
