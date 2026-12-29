#include "vision/CameraTracker.hpp"
#include "vision/ColorBlobDetector.hpp"
#include "vision/MotionDetector.hpp"
#include "vision/RingDetector.hpp"

#include <opencv2/core.hpp>

#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

namespace {

int parseCameraIndex(const std::string& value) {
    std::size_t parsedCharacters = 0;
    int index;
    try {
        index = std::stoi(value, &parsedCharacters);
    } catch (const std::exception&) {
        throw std::invalid_argument("Camera index must be a non-negative integer.");
    }
    if (parsedCharacters != value.size() || index < 0) {
        throw std::invalid_argument("Camera index must be a non-negative integer.");
    }
    return index;
}

std::unique_ptr<vision::Detector> makeDetector(const std::string& mode) {
    if (mode == "color") {
        return std::make_unique<vision::ColorBlobDetector>();
    }
    if (mode == "motion") {
        return std::make_unique<vision::MotionDetector>();
    }
    if (mode == "ring") {
        return std::make_unique<vision::RingDetector>();
    }
    throw std::invalid_argument("Detector mode must be 'color', 'motion', or 'ring'.");
}

void printUsage(const char* executable) {
    std::cerr << "Usage: " << executable << " [camera-index] [color|motion|ring]\n"
              << "  color  tracks the largest green object (default)\n"
              << "  motion tracks the largest moving region\n"
              << "  ring   tracks the largest red ring\n";
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc > 3) {
        printUsage(argv[0]);
        return 2;
    }

    try {
        const int cameraIndex = argc >= 2 ? parseCameraIndex(argv[1]) : 0;
        const std::string mode = argc == 3 ? argv[2] : "color";
        vision::CameraTracker tracker(cameraIndex, makeDetector(mode));
        return tracker.run();
    } catch (const cv::Exception& error) {
        std::cerr << "OpenCV error: " << error.what() << '\n';
        return 1;
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}
