#include <cassert>

#pragma once

#include <atomic>
#include <cstddef>
#include <new>
#include <type_traits>
#include <utility>

namespace lsm {

// Helper to check power of two at compile time
template <std::size_t N>
constexpr bool is_power_of_two() {
    return N != 0 && (N & (N - 1)) == 0;
}

/**
 * @brief Lock‑free single‑producer single‑consumer ring buffer.
 *
 * The implementation is wait‑free for both producer and consumer
 * when the buffer is not full/empty respectively. It uses only
 * std::atomic operations and does not allocate memory after construction.
 *
 * @tparam T          Type of element stored.
 * @tparam Capacity   Buffer capacity; must be a power of two.
 */
template <typename T, std::size_t Capacity>
class LockFreeRingBuffer {
    static_assert(is_power_of_two<Capacity>(), "Capacity must be a power of two");
    static_assert(Capacity >= 2, "Capacity must be at least 2");

public:
    LockFreeRingBuffer() noexcept
        : head_(0), tail_(0) {};

    // Non‑copyable, non‑movable (the atomic indices must stay stable)
    LockFreeRingBuffer(const LockFreeRingBuffer&) = delete;
    LockFreeRingBuffer& operator=(const LockFreeRingBuffer&) = delete;

    ~LockFreeRingBuffer() {
        // Destroy any remaining objects
        while (pop(dummy_)) { /* empty */ }
    }

    /**
     * @brief Enqueue an element.
     *
     * @param value Element to store (may be moved).
     * @return true  on success.
     * @return false if the buffer is full.
     */
    bool push(T&& value) noexcept(std::is_nothrow_move_constructible<T>::value) {
        const std::size_t tail = tail_.load(std::memory_order_relaxed);
        const std::size_t next_tail = increment(tail);
        if (next_tail == head_.load(std::memory_order_acquire)) {
            // Buffer full
            return false;
        }
        // Placement‑new into storage
        new (&storage_[index(tail)]) T(std::move(value));
        tail_.store(next_tail, std::memory_order_release);
        return true;
    }

    /**
     * @brief Enqueue a copy of an element.
     *
     * @param value Element to copy.
     * @return true  on success.
     * @return false if the buffer is full.
     */
    bool push(const T& value) noexcept(std::is_nothrow_copy_constructible<T>::value) {
        const std::size_t tail = tail_.load(std::memory_order_relaxed);
        const std::size_t next_tail = increment(tail);
        if (next_tail == head_.load(std::memory_order_acquire)) {
            return false;
        }
        new (&storage_[index(tail)]) T(value);
        tail_.store(next_tail, std::memory_order_release);
        return true;
    }

    /**
     * @brief Dequeue an element.
     *
     * @param out Reference where the removed element will be stored.
     * @return true  on success.
     * @return false if the buffer is empty.
     */
    bool pop(T& out) noexcept(std::is_nothrow_move_constructible<T>::value) {
        const std::size_t head = head_.load(std::memory_order_relaxed);
        if (head == tail_.load(std::memory_order_acquire)) {
            // Buffer empty
            return false;
        }
        T* ptr = reinterpret_cast<T*>(&storage_[index(head)]);
        out = std::move(*ptr);
        // Explicitly destroy the object
        ptr->~T();
        head_.store(increment(head), std::memory_order_release);
        return true;
    }

    /** @brief Check whether the buffer is empty. */
    bool empty() const noexcept {
        return head_.load(std::memory_order_acquire) == tail_.load(std::memory_order_acquire);
    }

    /** @brief Check whether the buffer is full. */
    bool full() const noexcept {
        const std::size_t next_tail = increment(tail_.load(std::memory_order_acquire));
        return next_tail == head_.load(std::memory_order_acquire);
    }

private:
    // Compute storage index using mask (capacity is power of two)
    static constexpr std::size_t mask = Capacity - 1;
    static constexpr std::size_t index(std::size_t i) noexcept { return i & mask; }
    static constexpr std::size_t increment(std::size_t i) noexcept { return i + 1; }

    // Raw storage for elements
    alignas(alignof(T)) unsigned char storage_[Capacity * sizeof(T)];
    std::atomic<std::size_t> head_;
    std::atomic<std::size_t> tail_;
    // Dummy variable used in destructor pop loop
    T dummy_;
};

} // namespace lsm
