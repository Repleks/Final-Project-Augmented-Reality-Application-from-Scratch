#include <opencv2/opencv.hpp>
#include <iostream>
#include <fstream>
#include <vector>
#include <filesystem>

// Function to write the calibration parameters to file
// Speeds up the process of testing the program 
// That's why the calibration is a separate program

void writeCacheFile(const std::string& filename, const cv::Mat& cameraMatrix, const cv::Mat& distCoeffs, double rms) {
    cv::FileStorage fsWrite(filename, cv::FileStorage::WRITE);
    if (fsWrite.isOpened()) {
        fsWrite << "camera_matrix" << cameraMatrix;
        fsWrite << "distortion_coefficients" << distCoeffs;
        fsWrite << "rms" << rms;
        fsWrite.release();
        std::cout << "Calib done: " << filename << std::endl;
    }
    else {
        std::cerr << "Failed to open: " << filename << std::endl;
    }
}

int main() {
    // My chessboard size, change here if the testing chessboard is different
    cv::Size boardSize(7, 10);
    // Size of the chessboard square in meters
    float squareSize = 0.015f;
    std::string calibrationFile = "../../../../cameraCalibrationStaticSmall.xml";

    std::vector<cv::Point3f> checkerboardPoints3D;
    for (int i = 0; i < boardSize.height; ++i) {
        for (int j = 0; j < boardSize.width; ++j) {
            checkerboardPoints3D.push_back(cv::Point3f(j * squareSize, i * squareSize, 0.0f));
        }
    }

    std::vector<std::vector<cv::Point3f>> objectPoints;
    std::vector<std::vector<cv::Point2f>> imagePoints;
    cv::Size imageSize;

    // this is for live camera calibration 
     
 //   cv::VideoCapture cap(0);
 //   if (!cap.isOpened()) {
 //       std::cerr << "No camera\n";
 //       return -1;
 //   }
 //   // For resolution 640x480, for the first experiment 
	//cap.set(cv::CAP_PROP_FRAME_WIDTH, 640);
	//cap.set(cv::CAP_PROP_FRAME_HEIGHT, 480);
	//// For resolution 1600x1200, for the second experiment 
 //   //cap.set(cv::CAP_PROP_FRAME_WIDTH, 1600);
 //   //cap.set(cv::CAP_PROP_FRAME_HEIGHT, 1200);
 //   cv::Mat frame;
 //   int successCount = 0;
 //   for (;;) {
 //       cap >> frame;
 //       if (frame.empty()) {
 //           std::cerr << "Empty\n";
 //           break;
 //       }
 //       imageSize = frame.size();
 //       cv::Mat displayMat = frame.clone();
 //       cv::Mat gray;
 //       cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);
 //       std::vector<cv::Point2f> corners;
 //       bool found = cv::findChessboardCorners(gray, boardSize, corners,
 //           cv::CALIB_CB_ADAPTIVE_THRESH + cv::CALIB_CB_NORMALIZE_IMAGE);
 //       if (found) {
 //           cv::drawChessboardCorners(displayMat, boardSize, corners, found);
 //       }
 //       cv::imshow("Calibration", displayMat);
 //       int key = cv::waitKey(10);
 //       if (key == 27) { 
 //           std::cout << "Computing parameters\n";
 //           break;
 //       }
 //       else if (key == 'c' || key == 'C') {
 //           if (found) {
 //               cv::cornerSubPix(gray, corners, cv::Size(11, 11), cv::Size(-1, -1),
 //                   cv::TermCriteria(cv::TermCriteria::EPS + cv::TermCriteria::MAX_ITER, 30, 0.001));
 //               objectPoints.push_back(checkerboardPoints3D);
 //               imagePoints.push_back(corners);
 //               successCount++;
 //               std::cout << "Saved frame: " << successCount << "\n";
 //           }
 //           else {
 //               std::cout << "Chessboard not found\n";
 //           }
 //       }
 //   }
 //   cv::destroyAllWindows();
 //   if (successCount < 5) {
 //       std::cerr << "Not enough frames \n";
 //       return -1;
 //   }
 //   cv::Mat cameraMatrix = cv::Mat::eye(3, 3, CV_64F);
 //   cv::Mat distCoeffs = cv::Mat::zeros(8, 1, CV_64F);
 //   std::vector<cv::Mat> rvecs, tvecs;
 //   double rms = cv::calibrateCamera(objectPoints, imagePoints, imageSize,
 //       cameraMatrix, distCoeffs, rvecs, tvecs);
 //   std::cout << "RMS error: " << rms << std::endl;

    // this is for camera calibration from set of example images I supplied in exampleData

	// this is for 1600x1200 resolution, for the second experiment

    //const std::filesystem::path calibrationFolder = "../../../../exampleData/big";

	//this is for 640x480 resolution, for the first experiment

    const std::filesystem::path calibrationFolder = "../../../../exampleData/small";

    std::vector<std::filesystem::path> imagePaths;

    for (const auto& entry : std::filesystem::directory_iterator(calibrationFolder)) {
        if (!entry.is_regular_file()) {
            continue;
        }

        std::string extension = entry.path().extension().string();

        std::transform(extension.begin(), extension.end(), extension.begin(),
            [](unsigned char c) {
                return static_cast<char>(std::tolower(c));
            });

        if (extension == ".jpg") {
            imagePaths.push_back(entry.path());
        }
    }

    int successCount = 0;

    std::cout << "Calibration from preset photos \n";

    for (const auto& imagePath : imagePaths) {
        cv::Mat image = cv::imread(imagePath.string(), cv::IMREAD_COLOR);

        if (image.empty()) {
            std::cerr << "Error with file: "
                << imagePath.string() << "\n";
            continue;
        }

        imageSize = image.size();

        cv::Mat gray;
        cv::cvtColor(image, gray, cv::COLOR_BGR2GRAY);

        std::vector<cv::Point2f> corners;

        bool found = cv::findChessboardCorners(gray, boardSize, corners,
            cv::CALIB_CB_ADAPTIVE_THRESH + cv::CALIB_CB_NORMALIZE_IMAGE);

        cv::Mat displayMat = image.clone();

        if (found) {
            cv::cornerSubPix(gray, corners, cv::Size(11, 11), cv::Size(-1, -1),
                cv::TermCriteria(cv::TermCriteria::EPS | cv::TermCriteria::MAX_ITER, 30, 0.001));

            objectPoints.push_back(checkerboardPoints3D);
            imagePoints.push_back(corners);
            successCount++;

            std::cout << "Success with file: "
                << imagePath.filename().string()
                << " (" << successCount << ")\n";
        }

        cv::drawChessboardCorners(displayMat, boardSize, corners, found);
        cv::imshow("Calibration", displayMat);

        if (cv::waitKey(100) == 27) {
            break;
        }
    }

    cv::Mat cameraMatrix = cv::Mat::eye(3, 3, CV_64F);
    cv::Mat distCoeffs = cv::Mat::zeros(8, 1, CV_64F);

    std::vector<cv::Mat> rvecs;
    std::vector<cv::Mat> tvecs;
    double rms = cv::calibrateCamera(objectPoints, imagePoints, imageSize,
        cameraMatrix, distCoeffs, rvecs, tvecs);

    std::cout << "Calibration done\n";
    std::cout << "RMS error: " << rms << "\n";

    cv::destroyWindow("Calibration");
    std::cout << "Calibration done\n";


    writeCacheFile(calibrationFile, cameraMatrix, distCoeffs, rms);

    return 0;
}