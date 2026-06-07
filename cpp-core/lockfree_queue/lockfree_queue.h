#pragma once
#ifdef _MSC_VER
#pragma warning(disable : 4324)
#endif

#include <atomic>
#include <cstddef>
#include <thread>
#include <type_traits>
#include <expected>
#include "message_types.h"

namespace trading {

/**
 * @brief Multi-Producer Single-Consumer lock-free ring buffer
 * 
 * A thread-safe lock-free queue that supports multiple producers and a single consumer.
 * Stores items by value - no heap allocation per push. Uses sequence numbers per slot
 * to prevent ABA problem on slot reuse.
 * 
 * @tparam T The type of items to store. Must be trivially copyable.
 * @tparam Size The capacity of the queue. MUST be a power of 2.
 */
template<typename T, size_t Size>
class LockFreeQueue {
    static_assert(Size > 0 && (Size & (Size - 1)) == 0,
                  "LockFreeQueue Size must be a power of 2");
    static_assert(std::is_trivially_copyable_v<T>,
                  "T must be trivially copyable");

    struct Slot {
        std::atomic<size_t> seq;
        T data;
    };

public:
    /**
     * @brief Construct a new LockFreeQueue object
     */
    LockFreeQueue() {
        for (size_t i = 0; i < Size; ++i) {
            m_buffer[i].seq.store(i, std::memory_order_relaxed);
        }
    }

    ~LockFreeQueue() = default;

    /**
     * @brief Push an item to the queue
     * 
     * @param item The item to push
     * @return std::expected<void, QueueError> Empty on success, QueueError::Full if queue is full
     */
    [[nodiscard]] std::expected<void, QueueError> push(const T& item) {
        size_t tail;
        do {
            tail = m_tail.load(std::memory_order_relaxed);
            size_t head = m_head.load(std::memory_order_acquire);
            if ((tail - head) >= Size) {
                return std::unexpected(QueueError::Full);
            }
        } while (!m_tail.compare_exchange_weak(tail, tail + 1,
                                                  std::memory_order_release,
                                                  std::memory_order_relaxed));

        Slot& slot = m_buffer[tail & (Size - 1)];
        while (slot.seq.load(std::memory_order_acquire) != tail) {
            std::this_thread::yield();
        }

        slot.data = item;
        slot.seq.store(tail + 1, std::memory_order_release);
        return {};
    }

    /**
     * @brief Pop an item from the queue
     * 
     * @return std::expected<T, QueueError> The popped item on success, QueueError::Empty if queue is empty
     */
    [[nodiscard]] std::expected<T, QueueError> pop() {
        size_t head = m_head.load(std::memory_order_relaxed);
        size_t idx = head & (Size - 1);
        Slot& slot = m_buffer[idx];

        if (slot.seq.load(std::memory_order_acquire) != head + 1) {
            return std::unexpected(QueueError::Empty);
        }

        T out = slot.data;
        slot.seq.store(head + Size, std::memory_order_release);
        m_head.store(head + 1, std::memory_order_release);
        return out;
    }

    /**
     * @brief Get the current size of the queue
     * 
     * @return size_t Number of items in the queue
     */
    size_t size() const {
        size_t tail = m_tail.load(std::memory_order_relaxed);
        size_t head = m_head.load(std::memory_order_relaxed);
        return tail - head;
    }

    /**
     * @brief Check if the queue is empty
     * 
     * @return true if the queue is empty, false otherwise
     */
    bool empty() const {
        size_t tail = m_tail.load(std::memory_order_acquire);
        size_t head = m_head.load(std::memory_order_acquire);
        return head == tail;
    }

    LockFreeQueue(const LockFreeQueue&) = delete;
    LockFreeQueue& operator=(const LockFreeQueue&) = delete;

private:
    /** @brief Internal slot structure with sequence number for ABA prevention */
    struct Slot {
        std::atomic<size_t> seq;
        T data;
    };

    /** @brief Head index for consumer */
    alignas(64) std::atomic<size_t> m_head{0};
    /** @brief Tail index for producers */
    alignas(64) std::atomic<size_t> m_tail{0};
    /** @brief Ring buffer of slots */
    Slot m_buffer[Size];
};

} // namespace trading
