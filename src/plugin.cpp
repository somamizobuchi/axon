/**
 * @file plugin.cpp
 * @brief Implementation of PluginLoader
 */

#include "axon/plugin.hpp"
#include <format>
#include <filesystem>

namespace axon {

PluginLoader::PluginLoader(const std::string& libPath)
    : _handle(nullptr)
    , _createFunc(nullptr)
    , _destroyFunc(nullptr)
    , _path(libPath) {

    namespace fs = std::filesystem;

    try {
        // Resolve and validate the path
        fs::path pluginPath(libPath);

        // Check if file exists
        if (!fs::exists(pluginPath)) {
            throw PluginException(std::format("Plugin file does not exist: '{}'", libPath));
        }

        // Check if it's a regular file (not a directory)
        if (!fs::is_regular_file(pluginPath)) {
            throw PluginException(std::format("Plugin path is not a regular file: '{}'", libPath));
        }

        // Get the absolute path for storage and loading
        _path = fs::absolute(pluginPath).string();

    } catch (const fs::filesystem_error& e) {
        throw PluginException(std::format("Filesystem error while validating plugin path '{}': {}", libPath, e.what()));
    } catch (const PluginException&) {
        throw; // Re-throw PluginException
    }

    // Load the shared library
    _handle = dlopen(_path.c_str(), RTLD_LAZY | RTLD_LOCAL);
    if (!_handle) {
        throw PluginException(std::format("Failed to load plugin '{}': {}", _path, dlerror()));
    }

    // Clear any previous error
    dlerror();

    // Load the create function
    _createFunc = reinterpret_cast<PluginCreateFunc>(dlsym(_handle, "axon_plugin_create"));
    const char* createError = dlerror();
    if (createError || !_createFunc) {
        dlclose(_handle);
        _handle = nullptr;
        throw PluginException(std::format("Plugin '{}' missing 'axon_plugin_create' symbol: {}",
                                          _path, (createError ? createError : "symbol not found")));
    }

    // Load the destroy function
    _destroyFunc = reinterpret_cast<PluginDestroyFunc>(dlsym(_handle, "axon_plugin_destroy"));
    const char* destroyError = dlerror();
    if (destroyError || !_destroyFunc) {
        dlclose(_handle);
        _handle = nullptr;
        throw PluginException(std::format("Plugin '{}' missing 'axon_plugin_destroy' symbol: {}",
                                          _path, (destroyError ? destroyError : "symbol not found")));
    }
}

PluginLoader::~PluginLoader() {
    if (_handle) {
        dlclose(_handle);
        _handle = nullptr;
    }
}

IPlugin* PluginLoader::create() {
    if (!isValid()) {
        throw PluginException("Plugin not loaded");
    }

    IPlugin* plugin = _createFunc();
    if (!plugin) {
        throw PluginException("Plugin create function returned null");
    }

    return plugin;
}

void PluginLoader::destroy(IPlugin* plugin) noexcept {
    if (plugin && _destroyFunc) {
        _destroyFunc(plugin);
    }
}

bool PluginLoader::isValid() const noexcept {
    return _handle && _createFunc && _destroyFunc;
}

const std::string& PluginLoader::getPath() const noexcept {
    return _path;
}

std::shared_ptr<IPlugin> PluginLoader::createShared() {
    IPlugin* plugin = create();
    // Create a custom deleter that calls destroy() on this loader
    auto deleter = [this](IPlugin* p) { destroy(p); };
    return std::shared_ptr<IPlugin>(plugin, deleter);
}

std::unique_ptr<IPlugin, std::function<void(IPlugin*)>> PluginLoader::createUnique() {
    IPlugin* plugin = create();
    // Create a custom deleter that calls destroy() on this loader
    auto deleter = [this](IPlugin* p) { destroy(p); };
    return std::unique_ptr<IPlugin, std::function<void(IPlugin*)>>(plugin, deleter);
}

} // namespace axon
