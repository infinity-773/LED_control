#include "vision/MotionDetector.hpp"

#include "detail/ContourUtils.hpp"

#include <opencv2/imgproc.hpp>

namespace vision {

MotionDetector::MotionDetector()
    : background_(cv::createBackgroundSubtractorMOG2(500, 32.0, false)) {}

Detection MotionDetector::detect(const cv::Mat& frame) {
    cv::Mat foreground;
    background_->apply(frame, foreground);
    cv::threshold(foreground, foreground, 200, 255, cv::THRESH_BINARY);
    const cv::Mat kernel = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(5, 5));
    cv::morphologyEx(foreground, foreground, cv::MORPH_OPEN, kernel);
    cv::morphologyEx(foreground, foreground, cv::MORPH_CLOSE, kernel);
    return detail::largestContour(foreground, 800.0);
}

std::string MotionDetector::name() const {
    return "motion";
}

}  // namespace led_vision
