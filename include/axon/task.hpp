/**
 * @file task.hpp
 * @brief Task abstraction for real-time processing
 */

#pragma once

#include <atomic>
#include <memory>

#include "axon/lifecycle.hpp"
#include "axon/queue.hpp"

namespace axon {
/**
 * @brief Task interface combining lifecycle and identity
 *
 * Tasks are the fundamental unit of work in axon. They support initialization,
 * execution, and proper cleanup. Tasks can be identified by a unique ID and
 * name.
 */

class ITask : public ILifecycle {
  public:
    virtual ~ITask() = default;

    /**
     * @brief Get current lifecycle state
     * @return Current state
     */
    virtual LifecycleState getState() const noexcept = 0;

    /**
     * @brief Execute the task
     * @return std::expected<void, std::error_code>
     */
    virtual std::expected<void, std::error_code> execute() noexcept = 0;
};

/**
 * @brief Concrete implementation of ITask with minimal lifecycle management
 *
 * Task provides the core execution model: initialize, execute, shutdown.
 * Subclasses override protected hook methods to define custom behavior.
 *
 * Task is templated on DataType to allow type-safe data passing:
 * - Task<void> - No data processing (default)
 * - Task<int> - Process integers via input queue
 * - Task<MyStruct> - Process custom data types via input queue
 *
 * For Task<DataType>, subclasses manually pop data from the queue using
 * popInput() within their onExecute() implementation. This allows flexible
 * processing patterns: single-item, batch, or custom logic.
 *
 * Template specialization happens at compile time in each translation unit.
 * The interface (ITask) is non-templated, so plugin boundaries remain ABI-safe.
 */
template <typename DataType = void> class Task : public ITask {
  public:
    /**
     * @brief Construct a task with a name
     * @param name Task name
     * @param inputCapacity Capacity of input queue (default 256)
     */
    explicit Task(const std::string &name, size_t inputCapacity = 256)
        : _id(_nextId.fetch_add(1, std::memory_order_relaxed)), _name(name),
          _state(LifecycleState::Created), _inputQueue(inputCapacity) {}

    virtual ~Task() = default;

    // ILifecycle interface
    std::expected<void, std::error_code> initialize() override {
        LifecycleState expected = LifecycleState::Created;
        if (!_state.compare_exchange_strong(expected,
                                            LifecycleState::Initialized,
                                            std::memory_order_acq_rel)) {
            return std::unexpected(make_error_code(ErrorCode::InvalidState));
        }

        if (!onInitialize()) {
            _state.store(LifecycleState::Failed, std::memory_order_release);
            return std::unexpected(
                make_error_code(ErrorCode::InitializationFailed));
        }

        return {};
    }

    bool isInitialized() const noexcept override {
        auto state = _state.load(std::memory_order_acquire);
        return state != LifecycleState::Created &&
               state != LifecycleState::Failed;
    }

    std::expected<void, std::error_code> start() override {
        LifecycleState expected = LifecycleState::Initialized;
        if (!_state.compare_exchange_strong(expected, LifecycleState::Running,
                                            std::memory_order_acq_rel)) {
            // Allow restart from stopped state
            expected = LifecycleState::Stopped;
            if (!_state.compare_exchange_strong(expected,
                                                LifecycleState::Running,
                                                std::memory_order_acq_rel)) {
                return std::unexpected(
                    make_error_code(ErrorCode::InvalidState));
            }
        }

        return {};
    }

    void stop() override {
        LifecycleState expected = LifecycleState::Running;
        if (!_state.compare_exchange_strong(expected, LifecycleState::Stopped,
                                            std::memory_order_acq_rel)) {
            return; // Already stopped or not running
        }

        onShutdown();
    }

    bool isRunning() const noexcept override {
        return _state.load(std::memory_order_acquire) ==
               LifecycleState::Running;
    }

    void shutdown() override {
        LifecycleState current = _state.load(std::memory_order_acquire);
        if (current == LifecycleState::CleanedUp) {
            return; // Already shut down
        }

        if (current == LifecycleState::Running) {
            stop();
        }

        onShutdown();
        _state.store(LifecycleState::CleanedUp, std::memory_order_release);
    }

    bool isShutdown() const noexcept override {
        return _state.load(std::memory_order_acquire) ==
               LifecycleState::CleanedUp;
    }

    uint64_t getId() const noexcept override { return _id; }

    const std::string &getName() const noexcept override { return _name; }

    void setName(const std::string &name) override { _name = name; }

    // ITask interface
    LifecycleState getState() const noexcept override {
        return _state.load(std::memory_order_acquire);
    }

    std::expected<void, std::error_code> execute() noexcept override {
        if (!isRunning()) {
            return std::unexpected(make_error_code(ErrorCode::NotRunning));
        }

        if (!onExecute()) {
            _state.store(LifecycleState::Failed, std::memory_order_release);
            return std::unexpected(make_error_code(ErrorCode::ExecutionFailed));
        }

        return {};
    }

    /**
     * @brief Enqueue data to be processed
     * @param data Data to process
     * @return true if enqueued successfully, false if queue is full
     */
    bool enqueueInput(DataType &&data) {
        return _inputQueue.enqueue(std::move(data));
    }

    /**
     * @brief Enqueue data (const reference overload)
     * @param data Data to process
     * @return true if enqueued successfully, false if queue is full
     */
    bool enqueueInput(const DataType &data) {
        return _inputQueue.enqueue(data);
    }

    /**
     * @brief Check if input queue has pending data
     * @return true if data is available
     */
    bool hasInputData() const noexcept { return !_inputQueue.isEmpty(); }

    /**
     * @brief Get approximate number of items in input queue
     * @return Approximate size (lock-free approximation)
     */
    size_t inputQueueSize() const noexcept {
        return _inputQueue.approximateSize();
    }

  protected:
    /**
     * @brief Initialize implementation (called by initialize())
     * @return true if successful, false otherwise
     */
    virtual bool onInitialize() = 0;

    /**
     * @brief Execute implementation
     *
     * For Task<DataType>, subclasses should call popInput() to manually
     * dequeue data from the input queue. This allows processing one item,
     * multiple items, or implementing custom batching logic.
     *
     * @return true if successful, false otherwise
     */
    virtual bool onExecute() = 0;

    /**
     * @brief Shutdown implementation (called by stop() and cleanup())
     */
    virtual void onShutdown() = 0;

    /**
     * @brief Pop a single item from the input queue
     *
     * Call this method from onExecute() to manually dequeue data.
     * Returns std::nullopt if the queue is empty.
     *
     * @return std::optional<DataType> containing the data, or std::nullopt if empty
     */
    std::optional<DataType> popInput() {
        return _inputQueue.dequeue();
    }

    /**
     * @brief Access the input queue directly
     * @return Reference to the input queue
     */
    SPSCQueue<DataType> &getInputQueue() noexcept { return _inputQueue; }

    const SPSCQueue<DataType> &getInputQueue() const noexcept {
        return _inputQueue;
    }

  private:
    uint64_t _id;
    std::string _name;
    std::atomic<LifecycleState> _state;
    SPSCQueue<DataType> _inputQueue;

    static std::atomic<uint64_t> _nextId;
};

// Template specialization for Task<void> - no data processing
template <> class Task<void> : public ITask {
  public:
    explicit Task(const std::string &name, size_t = 256)
        : _id(_nextId.fetch_add(1, std::memory_order_relaxed)), _name(name),
          _state(LifecycleState::Created) {}

    virtual ~Task<void>() = default;

    // ILifecycle interface
    std::expected<void, std::error_code> initialize() override;
    bool isInitialized() const noexcept override;
    std::expected<void, std::error_code> start() override;
    void stop() override;
    bool isRunning() const noexcept override;
    void shutdown() override;
    bool isShutdown() const noexcept override;
    uint64_t getId() const noexcept override;
    const std::string &getName() const noexcept override;
    void setName(const std::string &name) override;

    // ITask interface
    LifecycleState getState() const noexcept override;
    std::expected<void, std::error_code> execute() noexcept override;

  protected:
    virtual bool onInitialize() = 0;
    virtual bool onExecute() = 0;
    virtual void onShutdown() = 0;

  private:
    uint64_t _id;
    std::string _name;
    std::atomic<LifecycleState> _state;

    static std::atomic<uint64_t> _nextId;
};

// ============================================================================
// Template static member initialization
// ============================================================================

template <typename DataType> std::atomic<uint64_t> Task<DataType>::_nextId{0};

} // namespace axon
