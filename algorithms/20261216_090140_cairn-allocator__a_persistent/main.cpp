#include <vector>
#include <stdexcept>

#include <iostream>
#include <cassert>
#include "core.cpp"   // bring in CairnAllocator definition

int main() {
    using cairn::CairnAllocator;

    // Basic parameters
    constexpr size_t totalBytes = 1024;   // 1 KiB pool
    constexpr size_t blockBytes = 64;     // 64 B blocks
    constexpr size_t numBlocks = totalBytes / blockBytes;

    // Construct allocator
    CairnAllocator allocator(totalBytes, blockBytes);
    assert(allocator.totalBlocks() == numBlocks);
    assert(allocator.allocatedBlocks() == 0);

    // Allocate all blocks
    std::vector<void*> ptrs;
    ptrs.reserve(numBlocks);
    for (size_t i = 0; i < numBlocks; ++i) {
        void* p = allocator.allocate();
        assert(p != nullptr);
        ptrs.push_back(p);
    }
    // Exhausted: next allocation must fail
    assert(allocator.allocate() == nullptr);
    assert(allocator.allocatedBlocks() == numBlocks);

    // Deallocate half of them (even indices)
    for (size_t i = 0; i < ptrs.size(); i += 2) {
        allocator.deallocate(ptrs[i]);
    }
    assert(allocator.allocatedBlocks() == numBlocks / 2);

    // Snapshot current state
    auto snap = allocator.snapshot();

    // Allocate again until full
    size_t extraAllocs = 0;
    while (allocator.allocate() != nullptr) {
        ++extraAllocs;
    }
    assert(allocator.allocatedBlocks() == numBlocks);
    // Restore snapshot: should revert to half‑full state
    allocator.restore(snap);
    assert(allocator.allocatedBlocks() == numBlocks / 2);

    // Verify that previously freed blocks are reusable
    for (size_t i = 0; i < ptrs.size(); i += 2) {
        void* p = allocator.allocate();
        assert(p != nullptr);
    }
    assert(allocator.allocate() == nullptr); // now full again

    // Test error handling (optional, will abort if violated)
    bool caught = false;
    try {
        allocator.deallocate(nullptr);
    } catch (const std::invalid_argument&) {
        caught = true;
    }
    assert(caught);

    // All tests passed
    std::cout << "All CairnAllocator unit tests passed.\n";
    return 0;
}
