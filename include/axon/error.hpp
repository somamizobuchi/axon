/**
 * @file error.hpp
 * @brief Error handling for axon library using std::error_code
 */

#pragma once

#include <system_error>

namespace axon {

/**
 * @brief Error codes for axon operations
 */
enum class ErrorCode : int {
    Success = 0,
    InvalidState = 1,           ///< Invalid state transition
    InitializationFailed = 2,   ///< Initialization failed
    ExecutionFailed = 3,        ///< Execution failed
    NotRunning = 4,             ///< Task is not running
    AlreadyInitialized = 5,     ///< Task already initialized
    NotInitialized = 6,         ///< Task not initialized
};

/**
 * @brief Error category for axon errors
 */
class AxonErrorCategory : public std::error_category {
public:
    static const AxonErrorCategory& instance() noexcept {
        static AxonErrorCategory instance;
        return instance;
    }

    const char* name() const noexcept override {
        return "axon";
    }

    std::string message(int ev) const noexcept override {
        switch (static_cast<ErrorCode>(ev)) {
            case ErrorCode::Success:
                return "Success";
            case ErrorCode::InvalidState:
                return "Invalid state transition";
            case ErrorCode::InitializationFailed:
                return "Initialization failed";
            case ErrorCode::ExecutionFailed:
                return "Execution failed";
            case ErrorCode::NotRunning:
                return "Task is not running";
            case ErrorCode::AlreadyInitialized:
                return "Task already initialized";
            case ErrorCode::NotInitialized:
                return "Task not initialized";
            default:
                return "Unknown error";
        }
    }
};

/**
 * @brief Create an error_code from axon ErrorCode
 */
inline std::error_code make_error_code(ErrorCode ec) noexcept {
    return std::error_code(static_cast<int>(ec), AxonErrorCategory::instance());
}

} // namespace axon

namespace std {
template <>
struct is_error_code_enum<axon::ErrorCode> : true_type {};
} // namespace std
