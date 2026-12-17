# Visual Computing — Feature-Based Augmented Reality

This C++17 project augmented reality using OpenCV and OpenGL. It detects `target.png` in a camera image or video, estimates its pose, and displays a rotating 3D cube over the detected target.

The project includes separate applications for several feature detectors and matchers, as well as a camera-calibration utility.

## Features

- live camera or prerecorded video input;
- camera undistortion using calibration parameters stored in XML files;
- feature detection and descriptor matching;
- Lowe's ratio test, homography estimation with RANSAC, and `solvePnPRansac`;
- OpenGL rendering of the camera frame and an animated 3D cube;
- FPS, OpenCV latency, and target-detection logging to CSV files.

## Algorithms

| Target | Detector | Matcher | Descriptor distance/index |
|---|---|---|---|
| `SIFTSolution` | SIFT | Brute force | L2 |
| `ORB` | ORB | Brute force | Hamming |
| `BRISK` | BRISK | Brute force | Hamming |
| `AKAZE` | AKAZE | Brute force | Hamming |
| `FLANNSIFT` | SIFT | FLANN | KD-tree |
| `FLANNBRISK` | BRISK | FLANN | LSH |

SIFT uses floating-point descriptors with NORM L2. ORB, BRISK, and AKAZE use binary descriptors and Hamming distance. The FLANN versions use approximate nearest-neighbor matching. `FLANNBRISK` uses an LSH index because BRISK descriptors are binary.

The `cameraCalibration` generates the camera matrix and distortion coefficients required by the AR applications.

## Requirements

- Windows with a working camera or video file;
- Visual Studio with the MSVC compiler;
- CMake 3.16 or newer;
- Ninja;
- C++17 support;
- vcpkg;
- OpenCV, including `features2d`, `calib3d`, `videoio`, and `highgui`;
- OpenGL;
- GLFW3;
- GLM.

GLAD is included in the repository in `glad/gl.h`.

The current `CMakeLists.txt` expects vcpkg at:

```text
C:/vcpkg/scripts/buildsystems/vcpkg.cmake
```

Needs to be changed if vcpkg is installed elsewhere or if the operating system is not Windows.

Install the main dependencies with vcpkg, for example:

```powershell
C:\vcpkg\vcpkg.exe install opencv4:x64-windows
C:\vcpkg\vcpkg.exe install glfw3:x64-windows
C:\vcpkg\vcpkg.exe install glm:x64-windows
```

Don't know how to do that on macOS.

If vcpkg is installed elsewhere, change the toolchain path in `CMakeLists.txt` or pass the correct path to CMake.

## Building

From a Developer PowerShell for Visual Studio:

```powershell
cmake -S . -B build -G Ninja `
  -DCMAKE_BUILD_TYPE=Release `
  -DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/scripts/buildsystems/vcpkg.cmake

cmake --build build
```

The project uses the Ninja generator, MSVC, and C++17. I don't reallly know how to compile it on macOS

## Required Runtime Files

The AR applications expect (not in the build directory, in the root directory):

```text
target.png
cameraCalibration.xml
cameraCalibrationBigger1200.xml
```

For video testing, place a file such as the following in the repository:

```text
videos/distanceOkLight.mp4
```

Create a `results` directory if necessary. The applications write files such as `arPerformanceSIFT.csv`, `arPerformanceORB.csv`, `arPerformanceBRISK.csv`, `arPerformanceAKAZE.csv`, `arPerformanceFLANNSIFT.csv`, and `arPerformanceFLANNBRISK.csv`. Their exact location depends on the executable working directory.

## Controls

### AR Applications

There is no graphical control panel.

| Key | Action |
|---|---|
| `Esc` | Exit the application |
| Window close button | Exit the application |

### Camera Calibration

| Key | Action |
|---|---|
| `C` or `c` | Save the current frame when the chessboard is detected |
| `Esc` | Finish collecting frames and calculate calibration |

The calibration code currently expects a `7 x 10` inner-corner chessboard and a square size of `0.015` meters. Change these values in `cameraCalibration.cpp` if necessary. At least five valid views are required.

## Camera Calibration

Run `cameraCalibration`, move the chessboard through different positions and angles, and press `C` for every valid view. After collecting enough views, press `Esc`. The program saves the camera matrix and distortion coefficients to an XML file.

Use a calibration file matching the input resolution:

| Resolution | Calibration file |
|---|---|
| `640 x 480` | `cameraCalibration.xml` |
| `1600 x 1200` | `cameraCalibrationBigger1200.xml` |

## Changing Resolution

Resolution is configured directly in each source file. For `640 x 480`:

```cpp
cap.set(cv::CAP_PROP_FRAME_WIDTH, 640);
cap.set(cv::CAP_PROP_FRAME_HEIGHT, 480);
```

For `1600 x 1200`:

```cpp
cap.set(cv::CAP_PROP_FRAME_WIDTH, 1600);
cap.set(cv::CAP_PROP_FRAME_HEIGHT, 1200);
```

When changing resolution, also update the `cv::Size(width, height)` used by `cv::initUndistortRectifyMap`, the width and height passed to `glTexImage2D`, and the calibration XML file. All dimensions must match.

## Using a Video Instead of the Camera

By default, the programs use camera index `0`:

```cpp
cv::VideoCapture cap(0);
```

To use a video, comment out that line and enable code similar to:

```cpp
std::string videoFilePath = "../../../../videos/distanceOkLight.mp4";
cv::VideoCapture cap(videoFilePath);

if (!cap.isOpened()) {
    std::cerr << "No file: " << videoFilePath << std::endl;
    return -1;
}
```

Adjust the relative path if the executable is started from a different working directory. An absolute path can also be used.

Using the same video for every algorithm makes performance comparisons more reliable.

## Changing the Target 

The target image is loaded as a grayscale image. To use another image, change the path to `target.png` in the selected source file.

```cpp
	cv::Mat targetImage = cv::imread("../../../target.png", cv::IMREAD_GRAYSCALE);
	if (targetImage.empty()) {
		std::cerr << "No target.png found\n";
		return -1;
	}
```

## Processing Pipeline

Each AR application:

1. opens a camera or video file;
2. loads calibration parameters and the target image;
3. detects and describes target and frame features;
4. matches descriptors and applies Lowe's ratio test;
5. estimates a homography with RANSAC;
6. estimates the target pose with `solvePnPRansac`;
7. renders the frame and cube using OpenGL;
8. saves FPS, latency, and target-detection status to a CSV file.

## Troubleshooting

- **`No camera`**: check permissions, close other camera applications, or try camera index `1`.
- **`No target.png found`**: check the working directory and relative path.
- **Calibration file cannot be opened**: verify that the XML file exists and matches the selected resolution.
- **Cube is not visible**: use a textured target, improve lighting, reduce motion blur, or increase the number of features.
- **Unstable tracking**: try SIFT or FLANNSIFT, improve calibration, or adjust the ratio-test and RANSAC thresholds.
- **CSV cannot be opened**: create the `results` directory and verify write permissions.
- **Calibration**: calibration photos are added to `exampleData` catalogue for testing. 
- **Videos for testing**: testing videos are in videos catalogue.

The target should contain enough texture and should not be heavily blurred, overexposed, or covered by other objects.
