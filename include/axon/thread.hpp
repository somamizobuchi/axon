/**
 * @file thread.hpp
 * @brief Thread-based task execution using std::jthread
 */

#pragma once

#include <condition_variable>
#include <memory>
#include <mutex>
#include <thread>

#include "axon/task.hpp"

namespace axon {

/**
 * @brief Executes a task in a dedicated thread
 *
 * Thread uses composition to run an ITask in a separate thread. The task's
 * lifecycle methods are called in the thread context.
 */
class Thread {
  public:
    /**
     * @brief Construct a thread with a task to execute
     * @param task Shared pointer to the task to execute
     */
    explicit Thread(std::shared_ptr<ITask> task);

    ~Thread();

    // Non-copyable, non-movable
    Thread(const Thread &) = delete;
    Thread &operator=(const Thread &) = delete;
    Thread(Thread &&) = delete;
    Thread &operator=(Thread &&) = delete;

    /**
     * @brief Start the thread and execute the task
     * @return true if thread started successfully
     */
    bool start();

    /**
     * @brief Stop the thread
     */
    void stop();

    /**
     * @brief Check if thread is currently running
     * @return true if thread is active
     */
    bool isRunning() const noexcept;

    /**
     * @brief Get the task being executed
     * @return Shared pointer to the task
     */
    std::shared_ptr<ITask> getTask() const noexcept;

  private:
    /**
     * @brief Main thread loop
     * @param stopToken Stop token for cooperative cancellation
     */
    void threadLoop(std::stop_token stopToken);

    std::shared_ptr<ITask> _task;
    std::jthread _thread;
    std::mutex _mutex;
    std::condition_variable _cv;
    std::atomic<bool> _running;
};

} // namespace axon