#pragma once

#include <opencv2/core.hpp>

#include <iosfwd>

namespace vision {

struct Detection {
    cv::Rect bounds;
    cv::Point2f center;

    explicit operator bool() const noexcept {
        return !bounds.empty();
    }
};

std::ostream& operator<<(std::ostream& stream, const Detection& detection);

}  // namespace vision
