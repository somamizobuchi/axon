# Building and Viewing Axon Documentation

This guide explains how to generate and view the API documentation for the Axon library using Doxygen.

## Prerequisites

Doxygen must be installed on your system.

### Installation

#### macOS (using Homebrew)
```bash
brew install doxygen
```

Optionally, install Graphviz for better diagram generation:
```bash
brew install graphviz
```

#### Linux (Ubuntu/Debian)
```bash
sudo apt-get update
sudo apt-get install doxygen doxygen-doc graphviz
```

#### Linux (Fedora/RHEL)
```bash
sudo dnf install doxygen doxygen-docs graphviz
```

#### Verify Installation
```bash
doxygen --version
```

## Generating Documentation

### Basic Documentation Build

From the repository root:

```bash
# Configure with documentation enabled
cmake -B build -DCMAKE_BUILD_TYPE=Release -DAXON_BUILD_DOCS=ON

# Build the documentation
cmake --build build --target docs
```

Documentation will be generated in `build/docs/html/`.

### Viewing the Documentation

After building:

```bash
# Open in default browser (macOS)
open build/docs/html/index.html

# Open in default browser (Linux)
xdg-open build/docs/html/index.html

# Or manually navigate to the file
```

## Configuration

The documentation is configured via the `Doxyfile.in` template in the repository root. This file is automatically processed by CMake with the following substitutions:

- `@PROJECT_VERSION@` - Project version from CMakeLists.txt
- `@CMAKE_CURRENT_SOURCE_DIR@` - Source directory
- `@DOXYGEN_OUTPUT_DIR@` - Output directory (build/docs)

### Customizing Documentation

To customize documentation settings, edit `Doxyfile.in`:

```cmake
# Project information
PROJECT_NAME           = "Axon"
PROJECT_BRIEF          = "Your custom description"

# Output formats
GENERATE_HTML          = YES    # Generate HTML documentation
GENERATE_LATEX         = NO     # Disable LaTeX generation
GENERATE_MAN           = NO     # Disable man pages

# Features
SOURCE_BROWSER         = YES    # Include source code
GENERATE_TODOLIST      = YES    # Include @todo markers
GENERATE_TESTLIST      = YES    # Include @test markers
```

## Documentation Features

### What Gets Documented

The documentation includes:

1. **API Reference**
   - All public classes and interfaces
   - Function signatures and descriptions
   - Template parameters
   - Return values and exceptions

2. **Source Code**
   - Inline code examples
   - Implementation details
   - Call relationships

3. **Special Markers**
   - `@todo` - Items marked for future work
   - `@test` - References to test coverage
   - `@bug` - Known bugs
   - `@deprecated` - Deprecated features

### Writing Documentable Code

Use Doxygen-style comments in your code:

```cpp
/**
 * @brief Brief description of the function
 * @param param1 Description of first parameter
 * @param param2 Description of second parameter
 * @return Description of return value
 * @throws SomeException When something goes wrong
 */
void myFunction(int param1, const std::string& param2);
```

### Documentation for Classes

```cpp
/**
 * @brief A sample real-time task
 *
 * This task demonstrates the Axon plugin system.
 * It can be loaded at runtime as a shared library.
 *
 * @see axon::Task
 * @see axon::PluginLoader
 */
class MyTask : public axon::Task {
public:
    /**
     * @brief Constructor
     * @param name Task name
     */
    explicit MyTask(const std::string& name);

protected:
    /**
     * @brief Initialization hook
     * @return true if successful, false otherwise
     * @note Called before task starts
     */
    bool onInitialize() override;

    /// Execution hook
    bool onExecute() override;

    /// Shutdown hook
    void onShutdown() override;
};
```

## Documentation Structure

### Files Included

The documentation includes the following source files:

- `include/axon/` - Public headers and interfaces
- `src/` - Implementation files
- `PLUGIN_GUIDE.md` - Plugin development guide

### Excluded Directories

The following are excluded from documentation:

- `build/` - Build artifacts
- `tests/` - Test files
- `_deps/` - External dependencies
- Any directory matching `*/test*`

## Troubleshooting

### "Doxygen not found" Error

If you get an error that Doxygen is not found:

```bash
# Install Doxygen
brew install doxygen  # macOS
# or
sudo apt-get install doxygen  # Linux

# Then reconfigure CMake
cmake -B build -DAXON_BUILD_DOCS=ON
```

### Documentation Not Generated

If the documentation target exists but nothing is generated:

```bash
# Ensure you're building the docs target
cmake --build build --target docs

# Check for errors in the output
cmake --build build --target docs -- VERBOSE=1
```

### Graphviz Warnings

If you see warnings about Graphviz:

```bash
# Install Graphviz for better diagrams
brew install graphviz     # macOS
# or
sudo apt-get install graphviz  # Linux
```

Note: Documentation will still generate without Graphviz; diagram generation will just be disabled.

## CI/CD Integration

To generate documentation as part of your build pipeline:

```bash
#!/bin/bash
# Build and generate documentation
cmake -B build -DCMAKE_BUILD_TYPE=Release -DAXON_BUILD_DOCS=ON
cmake --build build --target docs

# Copy to documentation server (example)
cp -r build/docs/html/* /var/www/docs/axon/
```

## Continuous Improvement

### Finding Undocumented Code

Doxygen warnings will point out undocumented code:

```bash
# Build docs and capture warnings
cmake --build build --target docs 2>&1 | grep -i "warning"
```

Fix these warnings by:

1. Adding documentation comments to your code
2. Or marking intentionally undocumented items with `@internal`

### Test Coverage Documentation

Link your tests to documented functions:

```cpp
/**
 * @brief Get the current state
 * @return Current lifecycle state
 * @test TaskTest.Construction in test_task.cpp
 */
LifecycleState getState() const noexcept;
```

## Installation and Hosting

### Installing Docs with Library

When installing the library, documentation is automatically installed:

```bash
cmake -B build -DAXON_BUILD_DOCS=ON
cmake --install build --prefix /usr/local

# Documentation installed to /usr/local/share/doc/axon/html/
```

### Hosting on Web Server

```bash
# Copy generated HTML to web server
sudo cp -r build/docs/html/* /var/www/html/axon-docs/
```

## See Also

- [Doxygen Official Documentation](https://www.doxygen.nl/)
- [Doxygen Special Commands](https://www.doxygen.nl/manual/commands.html)
- [PLUGIN_GUIDE.md](PLUGIN_GUIDE.md) - Plugin documentation
- [CLAUDE.md](CLAUDE.md) - Development guidelines
