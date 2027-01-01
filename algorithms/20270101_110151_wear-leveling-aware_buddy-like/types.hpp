#include <unordered_map>
#include <map>
#include <set>

#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>
#include <unordered_set>
#include <algorithm>
#include <stdexcept>

namespace pmem {

struct AllocationResult {
    std::size_t offset; // byte offset from start of memory pool
    std::size_t order;  // power-of-two order of the allocated block
};

class BuddyAllocator {
public:
    // Constructs an allocator with total size = 2^maxOrder bytes
    // and minimal allocatable block size = 2^minOrder bytes.
    BuddyAllocator(std::size_t minOrder = 12, std::size_t maxOrder = 20);

    // Allocate at least `size` bytes. Returns offset or SIZE_MAX on failure.
    std::size_t allocate(std::size_t size);

    // Deallocate a previously allocated block given its offset and original size.
    void deallocate(std::size_t offset, std::size_t size);

    // Returns the wear count of the leaf block containing `offset`.
    std::uint64_t leafWear(std::size_t offset) const;

    // Returns total size of the managed pool.
    std::size_t totalSize() const { return totalSize_; };

private:
    // Internal helpers
    std::size_t orderForSize(std::size_t size) const;
    std::size_t blockSize(std::size_t order) const { return std::size_t(1) << order; }
    std::size_t blockIndex(std::size_t offset, std::size_t order) const;
    std::size_t blockOffset(std::size_t index, std::size_t order) const;
    std::size_t buddyOffset(std::size_t offset, std::size_t order) const;
    void splitBlock(std::size_t order);
    void coalesce(std::size_t offset, std::size_t order);
    void incrementWear(std::size_t offset, std::size_t order);
    std::uint64_t wearSum(std::size_t offset, std::size_t order) const;

    const std::size_t minOrder_;
    const std::size_t maxOrder_;
    const std::size_t totalSize_;
    const std::size_t leafCount_; // number of minimal blocks

    // Free lists per order; each list stores block offsets.
    std::vector<std::vector<std::size_t>> freeLists_;

    // For O(1) buddy existence test per order.
    std::vector<std::unordered_set<std::size_t>> freeSets_;

    // Wear counters for each leaf block.
    std::vector<std::uint64_t> leafWear_;
};

} // namespace pmem
