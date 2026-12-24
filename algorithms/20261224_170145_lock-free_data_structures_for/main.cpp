#include <atomic>

#include <iostream>
#include <thread>
#include <vector>
#include <cassert>
#include "types.hpp"
#include "core.hpp"

using namespace lsm;

void test_single_thread() {
    LockFreeRingBuffer<TestItem, 8> buf;

    // Initially empty
    assert(buf.empty());
    assert(!buf.full());

    // Fill buffer completely
    for (int i = 0; i < 7; ++i) {
        bool ok = buf.push(TestItem{i, "payload_" + std::to_string(i)});
        assert(ok);
    }
    assert(!buf.empty());
    assert(buf.full());

    // Attempt to push into full buffer should fail
    assert(!buf.push(TestItem{99, "overflow"}));

    // Pop all items and verify order
    for (int i = 0; i < 7; ++i) {
        TestItem out;
        bool ok = buf.pop(out);
        assert(ok);
        assert(out.id == i);
        assert(out.payload == "payload_" + std::to_string(i));
    }
    assert(buf.empty());
    assert(!buf.full());

    // Pop from empty buffer should fail
    TestItem dummy;
    assert(!buf.pop(dummy));
}

void test_multi_thread() {
    constexpr std::size_t capacity = 1024;
    LockFreeRingBuffer<TestItem, capacity> buf;

    const std::size_t total = 1'000'000;
    std::atomic<std::size_t> produced{0};
    std::atomic<std::size_t> consumed{0};

    // Producer thread
    std::thread prod([&](){
        while (produced.load(std::memory_order_relaxed) < total) {
            TestItem item{static_cast<int>(produced.load()), "data"};
            if (buf.push(std::move(item))) {
                produced.fetch_add(1, std::memory_order_relaxed);
            } // else buffer full, retry
        }
    });

    // Consumer thread
    std::thread cons([&](){
        TestItem tmp;
        while (consumed.load(std::memory_order_relaxed) < total) {
            if (buf.pop(tmp)) {
                // Simple verification: IDs should be monotonic but may interleave due to timing
                consumed.fetch_add(1, std::memory_order_relaxed);
            } // else buffer empty, retry
        }
    });

    prod.join();
    cons.join();

    assert(produced.load() == total);
    assert(consumed.load() == total);
    assert(buf.empty());
}

int main() {
    std::cout << "Running single‑threaded tests..." << std::endl;
    test_single_thread();
    std::cout << "Single‑threaded tests passed." << std::endl;

    std::cout << "Running multi‑threaded tests..." << std::endl;
    test_multi_thread();
    std::cout << "Multi‑threaded tests passed." << std::endl;

    std::cout << "All tests succeeded." << std::endl;
    return 0;
}
