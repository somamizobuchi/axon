/**
 * @file load_plugin_example.cpp
 * @brief Example of loading and using a plugin
 *
 * This program demonstrates how to load a plugin at runtime and execute it.
 * Build and run with:
 *   cmake -B build -DAXON_BUILD_EXAMPLES=ON
 *   cmake --build build
 *   ./build/examples/load_plugin_example ./build/lib/libecho_plugin.so
 */

#include "axon/plugin.hpp"
#include "axon/thread.hpp"
#include <iostream>
#include <memory>
#include <chrono>

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <plugin_path>" << std::endl;
        std::cerr << "Example: " << argv[0] << " ./lib/libecho_plugin.so" << std::endl;
        return 1;
    }

    const std::string pluginPath = argv[1];

    try {
        std::cout << "Loading plugin from: " << pluginPath << std::endl;
        axon::PluginLoader loader(pluginPath);

        if (!loader.isValid()) {
            std::cerr << "Plugin failed to load" << std::endl;
            return 1;
        }

        std::cout << "Plugin loaded successfully!" << std::endl;

        // Create a plugin instance
        std::cout << "\nCreating plugin instance..." << std::endl;
        axon::IPlugin* plugin = loader.create();

        if (!plugin) {
            std::cerr << "Failed to create plugin" << std::endl;
            return 1;
        }

        // Get the task interface from the plugin
        axon::ITask* task = plugin->getTask();

        std::cout << "Task created: " << task->getName() << " (ID: " << task->getId() << ")"
                  << std::endl;

        // Initialize the task
        std::cout << "\nInitializing task..." << std::endl;
        auto initResult = task->initialize();
        if (!initResult) {
            std::cerr << "Task initialization failed" << std::endl;
            loader.destroy(plugin);
            return 1;
        }

        // Start the task
        std::cout << "Starting task..." << std::endl;
        auto startResult = task->start();
        if (!startResult) {
            std::cerr << "Task start failed: " << startResult.error().message() << std::endl;
            task->shutdown();
            loader.destroy(plugin);
            return 1;
        }

        std::cout << "Task is running!" << std::endl;

        // Let it run for a bit
        std::cout << "\nLetting task run for 1 second..." << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));

        // Stop the task
        std::cout << "\nStopping task..." << std::endl;
        task->stop();

        // Shutdown
        std::cout << "Shutting down..." << std::endl;
        task->shutdown();

        // Destroy the plugin
        std::cout << "Destroying plugin..." << std::endl;
        loader.destroy(plugin);

        std::cout << "\nSuccess! Plugin executed without errors." << std::endl;
        return 0;

    } catch (const axon::PluginException& e) {
        std::cerr << "Plugin error: " << e.what() << std::endl;
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
}
