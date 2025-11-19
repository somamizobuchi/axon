/**
 * @file sensor_common.hpp
 * @brief Shared sensor data definitions for sensor plugin example
 *
 * This header is included by both the sensor plugin and the loader example,
 * allowing them to safely share the SensorReading type without ABI issues.
 * Since both are compiled in the same process, they get the same type definition.
 */

#pragma once

#include <cstdint>

// Forward declare the Task template to avoid circular includes
namespace axon {
template<typename T>
class Task;
} // namespace axon

namespace sensor_example {

/**
 * @brief Sensor reading data type
 *
 * This struct must be trivially copyable to work efficiently with lock-free queues.
 * It represents a single sensor measurement with temperature, humidity, and timestamp.
 */
struct SensorReading {
    float temperature;  // in Celsius
    float humidity;     // in percent (0-100)
    uint64_t timestamp; // microseconds since epoch
};

static_assert(std::is_trivially_copyable_v<SensorReading>,
              "SensorReading must be trivially copyable for queue operations");

/**
 * @brief Type alias for the sensor plugin task type
 *
 * This is a convenience alias for code that needs to work with the templated
 * Task type that processes SensorReading data.
 */
using SensorTask = axon::Task<SensorReading>;

} // namespace sensor_example
