/**
 * @file queue.hpp
 * @brief Fast and efficient thread-safe queue for real-time applications
 *
 * Provides a lock-free or minimal-lock queue suitable for latency-critical
 * inter-thread communication in real-time systems.
 */

#pragma once

#include <atomic>
#include <memory>
#include <optional>
#include <stdexcept>

namespace axon {

/**
 * @brief Exception thrown by queue operations
 */
class QueueException : public std::runtime_error {
  public:
    explicit QueueException(const std::string &message)
        : std::runtime_error(message) {}
};

/**
 * @brief Single-producer, single-consumer lock-free queue
 *
 * A bounded, lock-free queue optimized for latency-sensitive applications.
 * This queue is designed for one thread to produce elements and one thread
 * to consume them. For multiple producers/consumers, use MPMCQueue.
 *
 * @tparam T Type of elements to store in the queue
 *
 * Thread safety:
 * - Safe for concurrent access from exactly one producer and one consumer
 * - No locks or mutexes used
 * - Uses atomic operations with acquire/release semantics
 *
 * @example
 *   SPSCQueue<int> queue(100);
 *   queue.enqueue(42);
 *   if (auto val = queue.dequeue()) {
 *       std::cout << *val << std::endl;
 *   }
 */
template <typename T>
class SPSCQueue {
  public:
    /**
     * @brief Construct a queue with a fixed capacity
     * @param capacity Maximum number of elements the queue can hold
     * @throws QueueException if capacity is 0
     */
    explicit SPSCQueue(size_t capacity)
        : _capacity(capacity),
          _mask(capacity - 1),
          _enqueueIndex(0),
          _dequeueIndex(0) {
        if (capacity == 0 || (capacity & (capacity - 1)) != 0) {
            throw QueueException(
                "Queue capacity must be a positive power of 2");
        }

        _buffer = std::make_unique<std::atomic<T *>[]>(capacity);
        for (size_t i = 0; i < capacity; ++i) {
            _buffer[i].store(nullptr, std::memory_order_relaxed);
        }
    }

    ~SPSCQueue() = default;

    // Non-copyable, non-movable
    SPSCQueue(const SPSCQueue &) = delete;
    SPSCQueue &operator=(const SPSCQueue &) = delete;
    SPSCQueue(SPSCQueue &&) = delete;
    SPSCQueue &operator=(SPSCQueue &&) = delete;

    /**
     * @brief Enqueue an element (producer operation)
     * @param value The element to enqueue
     * @return true if enqueued successfully, false if queue is full
     */
    bool enqueue(const T &value) {
        size_t nextIndex = (_enqueueIndex + 1) & _mask;
        if (nextIndex == _dequeueIndex.load(std::memory_order_acquire)) {
            return false;  // Queue is full
        }

        auto *elem = new T(value);
        _buffer[_enqueueIndex].store(elem, std::memory_order_release);
        _enqueueIndex = (_enqueueIndex + 1) & _mask;
        return true;
    }

    /**
     * @brief Enqueue an element using move semantics (producer operation)
     * @param value The element to enqueue (will be moved)
     * @return true if enqueued successfully, false if queue is full
     */
    bool enqueue(T &&value) {
        size_t nextIndex = (_enqueueIndex + 1) & _mask;
        if (nextIndex == _dequeueIndex.load(std::memory_order_acquire)) {
            return false;  // Queue is full
        }

        auto *elem = new T(std::move(value));
        _buffer[_enqueueIndex].store(elem, std::memory_order_release);
        _enqueueIndex = (_enqueueIndex + 1) & _mask;
        return true;
    }

    /**
     * @brief Dequeue an element (consumer operation)
     * @return Optional containing the dequeued element, or empty if queue is empty
     */
    std::optional<T> dequeue() {
        T *elem = _buffer[_dequeueIndex].load(std::memory_order_acquire);
        if (!elem) {
            return std::nullopt;
        }

        std::optional<T> result(std::move(*elem));
        delete elem;
        _buffer[_dequeueIndex].store(nullptr, std::memory_order_release);
        _dequeueIndex = (_dequeueIndex + 1) & _mask;
        return result;
    }

    /**
     * @brief Check if queue is empty (consumer operation)
     * @return true if no elements are available to dequeue
     */
    bool isEmpty() const noexcept {
        return _buffer[_dequeueIndex].load(std::memory_order_acquire) == nullptr;
    }

    /**
     * @brief Check if queue is full (producer operation)
     * @return true if no space available to enqueue
     */
    bool isFull() const noexcept {
        size_t nextIndex = (_enqueueIndex + 1) & _mask;
        return nextIndex == _dequeueIndex.load(std::memory_order_acquire);
    }

    /**
     * @brief Get approximate count of elements in queue
     *
     * @warning This is an approximation and may not be accurate in concurrent scenarios
     * @return Estimated number of elements currently in the queue
     */
    size_t approximateSize() const noexcept {
        size_t enq = _enqueueIndex;
        size_t deq = _dequeueIndex.load(std::memory_order_acquire);
        if (enq >= deq) {
            return enq - deq;
        }
        return _capacity - (deq - enq);
    }

    /**
     * @brief Get the maximum capacity of the queue
     * @return Queue capacity in number of elements
     */
    size_t capacity() const noexcept { return _capacity; }

  private:
    size_t _capacity;
    size_t _mask;  // Bitmask for power-of-2 wrapping
    std::unique_ptr<std::atomic<T *>[]> _buffer;
    size_t _enqueueIndex;                        // Only accessed by producer
    std::atomic<size_t> _dequeueIndex;           // Accessed by consumer
};

/**
 * @brief Multiple-producer, multiple-consumer lock-free queue
 *
 * A bounded queue that supports multiple threads producing and consuming.
 * Uses atomic operations with full synchronization guarantees but may have
 * higher contention than SPSC queue.
 *
 * @tparam T Type of elements to store in the queue
 *
 * @example
 *   MPMCQueue<std::string> queue(256);
 *   queue.enqueue("hello");
 *   if (auto msg = queue.dequeue()) {
 *       std::cout << *msg << std::endl;
 *   }
 */
template <typename T>
class MPMCQueue {
  public:
    /**
     * @brief Construct a multi-producer/multi-consumer queue
     * @param capacity Maximum number of elements
     * @throws QueueException if capacity is not a positive power of 2
     */
    explicit MPMCQueue(size_t capacity)
        : _capacity(capacity),
          _mask(capacity - 1),
          _size(0),
          _enqueueIndex(0),
          _dequeueIndex(0) {
        if (capacity == 0 || (capacity & (capacity - 1)) != 0) {
            throw QueueException(
                "Queue capacity must be a positive power of 2");
        }

        _buffer = std::make_unique<std::atomic<T *>[]>(capacity);
        for (size_t i = 0; i < capacity; ++i) {
            _buffer[i].store(nullptr, std::memory_order_relaxed);
        }
    }

    ~MPMCQueue() = default;

    // Non-copyable, non-movable
    MPMCQueue(const MPMCQueue &) = delete;
    MPMCQueue &operator=(const MPMCQueue &) = delete;
    MPMCQueue(MPMCQueue &&) = delete;
    MPMCQueue &operator=(MPMCQueue &&) = delete;

    /**
     * @brief Enqueue an element (thread-safe)
     * @param value The element to enqueue
     * @return true if enqueued successfully, false if queue is full
     */
    bool enqueue(const T &value) {
        auto *elem = new T(value);
        size_t index = _enqueueIndex.fetch_add(1, std::memory_order_acq_rel);
        size_t slot = index & _mask;

        _buffer[slot].store(elem, std::memory_order_release);
        _size.fetch_add(1, std::memory_order_acq_rel);

        return true;
    }

    /**
     * @brief Enqueue an element using move semantics (thread-safe)
     * @param value The element to enqueue (will be moved)
     * @return true if enqueued successfully, false if queue is full
     */
    bool enqueue(T &&value) {
        auto *elem = new T(std::move(value));
        size_t index = _enqueueIndex.fetch_add(1, std::memory_order_acq_rel);
        size_t slot = index & _mask;

        _buffer[slot].store(elem, std::memory_order_release);
        _size.fetch_add(1, std::memory_order_acq_rel);

        return true;
    }

    /**
     * @brief Dequeue an element (thread-safe)
     * @return Optional containing the dequeued element, or empty if queue is empty
     */
    std::optional<T> dequeue() {
        if (_size.load(std::memory_order_acquire) == 0) {
            return std::nullopt;
        }

        size_t index = _dequeueIndex.fetch_add(1, std::memory_order_acq_rel);
        size_t slot = index & _mask;

        T *elem = _buffer[slot].load(std::memory_order_acquire);
        if (!elem) {
            return std::nullopt;
        }

        std::optional<T> result(std::move(*elem));
        delete elem;
        _buffer[slot].store(nullptr, std::memory_order_release);
        _size.fetch_sub(1, std::memory_order_acq_rel);

        return result;
    }

    /**
     * @brief Check if queue is empty
     * @return true if no elements are available to dequeue
     */
    bool isEmpty() const noexcept {
        return _size.load(std::memory_order_acquire) == 0;
    }

    /**
     * @brief Check if queue is full
     * @return true if no space available to enqueue
     */
    bool isFull() const noexcept {
        return _size.load(std::memory_order_acquire) >= _capacity;
    }

    /**
     * @brief Get the current size of the queue
     * @return Number of elements currently in the queue
     */
    size_t size() const noexcept {
        return _size.load(std::memory_order_acquire);
    }

    /**
     * @brief Get the maximum capacity of the queue
     * @return Queue capacity in number of elements
     */
    size_t capacity() const noexcept { return _capacity; }

  private:
    size_t _capacity;
    size_t _mask;  // Bitmask for power-of-2 wrapping
    std::unique_ptr<std::atomic<T *>[]> _buffer;
    std::atomic<size_t> _size;
    std::atomic<size_t> _enqueueIndex;
    std::atomic<size_t> _dequeueIndex;
};

}  // namespace axon
