#include "vision/CameraTracker.hpp"

#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>

#include <algorithm>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace vision {

CameraTracker::CameraTracker(int cameraIndex, std::unique_ptr<Detector> detector)
    : detector_(std::move(detector)) {
    if (!detector_) {
        throw std::invalid_argument("A detector must be provided.");
    }
    if (!camera_.open(cameraIndex)) {
        throw std::runtime_error(
            "Unable to open camera " + std::to_string(cameraIndex) +
            ". Check that it is connected and accessible.");
    }
}

int CameraTracker::run() {
    cv::namedWindow("Camera tracker", cv::WINDOW_AUTOSIZE);
    try {
        cv::Mat frame;
        while (true) {
            if (!camera_.read(frame)) {
                throw std::runtime_error("Unable to read a frame from the camera.");
            }
            if (frame.empty()) {
                continue;
            }

            const Detection detection = detector_->detect(frame);
            if (detection) {
                const cv::Point2f center = smoother_.update(detection.center);
                cv::rectangle(frame, detection.bounds, cv::Scalar(0, 255, 0), 2);
                cv::circle(frame, center, 5, cv::Scalar(0, 0, 255), cv::FILLED);
            } else {
                smoother_.reset();
            }

            std::ostringstream status;
            status << detector_->name() << " | " << detection;
            cv::putText(frame, status.str(), cv::Point(12, 28), cv::FONT_HERSHEY_SIMPLEX,
                        0.65, cv::Scalar(0, 255, 255), 2);
            cv::putText(frame, "q/Esc: quit  s: print detection",
                        cv::Point(12, std::max(20, frame.rows - 14)), cv::FONT_HERSHEY_SIMPLEX,
                        0.55, cv::Scalar(255, 255, 255), 1);
            cv::imshow("Camera tracker", frame);

            const int key = cv::waitKey(1) & 0xFF;
            if (key == 27 || key == 'q' || key == 'Q') {
                break;
            }
            if (key == 's' || key == 'S') {
                std::cout << detection << '\n';
            }
        }
    } catch (...) {
        camera_.release();
        cv::destroyWindow("Camera tracker");
        throw;
    }

    camera_.release();
    cv::destroyWindow("Camera tracker");
    return 0;
}

}  // namespace led_vision
