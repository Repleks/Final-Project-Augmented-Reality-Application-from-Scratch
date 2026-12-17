# CMake entry point
cmake_minimum_required (VERSION 3.16)

set(CMAKE_TOOLCHAIN_FILE "C:/vcpkg/scripts/buildsystems/vcpkg.cmake"
    CACHE STRING "Vcpkg toolchain file")

include(CMakePrintHelpers)
project (SIFTSolution)

cmake_print_variables(CMAKE_PREFIX_PATH)
cmake_print_variables(CMAKE_SOURCE_DIR)


find_package(OpenCV REQUIRED)
find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)
find_package(glm REQUIRED)


include_directories(
	${GLM_INCLUDE_DIRS}
	"external"
	${GLFW_INCLUDE_DIRS}
	.
)
#we use the experimental features of the glm library
add_definitions(-D GLM_ENABLE_EXPERIMENTAL)


set(ALL_LIBS
	${OPENGL_LIBRARY}
	glfw
	${OpenCV_LIBS}
)

add_definitions(
	-DTW_STATIC
	-DTW_NO_LIB_PRAGMA
	-DTW_NO_DIRECT3D
	-DGLEW_STATIC
	-D_CRT_SECURE_NO_WARNINGS
)

# OpenGL Part Intro
add_executable(SIFTSolution SIFTSolution.cpp "glad/gl.h")

target_link_libraries(SIFTSolution
    PRIVATE
    OpenGL::GL
    glfw
    ${OpenCV_LIBS}
)

add_subdirectory(cameraCalibration)
add_subdirectory(ORB)
add_subdirectory(BRISK)
add_subdirectory(AKAZE)
add_subdirectory(FLANNSIFT)
add_subdirectory(FLANNBRISK)
