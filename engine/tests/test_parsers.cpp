#include "../src/parsers/binance_parser.h"
#include "../src/parsers/okx_parser.h"
#include "../src/parsers/coinbase_parser.h"
#include "../src/parsers/kraken_parser.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <cstring>

static bool approx_eq(double a, double b, double eps = 0.01) {
    return std::fabs(a - b) < eps;
}

void test_binance_parser() {
    const char* msg = R"({"e":"trade","E":1704067200000,"s":"BTCUSDT","t":123456,"p":"67450.50","q":"0.001","T":1704067200123,"m":true})";

    PriceUpdate update{};
    assert(parse_binance(msg, strlen(msg), update));
    assert(update.exchange == Exchange::BINANCE);
    assert(approx_eq(update.price, 67450.50));
    assert(approx_eq(update.quantity, 0.001));
    assert(update.timestamp_us == 1704067200123ULL * 1000);

    printf("  [PASS] binance parser\n");
}

void test_okx_parser() {
    const char* msg = R"({"arg":{"channel":"trades","instId":"BTC-USDT"},"data":[{"instId":"BTC-USDT","tradeId":"1234","px":"67450.50","sz":"0.001","side":"buy","ts":"1704067200123"}]})";

    PriceUpdate update{};
    assert(parse_okx(msg, strlen(msg), update));
    assert(update.exchange == Exchange::OKX);
    assert(approx_eq(update.price, 67450.50));
    assert(approx_eq(update.quantity, 0.001));
    assert(update.timestamp_us == 1704067200123ULL * 1000);

    printf("  [PASS] okx parser\n");
}

void test_coinbase_parser() {
    const char* msg = R"({"type":"ticker","product_id":"BTC-USD","price":"67450.50","last_size":"0.001","time":"2024-01-01T00:00:00.000000Z","open_24h":"67000.00","volume_24h":"12345.67"})";

    PriceUpdate update{};
    assert(parse_coinbase(msg, strlen(msg), update));
    assert(update.exchange == Exchange::COINBASE);
    assert(approx_eq(update.price, 67450.50));
    assert(approx_eq(update.quantity, 0.001));

    printf("  [PASS] coinbase parser\n");
}

void test_coinbase_ignores_non_ticker() {
    const char* msg = R"({"type":"subscriptions","channels":["ticker"]})";

    PriceUpdate update{};
    assert(!parse_coinbase(msg, strlen(msg), update));

    printf("  [PASS] coinbase ignores non-ticker\n");
}

void test_kraken_parser() {
    const char* msg = R"({"channel":"ticker","type":"update","data":[{"symbol":"BTC/USD","last":"67450.50","volume":"12345.67","bid":"67449.00","ask":"67451.00"}]})";

    PriceUpdate update{};
    assert(parse_kraken(msg, strlen(msg), update));
    assert(update.exchange == Exchange::KRAKEN);
    assert(approx_eq(update.price, 67450.50));
    assert(approx_eq(update.quantity, 12345.67));

    printf("  [PASS] kraken parser\n");
}

void test_invalid_json() {
    PriceUpdate update{};
    assert(!parse_binance("{invalid", 8, update));
    assert(!parse_okx("{invalid", 8, update));
    assert(!parse_coinbase("{invalid", 8, update));
    assert(!parse_kraken("{invalid", 8, update));

    printf("  [PASS] invalid JSON rejected\n");
}

void test_missing_fields() {
    PriceUpdate update{};

    // Binance missing price
    const char* b = R"({"e":"trade","q":"0.001"})";
    assert(!parse_binance(b, strlen(b), update));

    // OKX missing data array
    const char* o = R"({"arg":{"channel":"trades"}})";
    assert(!parse_okx(o, strlen(o), update));

    // Coinbase missing price
    const char* c = R"({"type":"ticker","last_size":"0.001"})";
    assert(!parse_coinbase(c, strlen(c), update));

    // Kraken missing data
    const char* k = R"({"channel":"ticker"})";
    assert(!parse_kraken(k, strlen(k), update));

    printf("  [PASS] missing fields rejected\n");
}

int main() {
    printf("=== Parser Tests ===\n");
    test_binance_parser();
    test_okx_parser();
    test_coinbase_parser();
    test_coinbase_ignores_non_ticker();
    test_kraken_parser();
    test_invalid_json();
    test_missing_fields();
    printf("All parser tests passed!\n\n");
    return 0;
}
