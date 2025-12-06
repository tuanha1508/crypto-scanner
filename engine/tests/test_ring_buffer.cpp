#include "../src/ring_buffer.h"
#include "../src/types.h"
#include <cassert>
#include <cstdio>
#include <thread>
#include <vector>

void test_basic_push_pop() {
    SPSCRingBuffer<int, 8> rb;
    int val;

    // Empty buffer
    assert(!rb.try_pop(val));
    assert(rb.size_approx() == 0);

    // Push and pop
    assert(rb.try_push(42));
    assert(rb.size_approx() == 1);
    assert(rb.try_pop(val));
    assert(val == 42);
    assert(rb.size_approx() == 0);

    printf("  [PASS] basic push/pop\n");
}

void test_fill_buffer() {
    SPSCRingBuffer<int, 8> rb;  // capacity = 7 (N-1)

    for (int i = 0; i < 7; ++i) {
        assert(rb.try_push(i));
    }
    // Buffer should be full
    assert(!rb.try_push(99));
    assert(rb.size_approx() == 7);

    // Drain
    int val;
    for (int i = 0; i < 7; ++i) {
        assert(rb.try_pop(val));
        assert(val == i);
    }
    assert(!rb.try_pop(val));

    printf("  [PASS] fill and drain\n");
}

void test_wraparound() {
    SPSCRingBuffer<int, 4> rb;  // capacity = 3
    int val;

    // Push 3, pop 3
    for (int round = 0; round < 10; ++round) {
        for (int i = 0; i < 3; ++i) {
            assert(rb.try_push(round * 10 + i));
        }
        for (int i = 0; i < 3; ++i) {
            assert(rb.try_pop(val));
            assert(val == round * 10 + i);
        }
    }

    printf("  [PASS] wraparound\n");
}

void test_concurrent() {
    static constexpr size_t COUNT = 1000000;
    SPSCRingBuffer<uint64_t, 65536> rb;

    std::thread producer([&]() {
        for (uint64_t i = 0; i < COUNT; ++i) {
            while (!rb.try_push(i)) {
                std::this_thread::yield();
            }
        }
    });

    std::thread consumer([&]() {
        uint64_t expected = 0;
        while (expected < COUNT) {
            uint64_t val;
            if (rb.try_pop(val)) {
                assert(val == expected);
                ++expected;
            } else {
                std::this_thread::yield();
            }
        }
    });

    producer.join();
    consumer.join();

    printf("  [PASS] concurrent 1M items\n");
}

void test_price_update() {
    SPSCRingBuffer<PriceUpdate, 1024> rb;

    PriceUpdate in{};
    in.exchange     = Exchange::BINANCE;
    in.symbol       = Symbol::BTC_USDT;
    in.price        = 67450.50;
    in.quantity     = 0.001;
    in.timestamp_us = 1234567890;
    in.local_ts_us  = 1234567900;

    assert(rb.try_push(in));

    PriceUpdate out{};
    assert(rb.try_pop(out));
    assert(out.exchange == Exchange::BINANCE);
    assert(out.symbol == Symbol::BTC_USDT);
    assert(out.price == 67450.50);
    assert(out.quantity == 0.001);
    assert(out.timestamp_us == 1234567890);

    printf("  [PASS] PriceUpdate struct\n");
}

int main() {
    printf("=== Ring Buffer Tests ===\n");
    test_basic_push_pop();
    test_fill_buffer();
    test_wraparound();
    test_concurrent();
    test_price_update();
    printf("All ring buffer tests passed!\n\n");
    return 0;
}
