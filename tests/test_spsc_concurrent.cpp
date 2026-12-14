#include "spsc_queue.hpp"

#include <gtest/gtest.h>
#include <thread>
#include <cstdint>
#include <stop_token>

TEST(SPSCConcurrent, ProducerConsumer) {
    const uint64_t count = 1000000;
    SPSCQueue<uint64_t, 1024> q;

    std::jthread producer([&] (std::stop_token stop_token) {
        for (uint64_t i = 0; i < count; ++i)
            while (!q.push(i)) {
                if (stop_token.stop_requested()) return;
            }
    });

    // consumer thread is a test thread itself
    uint64_t expected = 0, out = 0;
    while (expected < count) {
        if (q.pop(out)) {
            ASSERT_EQ(out, expected);
            ++expected;
        }
    }

    producer.join();
    EXPECT_EQ(expected, count);
}

TEST(SPSCConcurrent, ProducerConsumerBatch) {
    const uint64_t count = 1000000;
    SPSCQueue<uint64_t, 1024> q;

    std::jthread producer([&] (std::stop_token stop_token) {
        for (uint64_t i = 0; i < count; ++i) {
            while (!q.push(i)) {
                if (stop_token.stop_requested()) return;
            }
        }
    });

    uint64_t out[8];
    uint64_t expected = 0;
    while (expected < count) {
        size_t batch_size = q.pop_batch(out, 8);
        for (size_t i = 0; i < batch_size; ++i) {
            ASSERT_EQ(out[i], expected);
            ++expected;
        }
    }

    producer.join();
    EXPECT_EQ(expected, count);
}
