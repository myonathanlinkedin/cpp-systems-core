#include <algorithm>
#include <stdexcept>

#include "types.hpp"

namespace pmem {

BuddyAllocator::BuddyAllocator(std::size_t minOrder, std::size_t maxOrder)
    : minOrder_(minOrder),
      maxOrder_(maxOrder),
      totalSize_(std::size_t(1) << maxOrder),
      leafCount_(totalSize_ >> minOrder),
      freeLists_(maxOrder + 1),
      freeSets_(maxOrder + 1),
      leafWear_(leafCount_, 0)
{
    // Initially the whole memory is a single free block of maxOrder.
    freeLists_[maxOrder].push_back(0);
    freeSets_[maxOrder].insert(0);
}

std::size_t BuddyAllocator::orderForSize(std::size_t size) const {
    std::size_t needed = std::max(size, std::size_t(1) << minOrder_);
    std::size_t order = minOrder_;
    while ((std::size_t(1) << order) < needed) {
        ++order;
        if (order > maxOrder_) break;
    }
    return order;
}

std::size_t BuddyAllocator::blockIndex(std::size_t offset, std::size_t order) const {
    return offset >> order;
}

std::size_t BuddyAllocator::blockOffset(std::size_t index, std::size_t order) const {
    return index << order;
}

std::size_t BuddyAllocator::buddyOffset(std::size_t offset, std::size_t order) const {
    std::size_t index = blockIndex(offset, order);
    std::size_t buddyIdx = index ^ 1; // flip lowest bit
    return blockOffset(buddyIdx, order);
}

void BuddyAllocator::splitBlock(std::size_t order) {
    // Split one block from a higher order into two buddies of (order-1).
    if (order > maxOrder_ || freeLists_[order].empty()) return;
    std::size_t block = freeLists_[order].back();
    freeLists_[order].pop_back();
    freeSets_[order].erase(block);

    std::size_t halfSize = blockSize(order - 1);
    std::size_t left = block;
    std::size_t right = block + halfSize;

    freeLists_[order - 1].push_back(left);
    freeLists_[order - 1].push_back(right);
    freeSets_[order - 1].insert(left);
    freeSets_[order - 1].insert(right);
}

std::size_t BuddyAllocator::allocate(std::size_t size) {
    std::size_t targetOrder = orderForSize(size);
    if (targetOrder > maxOrder_) return SIZE_MAX;

    // Find the smallest order >= targetOrder that has a free block.
    std::size_t curOrder = targetOrder;
    while (curOrder <= maxOrder_ && freeLists_[curOrder].empty()) {
        ++curOrder;
    }
    if (curOrder > maxOrder_) return SIZE_MAX; // out of memory

    // Split down to targetOrder, always picking the block with minimal wear.
    while (curOrder > targetOrder) {
        splitBlock(curOrder);
        --curOrder;
    }

    // Choose block with minimal wear among free blocks of targetOrder.
    std::size_t bestIdx = SIZE_MAX;
    std::uint64_t bestWear = UINT64_MAX;
    for (std::size_t i = 0; i < freeLists_[targetOrder].size(); ++i) {
        std::size_t off = freeLists_[targetOrder][i];
        std::uint64_t w = wearSum(off, targetOrder);
        if (w < bestWear) {
            bestWear = w;
            bestIdx = i;
        }
    }
    if (bestIdx == SIZE_MAX) return SIZE_MAX; // should not happen

    std::size_t offset = freeLists_[targetOrder][bestIdx];
    // Remove chosen block from free list/set.
    freeLists_[targetOrder].erase(freeLists_[targetOrder].begin() + bestIdx);
    freeSets_[targetOrder].erase(offset);

    // Update wear counters.
    incrementWear(offset, targetOrder);
    return offset;
}

void BuddyAllocator::incrementWear(std::size_t offset, std::size_t order) {
    std::size_t leafSize = blockSize(minOrder_);
    std::size_t blockSizeBytes = blockSize(order);
    std::size_t startLeaf = offset >> minOrder_;
    std::size_t leafCount = blockSizeBytes >> minOrder_;
    for (std::size_t i = 0; i < leafCount; ++i) {
        leafWear_[startLeaf + i] += 1;
    }
}

std::uint64_t BuddyAllocator::wearSum(std::size_t offset, std::size_t order) const {
    std::size_t leafSize = blockSize(minOrder_);
    std::size_t blockSizeBytes = blockSize(order);
    std::size_t startLeaf = offset >> minOrder_;
    std::size_t leafCount = blockSizeBytes >> minOrder_;
    std::uint64_t sum = 0;
    for (std::size_t i = 0; i < leafCount; ++i) {
        sum += leafWear_[startLeaf + i];
    }
    return sum;
}

void BuddyAllocator::deallocate(std::size_t offset, std::size_t size) {
    std::size_t order = orderForSize(size);
    // Simple validation: offset must be aligned to block size.
    if (offset % blockSize(order) != 0) {
        throw std::invalid_argument("Invalid deallocation offset/alignment");
    }
    // Insert block into free list/set and attempt coalescence.
    freeLists_[order].push_back(offset);
    freeSets_[order].insert(offset);
    coalesce(offset, order);
}

void BuddyAllocator::coalesce(std::size_t offset, std::size_t order) {
    while (order < maxOrder_) {
        std::size_t buddy = buddyOffset(offset, order);
        auto it = freeSets_[order].find(buddy);
        if (it == freeSets_[order].end()) break; // buddy not free

        // Remove buddy from free structures.
        freeSets_[order].erase(it);
        auto &vec = freeLists_[order];
        vec.erase(std::remove(vec.begin(), vec.end(), buddy), vec.end());

        // Remove current block from free structures.
        freeSets_[order].erase(offset);
        vec.erase(std::remove(vec.begin(), vec.end(), offset), vec.end());

        // Merge into higher order block.
        offset = std::min(offset, buddy);
        ++order;
        freeLists_[order].push_back(offset);
        freeSets_[order].insert(offset);
    }
}

std::uint64_t BuddyAllocator::leafWear(std::size_t offset) const {
    if (offset >= totalSize_) throw std::out_of_range("offset out of range");
    std::size_t leafIdx = offset >> minOrder_;
    return leafWear_[leafIdx];
}

} // namespace pmem
