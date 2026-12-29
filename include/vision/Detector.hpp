#pragma once

#include "vision/Detection.hpp"

#include <opencv2/core.hpp>

#include <string>

namespace vision {

class Detector {
public:
    virtual ~Detector() = default;
    virtual Detection detect(const cv::Mat& frame) = 0;
    virtual std::string name() const = 0;
};

}  // namespace vision
