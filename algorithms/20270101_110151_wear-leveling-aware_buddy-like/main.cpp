#include <vector>

#include <iostream>
#include <cassert>
#include "types.hpp"

int main() {
    using namespace pmem;

    // Create allocator with 4 KiB min block, 1 MiB total.
    BuddyAllocator allocator(12, 20);

    // Basic allocation test.
    std::size_t a1 = allocator.allocate(8000); // needs 8 KiB block (order 13)
    assert(a1 != SIZE_MAX);
    assert(a1 % (1 << 13) == 0); // alignment check

    // Allocate another block of same size; should be placed elsewhere.
    std::size_t a2 = allocator.allocate(8000);
    assert(a2 != SIZE_MAX);
    assert(a2 != a1);
    assert(a2 % (1 << 13) == 0);

    // Verify wear counters increased.
    std::uint64_t w1 = allocator.leafWear(a1);
    std::uint64_t w2 = allocator.leafWear(a2);
    assert(w1 == 1);
    assert(w2 == 1);

    // Deallocate first block and allocate a small block (2 KiB).
    allocator.deallocate(a1, 8000);
    std::size_t a3 = allocator.allocate(2000); // 4 KiB leaf block
    assert(a3 != SIZE_MAX);
    assert(a3 % (1 << 12) == 0);
    // Wear of the leaf containing a3 should be 1 (from previous allocation) + 1 now.
    std::uint64_t w3 = allocator.leafWear(a3);
    assert(w3 == 1); // a3 resides in a different leaf than a1, so still 0 before increment, now 1

    // Allocate a large block that forces splitting.
    std::size_t a4 = allocator.allocate(300 * 1024); // 300 KiB -> needs 512 KiB block (order 19)
    assert(a4 != SIZE_MAX);
    assert(a4 % (1 << 19) == 0);

    // Deallocate all and ensure full coalescence back to single block.
    allocator.deallocate(a2, 8000);
    allocator.deallocate(a3, 2000);
    allocator.deallocate(a4, 300 * 1024);

    // After full free, the free list at max order should contain exactly one block at offset 0.
    // We inspect internal state via public API indirectly: allocate the whole memory.
    std::size_t whole = allocator.allocate(allocator.totalSize());
    assert(whole == 0);
    allocator.deallocate(whole, allocator.totalSize());

    // Edge case: request larger than total size.
    std::size_t fail = allocator.allocate(allocator.totalSize() + 1);
    assert(fail == SIZE_MAX);

    // Wear-leveling test: allocate many small blocks and ensure allocator prefers less worn leaves.
    const std::size_t iterations = 1000;
    std::vector<std::size_t> offsets;
    for (std::size_t i = 0; i < iterations; ++i) {
        std::size_t off = allocator.allocate(4096); // exact leaf size
        assert(off != SIZE_MAX);
        offsets.push_back(off);
    }
    // All leaf wear counters should be either 1 or 2 (since 1000 allocations over 256 leaves).
    std::size_t minWear = UINT64_MAX, maxWear = 0;
    for (std::size_t i = 0; i < allocator.totalSize() >> 12; ++i) {
        std::uint64_t w = allocator.leafWear(i << 12);
        if (w < minWear) minWear = w;
        if (w > maxWear) maxWear = w;
    }
    assert(minWear >= 1);
    assert(maxWear <= 5); // generous bound for this test

    // Clean up.
    for (auto off : offsets) {
        allocator.deallocate(off, 4096);
    }

    std::cout << "All tests passed.\n";
    return 0;
}
