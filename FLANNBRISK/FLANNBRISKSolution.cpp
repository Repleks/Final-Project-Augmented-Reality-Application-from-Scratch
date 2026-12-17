#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <vector>
#include <iostream>
#include <fstream>
#include <algorithm>

#define GLAD_GL_IMPLEMENTATION
#include <../glad/gl.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
GLFWwindow* window;

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
using namespace glm;

#include <opencv2/opencv.hpp>
#include <opencv2/features2d.hpp>
#include <opencv2/calib3d.hpp>

// background quad vertices here

std::vector<vec4> quadBackgroundVertices = {
{ -1.0f, 1.0f, 0.0f, 0.0f },
{ -1.0f, -1.0f, 0.0f, 1.0f },
{ 1.0f, -1.0f, 1.0f, 1.0f },

{ -1.0f, 1.0f, 0.0f, 0.0f},
{ 1.0f, -1.0f, 1.0f, 1.0f },
{ 1.0f, 1.0f, 1.0f, 0.0f }
};

// cube vertices here

std::vector<vec3> cubeVertices = {
	{-0.5f, -0.5f,  0.5f}, { 0.5f, -0.5f,  0.5f}, { 0.5f,  0.5f,  0.5f},
	{ 0.5f,  0.5f,  0.5f}, {-0.5f,  0.5f,  0.5f}, {-0.5f, -0.5f,  0.5f},
	{-0.5f, -0.5f, -0.5f}, {-0.5f,  0.5f, -0.5f}, { 0.5f,  0.5f, -0.5f},
	{ 0.5f,  0.5f, -0.5f}, { 0.5f, -0.5f, -0.5f}, {-0.5f, -0.5f, -0.5f},
	{-0.5f,  0.5f,  0.5f}, {-0.5f,  0.5f, -0.5f}, {-0.5f, -0.5f, -0.5f},
	{-0.5f, -0.5f, -0.5f}, {-0.5f, -0.5f,  0.5f}, {-0.5f,  0.5f,  0.5f},
	{ 0.5f,  0.5f,  0.5f}, { 0.5f, -0.5f,  0.5f}, { 0.5f, -0.5f, -0.5f},
	{ 0.5f, -0.5f, -0.5f}, { 0.5f,  0.5f, -0.5f}, { 0.5f,  0.5f,  0.5f},
	{-0.5f,  0.5f, -0.5f}, {-0.5f,  0.5f,  0.5f}, { 0.5f,  0.5f,  0.5f},
	{ 0.5f,  0.5f,  0.5f}, { 0.5f,  0.5f, -0.5f}, {-0.5f,  0.5f, -0.5f},
	{-0.5f, -0.5f, -0.5f}, { 0.5f, -0.5f, -0.5f}, { 0.5f, -0.5f,  0.5f},
	{ 0.5f, -0.5f,  0.5f}, {-0.5f, -0.5f,  0.5f}, {-0.5f, -0.5f, -0.5f}
};

// initalization of the OpenGL context and GLFW window

bool initWindow(std::string windowName) {
	if (!glfwInit()) {
		fprintf(stderr, "Failed to initialize GLFW\n");
		return false;
	}

	glfwWindowHint(GLFW_SAMPLES, 4);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

	window = glfwCreateWindow(1024, 768, windowName.c_str(), NULL, NULL);
	if (window == NULL) {
		fprintf(stderr, "Failed to create GLFW window\n");
		glfwTerminate();
		return false;
	}
	glfwMakeContextCurrent(window);
	glfwSwapInterval(0);
	return true;
}

// funtion to create shader program from vertex and fragment shader sources
// returns the program ID
// here to avoid repreating the same code for background and cube 

GLuint createShaderProgram(const char* vertSrc, const char* fragSrc) {
	GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
	glShaderSource(vertexShader, 1, &vertSrc, NULL);
	glCompileShader(vertexShader);

	GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
	glShaderSource(fragmentShader, 1, &fragSrc, NULL);
	glCompileShader(fragmentShader);

	GLuint shaderProgram = glCreateProgram();
	glAttachShader(shaderProgram, vertexShader);
	glAttachShader(shaderProgram, fragmentShader);
	glLinkProgram(shaderProgram);

	glDeleteShader(vertexShader);
	glDeleteShader(fragmentShader);
	return shaderProgram;
}

// shader sources for background vertex shader 

const char* backgroundVertexShaderSource = R"(#version 330 core
layout(location = 0) in vec2 aPos;
layout(location = 1) in vec2 aTexCoords;
out vec2 TexCoords;
void main() {
	TexCoords = aTexCoords;
	gl_Position = vec4(aPos, 0.0, 1.0);
}
)";

// shader sources for background fragment shader 

const char* backgroundFragmentShaderSource = R"(#version 330 core
in vec2 TexCoords;
out vec4 FragColor;
uniform sampler2D backgroundTexture;
void main() {
	FragColor = texture(backgroundTexture, TexCoords);
}
)";

// shader sources for cube vertex shader

const GLchar* cubeVertexShaderSource = R"(#version 330 core
layout(location = 0) in vec3 aPos;
uniform mat4 MVP;
void main() {
	gl_Position = MVP * vec4(aPos, 1.0);
}
)";

// shader sources for cube fragment shader 

const GLchar* cubeFragmentShaderSource = R"(#version 330 core
out vec4 FragColor;
void main() {
	FragColor = vec4(1.0f, 0.5f, 0.2f, 1.0f);
}
)";

// main render function of the program
// it handles the live frame caputre, feature detection, matching, pose estimation, and rendering of the cube on the detected target
// logging performance metrics (FPS, OpenCV latency, flag for target found) to CSV file
// the loop continues until "esc" is pressed	
// the parameters are: shader programs, VAOs, camera parameters, BRISK descriptors, and the target image for feature matching
// undistortion of the captured frames using the camera calibration parameters happens here
// OpenCV BRISK feature detector and descriptor matcher to find the target in the live video feed
// BruteFroce matcher with FLANN based matcher for binary descriptors from BRISK 
// creates a histogram of matches based on LSH index with 6 hash tables, 12 key size, and 1 multi-probe level
// OpenGL to render the live video feed as a background and the cube on top of the detected target
// the transformation from OpenCV's coordinate system to OpenGL's coordinate system for proper rendering of the cube
// MVP matrix is calculated using the estimated pose of the target and the camera's intrinsic parameters
// if the target is found, the cube is rendered with a rotation animation to indicate successful detection
// else the cube is not rendered and only the live video feed is displayed

void renderLoop(GLuint shaderProgramBackground, GLuint VAOBackground, GLuint textureID,
	cv::VideoCapture& cap, GLuint shaderProgramCube, GLuint cubeVAO,
	cv::Mat& cameraMatrix, cv::Mat& distCoeffs, cv::Mat& desc1, std::vector<cv::KeyPoint>& kps1, cv::Ptr<cv::Feature2D>& sift,
	cv::Ptr<cv::DescriptorMatcher>& matcher, const cv::Mat& targetImage)
{
	cv::Mat frame, frameGray, frameUndistorted;
	GLuint MatrixID = glGetUniformLocation(shaderProgramCube, "MVP");

	// precompute the 3D points of the target image keypoints in the camera coordinate system

	std::vector<cv::Point3f> pts1_3d_ref;
	for (const auto& ptTar : kps1) {
		float cx = ptTar.pt.x - targetImage.cols / 2.0f;
		float cy = ptTar.pt.y - targetImage.rows / 2.0f;
		pts1_3d_ref.push_back(cv::Point3f(cx, cy, 0.0f));
	}

	// precompute the undistorted maps for the camera calibration parameters 
	// this speeds up the undistortion process for each captured frame 
	// this undistortion maps are used in cv::remap to correct the distortion in the captured frames 

	// this is for 640x480px resoultion
	//cv::Mat map1, map2;
	//cv::initUndistortRectifyMap(cameraMatrix, distCoeffs, cv::Mat(),
	//	cameraMatrix, cv::Size(640, 480),
	//	CV_16SC2, map1, map2);

	//this is for 1600x1200px resolution
	cv::Mat map1, map2;
	cv::initUndistortRectifyMap(cameraMatrix, distCoeffs, cv::Mat(),
		cameraMatrix, cv::Size(1600, 1200),
		CV_16SC2, map1, map2);

	// set up OpenGL texture from the captured frames from BGR to RGB format
	// the texture is updated every frame with the undistorted frame data

	// this is for 640x480px resoultion
	//glBindTexture(GL_TEXTURE_2D, textureID);
	//glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	//glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 640, 480, 0, GL_BGR, GL_UNSIGNED_BYTE, nullptr);

	//this is for 1600x1200px resolution
	glBindTexture(GL_TEXTURE_2D, textureID);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 1600, 1200, 0, GL_BGR, GL_UNSIGNED_BYTE, nullptr);

	std::ofstream csvFile("../../../../results/arPerformanceFLANNBRISK.csv");
	if (csvFile.is_open()) {
		csvFile << "Time_sec,FPS,OpenCV_Latency_ms,Target_Found\n";
	}
	else {
		std::cerr << "Couldn't open CSV file\n";
	}

	double fps = 0.0;
	double cvLantecyMS = 0.0;
	int frameCount = 0;
	double lastTime = glfwGetTime();

	// main loop inside the rendering function

	while (glfwGetKey(window, GLFW_KEY_ESCAPE) != GLFW_PRESS &&
		glfwWindowShouldClose(window) == 0) {

		double currentTime = glfwGetTime();
		frameCount++;

		// FPS calculation every second

		if (currentTime - lastTime >= 1.0) {
			fps = double(frameCount) / (currentTime - lastTime);
			frameCount = 0;
			lastTime = currentTime;
		}

		cap >> frame;

		if (frame.empty()) break;

		// start measuring OpenCV time 

		double cvStartTime = (double)cv::getTickCount();

		// undistort the captured frame using the precomputed undistortion maps

		cv::remap(frame, frameUndistorted, map1, map2, cv::INTER_LINEAR);
		cv::cvtColor(frameUndistorted, frameGray, cv::COLOR_BGR2GRAY);

		// detect and compute BRISK features in the current frame

		std::vector<cv::KeyPoint> kps2;
		cv::Mat desc2;
		sift->detectAndCompute(frameGray, cv::noArray(), kps2, desc2);

		// from the whole vector of detected keypoints, only keeping 2000 best ones for optimization purposes
		// sorting them in descending order and recomputing the descriptors for the selected keypoints

		if (kps2.size() > 2000) {
			std::sort(kps2.begin(), kps2.end(), [](const cv::KeyPoint& a, const cv::KeyPoint& b) {
				return a.response > b.response;
				});	
			kps2.resize(2000);
			sift->compute(frameGray, kps2, desc2);
		}

		// initializing the Model, View, and Projection matrices for OpenGL rendering
		// Projection matrix is hardcoded for a 45-degree field of view, and a 1024x768 apect ratio so sometimes the cube is not in center of the screen, but it is not a problem for this experiment

		bool targetFound = false;
		mat4 Model(1.0f);
		mat4 View(1.0f);
		mat4 Projection = perspective(radians(45.0f), 1024.0f / 768.0f, 0.1f, 10000.0f);

		// feature matching and pose estimation using RANSAC and solvePnPRansac

		if (!desc1.empty() && !desc2.empty() && desc1.type() == CV_8U && desc2.type() == CV_8U && desc1.rows >= 2 && desc2.rows >= 2) {
			std::vector<std::vector<cv::DMatch>> knnMatches;
			matcher->knnMatch(desc1, desc2, knnMatches, 2);

			std::vector<cv::Point2f> pts1_2d, pts2_2d;
			std::vector<cv::Point3f> pts1_3d;

			// filter matches using Lowe's ration test and prepare 2D-3D correspondences for pose estimation

			for (const auto& knnMatch : knnMatches) {
				if (knnMatch.size() == 2 && knnMatch[0].distance < 0.75f * knnMatch[1].distance) {
					pts1_2d.push_back(kps1[knnMatch[0].queryIdx].pt);
					pts2_2d.push_back(kps2[knnMatch[0].trainIdx].pt);
					pts1_3d.push_back(pts1_3d_ref[knnMatch[0].queryIdx]);
				}
			}

			// if there are at least 4 correspondences, find the homography and use RANSAC to filter out outliers

			if (pts1_2d.size() >= 4) {
				std::vector<uchar> inliersMask;
				cv::Mat H = cv::findHomography(pts1_2d, pts2_2d, cv::RANSAC, 3.0, inliersMask);

				std::vector<cv::Point3f> inlierPts3D;
				std::vector<cv::Point2f> inlierPts2D;

				for (size_t i = 0; i < inliersMask.size(); i++) {
					if (inliersMask[i]) {
						inlierPts3D.push_back(pts1_3d[i]);
						inlierPts2D.push_back(pts2_2d[i]);
					}
				}

				// if there are at least 6 inliers, use solvePnPRansac to estimate the pose of the target

				if (inlierPts3D.size() >= 6) {
					cv::Mat rvec, tvec;
					bool success = cv::solvePnPRansac(inlierPts3D, inlierPts2D,
						cameraMatrix, cv::noArray(), rvec, tvec, false, 80, 2.0f, 0.99,
						cv::noArray(), cv::SOLVEPNP_ITERATIVE);

					// if the pose estimation is successful, compute the rotation matrix and construct the View matrix for OpenGL rendering 

					if (success) {
						targetFound = true;

						// convert rotation vector to rotation matrix for coordinate transformation from OpenCV to OpenGL

						cv::Mat R;
						cv::Rodrigues(rvec, R);

						// cvToGl matrix is used to convert from OpenCV's coordinate system (y down, z forward) to OpenGL's coordinate system (y up, z backward)
						// invertsion of y and z axes 

						mat4 cvToGl = mat4(1.0f);
						cvToGl[1][1] = -1.0f;
						cvToGl[2][2] = -1.0f;

						// construct the View matrix from the rotation matrix and translation vector obtained from solvePnPRansac

						mat4 ViewTransform = mat4(1.0f);
						for (int i = 0; i < 3; i++) {
							for (int j = 0; j < 3; j++) {
								ViewTransform[j][i] = (float)R.at<double>(i, j);
							}
							ViewTransform[3][i] = tvec.at<double>(i);
						}

						// apply the cvToGl transformation to the View matrix
						// to account for the coordinate system differences 

						View = cvToGl * ViewTransform;

						// scale and rotate the cube based on the size of the reference image and the elapsed time 

						float targetSize = std::min(targetImage.cols, targetImage.rows) * 0.5f;
						Model = scale(mat4(1.0f), vec3(targetSize, targetSize, targetSize));
						Model = rotate(Model, (float)glfwGetTime(), vec3(0.5f, 1.0f, 0.0f));
					}
				}
			}
		}

		// end of OpenCV processing, measure the time taken for the OpenCV operations

		double cvEndTime = (double)cv::getTickCount();
		cvLantecyMS = (cvEndTime - cvStartTime) * 1000.0 / cv::getTickFrequency();

		if (csvFile.is_open()) {
			csvFile << currentTime << "," << fps << "," << cvLantecyMS
				<< "," << (targetFound ? 1 : 0) << "\n";
		}
		std::cout << "Time: " << currentTime << " sec, FPS: " << fps
			<< ", OpenCV Latency: " << cvLantecyMS << " ms, Target Found: "
			<< (targetFound ? "Yes" : "No") << std::endl;

		// OpenGL renreding of the background and the cube based on the estimated pose of the target

		glBindTexture(GL_TEXTURE_2D, textureID);
		glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, frameUndistorted.cols, frameUndistorted.rows,
			GL_BGR, GL_UNSIGNED_BYTE, frameUndistorted.data);

		// clear the screen and depth buffer for the new frame

		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		// render the background quad with the live video frames
		// turning off depth wirting to ensure the background is always rendered behind the cube

		glDepthMask(GL_FALSE);
		glUseProgram(shaderProgramBackground);
		glBindVertexArray(VAOBackground);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, textureID);
		glDrawArrays(GL_TRIANGLES, 0, quadBackgroundVertices.size());
		glDepthMask(GL_TRUE);

		// if target found, render the cube on top of the detected targer using the calculated MVP matrix

		if (targetFound) {
			glUseProgram(shaderProgramCube);
			mat4 MVP = Projection * View * Model;
			glUniformMatrix4fv(MatrixID, 1, GL_FALSE, &MVP[0][0]);

			glBindVertexArray(cubeVAO);
			glDrawArrays(GL_TRIANGLES, 0, cubeVertices.size());
		}

		glfwSwapBuffers(window);
		glfwPollEvents();
	}

	if (csvFile.is_open()) {
		csvFile.close();
		std::cout << "Performance metrics saved to arPerformanceFLANNBRISK.csv" << std::endl;
	}
}

int main() {
	cv::VideoCapture cap(0);
	if (!cap.isOpened()) {
		std::cerr << "No camera\n";
		return -1;
	}

	//cap.set(cv::CAP_PROP_FRAME_WIDTH, 640);
	//cap.set(cv::CAP_PROP_FRAME_HEIGHT, 480);

	// this was used for the second experiment with higher resolution
	cap.set(cv::CAP_PROP_FRAME_WIDTH, 1600);
	cap.set(cv::CAP_PROP_FRAME_HEIGHT, 1200);

	// this function was used for experimenting with a video file instead of a live camera feed
	// so that the same video was used for testing the performance of the application 

	//std::string videoFilePath = "../../../../videos/distanceOkLight.mp4";
	//cv::VideoCapture cap(videoFilePath);
	//if (!cap.isOpened()) {
	//	std::cerr << "No file: " << videoFilePath << std::endl;
	//	return -1;
	//}

	// reading the camera calibration from the file for undistorting captured frames

	//std::string calibrationFile = "../../../../cameraCalibration.xml";

	// this is for 1600x1200px resolution

	std::string calibrationFile = "../../../../cameraCalibrationBigger1200.xml";
	cv::Mat cameraMatrix, distCoeffs;

	cv::FileStorage fs(calibrationFile, cv::FileStorage::READ);
	if (!fs.isOpened()) {
		std::cerr << "Couldn't open: " << calibrationFile << std::endl;
		return -1;
	}

	fs["camera_matrix"] >> cameraMatrix;
	fs["distortion_coefficients"] >> distCoeffs;
	fs.release();

	if (cameraMatrix.empty() || distCoeffs.empty()) {
		std::cerr << "Camera calibration parameters are empty\n";
		return -1;
	}

	std::cout << "Calibration loaded\n" << std::endl;

	cv::Mat targetImage = cv::imread("../../../../target.png", cv::IMREAD_GRAYSCALE);
	if (targetImage.empty()) {
		std::cerr << "No target.png found\n";
		return -1;
	}

	// BRISK feature detection and descriptor computation for the target image

	cv::Ptr<cv::Feature2D> brisk = cv::BRISK::create();
	std::vector<cv::KeyPoint> kps1;
	cv::Mat desc1;
	brisk->detectAndCompute(targetImage, cv::noArray(), kps1, desc1);

	// from the whole vector of detected keypoints, only keeping 2000 best ones for optimization purposes
	// sorting them in descending order and recomputing the descriptors for the selected keypoints

	if (kps1.size() > 2000) {
		std::sort(kps1.begin(), kps1.end(), [](const cv::KeyPoint& a, const cv::KeyPoint& b) {
			return a.response > b.response;
			});
		kps1.resize(2000);
		brisk->compute(targetImage, kps1, desc1);
	}

	// FLANN based matcher for binary descriptors from BRISK
	// creates a histogram of matches based on LSH index with 6 hash tables, 12 key size, and 1 multi-probe level

	cv::Ptr<cv::DescriptorMatcher> matcher = cv::makePtr<cv::FlannBasedMatcher>(cv::makePtr<cv::flann::LshIndexParams>(6, 12, 1));

	if (!initWindow("AR Feature tracking")) {
		return -1;
	}

	int version = gladLoadGL(glfwGetProcAddress);
	if (version == 0) {
		printf("Failed to initialize OpenGL context\n");
		return -1;
	}

	// OpenGL setting for depth testing and input mode for the GLFW window 

	glEnable(GL_DEPTH_TEST);
	glDepthFunc(GL_LESS);
	glfwSetInputMode(window, GLFW_STICKY_KEYS, GL_TRUE);

	// create OpenGL texture and VAOs/VBOs for the background quad and the cube
	// create shader programs for the background and the cube

	GLuint textureID;
	glGenTextures(1, &textureID);
	glBindTexture(GL_TEXTURE_2D, textureID);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

	// connect the VAO and VBO for the background quad and the cube to OpenGL

	GLuint VAOBackground, VBOBackground;
	glGenVertexArrays(1, &VAOBackground);
	glGenBuffers(1, &VBOBackground);
	glBindVertexArray(VAOBackground);
	glBindBuffer(GL_ARRAY_BUFFER, VBOBackground);
	glBufferData(GL_ARRAY_BUFFER, quadBackgroundVertices.size() * sizeof(vec4),
		quadBackgroundVertices.data(), GL_STATIC_DRAW);
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(vec4), nullptr);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(vec4), (void*)(2 * sizeof(float)));
	glEnableVertexAttribArray(1);

	GLuint cubeVAO, cubeVBO;
	glGenVertexArrays(1, &cubeVAO);
	glGenBuffers(1, &cubeVBO);
	glBindVertexArray(cubeVAO);
	glBindBuffer(GL_ARRAY_BUFFER, cubeVBO);
	glBufferData(GL_ARRAY_BUFFER, cubeVertices.size() * sizeof(vec3), cubeVertices.data(), GL_STATIC_DRAW);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);
	glEnableVertexAttribArray(0);
	glBindVertexArray(0);

	GLuint shaderProgramBackground = createShaderProgram(backgroundVertexShaderSource, backgroundFragmentShaderSource);
	GLuint shaderProgramCube = createShaderProgram(cubeVertexShaderSource, cubeFragmentShaderSource);

	// render loop function hadnles the main AR processing and rendering 

	renderLoop(shaderProgramBackground, VAOBackground, textureID, cap,
		shaderProgramCube, cubeVAO, cameraMatrix, distCoeffs, desc1, kps1,
		brisk, matcher, targetImage);

	glfwTerminate();
	return 0;
}