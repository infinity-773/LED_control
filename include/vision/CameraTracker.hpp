#pragma once

#include "vision/Detector.hpp"
#include "vision/ExponentialSmoother.hpp"

#include <opencv2/videoio.hpp>

#include <memory>

namespace vision {

class CameraTracker {
public:
    CameraTracker(int cameraIndex, std::unique_ptr<Detector> detector);

    int run();

private:
    cv::VideoCapture camera_;
    std::unique_ptr<Detector> detector_;
    ExponentialSmoother<cv::Point2f> smoother_;
};

}  // namespace vision
