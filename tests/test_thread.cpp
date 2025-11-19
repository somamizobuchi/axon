/**
 * @file test_thread.cpp
 * @brief Unit tests for Thread class
 */

#include "axon/thread.hpp"
#include <gtest/gtest.h>
#include <atomic>
#include <chrono>
#include <thread>

using namespace axon;

// Mock task for testing (uses Task<void> for non-templated behavior)
class MockTask : public Task<void> {
public:
    MockTask(const std::string& name)
        : Task<void>(name)
        , _initCalled(false)
        , _executeCalled(false)
        , _shutdownCalled(false)
        , _shouldFailInit(false)
        , _shouldFailExecute(false) {}

    ~MockTask() {
        if (isRunning()) {
            stop();
        }
        if (!isShutdown()) {
            shutdown();
        }
    }

    bool onInitialize() override {
        _initCalled = true;
        return !_shouldFailInit;
    }

    bool onExecute() override {
        _executeCalled = true;
        return !_shouldFailExecute;
    }

    void onShutdown() override {
        _shutdownCalled = true;
    }

    std::atomic<bool> _initCalled;
    std::atomic<bool> _executeCalled;
    std::atomic<bool> _shutdownCalled;

    bool _shouldFailInit;
    bool _shouldFailExecute;
};

TEST(ThreadTest, Construction) {
    auto task = std::make_shared<MockTask>("TestTask");
    Thread thread(task);

    EXPECT_FALSE(thread.isRunning());
    EXPECT_EQ(thread.getTask(), task);
}

TEST(ThreadTest, NullTaskThrows) {
    EXPECT_THROW(Thread(nullptr), std::invalid_argument);
}

TEST(ThreadTest, StartAndStop) {
    auto task = std::make_shared<MockTask>("TestTask");
    Thread thread(task);

    EXPECT_TRUE(thread.start());
    EXPECT_TRUE(thread.isRunning());

    // Give thread time to initialize and start
    std::this_thread::sleep_for(std::chrono::milliseconds(50));

    EXPECT_TRUE(task->_initCalled);
    EXPECT_TRUE(task->_executeCalled);

    thread.stop();
    EXPECT_FALSE(thread.isRunning());
    EXPECT_TRUE(task->_shutdownCalled);
}

TEST(ThreadTest, InitializeFailure) {
    auto task = std::make_shared<MockTask>("TestTask");
    task->_shouldFailInit = true;

    Thread thread(task);
    EXPECT_TRUE(thread.start());

    // Wait for thread to exit
    std::this_thread::sleep_for(std::chrono::milliseconds(50));

    EXPECT_TRUE(task->_initCalled);
    EXPECT_FALSE(task->_executeCalled);
    EXPECT_FALSE(thread.isRunning());
}

TEST(ThreadTest, ExecuteFailure) {
    auto task = std::make_shared<MockTask>("TestTask");
    task->_shouldFailExecute = true;

    Thread thread(task);
    EXPECT_TRUE(thread.start());

    // Wait for thread to exit
    std::this_thread::sleep_for(std::chrono::milliseconds(50));

    EXPECT_TRUE(task->_initCalled);
    EXPECT_TRUE(task->_executeCalled);
    EXPECT_FALSE(thread.isRunning());
}

TEST(ThreadTest, DoubleStartFails) {
    auto task = std::make_shared<MockTask>("TestTask");
    Thread thread(task);

    EXPECT_TRUE(thread.start());
    EXPECT_FALSE(thread.start()); // Second start should fail

    thread.stop();
}

TEST(ThreadTest, DestructorStopsThread) {
    auto task = std::make_shared<MockTask>("TestTask");
    Thread* thread = new Thread(task);

    thread->start();
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    EXPECT_TRUE(thread->isRunning());

    delete thread;

    // Thread should be stopped
    EXPECT_TRUE(task->_shutdownCalled);
}

TEST(ThreadTest, TaskLifecycle) {
    auto task = std::make_shared<MockTask>("TestTask");
    Thread thread(task);

    thread.start();

    // Give thread time to start
    std::this_thread::sleep_for(std::chrono::milliseconds(50));

    // Check task state
    EXPECT_TRUE(task->isInitialized());
    EXPECT_TRUE(task->isRunning());

    thread.stop();

    // Check final state
    EXPECT_FALSE(task->isRunning());
}

TEST(ThreadTest, MultipleTasksMultipleThreads) {
    auto task1 = std::make_shared<MockTask>("Task1");
    auto task2 = std::make_shared<MockTask>("Task2");

    Thread thread1(task1);
    Thread thread2(task2);

    thread1.start();
    thread2.start();

    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    EXPECT_TRUE(task1->_executeCalled);
    EXPECT_TRUE(task2->_executeCalled);

    thread1.stop();
    thread2.stop();

    EXPECT_TRUE(task1->_shutdownCalled);
    EXPECT_TRUE(task2->_shutdownCalled);
}

TEST(ThreadTest, GetTask) {
    auto task = std::make_shared<MockTask>("TestTask");
    Thread thread(task);

    auto retrievedTask = thread.getTask();
    EXPECT_EQ(retrievedTask, task);
    EXPECT_EQ(retrievedTask->getName(), "TestTask");
}
