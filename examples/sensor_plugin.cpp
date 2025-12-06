/**
 * @file sensor_plugin.cpp
 * @brief Example plugin that processes typed sensor data with metadata
 *
 * This plugin demonstrates how to create a templated plugin using PluginBase<T>
 * with metadata support. It shows type-safe data passing with input queues and
 * provides version, author, and description information.
 *
 * The SensorReading type is defined in sensor_common.hpp, which is shared
 * with the loader example, allowing them to safely interoperate.
 */

#include "axon/plugin.hpp"
#include "sensor_common.hpp"
#include <iostream>
#include <iomanip>

namespace {

using sensor_example::SensorReading;

/**
 * @brief Sensor data processor plugin with metadata
 *
 * This plugin inherits from PluginBase<SensorReading>, which means:
 * - It processes SensorReading objects from an input queue
 * - onExecute() manually pops data using popInput()
 * - This allows flexible processing (single item, batch, etc.)
 * - It provides metadata accessible via IPlugin interface
 */
class SensorPlugin : public axon::PluginBase<SensorReading> {
public:
    SensorPlugin() : axon::PluginBase<SensorReading>("SensorPlugin") {}

    ~SensorPlugin() override = default;

protected:
    bool onInitialize() override {
        std::cout << "[" << getName() << "] Initialized\n";
        std::cout << "[" << getName() << "] Ready to process sensor readings\n";
        return true;
    }

    /**
     * @brief Execute task implementation
     *
     * Manually pops sensor readings from the input queue and processes them.
     * This example processes one reading per execute() call, but could be
     * modified to batch-process multiple readings.
     *
     * @return true if processing succeeded, false to fail the task
     */
    bool onExecute() override {
        // Try to pop a sensor reading from the queue
        auto reading = popInput();
        if (!reading) {
            // No data available - not an error
            return true;
        }

        // Validate the reading
        if (reading->temperature < -50.0f || reading->temperature > 150.0f) {
            std::cerr << "[" << getName() << "] WARNING: Invalid temperature: "
                      << reading->temperature << "°C\n";
        }

        if (reading->humidity < 0.0f || reading->humidity > 100.0f) {
            std::cerr << "[" << getName() << "] WARNING: Invalid humidity: "
                      << reading->humidity << "%\n";
        }

        // Print the reading
        std::cout << "[" << getName() << "] Sensor Reading:\n"
                  << "    Temperature: " << std::fixed << std::setprecision(2)
                  << reading->temperature << "°C\n"
                  << "    Humidity:    " << reading->humidity << "%\n"
                  << "    Timestamp:   " << reading->timestamp << " μs\n";

        return true;
    }

    void onShutdown() override {
        std::cout << "[" << getName() << "] Shutting down\n";
    }
};

} // anonymous namespace

// Register the plugin with the framework and metadata
AXON_PLUGIN_ENTRY(SensorPlugin, "2.1.0", "Axon Team",
                   "High-precision temperature and humidity sensor processor")
