#pragma once

#include <cstddef>
#include <atomic>
#include <print>

template<typename T, size_t N>
class ShmRing { // Single Producer Single Consumer Lock Free Ring Buffer
    static_assert((N & (N - 1)) == 0);
    alignas(64) std::atomic<std::size_t> head_{0}; // Counter for # of pushed items
    alignas(64) std::atomic<std::size_t> tail_{0}; // Counter for # of popped items
    alignas(64) T buf_[N]; // The buffer that actually holds the data

    public:
    bool push(const T& v) {
        // head and tail are counters meaning number of items pushed and number of items popped
        std::size_t head = head_.load(std::memory_order_relaxed); // 'relaxed' means that the CPU can reorder this operation. This is safe because only the 'push' thread would be looking at the head
        std::size_t tail = tail_.load(std::memory_order_acquire);
        if (head - tail == N) return false; // If I take away the amount popped from the amount added and I am still at capacity, then there is no space to push more

        buf_[head & (N - 1)] = v;
        head_.store(head + 1, std::memory_order_release); // Increment the num items pushed counter and store it

        return true;
    }

    bool pop(T& out) {
        std::size_t tail = tail_.load(std::memory_order_relaxed);
        std::size_t head = head_.load(std::memory_order_acquire);
        if (head == tail) return false; // There is nothing in the buffer if head and tail are equal, because that means we have pushed and popped the same amount of items

        out = buf_[tail & (N - 1)];
        tail_.store(tail + 1, std::memory_order_release); // Increment the num items popped counter and store it

        return true;
    }

    void print_elements() {
        std::size_t h = head_.load(std::memory_order_relaxed);
        std::size_t t = tail_.load(std::memory_order_acquire);

        for (size_t i = t; i != h; ++i) {
            std::println("idx: {}  value: {}", i & (N - 1), buf_[i & (N - 1)]);
        }
    }
};
