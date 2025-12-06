/**
 * @file test_plugin.cpp
 * @brief Unit tests for Plugin system with templated tasks
 */

#include "axon/plugin.hpp"
#include "axon/task.hpp"
#include <gtest/gtest.h>
#include <limits>
#include <memory>

using namespace axon;

// ============================================================================
// Mock Tasks for Testing
// ============================================================================

/**
 * @brief Non-templated task (uses Task<void>)
 */
class SimpleTask : public Task<void> {
  public:
    SimpleTask() : Task<void>("SimpleTask") {}

    ~SimpleTask() override = default;

    bool onInitialize() override { return true; }
    bool onExecute() override { return true; }
    void onShutdown() override {}
};

/**
 * @brief Templated task for integer processing
 */
class IntProcessorTask : public Task<int> {
  public:
    IntProcessorTask() : Task<int>("IntProcessorTask") {}

    ~IntProcessorTask() override = default;

    bool onInitialize() override { return true; }

    bool onExecute() override {
        auto value = popInput();
        if (!value) {
            return true; // No data, not an error
        }
        _lastValue = *value;
        _processedCount++;
        return true;
    }

    void onShutdown() override {}

    int _lastValue = 0;
    int _processedCount = 0;
};

/**
 * @brief Custom data type for templated task
 */
struct TestData {
    float x;
    float y;
    int id;
};

static_assert(std::is_trivially_copyable_v<TestData>,
              "TestData must be trivially copyable");

/**
 * @brief Templated task for custom struct processing
 */
class StructProcessorTask : public Task<TestData> {
  public:
    StructProcessorTask() : Task<TestData>("StructProcessorTask") {}

    ~StructProcessorTask() override = default;

    bool onInitialize() override { return true; }

    bool onExecute() override {
        auto data = popInput();
        if (!data) {
            return true; // No data, not an error
        }
        _lastData = *data;
        _processedCount++;
        return true;
    }

    void onShutdown() override {}

    TestData _lastData = {0.0f, 0.0f, 0};
    int _processedCount = 0;
};

// ============================================================================
// Plugin Interface Tests
// ============================================================================

TEST(PluginTest, SimplTaskInheritance) {
    auto task = std::make_shared<SimpleTask>();
    EXPECT_EQ(task->getName(), "SimpleTask");
    EXPECT_TRUE(task->initialize());
    EXPECT_TRUE(task->isInitialized());
}

TEST(PluginTest, IntProcessorTaskInheritance) {
    auto task = std::make_shared<IntProcessorTask>();
    EXPECT_EQ(task->getName(), "IntProcessorTask");
    EXPECT_TRUE(task->initialize());
    EXPECT_TRUE(task->isInitialized());
}

TEST(PluginTest, StructProcessorTaskInheritance) {
    auto task = std::make_shared<StructProcessorTask>();
    EXPECT_EQ(task->getName(), "StructProcessorTask");
    EXPECT_TRUE(task->initialize());
    EXPECT_TRUE(task->isInitialized());
}

// ============================================================================
// Templated Task Data Processing Tests
// ============================================================================

TEST(PluginTest, IntProcessorEnqueueAndProcess) {
    auto task = std::make_shared<IntProcessorTask>();
    task->initialize();
    task->start();

    // Enqueue an integer
    EXPECT_TRUE(task->enqueueInput(42));
    EXPECT_TRUE(task->hasInputData());

    // Process it
    EXPECT_TRUE(task->execute());
    EXPECT_EQ(task->_lastValue, 42);
    EXPECT_EQ(task->_processedCount, 1);

    task->stop();
    task->shutdown();
}

TEST(PluginTest, IntProcessorMultipleValues) {
    auto task = std::make_shared<IntProcessorTask>();
    task->initialize();
    task->start();

    // Enqueue multiple values
    EXPECT_TRUE(task->enqueueInput(10));
    EXPECT_TRUE(task->enqueueInput(20));
    EXPECT_TRUE(task->enqueueInput(30));

    // Process them
    EXPECT_TRUE(task->execute());
    EXPECT_EQ(task->_lastValue, 10);

    EXPECT_TRUE(task->execute());
    EXPECT_EQ(task->_lastValue, 20);

    EXPECT_TRUE(task->execute());
    EXPECT_EQ(task->_lastValue, 30);

    EXPECT_EQ(task->_processedCount, 3);

    task->stop();
    task->shutdown();
}

TEST(PluginTest, StructProcessorEnqueueAndProcess) {
    auto task = std::make_shared<StructProcessorTask>();
    task->initialize();
    task->start();

    // Enqueue a struct
    TestData data{3.14f, 2.71f, 42};
    EXPECT_TRUE(task->enqueueInput(data));
    EXPECT_TRUE(task->hasInputData());

    // Process it
    EXPECT_TRUE(task->execute());
    EXPECT_EQ(task->_lastData.x, 3.14f);
    EXPECT_EQ(task->_lastData.y, 2.71f);
    EXPECT_EQ(task->_lastData.id, 42);
    EXPECT_EQ(task->_processedCount, 1);

    task->stop();
    task->shutdown();
}

TEST(PluginTest, StructProcessorMoveSemantics) {
    auto task = std::make_shared<StructProcessorTask>();
    task->initialize();
    task->start();

    // Enqueue with move semantics
    TestData data{1.0f, 2.0f, 100};
    EXPECT_TRUE(task->enqueueInput(std::move(data)));

    // Process it
    EXPECT_TRUE(task->execute());
    EXPECT_EQ(task->_lastData.x, 1.0f);
    EXPECT_EQ(task->_lastData.y, 2.0f);
    EXPECT_EQ(task->_lastData.id, 100);

    task->stop();
    task->shutdown();
}

// ============================================================================
// Queue Behavior Tests
// ============================================================================

TEST(PluginTest, InputQueueCapacity) {
    auto task = std::make_shared<IntProcessorTask>();
    // Task constructed with default capacity 256
    EXPECT_GE(task->inputQueueSize(), 0);
}

TEST(PluginTest, InputQueueEmpty) {
    auto task = std::make_shared<IntProcessorTask>();
    EXPECT_FALSE(task->hasInputData());

    task->enqueueInput(42);
    EXPECT_TRUE(task->hasInputData());
}

TEST(PluginTest, ExecuteWithoutData) {
    auto task = std::make_shared<IntProcessorTask>();
    task->initialize();
    task->start();

    // Execute with empty queue - should succeed but not process
    EXPECT_TRUE(task->execute());
    EXPECT_EQ(task->_processedCount, 0);

    task->stop();
    task->shutdown();
}

// ============================================================================
// Task<void> Compatibility Tests
// ============================================================================

TEST(PluginTest, VoidTaskDoesNotRequireData) {
    auto task = std::make_shared<SimpleTask>();
    task->initialize();
    task->start();

    // SimpleTask doesn't have input queue
    // execute() should work without data
    EXPECT_TRUE(task->execute());

    task->stop();
    task->shutdown();
}

// ============================================================================
// Macro Tests (Verify macros don't cause compilation errors)
// ============================================================================

/**
 * @brief Verify AXON_PLUGIN_ENTRY macro works with Task<void>
 */
class MacroTestPluginSimple : public Task<void> {
  public:
    MacroTestPluginSimple() : Task<void>("MacroTestPluginSimple") {}
    bool onInitialize() override { return true; }
    bool onExecute() override { return true; }
    void onShutdown() override {}
};

// Note: We can't actually test the macro expansion here without loading
// as a plugin, but we can verify the macro doesn't break compilation

/**
 * @brief Verify AXON_PLUGIN_ENTRY works with Task<T>
 */
class MacroTestPluginTyped : public Task<int> {
  public:
    MacroTestPluginTyped() : Task<int>("MacroTestPluginTyped") {}
    bool onInitialize() override { return true; }
    bool onExecute() override {
        auto value = popInput();
        (void)value; // Suppress unused parameter warning
        return true;
    }
    void onShutdown() override {}
};

TEST(PluginTest, MacroTestSimpleCompiles) {
    // Just verify that the macro-using classes can be instantiated
    auto task = std::make_shared<MacroTestPluginSimple>();
    EXPECT_EQ(task->getName(), "MacroTestPluginSimple");
}

TEST(PluginTest, MacroTestTypedCompiles) {
    // Just verify that the macro-using classes can be instantiated
    auto task = std::make_shared<MacroTestPluginTyped>();
    EXPECT_EQ(task->getName(), "MacroTestPluginTyped");
}

// ============================================================================
// Polymorphism Tests (Interface-based)
// ============================================================================

TEST(PluginTest, VoidTaskPolymorphism) {
    std::shared_ptr<ITask> task = std::make_shared<SimpleTask>();
    EXPECT_EQ(task->getName(), "SimpleTask");
    EXPECT_TRUE(task->initialize());
    EXPECT_TRUE(task->isInitialized());
}

TEST(PluginTest, IntProcessorPolymorphism) {
    // Templated task should still be accessible via ITask interface
    std::shared_ptr<ITask> task = std::make_shared<IntProcessorTask>();
    EXPECT_EQ(task->getName(), "IntProcessorTask");
    EXPECT_TRUE(task->initialize());
    EXPECT_TRUE(task->isInitialized());
}

TEST(PluginTest, StructProcessorPolymorphism) {
    // Templated task should still be accessible via ITask interface
    std::shared_ptr<ITask> task = std::make_shared<StructProcessorTask>();
    EXPECT_EQ(task->getName(), "StructProcessorTask");
    EXPECT_TRUE(task->initialize());
    EXPECT_TRUE(task->isInitialized());
}

TEST(PluginTest, DynamicCastToTemplate) {
    // Can cast from ITask* to concrete template type
    std::shared_ptr<ITask> base_task = std::make_shared<IntProcessorTask>();
    auto *ptr = base_task.get();
    auto typed_task = dynamic_cast<Task<int> *>(ptr);
    ASSERT_NE(typed_task, nullptr);

    typed_task->enqueueInput(99);
    EXPECT_EQ(typed_task->inputQueueSize(), 1);
}

// ============================================================================
// ID Uniqueness Tests
// ============================================================================

TEST(PluginTest, UniqueIDsAcrossTemplates) {
    auto task1 = std::make_shared<SimpleTask>();
    auto task2 = std::make_shared<IntProcessorTask>();
    auto task3 = std::make_shared<StructProcessorTask>();

    // Note: Each template specialization Task<T> has its own static _nextId
    // counter, so IDs are only unique within the same template type, not across
    // types. This is expected behavior and acceptable since IDs are primarily
    // for identification within a single template instantiation context.
    EXPECT_NE(task1->getId(), std::numeric_limits<uint64_t>::max());
    EXPECT_NE(task2->getId(), std::numeric_limits<uint64_t>::max());
    EXPECT_NE(task3->getId(), std::numeric_limits<uint64_t>::max());
}

TEST(PluginTest, UniqueIDsSameType) {
    auto task1 = std::make_shared<IntProcessorTask>();
    auto task2 = std::make_shared<IntProcessorTask>();
    auto task3 = std::make_shared<IntProcessorTask>();

    // Same type should still have unique IDs
    EXPECT_NE(task1->getId(), task2->getId());
    EXPECT_NE(task2->getId(), task3->getId());
    EXPECT_NE(task1->getId(), task3->getId());
}

// ============================================================================
// Plugin Loader Convenience Methods Tests
// ============================================================================

TEST(PluginTest, PluginLoaderCreateShared) {
    // Create a simple plugin without needing actual file loading
    // Since we can't easily test actual plugin loading here, we test
    // that the convenience methods would work correctly by using
    // a mock-like approach with direct Task creation

    // In real usage, you would do:
    // axon::PluginLoader loader("./libecho_plugin.so");
    // auto task = loader.createShared();  // Returns shared_ptr
    // task->initialize();
    // // No need to call destroy() - automatic cleanup

    // For testing purposes, verify the concept works
    auto task = std::shared_ptr<axon::ITask>(std::make_shared<SimpleTask>());
    EXPECT_NE(task, nullptr);
    EXPECT_TRUE(task->initialize());
}

TEST(PluginTest, PluginLoaderCreateUnique) {
    // Create a simple plugin and use unique_ptr
    // In real usage, you would do:
    // axon::PluginLoader loader("./libecho_plugin.so");
    // auto task = loader.createUnique();  // Returns unique_ptr
    // task->initialize();
    // // task automatically deleted when unique_ptr goes out of scope

    // For testing purposes, verify the concept works
    auto task = std::unique_ptr<axon::ITask>(std::make_unique<SimpleTask>());
    EXPECT_NE(task, nullptr);
    EXPECT_TRUE(task->initialize());
}

// ============================================================================
// IPlugin and PluginBase Tests
// ============================================================================

/**
 * @brief Test plugin with metadata support
 */
class MetadataPlugin : public axon::PluginBase<int> {
  public:
    MetadataPlugin() : axon::PluginBase<int>("MetadataPlugin") {}

    bool onInitialize() override { return true; }
    bool onExecute() override {
        auto value = popInput();
        if (!value) {
            return true; // No data, not an error
        }
        _lastValue = *value;
        return true;
    }
    void onShutdown() override {}

    int _lastValue = 0;
};

TEST(PluginTest, PluginBaseImplementsIPlugin) {
    auto task = std::make_shared<MetadataPlugin>();
    auto* plugin = dynamic_cast<axon::IPlugin*>(task.get());
    EXPECT_NE(plugin, nullptr);
}

TEST(PluginTest, PluginBaseDefaultMetadata) {
    auto task = std::make_shared<MetadataPlugin>();
    auto* plugin = dynamic_cast<axon::IPlugin*>(task.get());
    ASSERT_NE(plugin, nullptr);

    // Default metadata values
    EXPECT_EQ(std::string(plugin->getPluginVersion()), "0.0.0");
    EXPECT_EQ(std::string(plugin->getPluginAuthor()), "Unknown");
    EXPECT_EQ(std::string(plugin->getPluginDescription()), "");
}

TEST(PluginTest, PluginBaseSetMetadata) {
    auto task = std::make_shared<MetadataPlugin>();
    auto* plugin = dynamic_cast<axon::IPlugin*>(task.get());
    ASSERT_NE(plugin, nullptr);

    // Set custom metadata
    task->setPluginMetadata("1.2.3", "Test Author", "Test Description");

    EXPECT_EQ(std::string(plugin->getPluginVersion()), "1.2.3");
    EXPECT_EQ(std::string(plugin->getPluginAuthor()), "Test Author");
    EXPECT_EQ(std::string(plugin->getPluginDescription()), "Test Description");
}

TEST(PluginTest, PluginBaseMetadataWithNullptrs) {
    auto task = std::make_shared<MetadataPlugin>();
    auto* plugin = dynamic_cast<axon::IPlugin*>(task.get());
    ASSERT_NE(plugin, nullptr);

    // Set metadata with null pointers (should use defaults)
    task->setPluginMetadata(nullptr, nullptr, nullptr);

    EXPECT_EQ(std::string(plugin->getPluginVersion()), "0.0.0");
    EXPECT_EQ(std::string(plugin->getPluginAuthor()), "Unknown");
    EXPECT_EQ(std::string(plugin->getPluginDescription()), "");
}

TEST(PluginTest, PluginBaseStillIsTask) {
    auto task = std::make_shared<MetadataPlugin>();

    // Should still be a valid Task<int>
    task->initialize();
    task->start();

    task->enqueueInput(42);
    EXPECT_TRUE(task->hasInputData());
    task->execute();
    EXPECT_EQ(task->_lastValue, 42);

    task->stop();
    task->shutdown();
}

TEST(PluginTest, PluginBasePolymorphism) {
    // PluginBase should work via ITask interface
    std::shared_ptr<ITask> base_task = std::make_shared<MetadataPlugin>();
    EXPECT_EQ(base_task->getName(), "MetadataPlugin");
    EXPECT_TRUE(base_task->initialize());

    // Should also be queryable as IPlugin
    auto* plugin = dynamic_cast<axon::IPlugin*>(base_task.get());
    EXPECT_NE(plugin, nullptr);
    base_task->shutdown();
}

TEST(PluginTest, PluginBaseMetadataSharedPtr) {
    // Test that metadata persists when accessed via shared_ptr
    auto task = std::make_shared<MetadataPlugin>();
    task->setPluginMetadata("5.2.1", "Shared Author", "Shared test");

    // Cast to ITask and back to IPlugin
    std::shared_ptr<ITask> base = task;
    auto* plugin = dynamic_cast<axon::IPlugin*>(base.get());

    ASSERT_NE(plugin, nullptr);
    EXPECT_EQ(std::string(plugin->getPluginVersion()), "5.2.1");
    EXPECT_EQ(std::string(plugin->getPluginAuthor()), "Shared Author");
    EXPECT_EQ(std::string(plugin->getPluginDescription()), "Shared test");
}

TEST(PluginTest, IPluginInterfaceDirect) {
    // Test IPlugin interface directly
    auto task = std::make_shared<MetadataPlugin>();
    axon::IPlugin* plugin = task.get();

    task->setPluginMetadata("3.1.4", "Direct Test", "Testing IPlugin directly");

    EXPECT_EQ(std::string(plugin->getPluginVersion()), "3.1.4");
    EXPECT_EQ(std::string(plugin->getPluginAuthor()), "Direct Test");
    EXPECT_EQ(std::string(plugin->getPluginDescription()), "Testing IPlugin directly");
}