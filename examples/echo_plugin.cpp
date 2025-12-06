/**
 * @file echo_plugin.cpp
 * @brief Example plugin that prints when it runs
 *
 * This is a simple example plugin demonstrating how to create a PluginBase-based plugin.
 * It prints messages during initialization, execution, and shutdown.
 */

#include "axon/plugin.hpp"
#include <iostream>

namespace {

/**
 * @brief Simple echo plugin that logs lifecycle events
 *
 * This plugin uses PluginBase<> (the default template parameter is void),
 * so it doesn't process any input data.
 */
class EchoPlugin : public axon::PluginBase<> {
public:
    EchoPlugin() : axon::PluginBase<>("EchoPlugin") {}

    ~EchoPlugin() override = default;

protected:
    bool onInitialize() override {
        std::cout << "[" << getName() << "] Initializing..." << std::endl;
        return true;
    }

    bool onExecute() override {
        std::cout << "[" << getName() << "] Executing!" << std::endl;
        return true;
    }

    void onShutdown() override {
        std::cout << "[" << getName() << "] Shutting down..." << std::endl;
    }
};

} // anonymous namespace

// Register the plugin
AXON_PLUGIN_ENTRY(EchoPlugin, "1.0.0", "Axon Team", "Simple echo plugin that logs lifecycle events")
