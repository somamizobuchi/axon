#include <vec2.hpp>

namespace axon {

struct MonitorInfo {
    float width_mm;
    float height_mm;
    float view_distance_mm;
    uint32_t width_px;
    uint32_t height_px;
};

enum class angular_units : uint8_t { degrees = 0, radians, arcminutes };

} // namespace axon
