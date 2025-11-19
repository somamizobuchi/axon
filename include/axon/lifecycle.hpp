/**
 * @file lifecycle.hpp
 * @brief Lifecycle management interfaces for real-time objects
 */

#pragma once

#include <cstdint>
#include <expected>
#include <string>
#include <system_error>

#include "axon/error.hpp"

namespace axon {

/**
 * @brief Identification interface for named, uniquely-identified objects
 *
 * Provides identity information for objects in the axon framework.
 * Useful for logging, debugging, and tracking object instances.
 */
class IIdentifiable {
public:
    virtual ~IIdentifiable() = default;

    /**
     * @brief Get unique identifier
     * @return Unique ID
     */
    virtual uint64_t getId() const noexcept = 0;

    /**
     * @brief Get name/label
     * @return Name string
     */
    virtual const std::string& getName() const noexcept = 0;

    /**
     * @brief Set name/label
     * @param name New name
     */
    virtual void setName(const std::string& name) = 0;
};

/**
 * @brief Complete lifecycle interface combining initialization, execution, and identification
 */
class ILifecycle : public IIdentifiable {
public:
    virtual ~ILifecycle() = default;

    /**
     * @brief Initialize the object
     * @return std::expected<void, std::error_code>
     */
    virtual std::expected<void, std::error_code> initialize() = 0;

    /**
     * @brief Check if object is initialized
     * @return true if initialized, false otherwise
     */
    virtual bool isInitialized() const noexcept = 0;

    /**
     * @brief Start the runnable object
     * @return std::expected<void, std::error_code>
     */
    virtual std::expected<void, std::error_code> start() = 0;

    /**
     * @brief Stop the runnable object
     */
    virtual void stop() = 0;

    /**
     * @brief Check if object is running
     * @return true if running, false otherwise
     */
    virtual bool isRunning() const noexcept = 0;

    /**
     * @brief Shutdown resources
     */
    virtual void shutdown() = 0;

    /**
     * @brief Check if shutdown has been performed
     * @return true if shutdown, false otherwise
     */
    virtual bool isShutdown() const noexcept = 0;
};

/**
 * @brief State enumeration for lifecycle objects
 */
enum class LifecycleState : uint8_t {
    Created,      ///< Object created but not initialized
    Initialized,  ///< Object initialized but not started
    Running,      ///< Object running
    Stopped,      ///< Object stopped
    Failed,       ///< Object in failed state
    CleanedUp     ///< Object cleaned up
};

/**
 * @brief Convert lifecycle state to string
 * @param state The lifecycle state
 * @return String representation
 */
inline const char* lifecycleStateToString(LifecycleState state) noexcept {
    switch (state) {
        case LifecycleState::Created:     return "Created";
        case LifecycleState::Initialized: return "Initialized";
        case LifecycleState::Running:     return "Running";
        case LifecycleState::Stopped:     return "Stopped";
        case LifecycleState::Failed:      return "Failed";
        case LifecycleState::CleanedUp:   return "CleanedUp";
        default:                          return "Unknown";
    }
}

} // namespace axon
