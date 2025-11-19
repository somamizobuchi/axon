/**
 * @file vec2.hpp
 * @brief 2D vector type for real-time applications
 */

#pragma once

#include <cmath>
#include <concepts>

namespace axon {

/**
 * @brief 2D vector with generic numeric type
 * @tparam T Numeric type (float, double, int, etc.)
 */
template <std::floating_point T = float> class Vec2 {
  public:
    T x;
    T y;

    /// @brief Default constructor - initializes to zero
    constexpr Vec2() noexcept : x(0), y(0) {}

    /// @brief Construct from x and y components
    constexpr Vec2(T x, T y) noexcept : x(x), y(y) {}

    /// @brief Copy constructor
    constexpr Vec2(const Vec2 &) noexcept = default;

    /// @brief Copy assignment
    constexpr Vec2 &operator=(const Vec2 &) noexcept = default;

    /// @brief Move constructor
    constexpr Vec2(Vec2 &&) noexcept = default;

    /// @brief Move assignment
    constexpr Vec2 &operator=(Vec2 &&) noexcept = default;

    /// @brief Destructor
    ~Vec2() = default;

    // Arithmetic operators
    constexpr Vec2 operator+(const Vec2 &other) const noexcept {
        return Vec2(x + other.x, y + other.y);
    }

    constexpr Vec2 operator-(const Vec2 &other) const noexcept {
        return Vec2(x - other.x, y - other.y);
    }

    constexpr Vec2 operator*(T scalar) const noexcept {
        return Vec2(x * scalar, y * scalar);
    }

    constexpr Vec2 operator/(T scalar) const noexcept {
        return Vec2(x / scalar, y / scalar);
    }

    // Compound assignment operators
    constexpr Vec2 &operator+=(const Vec2 &other) noexcept {
        x += other.x;
        y += other.y;
        return *this;
    }

    constexpr Vec2 &operator-=(const Vec2 &other) noexcept {
        x -= other.x;
        y -= other.y;
        return *this;
    }

    constexpr Vec2 &operator*=(T scalar) noexcept {
        x *= scalar;
        y *= scalar;
        return *this;
    }

    constexpr Vec2 &operator/=(T scalar) noexcept {
        x /= scalar;
        y /= scalar;
        return *this;
    }

    // Unary operators
    constexpr Vec2 operator-() const noexcept { return Vec2(-x, -y); }

    // Comparison operators
    constexpr bool operator==(const Vec2 &other) const noexcept = default;

    /**
     * @brief Calculate dot product with another vector
     * @param other The other vector
     * @return Dot product
     */
    constexpr T dot(const Vec2 &other) const noexcept {
        return x * other.x + y * other.y;
    }

    /**
     * @brief Calculate magnitude (length) of the vector
     * @return Magnitude
     */
    T magnitude() const noexcept { return std::sqrt(x * x + y * y); }

    /**
     * @brief Calculate squared magnitude (avoids sqrt for performance)
     * @return Squared magnitude
     */
    constexpr T magnitudeSquared() const noexcept { return x * x + y * y; }

    /**
     * @brief Normalize the vector (make unit length)
     * @return Normalized vector
     */
    Vec2 normalized() const noexcept {
        T mag = magnitude();
        if (mag > T(0)) {
            return *this / mag;
        }
        return Vec2();
    }

    /**
     * @brief Normalize this vector in place
     */
    void normalize() noexcept {
        T mag = magnitude();
        if (mag > T(0)) {
            x /= mag;
            y /= mag;
        }
    }

    /**
     * @brief Calculate distance to another vector
     * @param other The other vector
     * @return Distance
     */
    T distance(const Vec2 &other) const noexcept {
        return (*this - other).magnitude();
    }

    /**
     * @brief Calculate squared distance (avoids sqrt for performance)
     * @param other The other vector
     * @return Squared distance
     */
    constexpr T distanceSquared(const Vec2 &other) const noexcept {
        return (*this - other).magnitudeSquared();
    }

    /**
     * @brief Linear interpolation between this and another vector
     * @param other Target vector
     * @param t Interpolation factor [0, 1]
     * @return Interpolated vector
     */
    constexpr Vec2 lerp(const Vec2 &other, T t) const noexcept {
        return *this + (other - *this) * t;
    }
};

// Non-member operators for scalar multiplication
template <std::floating_point T>
constexpr Vec2<T> operator*(T scalar, const Vec2<T> &vec) noexcept {
    return vec * scalar;
}

// Common type aliases
using Vec2f = Vec2<float>;
using Vec2d = Vec2<double>;

} // namespace axon
