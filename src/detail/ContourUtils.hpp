#pragma once

#include "vision/Detection.hpp"

#include <opencv2/core.hpp>

namespace vision::detail {

Detection largestContour(const cv::Mat& mask, double minimumArea);

}  // namespace vision::detail
