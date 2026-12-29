#include "vision/Detection.hpp"

#include <iomanip>
#include <ostream>

namespace vision {

std::ostream& operator<<(std::ostream& stream, const Detection& detection) {
    if (!detection) {
        return stream << "no target";
    }

    const auto flags = stream.flags();
    const auto precision = stream.precision();
    stream << "center=(" << std::fixed << std::setprecision(1) << detection.center.x << ", "
           << detection.center.y << "), box=" << detection.bounds.width << 'x'
           << detection.bounds.height;
    stream.flags(flags);
    stream.precision(precision);
    return stream;
}

}  // namespace led_vision
