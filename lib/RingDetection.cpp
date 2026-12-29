#include "vision/RingDetector.hpp"

#include <opencv2/imgproc.hpp>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace {

bool isNearlyCircular(const std::vector<cv::Point>& contour, double area) {
    const double perimeter = cv::arcLength(contour, true);
    if (perimeter <= 1e-6) {
        return false;
    }

    const double circularity = 4.0 * CV_PI * area / (perimeter * perimeter);
    return circularity >= 0.85 && circularity <= 1.18;
}

std::vector<cv::Rect> findRedRings(const cv::Mat& frame) {
    if (frame.empty()) {
        return {};
    }

    cv::Mat hsv;
    cv::cvtColor(frame, hsv, cv::COLOR_BGR2HSV);

    cv::Mat lowRedMask;
    cv::Mat highRedMask;
    cv::inRange(hsv, cv::Scalar(0, 130, 137), cv::Scalar(11, 255, 255), lowRedMask);
    cv::inRange(hsv, cv::Scalar(168, 130, 137), cv::Scalar(179, 255, 255), highRedMask);

    cv::Mat mask;
    cv::bitwise_or(lowRedMask, highRedMask, mask);
    const cv::Mat kernel = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(3, 3));
    cv::morphologyEx(mask, mask, cv::MORPH_CLOSE, kernel);
    cv::morphologyEx(mask, mask, cv::MORPH_OPEN, kernel);

    std::vector<std::vector<cv::Point>> contours;
    std::vector<cv::Vec4i> hierarchy;
    cv::findContours(mask, contours, hierarchy, cv::RETR_CCOMP, cv::CHAIN_APPROX_SIMPLE);

    std::vector<cv::Rect> ringBounds;
    for (std::size_t outerIndex = 0; outerIndex < contours.size(); ++outerIndex) {
        const auto& outer = contours[outerIndex];
        const double outerArea = cv::contourArea(outer);
        if (outerArea < 80.0 || hierarchy[outerIndex][3] != -1) {
            continue;
        }

        int innerIndex = hierarchy[outerIndex][2];
        if (innerIndex < 0) {
            continue;
        }

        int largestInnerIndex = -1;
        double largestInnerArea = 0.0;
        for (int child = innerIndex; child >= 0; child = hierarchy[child][0]) {
            const double area = cv::contourArea(contours[child]);
            if (area > largestInnerArea) {
                largestInnerArea = area;
                largestInnerIndex = child;
            }
        }
        if (largestInnerIndex < 0 || largestInnerArea < 80.0) {
            continue;
        }

        const auto& inner = contours[largestInnerIndex];
        if (!isNearlyCircular(outer, outerArea) ||
            !isNearlyCircular(inner, largestInnerArea) ||
            cv::matchShapes(outer, inner, cv::CONTOURS_MATCH_I1, 0.0) > 0.2) {
            continue;
        }

        cv::Point2f outerCenter;
        cv::Point2f innerCenter;
        float outerRadius = 0.0F;
        float innerRadius = 0.0F;
        cv::minEnclosingCircle(outer, outerCenter, outerRadius);
        cv::minEnclosingCircle(inner, innerCenter, innerRadius);
        if (outerRadius <= 1e-6F) {
            continue;
        }

        const cv::Point2f centerOffset = outerCenter - innerCenter;
        const double normalizedOffset = cv::norm(centerOffset) / outerRadius;
        const double radiusRatio = innerRadius / outerRadius;
        if (normalizedOffset > 0.2 || radiusRatio < 0.6 || radiusRatio > 0.9) {
            continue;
        }

        const cv::Rect bounds = cv::boundingRect(outer);
        if (bounds.height == 0) {
            continue;
        }
        const double aspectRatio = static_cast<double>(bounds.width) / bounds.height;
        if (aspectRatio < 0.8 || aspectRatio > 1.2) {
            continue;
        }

        ringBounds.push_back(bounds);
    }

    return ringBounds;
}

}  // namespace

namespace vision {

Detection RingDetector::detect(const cv::Mat& frame) {
    const std::vector<cv::Rect> rings = findRedRings(frame);
    if (rings.empty()) {
        return {};
    }

    const cv::Rect largest = *std::max_element(
        rings.begin(), rings.end(),
        [](const cv::Rect& left, const cv::Rect& right) {
            return left.area() < right.area();
        });
    const cv::Point2f center(
        static_cast<float>(largest.x) + largest.width / 2.0F,
        static_cast<float>(largest.y) + largest.height / 2.0F);
    return {largest, center};
}

std::string RingDetector::name() const {
    return "red ring";
}

}  // namespace vision
