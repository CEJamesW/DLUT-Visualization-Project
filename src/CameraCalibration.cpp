#include "CameraCalibration.h"

#include <algorithm>

#include <opencv2/core/persistence.hpp>

bool loadCameraCalibration(const std::string& path, CameraCalibration* calibration) {
    if (calibration == nullptr) {
        return false;
    }

    cv::FileStorage storage(path, cv::FileStorage::READ);
    if (!storage.isOpened()) {
        return false;
    }

    storage["camera_matrix"] >> calibration->cameraMatrix;
    storage["distortion_coefficients"] >> calibration->distCoeffs;

    if (calibration->cameraMatrix.empty() || calibration->distCoeffs.empty()) {
        return false;
    }

    calibration->cameraMatrix.convertTo(calibration->cameraMatrix, CV_64F);
    calibration->distCoeffs.convertTo(calibration->distCoeffs, CV_64F);
    return calibration->cameraMatrix.rows == 3 && calibration->cameraMatrix.cols == 3;
}

CameraCalibration makeDefaultCalibration(int width, int height) {
    const double focal = static_cast<double>(std::max(width, height));
    CameraCalibration calibration;
    calibration.cameraMatrix = (cv::Mat_<double>(3, 3) << focal, 0.0, width * 0.5,
                                                        0.0, focal, height * 0.5,
                                                        0.0, 0.0, 1.0);
    calibration.distCoeffs = cv::Mat::zeros(1, 5, CV_64F);
    return calibration;
}

glm::mat4 cameraMatrixToOpenGLProjection(const cv::Mat& cameraMatrix,
                                         int width,
                                         int height,
                                         float nearPlane,
                                         float farPlane) {
    const float fx = static_cast<float>(cameraMatrix.at<double>(0, 0));
    const float fy = static_cast<float>(cameraMatrix.at<double>(1, 1));
    const float cx = static_cast<float>(cameraMatrix.at<double>(0, 2));
    const float cy = static_cast<float>(cameraMatrix.at<double>(1, 2));
    const float w = static_cast<float>(width);
    const float h = static_cast<float>(height);

    glm::mat4 projection(0.0f);
    projection[0][0] = 2.0f * fx / w;
    projection[1][1] = 2.0f * fy / h;
    projection[2][0] = 1.0f - 2.0f * cx / w;
    projection[2][1] = 2.0f * cy / h - 1.0f;
    projection[2][2] = -(farPlane + nearPlane) / (farPlane - nearPlane);
    projection[2][3] = -1.0f;
    projection[3][2] = -2.0f * farPlane * nearPlane / (farPlane - nearPlane);
    return projection;
}
