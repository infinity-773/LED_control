#include "ContourUtils.hpp"

#include <opencv2/imgproc.hpp>

#include <vector>

namespace vision::detail {

Detection largestContour(const cv::Mat& mask, double minimumArea) {
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    double largestArea = minimumArea;
    cv::Rect largestBounds;
    for (const auto& contour : contours) {
        const double area = cv::contourArea(contour);
        if (area > largestArea) {
            largestArea = area;
            largestBounds = cv::boundingRect(contour);
        }
    }

    if (largestBounds.empty()) {
        return {};
    }

    const cv::Point2f center(
        static_cast<float>(largestBounds.x) + largestBounds.width / 2.0F,
        static_cast<float>(largestBounds.y) + largestBounds.height / 2.0F);
    return {largestBounds, center};
}

}  // namespace vision::detail
