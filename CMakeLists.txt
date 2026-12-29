cmake_minimum_required(VERSION 3.16)
project(led_vision LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(OpenCV 4 REQUIRED COMPONENTS core imgproc video videoio highgui)
# 添加库源文件
add_library(vision
    lib/CameraTracker.cpp
    lib/ColorBlobDetector.cpp
    lib/Detection.cpp
    lib/MotionDetector.cpp
    lib/detail/ContourUtils.cpp
    lib/RingDetection.cpp
)
target_include_directories(vision
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include ${OpenCV_INCLUDE_DIRS}
)
target_link_libraries(vision PUBLIC ${OpenCV_LIBS})

add_executable(project src/main.cpp)
target_link_libraries(project PRIVATE vision)
