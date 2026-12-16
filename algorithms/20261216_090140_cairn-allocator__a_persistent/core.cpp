#pragma once
#include <vector>
#include <cstddef>
#include <algorithm>
#include <stdexcept>

namespace cairn {

class CairnAllocator {
public:
    struct Snapshot {
        std::vector<size_t> freeListCopy;
        size_t allocatedCountCopy;
    };

    // Constructs an allocator that manages `totalBytes` of memory divided into blocks of `blockBytes`.
    // `blockBytes` must be > 0 and `totalBytes` must be a multiple of `blockBytes`.
    CairnAllocator(size_t totalBytes, size_t blockBytes)
        : blockSize_(blockBytes),
          totalBlocks_(totalBytes / blockBytes),
          pool_(totalBytes, 0),
          freeList_(),
          allocatedCount_(0)
    {
        if (blockBytes == 0) {
            throw std::invalid_argument("block size must be greater than zero");
        }
        if (totalBytes == 0 || totalBytes % blockBytes != 0) {
            throw std::invalid_argument("total bytes must be a positive multiple of block size");
        }
        // Initially all blocks are free; push indices in reverse order for O(1) pop.
        freeList_.reserve(totalBlocks_);
        for (size_t i = totalBlocks_; i-- > 0;) {
            freeList_.push_back(i);
        }
    }

    // Allocate a single block. Returns nullptr if no free block exists.
    void* allocate() {
        if (freeList_.empty()) {
            return nullptr;
        }
        size_t idx = freeList_.back();
        freeList_.pop_back();
        ++allocatedCount_;
        return static_cast<void*>(pool_.data() + idx * blockSize_);
    }

    // Return a previously allocated block to the free pool.
    void deallocate(void* ptr) {
        if (ptr == nullptr) {
            throw std::invalid_argument("cannot deallocate nullptr");
        }
        size_t idx = offsetFromPtr(ptr);
        if (idx >= totalBlocks_) {
            throw std::out_of_range("pointer does not belong to allocator");
        }
        // Prevent double free by checking if idx already in freeList_ (optional, O(N)).
        // For production, a bitmap would be used; here we keep it simple.
        freeList_.push_back(idx);
        --allocatedCount_;
    }

    // Capture the current allocator state.
    Snapshot snapshot() const {
        Snapshot snap;
        snap.freeListCopy = freeList_;               // copy of free list (stack order preserved)
        snap.allocatedCountCopy = allocatedCount_;
        return snap;
    }

    // Restore a previously captured state.
    void restore(const Snapshot& snap) {
        freeList_ = snap.freeListCopy;
        allocatedCount_ = snap.allocatedCountCopy;
    }

    size_t blockSize() const noexcept { return blockSize_; }
    size_t totalBlocks() const noexcept { return totalBlocks_; }
    size_t allocatedBlocks() const noexcept { return allocatedCount_; }

private:
    size_t blockSize_;
    size_t totalBlocks_;
    std::vector<char> pool_;
    std::vector<size_t> freeList_; // stack semantics
    size_t allocatedCount_;

    // Compute block index from a raw pointer.
    size_t offsetFromPtr(void* ptr) const {
        char* base = const_cast<char*>(pool_.data());
        char* cptr = static_cast<char*>(ptr);
        if (cptr < base) {
            throw std::out_of_range("pointer below pool base");
        }
        size_t diff = static_cast<size_t>(cptr - base);
        if (diff % blockSize_ != 0) {
            throw std::invalid_argument("pointer not aligned to block size");
        }
        return diff / blockSize_;
    }
};

} // namespace cairn
