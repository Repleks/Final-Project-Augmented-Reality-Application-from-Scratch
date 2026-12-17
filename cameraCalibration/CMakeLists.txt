cmake_minimum_required(VERSION 3.16)

add_executable(cameraCalibration cameraCalibration.cpp)

set_target_properties(cameraCalibration PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
)

target_link_libraries(cameraCalibration PRIVATE ${OpenCV_LIBS})
