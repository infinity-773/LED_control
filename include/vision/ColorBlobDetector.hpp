#pragma once

#include "vision/Detector.hpp"

namespace vision {

class ColorBlobDetector final : public Detector {
public:
    Detection detect(const cv::Mat& frame) override;
    std::string name() const override;
};

}  // namespace vision
