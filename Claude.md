# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Overview

`axon` is a C++23 library for real-time data processing and acquisition for general purpose, latency critical applications in Linux and Unix-style OSs. Windows support is never necessary.

The library uses an interface-based composition pattern to provide fine-grained control over object capabilities (initialization, execution, updates, priority, identification, cleanup) that can be mixed to create flexible task execution models.

## Quick Start Commands

### Building

```bash
# Configure (from repository root)
cmake -B build -DCMAKE_BUILD_TYPE=Release

# Build library
cmake --build build

# Build with tests enabled (default)
cmake -B build -DCMAKE_BUILD_TYPE=Release -DAXON_BUILD_TESTS=ON
cmake --build build
```

### Testing

```bash
# Run all tests
cd build && ctest --output-on-failure

# Run a specific test
cd build && ctest -R test_task --output-on-failure

# Run tests with verbose output
cd build && ctest --verbose

# Build and run tests in one command
cmake --build build --target test
```

### Installation

```bash
# Install to system (requires proper CMake configuration)
cmake --install build --prefix /usr/local

# Install to custom location
cmake --install build --prefix ~/local
```

### Code Quality

```bash
# Format code (if clang-format is configured)
find include src -name "*.hpp" -o -name "*.cpp" | xargs clang-format -i
```

### Documentation

```bash
# Build documentation with Doxygen (requires doxygen to be installed)
# Install doxygen first: brew install doxygen
cmake -B build -DCMAKE_BUILD_TYPE=Release -DAXON_BUILD_DOCS=ON
cmake --build build --target docs

# Documentation will be generated in build/docs/html/
# Open in browser: open build/docs/html/index.html
```

## Architecture Overview

### Core Components

The library is organized around several key abstractions:

1. **Lifecycle Interfaces** (`include/axon/lifecycle.hpp`)
   - `IIdentifiable` - Unique ID and naming capability
   - `ILifecycle` - Composite interface combining initialization, running, cleanup, and identification

2. **Task System** (`include/axon/task.hpp`, `src/task.cpp`)
   - Templated `Task<DataType>` class implementing core lifecycle (ILifecycle)
   - `Task<void>` specialization for non-data tasks
   - `Task<T>` for custom data types with type-safe input queuing
   - `PluginBase<DataType>` - Base class for plugins with metadata support (inherits Task<T> + IPlugin)
   - Minimal design: hook methods for custom behavior
     - `Task<void>`: `onInitialize()`, `onExecute()`, `onShutdown()`
     - `Task<T>`: `onInitialize()`, `onExecute()` + manual `popInput()`, `onShutdown()`
   - Thread-safe state machine with atomic operations
   - Auto-generated unique 64-bit IDs (per template specialization)
   - Allows restart from Stopped state
   - Lock-free SPSC queue for typed data passing: `enqueueInput()`, `popInput()`, `hasInputData()`, `inputQueueSize()`

3. **Thread Execution** (`include/axon/thread.hpp`, `src/thread.cpp`)
   - Non-copyable, non-movable wrapper using C++20 `std::jthread`
   - Manages task lifecycle: initialize → execute → shutdown
   - Graceful shutdown via `std::stop_token`

4. **Utility Types** (`include/axon/vec2.hpp`, `src/vec2.cpp`)
   - Generic `Vec2<T>` template over floating-point types
   - Type aliases: `Vec2f` (float), `Vec2d` (double)
   - `constexpr` operations for compile-time evaluation
   - Performance-optimized: uses squared magnitude where possible

### Design Patterns

- **Template Method** - Task subclasses override protected `on*` methods
- **Composition** - Thread wraps Task without inheritance
- **RAII** - std::jthread ensures cleanup on scope exit
- **Atomic Operations** - Lock-free concurrency for latency-sensitive code

### Typical Usage Flow

**Non-templated Task (Task<void>):**
```
1. Create Task<void> subclass
   └─ Override onInitialize(), onExecute(), onShutdown()
2. Wrap in Thread for threaded execution
   └─ Or use Task directly for synchronous execution
3. Call initialize() → start() → stop() → shutdown()
   └─ State machine enforces correct sequencing
```

**Templated Task (Task<DataType>):**
```
1. Create Task<CustomType> subclass
   └─ Override onInitialize(), onExecute(), onShutdown()
   └─ In onExecute(), call popInput() to manually dequeue data
2. Enqueue typed data via enqueueInput(data)
3. execute() calls onExecute(), which pops and processes data as needed
4. Allows single-item, batch, or custom processing patterns
5. Can also wrap in Thread for autonomous execution
6. Call initialize() → start() → stop() → shutdown()
```

## Testing Strategy

Tests use GoogleTest (gtest) v1.17.0 and are organized by component:

- `tests/test_task.cpp` (16 tests) - Task<void> state machine, lifecycle, error handling
- `tests/test_thread.cpp` (10 tests) - Thread lifecycle, task integration, multi-threading
- `tests/test_plugin.cpp` (19 tests) - Templated Task<T> data processing, polymorphism, plugin interface
- `tests/test_vec2.cpp` (26 tests) - Vector operations, constexpr evaluation, both float/double types

Focus on non-trivial functionality; avoid testing simple getters/setters. Tests verify:
- State transitions and edge cases
- Thread safety and proper lifecycle sequencing
- Templated task data enqueuing and type-safe processing
- Numerical correctness and performance characteristics

Run tests after any changes to lifecycle, task, or thread code. Total: 71 tests.

## Style Guide

- **Files**: snake_case (e.g., `task.hpp`, `lifecycle.hpp`)
- **Classes**: PascalCase (e.g., `Task`, `Thread`, `Vec2`)
- **Namespaces**: snake_case (e.g., `axon`)
- **Variables**: camelCase (e.g., `deltaTimeUs`, `updateCount`)
- **Member Variables**: leading underscore + camelCase (e.g., `_task`, `_running`, `_state`)
- **Comments**: Doxygen-compatible format

## CMake Guidelines

- Require CMake 3.25+
- Use `FetchContent` for external dependencies (see: GoogleTest in `tests/CMakeLists.txt`)
- Configure proper `find_package()` support via `cmake/axonConfig.cmake.in`
- Export library as `axon::axon` alias for consuming projects
- Always specify `BUILD_INTERFACE` and `INSTALL_INTERFACE` for include directories
- Compile with `-Wall -Wextra -Wpedantic -O3` for production builds

## Tests

- Use gtest for all tests
- CMake option `AXON_BUILD_TESTS` controls test builds (default: ON)
- Tests are auto-discovered via `gtest_discover_tests()`
- Only test non-trivial functionality, not simple accessors
- Each component has its own test file in `tests/`

## Plugin System

Axon provides a plugin system for creating Task-based plugins as shared libraries:

### Plugin Architecture

- **ABI Safety**: Non-templated `ITask*` interface returned across plugin boundaries
- **Type-Safe Implementation**: Plugins inherit from `Task<DataType>` for typed data processing
- **Template Specialization**: Each plugin instantiates its own template specialization locally
- **Factory Functions**: C-linkage entry points create and destroy plugin instances

### Plugin Components

- **Plugin Header** (`include/axon/plugin.hpp`)
  - `IPlugin` - Interface for plugins with metadata support (version, author, description)
  - `PluginBase<DataType>` - Template base class for plugins (inherits from Task<DataType> + IPlugin)
  - `AXON_PLUGIN_ENTRY(ClassName, Version, Author, Description)` macro for registration (works with Task<void> or Task<T>)
  - `PluginLoader` class for dynamic loading and instance management
  - `PluginException` for error handling

- **CMake Helpers** (`cmake/AxonPlugin.cmake`)
  - `axon_add_plugin(name SOURCES ...)` - Build a plugin as shared library
  - `axon_install_plugin(target)` - Install plugin to system location

### Plugin Examples

- **Non-Templated Example** (`examples/echo_plugin.cpp`)
  - `PluginBase<>` (Task<void>) subclass for simple processing
  - Shows onInitialize/onExecute/onShutdown pattern
  - Uses `AXON_PLUGIN_ENTRY` macro with version, author, and description
  - Build: `axon_add_plugin(echo_plugin SOURCES echo_plugin.cpp)`

- **Templated Example** (`examples/sensor_plugin.cpp`)
  - `PluginBase<SensorReading>` subclass for typed data processing with metadata
  - Custom data struct with temperature, humidity, timestamp
  - Implements `onExecute()` with manual `popInput()` for type-safe processing
  - Uses `AXON_PLUGIN_ENTRY` macro with version, author, and description
  - Build: `axon_add_plugin(sensor_plugin SOURCES sensor_plugin.cpp)`

- **Plugin Loader Examples**
  - `load_plugin_example.cpp` - Load and execute non-templated Task<void> plugins
  - `load_typed_plugin_example.cpp` - Load templated Task<T> plugins and enqueue typed data
  - `plugin_with_metadata_loader.cpp` - Load plugins and query metadata via IPlugin interface

See [PLUGIN_GUIDE.md](PLUGIN_GUIDE.md) for complete plugin development documentation.

## Dependencies

- **External**:
  - GoogleTest v1.17.0 (fetched via FetchContent)
  - pthreads (system)
  - dl (for plugin loading)
  - Doxygen (optional, for documentation generation)
- **Standard Library**: C++23 features, `<atomic>`, `<thread>`, `<chrono>`, `<concepts>`, `<dlfcn.h>`

### Optional Doxygen Installation

If you want to generate documentation, install Doxygen:

```bash
# macOS
brew install doxygen

# Linux (Ubuntu/Debian)
sudo apt-get install doxygen graphviz

# Fedora/RHEL
sudo dnf install doxygen graphviz
```

After installing, configure with `-DAXON_BUILD_DOCS=ON` to enable documentation generation.

## Key Implementation Details

### Thread Safety

- Uses `std::atomic<T>` with explicit memory ordering (`memory_order_acquire`, `memory_order_release`)
- No mutexes needed in hot paths for state checks
- Condition variables for synchronization where necessary

### Real-Time Performance

- Avoids heap allocation in update loops
- Uses `constexpr` where possible (especially Vec2)
- Squared magnitude operations avoid expensive sqrt calls
- Delta time calculated once per frame with steady_clock

### Error Handling

- Task tracks errors via `setError()` and `getLastError()`
- State machine prevents invalid transitions
- Thread gracefully handles task failures during execution