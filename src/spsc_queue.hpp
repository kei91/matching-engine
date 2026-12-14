#pragma once

#include <array>
#include <atomic>
#include <algorithm>

template <typename T, std::size_t N>
class SPSCQueue {
    static_assert((N & (N - 1)) == 0, "N must be a power of two");
    static_assert(N >= 2, "N must be at least 2 (capacity is N-1)");

    std::array<T, N> m_buffer;

    alignas(64) std::atomic<std::size_t> read{0};
    alignas(64) std::atomic<std::size_t> write{0};

public:
    bool push(const T& t) {
        std::size_t cur = write.load(std::memory_order_relaxed);
        std::size_t next = (cur + 1) & (N - 1);

        if (next == read.load(std::memory_order_acquire))
            return false;

        m_buffer[cur] = t;
        write.store(next, std::memory_order_release);
        return true;
    }

    bool pop(T& t) {
        std::size_t cur = read.load(std::memory_order_relaxed);

        if (cur == write.load(std::memory_order_acquire))
            return false;

        t = m_buffer[cur];

        std::size_t next = (cur + 1) & (N - 1);
        read.store(next, std::memory_order_release);        
        return true;
    }

    std::size_t pop_batch(T* buf, std::size_t size) {
        std::size_t cur = read.load(std::memory_order_relaxed);
        std::size_t  available = write.load(std::memory_order_acquire);

        if (cur == available)
            return 0;

        size = std::min((available - cur)& (N - 1), size);
        for (size_t i = 0; i < size; ++i)
            buf[i] = m_buffer[(cur + i) & (N - 1)];

        std::size_t next = (cur + size) & (N - 1);
        read.store(next, std::memory_order_release);        
        return size;
    }
};