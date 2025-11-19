/**
 * @file thread.cpp
 * @brief Implementation of Thread class
 */

#include "axon/thread.hpp"

namespace axon {

Thread::Thread(std::shared_ptr<ITask> task)
    : _task(std::move(task))
    , _running(false) {

    if (!_task) {
        throw std::invalid_argument("Task cannot be null");
    }
}

Thread::~Thread() {
    stop();
}

bool Thread::start() {
    bool expected = false;
    if (!_running.compare_exchange_strong(expected, true)) {
        return false; // Already running
    }

    // Start the thread
    _thread = std::jthread([this](std::stop_token stopToken) {
        threadLoop(stopToken);
    });

    return true;
}

void Thread::stop() {
    if (_thread.joinable()) {
        _thread.request_stop();
        _cv.notify_one();
        _thread.join();
    }
    _running.store(false);
}

bool Thread::isRunning() const noexcept {
    return _running.load();
}

std::shared_ptr<ITask> Thread::getTask() const noexcept {
    return _task;
}

void Thread::threadLoop(std::stop_token stopToken) {
    // Initialize task
    auto initResult = _task->initialize();
    if (!initResult) {
        _running.store(false);
        return;
    }

    // Start task (transitions to Running state)
    auto startResult = _task->start();
    if (!startResult) {
        _task->shutdown();
        _running.store(false);
        return;
    }

    // Execute the task repeatedly until stop is requested
    while (!stopToken.stop_requested()) {
        auto execResult = _task->execute();
        if (!execResult) {
            break;
        }

        // Check if task is still running
        if (!_task->isRunning()) {
            break;
        }

        // Brief sleep to avoid busy loop
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }

    // Stop and shutdown task
    _task->stop();
    _task->shutdown();

    _running.store(false);
    _cv.notify_one();
}

} // namespace axon
