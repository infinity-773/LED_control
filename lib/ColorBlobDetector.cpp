#include "vision/ColorBlobDetector.hpp"

#include "detail/ContourUtils.hpp"

#include <opencv2/imgproc.hpp>

namespace vision {

Detection ColorBlobDetector::detect(const cv::Mat& frame) {
    cv::Mat hsv;
    cv::Mat mask;
    cv::cvtColor(frame, hsv, cv::COLOR_BGR2HSV);
    cv::inRange(hsv, cv::Scalar(35, 60, 40), cv::Scalar(85, 255, 255), mask);

    const cv::Mat kernel = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(5, 5));
    cv::morphologyEx(mask, mask, cv::MORPH_OPEN, kernel);
    cv::morphologyEx(mask, mask, cv::MORPH_CLOSE, kernel);
    return detail::largestContour(mask, 400.0);
}

std::string ColorBlobDetector::name() const {
    return "green color";
}

}  // namespace led_vision
