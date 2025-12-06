/**
 * @file load_typed_plugin_example.cpp
 * @brief Example of loading and using a templated plugin
 *
 * This program demonstrates how to load a templated Task-based plugin and send
 * typed data to it through the input queue.
 *
 * This example uses sensor_common.hpp to share the SensorReading type definition
 * with the plugin, allowing safe static_cast instead of dynamic_cast.
 *
 * Build and run with:
 *   cmake -B build -DAXON_BUILD_EXAMPLES=ON
 *   cmake --build build
 *   ./build/examples/load_typed_plugin_example ./build/lib/libsensor_plugin.so
 */

#include "axon/plugin.hpp"
#include "axon/thread.hpp"
#include "sensor_common.hpp"
#include <iostream>
#include <memory>
#include <chrono>
#include <iomanip>

using sensor_example::SensorReading;

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <plugin_path>" << std::endl;
        std::cerr << "Example: " << argv[0] << " ./lib/libsensor_plugin.so" << std::endl;
        return 1;
    }

    const std::string pluginPath = argv[1];

    try {
        std::cout << "Loading typed plugin from: " << pluginPath << std::endl;
        axon::PluginLoader loader(pluginPath);

        if (!loader.isValid()) {
            std::cerr << "Plugin failed to load" << std::endl;
            return 1;
        }

        std::cout << "Plugin loaded successfully!\n" << std::endl;

        // Create a plugin instance
        std::cout << "Creating plugin instance..." << std::endl;
        axon::IPlugin* plugin = loader.create();

        if (!plugin) {
            std::cerr << "Failed to create plugin" << std::endl;
            return 1;
        }

        // Get the task interface from the plugin
        axon::ITask* task = plugin->getTask();

        std::cout << "Task created: " << task->getName() << " (ID: " << task->getId() << ")\n" << std::endl;

        // Initialize the task
        std::cout << "Initializing task..." << std::endl;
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

        std::cout << "Task is running!\n" << std::endl;

        // IMPORTANT: Even though both the plugin and loader include sensor_common.hpp,
        // they are compiled separately. When the plugin is loaded as a shared library,
        // we must use dynamic_cast to safely check if the ITask* actually points to
        // a Task<SensorReading> instance. This is because symbol duplication and
        // separate compilation can result in different type identities at runtime.
        //
        // The shared header (sensor_common.hpp) ensures the binary layout is the same,
        // but only dynamic_cast can verify the runtime type at the plugin boundary.

        auto now = std::chrono::system_clock::now();
        auto duration = now.time_since_epoch();
        auto micros = std::chrono::duration_cast<std::chrono::microseconds>(duration);

        // Safely cast to the concrete templated type
        std::cout << "Casting to templated Task type..." << std::endl;
        auto* typed_task = dynamic_cast<sensor_example::SensorTask*>(task);

        if (!typed_task) {
            std::cerr << "ERROR: Plugin does not implement Task<SensorReading>" << std::endl;
            task->stop();
            task->shutdown();
            loader.destroy(plugin);
            return 1;
        }

        // Send a few sensor readings
        std::cout << "Sending sensor readings to the plugin...\n" << std::endl;
        for (int i = 0; i < 5; ++i) {
            SensorReading reading{
                20.0f + i * 0.5f,  // temperature increasing
                60.0f + i * 2.0f,  // humidity increasing
                static_cast<uint64_t>(micros.count() + i * 1000000)  // timestamp increment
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

        // Destroy the plugin
        std::cout << "Destroying plugin..." << std::endl;
        loader.destroy(plugin);

        std::cout << "\nSuccess! Typed plugin executed without errors." << std::endl;
        return 0;

    } catch (const axon::PluginException& e) {
        std::cerr << "Plugin error: " << e.what() << std::endl;
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
}
