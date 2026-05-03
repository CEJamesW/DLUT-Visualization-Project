#pragma once

#include <string>

#include <glm/glm.hpp>
#include <opencv2/core.hpp>

struct CameraCalibration {
    cv::Mat cameraMatrix;
    cv::Mat distCoeffs;
};

bool loadCameraCalibration(const std::string& path, CameraCalibration* calibration);
CameraCalibration makeDefaultCalibration(int width, int height);
glm::mat4 cameraMatrixToOpenGLProjection(const cv::Mat& cameraMatrix,
                                         int width,
                                         int height,
                                         float nearPlane,
                                         float farPlane);
