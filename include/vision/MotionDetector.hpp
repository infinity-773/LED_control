#pragma once

#include "vision/Detector.hpp"

#include <opencv2/video/background_segm.hpp>

namespace vision {

class MotionDetector final : public Detector {
public:
    MotionDetector();

    Detection detect(const cv::Mat& frame) override;
    std::string name() const override;

private:
    cv::Ptr<cv::BackgroundSubtractor> background_;
};

}  // namespace vision
