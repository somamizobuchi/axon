/**
 * @file utility.hpp
 * @brief General utility functions for the axon library
 *
 * This header provides utility functions for common operations across axon,
 * including type conversions, formatting, and debugging helpers.
 */

#pragma once
#include <axon/types.hpp>
#include <concepts>
#include <numbers>

namespace axon {

/**
 * @brief Convert radians to degrees
 * @tparam T Floating-point type (float, double, etc.)
 * @param rad Angle in radians
 * @return Angle in degrees
 */
template <std::floating_point T> T rad2deg(const T &rad) {
    return rad * 180.0 / std::numbers::pi;
}

/**
 * @brief Convert radians to arcminutes
 * @tparam T Floating-point type (float, double, etc.)
 * @param rad Angle in radians
 * @return Angle in arcminutes
 */
template <std::floating_point T> T rad2arcmin(const T &rad) {
    return rad2deg(rad) * 60.0;
}

/**
 * @brief Calculate visual angle subtended by a single pixel
 *
 * Computes the visual angle (in the specified units) that a single pixel
 * subtends at the viewer's eye, given monitor specifications.
 *
 * The calculation assumes:
 * - Viewing distance is perpendicular to the monitor
 * - Monitor dimensions are accurate and aligned with axes
 * - Pixel angle is uniform across the monitor
 *
 * @param info Monitor information including dimensions, resolution, and viewing
 * distance
 * @param units Output angle units (degrees or arcminutes; default: degrees)
 * @return Visual angle per pixel as a 2D vector {x_angle, y_angle}
 *
 * @note Returns zero vector if monitor has zero dimensions or viewing distance
 * is zero
 *
 * @example
 *   MonitorInfo monitor{1920, 1080, 527.04, 296.46, 600};
 *   auto angle = pixelAngle(monitor, angular_units::arcminutes);
 */
Vec2d pixelAngle(const MonitorInfo &info,
                 const angular_units &units = angular_units::degrees) {
    // Validate inputs to avoid division by zero or invalid calculations
    if (info.width_px <= 0 || info.height_px <= 0 ||
        info.view_distance_mm <= 0.0) {
        return Vec2d(0.0, 0.0);
    }

    // Calculate angle per pixel in radians
    // Formula: angle_per_pixel = 2 * atan2(dimension / 2, view_distance) /
    // pixel_count The factor of 2 comes from atan2(half_dim, dist) covering
    // half the angle
    Vec2d angle{2.0 * std::atan2(info.width_mm / 2.0, info.view_distance_mm) /
                    static_cast<double>(info.width_px),
                2.0 * std::atan2(info.height_mm / 2.0, info.view_distance_mm) /
                    static_cast<double>(info.height_px)};

    // Convert to requested units
    switch (units) {
    case angular_units::degrees:
        return Vec2d(rad2deg(angle.x), rad2deg(angle.y));
    case angular_units::arcminutes:
        return Vec2d(rad2arcmin(angle.x), rad2arcmin(angle.y));
    default:
        return angle;
    }
}

} // namespace axon
