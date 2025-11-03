#pragma once

#include <atomic>
#include <cstddef>
#include <new>
#include <type_traits>

// Cache line size for alignment to prevent false sharing
#ifdef __cpp_lib_hardware_interference_size
    static constexpr size_t CACHE_LINE_SIZE = std::hardware_destructive_interference_size;
#else
    static constexpr size_t CACHE_LINE_SIZE = 64;
#endif

/// Lock-free Single-Producer Single-Consumer ring buffer.
/// Producer: WebSocket feed thread writes price updates.
/// Consumer: Detection engine reads price updates.
///
/// Design choices:
///   - Power-of-2 capacity for fast modulo via bitmask
///   - Cache-line-aligned head/tail to eliminate false sharing
///   - Relaxed loads on own index, acquire/release on the other
template<typename T, size_t N>
class SPSCRingBuffer {
    static_assert(N > 0 && (N & (N - 1)) == 0, "N must be a power of 2");
    static_assert(std::is_trivially_copyable_v<T>, "T must be trivially copyable");

public:
    SPSCRingBuffer() = default;

    // Non-copyable, non-movable
    SPSCRingBuffer(const SPSCRingBuffer&) = delete;
    SPSCRingBuffer& operator=(const SPSCRingBuffer&) = delete;

    /// Called by producer thread only.
    /// Returns true if the item was enqueued, false if the buffer is full.
    bool try_push(const T& item) noexcept {
        const size_t w = write_pos_.load(std::memory_order_relaxed);
        const size_t next_w = (w + 1) & MASK;
        if (next_w == read_pos_.load(std::memory_order_acquire)) {
            return false; // buffer full
        }
        buffer_[w] = item;
        write_pos_.store(next_w, std::memory_order_release);
        return true;
    }

    /// Called by consumer thread only.
    /// Returns true if an item was dequeued into `item`, false if empty.
    bool try_pop(T& item) noexcept {
        const size_t r = read_pos_.load(std::memory_order_relaxed);
        if (r == write_pos_.load(std::memory_order_acquire)) {
            return false; // buffer empty
        }
        item = buffer_[r];
        read_pos_.store((r + 1) & MASK, std::memory_order_release);
        return true;
    }

    /// Approximate size (may be slightly stale).
    size_t size_approx() const noexcept {
        const size_t w = write_pos_.load(std::memory_order_relaxed);
        const size_t r = read_pos_.load(std::memory_order_relaxed);
        return (w - r) & MASK;
    }

    static constexpr size_t capacity() noexcept { return N - 1; }

private:
    static constexpr size_t MASK = N - 1;

    alignas(CACHE_LINE_SIZE) std::atomic<size_t> write_pos_{0};
    alignas(CACHE_LINE_SIZE) std::atomic<size_t> read_pos_{0};
    alignas(CACHE_LINE_SIZE) T buffer_[N];
};
