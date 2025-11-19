/**
 * @file task.cpp
 * @brief Implementation of Task<void> specialization
 *
 * The generic template Task<T> implementations are defined inline in task.hpp
 * to ensure they're available in all translation units that use them.
 * Only Task<void> is specialized and defined here.
 */

#include "axon/task.hpp"

namespace axon {

// ============================================================================
// Template specialization for Task<void> - backward compatible
// ============================================================================

std::atomic<uint64_t> Task<void>::_nextId{0};

std::expected<void, std::error_code> Task<void>::initialize() {
    LifecycleState expected = LifecycleState::Created;
    if (!_state.compare_exchange_strong(expected, LifecycleState::Initialized,
                                        std::memory_order_acq_rel)) {
        return std::unexpected(make_error_code(ErrorCode::InvalidState));
    }

    if (!onInitialize()) {
        _state.store(LifecycleState::Failed, std::memory_order_release);
        return std::unexpected(make_error_code(ErrorCode::InitializationFailed));
    }

    return {};
}

bool Task<void>::isInitialized() const noexcept {
    auto state = _state.load(std::memory_order_acquire);
    return state != LifecycleState::Created && state != LifecycleState::Failed;
}

std::expected<void, std::error_code> Task<void>::start() {
    LifecycleState expected = LifecycleState::Initialized;
    if (!_state.compare_exchange_strong(expected, LifecycleState::Running,
                                        std::memory_order_acq_rel)) {
        // Allow restart from stopped state
        expected = LifecycleState::Stopped;
        if (!_state.compare_exchange_strong(expected, LifecycleState::Running,
                                            std::memory_order_acq_rel)) {
            return std::unexpected(make_error_code(ErrorCode::InvalidState));
        }
    }

    return {};
}

std::expected<void, std::error_code> Task<void>::execute() noexcept {
    if (!isRunning()) {
        return std::unexpected(make_error_code(ErrorCode::NotRunning));
    }

    if (!onExecute()) {
        _state.store(LifecycleState::Failed, std::memory_order_release);
        return std::unexpected(make_error_code(ErrorCode::ExecutionFailed));
    }

    return {};
}

void Task<void>::stop() {
    LifecycleState expected = LifecycleState::Running;
    if (!_state.compare_exchange_strong(expected, LifecycleState::Stopped,
                                        std::memory_order_acq_rel)) {
        return; // Already stopped or not running
    }

    onShutdown();
}

bool Task<void>::isRunning() const noexcept {
    return _state.load(std::memory_order_acquire) == LifecycleState::Running;
}

void Task<void>::shutdown() {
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

bool Task<void>::isShutdown() const noexcept {
    return _state.load(std::memory_order_acquire) == LifecycleState::CleanedUp;
}

uint64_t Task<void>::getId() const noexcept {
    return _id;
}

const std::string& Task<void>::getName() const noexcept {
    return _name;
}

void Task<void>::setName(const std::string& name) {
    _name = name;
}

LifecycleState Task<void>::getState() const noexcept {
    return _state.load(std::memory_order_acquire);
}

} // namespace axon
