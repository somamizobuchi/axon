/**
 * @file plugin.hpp
 * @brief Plugin system for creating Task-based plugins
 *
 * This header provides utilities for creating plugins that extend axon's Task
 * system. Plugins are compiled as shared libraries and loaded dynamically at
 * runtime.
 *
 * Usage:
 *   1. Define your plugin class inheriting from axon::Task
 *   2. Use AXON_PLUGIN_ENTRY(YourPluginClass) macro
 *   3. Compile as a shared library (-shared flag)
 *   4. Load at runtime using PluginLoader
 */

#pragma once

#include <dlfcn.h>

#include <filesystem>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>

#include "axon/task.hpp"

namespace axon {

// Forward declaration
class IPlugin;

/**
 * @brief Plugin creation function signature
 *
 * All plugins must provide a function with this signature via AXON_PLUGIN_ENTRY
 * macro. The returned IPlugin will be owned by the caller.
 */
using PluginCreateFunc = IPlugin *(*)();

/**
 * @brief Plugin destruction function signature
 *
 * Called to properly delete plugin instances. Ensures cleanup happens in the
 * same compilation unit that allocated the memory.
 */
using PluginDestroyFunc = void (*)(IPlugin *);

/**
 * @brief Plugin interface with metadata and query capabilities
 *
 * Plugins can optionally implement this interface to provide metadata such as
 * version, author, and description. Plugins using PluginBase<T> automatically
 * implement this interface.
 *
 * Example:
 *   auto* task = loader.create();
 *   auto* plugin = dynamic_cast<IPlugin*>(task);
 *   if (plugin) {
 *       std::cout << "Version: " << plugin->getPluginVersion() << std::endl;
 *   }
 */
class IPlugin {
  public:
    virtual ~IPlugin() = default;

    /**
     * @brief Get the plugin version string
     * @return Version string (e.g., "1.0.0")
     */
    virtual const char *getPluginVersion() const noexcept = 0;

    /**
     * @brief Get the plugin author
     * @return Author name
     */
    virtual const char *getPluginAuthor() const noexcept = 0;

    /**
     * @brief Get the plugin description
     * @return Short description of the plugin
     */
    virtual const char *getPluginDescription() const noexcept = 0;

    /**
     * @brief Get the ITask interface for this plugin
     * @return Pointer to ITask interface
     */
    virtual ITask *getTask() = 0;
};

/**
 * @brief Exception thrown when plugin loading fails
 */
class PluginException : public std::runtime_error {
  public:
    explicit PluginException(const std::string &message)
        : std::runtime_error(message) {}
};

/**
 * @brief Base class for plugins with metadata support
 *
 * PluginBase<T> extends Task<T> with the IPlugin interface, enabling plugins
 * to provide metadata (version, author, description) while maintaining
 * type-safe data processing.
 *
 * Use PluginBase<YourDataType> as the base class for plugins that need
 * metadata, and register them with AXON_PLUGIN_ENTRY_WITH_METADATA macro.
 *
 * Example:
 *   class SensorPlugin : public axon::PluginBase<SensorReading> {
 *   protected:
 *       bool onInitialize() override { ... }
 *       bool onExecuteTyped(SensorReading& data) override { ... }
 *       void onShutdown() override { ... }
 *   };
 *
 *   AXON_PLUGIN_ENTRY_WITH_METADATA(SensorPlugin, "1.0.0", "Jane Doe",
 *       "Processes sensor readings with high precision")
 *
 * Loader code:
 *   auto task = loader.create();
 *   auto* plugin = dynamic_cast<IPlugin*>(task);
 *   if (plugin) {
 *       std::cout << "Version: " << plugin->getPluginVersion() << std::endl;
 *       // Cast to concrete type for data processing
 *       auto* typed = dynamic_cast<PluginBase<SensorReading>*>(plugin);
 *       typed->enqueueInput(reading);
 *   }
 */
template <typename DataType = void>
class PluginBase : public Task<DataType>, public IPlugin {
  public:
    /**
     * @brief Construct a PluginBase with a name
     * @param name Plugin name
     * @param inputCapacity Capacity of input queue (default 256)
     */
    explicit PluginBase(const std::string &name, size_t inputCapacity = 256)
        : Task<DataType>(name, inputCapacity), _version("0.0.0"),
          _author("Unknown"), _description("") {}

    virtual ~PluginBase() = default;

    /**
     * @brief Get the plugin version string
     * @return Version string (e.g., "1.0.0")
     */
    const char *getPluginVersion() const noexcept override { return _version; }

    /**
     * @brief Get the plugin author
     * @return Author name
     */
    const char *getPluginAuthor() const noexcept override { return _author; }

    /**
     * @brief Get the plugin description
     * @return Short description of the plugin
     */
    const char *getPluginDescription() const noexcept override {
        return _description;
    }

    /**
     * @brief Set plugin metadata (called from AXON_PLUGIN_ENTRY_WITH_METADATA)
     * @param version Version string
     * @param author Author name
     * @param description Plugin description
     */
    void setPluginMetadata(const char *version, const char *author,
                           const char *description) noexcept {
        _version = version ? version : "0.0.0";
        _author = author ? author : "Unknown";
        _description = description ? description : "";
    }

    /**
     * @brief Get the ITask interface for this plugin
     * @return Pointer to ITask interface
     */
    ITask *getTask() override { return static_cast<ITask *>(this); }

  private:
    const char *_version;
    const char *_author;
    const char *_description;
};

/**
 * @brief Loads and manages a plugin shared library
 *
 * PluginLoader handles dynamic loading of shared libraries (.so files).
 * It searches for plugin entry points and manages the lifetime of the plugin.
 *
 * Example:
 *   auto loader = axon::PluginLoader("./plugins/my_plugin.so");
 *   auto task = loader.create();
 *   // use task...
 *   loader.destroy(task);
 */
class PluginLoader {
  public:
    /**
     * @brief Load a plugin from a shared library
     * @param libPath Path to the .so file (relative or absolute)
     * @throws PluginException if loading fails
     */
    explicit PluginLoader(const std::string &libPath);

    ~PluginLoader();

    // Non-copyable, movable
    PluginLoader(const PluginLoader &) = delete;
    PluginLoader &operator=(const PluginLoader &) = delete;
    PluginLoader(PluginLoader &&) = default;
    PluginLoader &operator=(PluginLoader &&) = default;

    /**
     * @brief Create an instance of the plugin
     * @return Raw pointer to newly created IPlugin
     * @throws PluginException if creation fails
     */
    IPlugin *create();

    /**
     * @brief Destroy a plugin instance
     * @param plugin Pointer to plugin returned by create()
     */
    void destroy(IPlugin *plugin) noexcept;

    /**
     * @brief Check if plugin loaded successfully
     * @return true if ready to create instances
     */
    bool isValid() const noexcept;

    /**
     * @brief Get the library path
     * @return Path to the loaded .so file
     */
    const std::string &getPath() const noexcept;

    /**
     * @brief Create a shared_ptr-managed plugin instance
     * @return std::shared_ptr<IPlugin> with automatic cleanup
     * @throws PluginException if creation fails
     *
     * Convenience method that wraps create() to automatically manage lifetime
     * with a custom deleter that calls destroy().
     *
     * Example:
     *   auto loader = axon::PluginLoader("./lib/myplugin.so");
     *   auto plugin = loader.createShared();  // No manual destroy() needed
     *   plugin->getTask()->initialize();
     *   // plugin automatically cleaned up when shared_ptr goes out of scope
     */
    std::shared_ptr<IPlugin> createShared();

    /**
     * @brief Create a unique_ptr-managed plugin instance
     * @return std::unique_ptr<IPlugin, std::function<void(IPlugin*)>> with
     * automatic cleanup
     * @throws PluginException if creation fails
     *
     * Convenience method that wraps create() to automatically manage lifetime
     * with a custom deleter that calls destroy().
     *
     * Example:
     *   auto loader = axon::PluginLoader("./lib/myplugin.so");
     *   auto plugin = loader.createUnique();  // No manual destroy() needed
     *   plugin->getTask()->initialize();
     *   // plugin automatically cleaned up when unique_ptr goes out of scope
     */
    std::unique_ptr<IPlugin, std::function<void(IPlugin *)>> createUnique();

  private:
    void *_handle;
    PluginCreateFunc _createFunc;
    PluginDestroyFunc _destroyFunc;
    std::string _path;
};

} // namespace axon

/**
 * @brief Register a PluginBase-based plugin with metadata
 *
 * Place this macro in a .cpp file to create plugin entry points.
 * The class must be a subclass of axon::PluginBase and have a default
 * constructor.
 *
 * This macro works with both templated and non-templated PluginBase
 * subclasses:
 *
 * Example without templated data (Task<void>):
 *   class MyPlugin : public axon::PluginBase<> { ... };
 *   AXON_PLUGIN_ENTRY(MyPlugin, "1.0.0", "Jane Doe", "My plugin description")
 *
 * Example with templated data:
 *   struct SensorData { float temperature; float humidity; };
 *   class SensorPlugin : public axon::PluginBase<SensorData> { ... };
 *   AXON_PLUGIN_ENTRY(SensorPlugin, "1.2.3", "Jane Doe",
 *                     "Sensor data processor")
 *
 * The macro creates:
 *   - axon_plugin_create() - Creates instance and sets metadata
 *   - axon_plugin_destroy() - Destroys instance properly
 *
 * Note: Despite the template parameter being bound in the plugin class,
 * this macro returns IPlugin* which is non-templated. This maintains ABI
 * safety when plugins are loaded as shared libraries.
 */
#define AXON_PLUGIN_ENTRY(PluginClass, Version, Author, Description)           \
    extern "C" {                                                               \
    axon::IPlugin *axon_plugin_create() {                                      \
        auto *instance = new PluginClass();                                    \
        instance->setPluginMetadata(Version, Author, Description);             \
        return instance;                                                       \
    }                                                                          \
    void axon_plugin_destroy(axon::IPlugin *plugin) { delete plugin; }         \
    }