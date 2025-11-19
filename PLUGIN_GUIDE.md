# Axon Plugin Development Guide

This guide explains how to create and load plugins for the Axon real-time data processing library.

## Overview

Axon plugins are shared libraries (.so files) that define Task subclasses. Plugins allow you to:
- Extend Axon functionality without modifying the core library
- Distribute custom Tasks as reusable components
- Load Tasks dynamically at runtime
- Process type-safe data with templated Task<DataType> plugins

Plugins work with both non-templated `Task<void>` (for simple execution) and templated `Task<DataType>` (for type-safe data processing).

## Quick Start

### 1. Create a Plugin

Create a file `my_plugin.cpp`:

```cpp
#include "axon/plugin.hpp"
#include <iostream>

// Non-templated plugin using Task<void>
class MyPlugin : public axon::Task<void> {
public:
    MyPlugin() : axon::Task<void>("MyPlugin") {}

protected:
    bool onInitialize() override {
        std::cout << "Plugin initializing..." << std::endl;
        return true;
    }

    bool onExecute() override {
        std::cout << "Plugin executing!" << std::endl;
        return true;
    }

    void onShutdown() override {
        std::cout << "Plugin shutting down..." << std::endl;
    }
};

// Register the plugin
AXON_PLUGIN_ENTRY(MyPlugin)
```

### 2. Build the Plugin

**Option A: Using CMake (Recommended)**

Create a `CMakeLists.txt`:

```cmake
cmake_minimum_required(VERSION 3.25)
project(my_plugin)

find_package(axon REQUIRED)

# Add the AxonPlugin module
list(APPEND CMAKE_MODULE_PATH "${axon_DIR}")
include(AxonPlugin)

# Build your plugin
axon_add_plugin(my_plugin
    SOURCES my_plugin.cpp
)

# Install it
axon_install_plugin(my_plugin)
```

Build:
```bash
mkdir build && cd build
cmake .. -DCMAKE_PREFIX_PATH=/path/to/axon/install
cmake --build .
```

**Option B: Manual Compilation**

```bash
g++ -shared -fPIC -std=c++23 \
    -I/path/to/axon/include \
    -L/path/to/axon/lib \
    -laxon \
    my_plugin.cpp -o libmy_plugin.so
```

### 3. Load the Plugin at Runtime

```cpp
#include "axon/plugin.hpp"
#include "axon/thread.hpp"
#include <memory>

int main() {
    try {
        // Load the plugin
        axon::PluginLoader loader("./libmy_plugin.so");

        // Create a task from the plugin
        auto task = loader.create();

        // Use it in a thread
        auto thread = std::make_shared<axon::Thread>(
            std::shared_ptr<axon::ITask>(task, [&loader](axon::ITask* t) {
                loader.destroy(t);
            })
        );

        thread->start();
        std::this_thread::sleep_for(std::chrono::seconds(1));
        thread->stop();

        return 0;
    } catch (const axon::PluginException& e) {
        std::cerr << "Plugin error: " << e.what() << std::endl;
        return 1;
    }
}
```

## API Reference

### AXON_PLUGIN_ENTRY Macro

```cpp
AXON_PLUGIN_ENTRY(PluginClass)
```

Must be placed in a .cpp file exactly once per plugin. Creates two C-linkage functions:
- `axon_plugin_create()` - Returns a new instance of the plugin
- `axon_plugin_destroy(ITask*)` - Destroys an instance safely

Works with both `Task<void>` and templated `Task<DataType>` subclasses.

**Example with Task<void>:**
```cpp
class MyTask : public axon::Task<void> { /* ... */ };
AXON_PLUGIN_ENTRY(MyTask)  // Must be at global scope
```

**Example with Task<DataType>:**
```cpp
struct MyData { int value; };
class MyTask : public axon::Task<MyData> { /* ... */ };
AXON_PLUGIN_ENTRY(MyTask)  // Same macro works for templates
```

### AXON_PLUGIN_ENTRY_TYPED Macro

```cpp
AXON_PLUGIN_ENTRY_TYPED(PluginClass)
```

Alternative name for `AXON_PLUGIN_ENTRY`, provided for clarity when using templated Task<DataType> plugins. Functionally identical - use whichever reads better in your code.

**Example:**
```cpp
class SensorPlugin : public axon::Task<SensorReading> { /* ... */ };
AXON_PLUGIN_ENTRY_TYPED(SensorPlugin)  // Clarifies this is a templated plugin
```

### AXON_PLUGIN_ENTRY_WITH_METADATA Macro

```cpp
AXON_PLUGIN_ENTRY_WITH_METADATA(PluginClass, Version, Author, Description)
```

Register a plugin with metadata support. The class must inherit from `PluginBase<DataType>`. Automatically sets version, author, and description information accessible via the `IPlugin` interface.

**Parameters:**
- `PluginClass` - The plugin class name (must inherit from PluginBase<T>)
- `Version` - Version string, e.g., "1.0.0"
- `Author` - Author name or organization
- `Description` - Short description of the plugin

**Example:**
```cpp
class SensorPlugin : public axon::PluginBase<SensorReading> { /* ... */ };
AXON_PLUGIN_ENTRY_WITH_METADATA(SensorPlugin, "2.1.0", "Data Team",
    "Environmental sensor data processor")
```

**Loader Usage:**
```cpp
auto* plugin = dynamic_cast<axon::IPlugin*>(loader.create());
if (plugin) {
    std::cout << plugin->getPluginVersion() << std::endl;
    std::cout << plugin->getPluginAuthor() << std::endl;
    std::cout << plugin->getPluginDescription() << std::endl;
}
```

### PluginLoader Class

```cpp
class PluginLoader {
public:
    // Load a plugin from a .so file
    explicit PluginLoader(const std::string& libPath);

    // Create an instance of the plugin (raw pointer)
    ITask* create();

    // Create a shared_ptr-managed instance (automatic cleanup)
    std::shared_ptr<ITask> createShared();

    // Create a unique_ptr-managed instance (automatic cleanup)
    std::unique_ptr<ITask, std::function<void(ITask*)>> createUnique();

    // Destroy an instance
    void destroy(ITask* task) noexcept;

    // Check if plugin loaded successfully
    bool isValid() const noexcept;

    // Get the path to the loaded library
    const std::string& getPath() const noexcept;
};
```

### PluginException

```cpp
class PluginException : public std::runtime_error {
    // Thrown when plugin operations fail
};
```

### Convenience Methods: createShared() and createUnique()

The `PluginLoader` provides two convenience methods for automatic memory management:

#### createShared()

Returns a `std::shared_ptr<ITask>` that automatically calls `destroy()` when the last reference is released.

**Advantages:**
- Automatic cleanup - no need to manually call destroy()
- Safe with multiple references
- Exception-safe

**Usage:**
```cpp
axon::PluginLoader loader("./libecho_plugin.so");
auto task = loader.createShared();  // Returns shared_ptr<ITask>
task->initialize();
task->start();
// Automatic cleanup when task goes out of scope
```

#### createUnique()

Returns a `std::unique_ptr<ITask, std::function<void(ITask*)>>` that automatically calls `destroy()` when the unique_ptr is destroyed.

**Advantages:**
- Automatic cleanup with zero-cost abstraction
- Single owner semantics
- Lightweight pointer

**Usage:**
```cpp
axon::PluginLoader loader("./libsensor_plugin.so");
auto task = loader.createUnique();  // Returns unique_ptr<ITask, ...>
task->initialize();
task->start();
// Automatic cleanup when task goes out of scope
```

#### When to Use create(), createShared(), or createUnique()

| Method | Use When | Example |
|--------|----------|---------|
| `create()` | You need manual control or are using custom deleters | Threading, complex lifetime management |
| `createShared()` | Multiple parts of code need to share the task | Plugin passed to multiple components |
| `createUnique()` | Single owner with simple lifetime | Main event loop or simple plugins |

## Implementing Your Plugin

Your plugin class must inherit from either `Task<void>` or `Task<DataType>` and implement the corresponding hook methods.

### Option 1: Non-Templated Plugin (Task<void>)

For plugins that don't process typed data:

1. **Inherit from `axon::Task<void>`**
   ```cpp
   class MyPlugin : public axon::Task<void> { ... };
   ```

2. **Call Task constructor with a name**
   ```cpp
   MyPlugin() : axon::Task<void>("MyPlugin") {}
   ```

3. **Implement three hook methods:**
   - `bool onInitialize()` - Set up resources (return false on error)
   - `bool onExecute()` - Main execution logic (return false on error)
   - `void onShutdown()` - Clean up resources

4. **Register with AXON_PLUGIN_ENTRY**
   ```cpp
   AXON_PLUGIN_ENTRY(MyPlugin)
   ```

### Option 2: Templated Plugin (Task<DataType>)

For plugins that process type-safe data:

1. **Define your data structure** (must be trivially copyable)
   ```cpp
   struct MyData {
       float value;
       int id;
   };
   ```

2. **Inherit from `axon::Task<YourDataType>`**
   ```cpp
   class MyPlugin : public axon::Task<MyData> { ... };
   ```

3. **Call Task constructor with a name**
   ```cpp
   MyPlugin() : axon::Task<MyData>("MyPlugin") {}
   ```

4. **Implement three hook methods:**
   - `bool onInitialize()` - Set up resources (return false on error)
   - `bool onExecuteTyped(MyData& data)` - Process typed data (return false on error)
   - `void onShutdown()` - Clean up resources

5. **Register with AXON_PLUGIN_ENTRY_TYPED** (or AXON_PLUGIN_ENTRY)
   ```cpp
   AXON_PLUGIN_ENTRY_TYPED(MyPlugin)
   ```

### Option 3: Plugin with Metadata (PluginBase<DataType>)

For plugins that need to provide version, author, and description information:

1. **Inherit from `axon::PluginBase<YourDataType>`** (or `PluginBase<void>` for non-data plugins)
   ```cpp
   class MyPlugin : public axon::PluginBase<MyData> { ... };
   ```

2. **Call PluginBase constructor with a name**
   ```cpp
   MyPlugin() : axon::PluginBase<MyData>("MyPlugin") {}
   ```

3. **Implement three hook methods** (same as Task<T>)
   - `bool onInitialize()` - Set up resources (return false on error)
   - `bool onExecuteTyped(MyData& data)` - Process typed data (return false on error)
   - `void onShutdown()` - Clean up resources

4. **Register with AXON_PLUGIN_ENTRY_WITH_METADATA**
   ```cpp
   AXON_PLUGIN_ENTRY_WITH_METADATA(MyPlugin, "1.0.0", "Jane Doe",
       "Processes data with high performance")
   ```

**Loader Usage:**
```cpp
auto task = loader.create();
auto* plugin = dynamic_cast<axon::IPlugin*>(task);
if (plugin) {
    std::cout << "Version: " << plugin->getPluginVersion() << std::endl;
    std::cout << "Author: " << plugin->getPluginAuthor() << std::endl;
    std::cout << "Description: " << plugin->getPluginDescription() << std::endl;
}

// For data processing, cast to concrete type
auto* typed = dynamic_cast<PluginBase<MyData>*>(plugin);
if (typed) {
    typed->enqueueInput(myData);
}
```

## Advanced Examples

### Templated Plugin with Type-Safe Data Processing

```cpp
// Define your data structure
struct SensorReading {
    float temperature;
    float humidity;
    uint64_t timestamp;
};

// Plugin that processes typed data
class SensorPlugin : public axon::Task<SensorReading> {
private:
    int _readingCount = 0;

public:
    SensorPlugin() : axon::Task<SensorReading>("SensorPlugin") {}

protected:
    bool onInitialize() override {
        _readingCount = 0;
        std::cout << "Sensor plugin initialized" << std::endl;
        return true;
    }

    bool onExecuteTyped(SensorReading& reading) override {
        _readingCount++;
        std::cout << "Reading " << _readingCount << ": "
                  << "Temp=" << reading.temperature
                  << ", Humidity=" << reading.humidity << std::endl;
        return true;
    }

    void onShutdown() override {
        std::cout << "Processed " << _readingCount << " readings" << std::endl;
    }
};

// Register with AXON_PLUGIN_ENTRY_TYPED for clarity
AXON_PLUGIN_ENTRY_TYPED(SensorPlugin)
```

### Best Practice: Using a Shared Header

For the cleanest and safest implementation, define your data type in a shared header file that's included by both the plugin and the loader:

**sensor_common.hpp:**
```cpp
#pragma once
#include <cstdint>

// Forward declare Task template to avoid circular includes
namespace axon {
template<typename T>
class Task;
} // namespace axon

namespace sensor_example {

struct SensorReading {
    float temperature;
    float humidity;
    uint64_t timestamp;
};

static_assert(std::is_trivially_copyable_v<SensorReading>,
              "SensorReading must be trivially copyable");

// Convenient type alias for the sensor plugin task
using SensorTask = axon::Task<SensorReading>;

} // namespace sensor_example
```

**sensor_plugin.cpp:**
```cpp
#include "axon/plugin.hpp"
#include "sensor_common.hpp"

using sensor_example::SensorReading;

class SensorPlugin : public axon::Task<SensorReading> {
    // ... implementation ...
};

AXON_PLUGIN_ENTRY_TYPED(SensorPlugin)
```

**loader.cpp (recommended approach):**
```cpp
#include "axon/plugin.hpp"
#include "sensor_common.hpp"

using sensor_example::SensorReading;
using sensor_example::SensorTask;

int main() {
    axon::PluginLoader loader("./libsensor_plugin.so");
    auto task = loader.create();
    task->initialize();
    task->start();

    // Use dynamic_cast for safe type checking across plugin boundaries
    // Even though both include the same header, separate compilation can result
    // in different type identities, so runtime verification is essential
    auto* typed_task = dynamic_cast<SensorTask*>(task);
    if (!typed_task) {
        std::cerr << "Plugin does not implement SensorTask" << std::endl;
        task->shutdown();
        loader.destroy(task);
        return 1;
    }

    // Send data
    SensorReading reading{20.5f, 65.0f, 1234567890};
    typed_task->enqueueInput(std::move(reading));

    task->execute();  // Processes the reading
    task->stop();
    task->shutdown();
    loader.destroy(task);
}
```

**Benefits of this pattern:**
- ✅ Type-safe: `dynamic_cast` verifies types at runtime across plugin boundaries
- ✅ ABI-safe: `ITask*` crosses plugin boundary (non-templated)
- ✅ Safe: Detects type mismatches even with separate compilation
- ✅ Shared header: `sensor_common.hpp` ensures binary-compatible layout
- ✅ Standard: This is the recommended way to use templated plugins

**Why not static_cast?**

Although both the plugin and loader include `sensor_common.hpp`, they are compiled separately into different binaries. Each compilation can generate different type information, causing the templated types to have different identities at runtime. Only `dynamic_cast` can safely verify that the loaded plugin actually implements the expected templated interface. Using `static_cast` across plugin boundaries is undefined behavior if the types don't match.

### Plugin with Configuration

```cpp
class ConfigurablePlugin : public axon::Task<void> {
private:
    std::string _config;

public:
    ConfigurablePlugin() : axon::Task<void>("ConfigurablePlugin") {}

    void setConfig(const std::string& config) {
        _config = config;
    }

protected:
    bool onInitialize() override {
        std::cout << "Loaded with config: " << _config << std::endl;
        return true;
    }

    bool onExecute() override { return true; }
    void onShutdown() override {}
};

AXON_PLUGIN_ENTRY(ConfigurablePlugin)
```

Note: Configuration must be passed after creation via public methods.

### Plugin with State

```cpp
class StatefulPlugin : public axon::Task<void> {
private:
    int _counter = 0;

public:
    StatefulPlugin() : axon::Task<void>("StatefulPlugin") {}

protected:
    bool onInitialize() override {
        _counter = 0;
        return true;
    }

    bool onExecute() override {
        _counter++;
        std::cout << "Execution count: " << _counter << std::endl;
        return true;
    }

    void onShutdown() override {
        std::cout << "Total executions: " << _counter << std::endl;
    }
};

AXON_PLUGIN_ENTRY(StatefulPlugin)
```

## Plugin Types and When to Use Them

### Task<void> Plugins

Use `Task<void>` when your plugin:
- Performs autonomous work without external input
- Manages its own state and timing
- Doesn't need to process data from external sources
- Examples: logging, monitoring, background tasks

**Characteristics:**
- No input queue
- Override `onExecute()` for main logic
- Lightweight and simple

### Task<DataType> Plugins

Use `Task<DataType>` when your plugin:
- Processes data passed from the application
- Needs type-safe data handling
- Is part of a data pipeline
- Examples: sensor processing, signal filtering, data transformation

**Characteristics:**
- Lock-free SPSC input queue
- Override `onExecuteTyped(DataType&)` for main logic
- Type-safe data access
- Can be used standalone or in pipelines

**Key Difference:**
```cpp
// Task<void> - execute called continuously
for (int i = 0; i < 100; ++i) {
    task->execute();  // No data needed
}

// Task<DataType> - data pushed in, execute processes it
for (int i = 0; i < 100; ++i) {
    task->enqueueInput(myData[i]);
    task->execute();  // Dequeues and processes data
}
```

## CMake Helper Functions

### axon_add_plugin

```cmake
axon_add_plugin(plugin_name
    SOURCES source1.cpp source2.cpp
    [HEADERS header1.hpp header2.hpp]
    [LIBRARIES lib1 lib2]
    [COMPILE_OPTIONS -Wno-deprecated]
    [OUTPUT_DIR lib/plugins]
)
```

Creates a shared library plugin target.

**Arguments:**
- `plugin_name` - Name of the plugin (without lib prefix or .so)
- `SOURCES` - Source files to compile (required)
- `HEADERS` - Header files for IDE/dependency tracking
- `LIBRARIES` - Additional libraries to link
- `COMPILE_OPTIONS` - Additional compiler flags
- `OUTPUT_DIR` - Output directory (relative to CMAKE_BINARY_DIR)

### axon_install_plugin

```cmake
axon_install_plugin(plugin_target
    [DESTINATION lib/axon/plugins]
)
```

Installs a plugin to the system.

**Arguments:**
- `plugin_target` - Name of target created by axon_add_plugin
- `DESTINATION` - Installation directory (default: lib/axon/plugins)

## Error Handling

### Plugin Loading Errors

```cpp
try {
    axon::PluginLoader loader("./nonexistent.so");
} catch (const axon::PluginException& e) {
    // Handle: File not found, missing symbols, etc.
    std::cerr << e.what() << std::endl;
}
```

Common error cases:
- **File not found**: Check the path to the .so file
- **Missing symbols**: Ensure AXON_PLUGIN_ENTRY macro is used
- **Symbol mismatch**: Verify plugin was compiled with same compiler/flags

### Task Errors

```cpp
auto task = loader.create();

auto result = task->initialize();
if (!result) {
    std::cerr << "Init failed" << std::endl;
    loader.destroy(task);
    return 1;
}

// For Task<void>, use task->execute()
// For Task<DataType>, you can enqueue data and call task->execute()
```

## Best Practices

1. **Prefer createShared() or createUnique() for automatic cleanup**
   ```cpp
   // Recommended: Automatic cleanup
   auto task = loader.createShared();  // or createUnique()
   task->initialize();
   task->start();
   // No need to manually call destroy() - automatic cleanup
   ```

2. **If using create(), always pair with destroy()**
   ```cpp
   // Only when you need manual control
   auto task = loader.create();
   // ... use task ...
   loader.destroy(task);  // MUST be called
   ```

3. **Check isValid() before creating**
   ```cpp
   if (!loader.isValid()) {
       throw std::runtime_error("Plugin failed to load");
   }
   ```

4. **Choose the right pointer type**
   - `createShared()` - Multiple owners, shared lifetime
   - `createUnique()` - Single owner, simple lifetime
   - `create()` - Manual control, custom deleters, threading

5. **Keep plugins minimal**
   - Inherit only what you need from Task
   - Avoid heavy dependencies
   - Keep initialization fast

6. **Use consistent naming**
   - Plugin class: `YourNamePlugin`
   - Plugin file: `your_name_plugin.cpp`
   - Plugin library: `libyour_name_plugin.so`

## Installation and Distribution

### Installing Axon with Plugin Support

```bash
cd axon
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --install . --prefix /usr/local
```

This installs:
- Library: `/usr/local/lib/libaxon.so`
- Headers: `/usr/local/include/axon/`
- CMake modules: `/usr/local/lib/cmake/axon/`

### Creating a Plugin Package

```bash
# Build your plugin
mkdir my_plugin/build && cd my_plugin/build
cmake .. -DCMAKE_PREFIX_PATH=/usr/local
cmake --build .

# Install
cmake --install . --prefix /usr/local

# The plugin is now at: /usr/local/lib/axon/plugins/libmy_plugin.so
```

## Troubleshooting

### Plugin won't load: "Cannot open shared object file"
- Check file path and permissions
- Verify .so was created in correct directory
- Check LD_LIBRARY_PATH if using non-standard locations

### "Missing axon_plugin_create symbol"
- Ensure AXON_PLUGIN_ENTRY macro is present
- Verify it's at global scope (not inside a function)
- Check plugin was compiled as C++, not C

### Plugin crashes at runtime
- Ensure Task::onInitialize(), onExecute(), onShutdown() are safe
- Check for memory leaks or invalid pointers
- Use valgrind: `valgrind ./my_app`

### CMake find_package(axon) fails
- Ensure axon is installed to a standard location or add to CMAKE_PREFIX_PATH
- Check axonConfig.cmake exists in lib/cmake/axon/
- Try: `cmake .. -DCMAKE_PREFIX_PATH=/path/to/axon/install`

## See Also

- [Task API Documentation](include/axon/task.hpp) - Template and lifecycle details
- [Plugin API Documentation](include/axon/plugin.hpp) - PluginLoader, IPlugin, PluginBase
- [Lifecycle Interfaces](include/axon/lifecycle.hpp) - Base interfaces
- [Thread Execution](include/axon/thread.hpp) - Threading support
- [Non-Templated Example](examples/echo_plugin.cpp) - Task<void> plugin
- [Templated Example](examples/sensor_plugin.cpp) - Task<DataType> plugin with metadata
- [Plugin Loader Example](examples/load_plugin_example.cpp) - Loading Task<void> plugins
- [Typed Plugin Loader Example](examples/load_typed_plugin_example.cpp) - Loading Task<DataType> plugins
- [Metadata Plugin Loader Example](examples/plugin_with_metadata_loader.cpp) - Querying plugin metadata
