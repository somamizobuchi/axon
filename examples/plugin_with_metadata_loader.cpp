/**
 * @file plugin_with_metadata_loader.cpp
 * @brief Example of loading and querying plugin metadata
 *
 * This program demonstrates how to load a plugin with metadata and query
 * its version, author, and description information.
 *
 * Build and run with:
 *   cmake -B build -DAXON_BUILD_EXAMPLES=ON
 *   cmake --build build
 *   ./build/examples/plugin_with_metadata_loader ./build/lib/libsensor_plugin.so
 */

#include "axon/plugin.hpp"
#include "sensor_common.hpp"
#include <iostream>
#include <iomanip>
#include <chrono>
#include <thread>

using sensor_example::SensorReading;

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <plugin_path>" << std::endl;
        std::cerr << "Example: " << argv[0] << " ./lib/libsensor_plugin.so" << std::endl;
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

        std::cout << "Plugin loaded successfully!\n" << std::endl;

        // Create a task from the plugin
        std::cout << "Creating task from plugin..." << std::endl;
        axon::ITask* task = loader.create();

        if (!task) {
            std::cerr << "Failed to create task from plugin" << std::endl;
            return 1;
        }

        std::cout << "Task created: " << task->getName() << " (ID: " << task->getId() << ")\n"
                  << std::endl;

        // Query plugin metadata
        std::cout << "Querying plugin metadata..." << std::endl;
        auto* plugin = dynamic_cast<axon::IPlugin*>(task);

        if (plugin) {
            std::cout << "\n╔════════════════════════════════════════╗" << std::endl;
            std::cout << "║       Plugin Metadata Information       ║" << std::endl;
            std::cout << "╠════════════════════════════════════════╣" << std::endl;
            std::cout << "║ Version: " << std::setw(30) << std::left
                      << plugin->getPluginVersion() << "║" << std::endl;
            std::cout << "║ Author:  " << std::setw(30) << std::left
                      << plugin->getPluginAuthor() << "║" << std::endl;
            std::cout << "║ Descr:   " << std::setw(30) << std::left
                      << plugin->getPluginDescription() << "║" << std::endl;
            std::cout << "╚════════════════════════════════════════╝\n" << std::endl;
        } else {
            std::cout << "Plugin does not implement IPlugin interface (no metadata available)"
                      << std::endl;
        }

        // Initialize the task
        std::cout << "Initializing task..." << std::endl;
        auto initResult = task->initialize();
        if (!initResult) {
            std::cerr << "Task initialization failed" << std::endl;
            loader.destroy(task);
            return 1;
        }

        // Start the task
        std::cout << "Starting task..." << std::endl;
        auto startResult = task->start();
        if (!startResult) {
            std::cerr << "Task start failed: " << startResult.error().message() << std::endl;
            task->shutdown();
            loader.destroy(task);
            return 1;
        }

        std::cout << "Task is running!\n" << std::endl;

        // Cast to templated type for data processing
        std::cout << "Casting to templated Task type..." << std::endl;
        auto* typed_task = dynamic_cast<sensor_example::SensorTask*>(task);

        if (!typed_task) {
            std::cerr << "ERROR: Plugin does not implement Task<SensorReading>" << std::endl;
            task->stop();
            task->shutdown();
            loader.destroy(task);
            return 1;
        }

        // Get current time for timestamps
        auto now = std::chrono::system_clock::now();
        auto duration = now.time_since_epoch();
        auto micros = std::chrono::duration_cast<std::chrono::microseconds>(duration);

        // Send a few sensor readings
        std::cout << "Sending sensor readings to the plugin...\n" << std::endl;
        for (int i = 0; i < 3; ++i) {
            SensorReading reading{
                20.0f + i * 0.5f,                                         // temperature increasing
                60.0f + i * 2.0f,                                         // humidity increasing
                static_cast<uint64_t>(micros.count() + i * 1000000)      // timestamp increment
            };

            if (typed_task->enqueueInput(std::move(reading))) {
                std::cout << "  Reading " << (i + 1) << ": "
                          << "Temp=" << reading.temperature << "°C, "
                          << "Humidity=" << reading.humidity << "%" << std::endl;
            } else {
                std::cerr << "Failed to enqueue reading " << (i + 1)
                          << " (queue full?)" << std::endl;
            }
        }
        std::cout << std::endl;

        // Let it run for a bit to process the readings
        std::cout << "Waiting 1 second for task to process readings..." << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));

        // Stop the task
        std::cout << "\nStopping task..." << std::endl;
        task->stop();

        // Shutdown
        std::cout << "Shutting down..." << std::endl;
        task->shutdown();

        // Destroy the task
        std::cout << "Destroying task..." << std::endl;
        loader.destroy(task);

        std::cout << "\nSuccess! Plugin with metadata executed without errors." << std::endl;
        return 0;

    } catch (const axon::PluginException& e) {
        std::cerr << "Plugin error: " << e.what() << std::endl;
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
}
