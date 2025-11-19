/**
 * @file test_task.cpp
 * @brief Unit tests for Task and lifecycle classes
 */

#include "axon/task.hpp"
#include <gtest/gtest.h>

using namespace axon;

// Mock task for testing (uses Task<void> for non-templated behavior)
class MockTask : public Task<void> {
public:
    MockTask(const std::string& name) : Task<void>(name), _initCalled(false), _executeCalled(false),
                                        _shutdownCalled(false),
                                        _shouldFailInit(false), _shouldFailExecute(false) {}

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

    bool _initCalled;
    bool _executeCalled;
    bool _shutdownCalled;

    bool _shouldFailInit;
    bool _shouldFailExecute;
};

TEST(TaskTest, Construction) {
    MockTask task("TestTask");
    EXPECT_EQ(task.getName(), "TestTask");
    EXPECT_EQ(task.getState(), LifecycleState::Created);
    EXPECT_FALSE(task.isInitialized());
    EXPECT_FALSE(task.isRunning());
    EXPECT_FALSE(task.isShutdown());
}

TEST(TaskTest, UniqueIds) {
    MockTask task1("Task1");
    MockTask task2("Task2");
    EXPECT_NE(task1.getId(), task2.getId());
}

TEST(TaskTest, InitializeSuccess) {
    MockTask task("TestTask");
    EXPECT_TRUE(task.initialize());
    EXPECT_TRUE(task._initCalled);
    EXPECT_TRUE(task.isInitialized());
    EXPECT_EQ(task.getState(), LifecycleState::Initialized);
}

TEST(TaskTest, InitializeTwiceFails) {
    MockTask task("TestTask");
    auto result1 = task.initialize();
    EXPECT_TRUE(result1);
    auto result2 = task.initialize();
    EXPECT_FALSE(result2);
}

TEST(TaskTest, StartSuccess) {
    MockTask task("TestTask");
    auto initResult = task.initialize();
    EXPECT_TRUE(initResult);
    auto startResult = task.start();
    EXPECT_TRUE(startResult);
    EXPECT_TRUE(task.isRunning());
    EXPECT_EQ(task.getState(), LifecycleState::Running);
}

TEST(TaskTest, ExecuteSuccess) {
    MockTask task("TestTask");
    task.initialize();
    task.start();
    auto execResult = task.execute();
    EXPECT_TRUE(execResult);
    EXPECT_TRUE(task._executeCalled);
}

TEST(TaskTest, ExecuteFailure) {
    MockTask task("TestTask");
    task.initialize();
    task.start();
    task._shouldFailExecute = true;
    auto execResult = task.execute();
    EXPECT_FALSE(execResult);
    EXPECT_TRUE(task._executeCalled);
    EXPECT_EQ(task.getState(), LifecycleState::Failed);
}

TEST(TaskTest, StartWithoutInitializeFails) {
    MockTask task("TestTask");
    auto startResult = task.start();
    EXPECT_FALSE(startResult);
    EXPECT_FALSE(task._executeCalled);
}

TEST(TaskTest, Stop) {
    MockTask task("TestTask");
    task.initialize();
    task.start();
    task.stop();
    EXPECT_TRUE(task._shutdownCalled);
    EXPECT_FALSE(task.isRunning());
    EXPECT_EQ(task.getState(), LifecycleState::Stopped);
}

TEST(TaskTest, Restart) {
    MockTask task("TestTask");
    task.initialize();
    task.start();
    task.stop();

    // Should be able to restart
    EXPECT_TRUE(task.start());
    EXPECT_TRUE(task.isRunning());
}

TEST(TaskTest, Shutdown) {
    MockTask task("TestTask");
    task.initialize();
    task.start();
    task.shutdown();

    EXPECT_TRUE(task._shutdownCalled);
    EXPECT_TRUE(task.isShutdown());
    EXPECT_EQ(task.getState(), LifecycleState::CleanedUp);
}

TEST(TaskTest, ShutdownMultipleTimes) {
    MockTask task("TestTask");
    task.initialize();
    task.shutdown();

    // Second shutdown should be safe
    task.shutdown();
    EXPECT_TRUE(task.isShutdown());
}

TEST(TaskTest, Name) {
    MockTask task("OriginalName");
    EXPECT_EQ(task.getName(), "OriginalName");

    task.setName("NewName");
    EXPECT_EQ(task.getName(), "NewName");
}

TEST(TaskTest, LifecycleStateToString) {
    EXPECT_STREQ(lifecycleStateToString(LifecycleState::Created), "Created");
    EXPECT_STREQ(lifecycleStateToString(LifecycleState::Initialized), "Initialized");
    EXPECT_STREQ(lifecycleStateToString(LifecycleState::Running), "Running");
    EXPECT_STREQ(lifecycleStateToString(LifecycleState::Stopped), "Stopped");
    EXPECT_STREQ(lifecycleStateToString(LifecycleState::Failed), "Failed");
    EXPECT_STREQ(lifecycleStateToString(LifecycleState::CleanedUp), "CleanedUp");
}

TEST(TaskTest, DestructorShutsDown) {
    MockTask* task = new MockTask("TestTask");
    task->initialize();
    task->start();

    delete task;
    // Should call stop and shutdown in destructor
}

TEST(TaskTest, InitializeFailure) {
    MockTask task("TestTask");
    task._shouldFailInit = true;
    auto initResult = task.initialize();
    EXPECT_FALSE(initResult);
    EXPECT_EQ(initResult.error(), make_error_code(ErrorCode::InitializationFailed));
}
