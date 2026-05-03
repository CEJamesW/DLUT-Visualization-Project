#pragma once

#include <array>
#include <chrono>
#include <optional>
#include <string>
#include <vector>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <windowsx.h>
#include <GL/gl.h>

#include <glm/glm.hpp>
#include <opencv2/core.hpp>
#include <opencv2/objdetect/aruco_detector.hpp>
#include <opencv2/videoio.hpp>

#include "CameraCalibration.h"
#include "ObjLoader.h"
#include "Shader.h"

struct AppOptions {
    std::string videoPath = "assets/input.mp4";
    bool useCamera = false;
    int cameraIndex = 0;
    std::string cameraConfig = "assets/camera.yml";
    int markerId = 23;
    float markerSizeMeters = 0.08f;
    std::string modelPath = "assets/model.obj";
    std::string texturePath = "assets/model.png";
    bool debugOverlay = false;
    std::string capturePath;
    int captureFrame = 30;
    bool captureAndExit = false;
    std::string recordPath;
    int recordFps = 30;
    bool demoInteraction = false;
};

struct PoseResult {
    glm::mat4 viewFromMarker{1.0f};
    std::vector<cv::Point2f> corners;
    cv::Vec3d rvec{0.0, 0.0, 0.0};
    cv::Vec3d tvec{0.0, 0.0, 0.0};
    double distanceMeters = 0.0;
    bool valid = false;
};

class App {
public:
    explicit App(AppOptions options);
    ~App();

    App(const App&) = delete;
    App& operator=(const App&) = delete;

    int run();

private:
    static LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam);

    void initWindow();
    void initWglContext();
    void initOpenGLResources();
    void initVideo();
    void initMarkerDetector();
    bool processWindowMessages();
    void processFrame();
    PoseResult estimateMarkerPose(const cv::Mat& frame);
    void draw();
    void drawBackground();
    void drawModel(const PoseResult& pose);
    void updateVideoTexture(const cv::Mat& frame);
    void updateProjection(int frameWidth, int frameHeight);
    void syncViewportWithClient();
    void saveFramebuffer(const std::string& path);
    void maybeCaptureFrame();
    bool startRecording(const std::string& path);
    void stopRecording(const std::string& message = std::string(), bool error = false);
    void toggleRecording();
    void recordFramebuffer();
    std::string makeTimestampedRecordingPath();
    void drawRecordingHud(cv::Mat* frame) const;
    void updateFps();
    void handleKey(WPARAM key);
    void handleMouseButton(int x, int y);
    void handleMouseWheel(int delta);
    void handleMouseMove(int x, int y, WPARAM keys);
    void handleMouseUp();
    void resetInteraction();
    void pickTriangle(int mouseX, int mouseY);
    glm::mat4 buildInteractionTransform() const;
    glm::mat4 markerPoseToOpenGLView(const cv::Mat& rvec, const cv::Mat& tvec) const;

    AppOptions options_;
    HWND hwnd_ = nullptr;
    HDC hdc_ = nullptr;
    HGLRC glrc_ = nullptr;
    int windowWidth_ = 1280;
    int windowHeight_ = 720;
    bool running_ = true;
    int renderedFrames_ = 0;
    cv::VideoWriter videoWriter_;
    bool recording_ = false;
    std::chrono::steady_clock::time_point recordStartTime_{};
    std::string recordPath_;
    int recordFps_ = 30;
    int recordWidth_ = 0;
    int recordHeight_ = 0;

    cv::VideoCapture capture_;
    cv::Mat currentFrameBgr_;
    cv::Mat currentFrameRgb_;
    cv::Rect displayCropRect_;
    bool paused_ = false;
    bool inputEnded_ = false;

    CameraCalibration calibration_;
    bool calibrationLoaded_ = false;
    glm::mat4 projection_{1.0f};

    cv::aruco::Dictionary dictionary_;
    cv::aruco::DetectorParameters detectorParams_;

    Shader backgroundShader_;
    Shader modelShader_;
    GLuint backgroundVao_ = 0;
    GLuint backgroundVbo_ = 0;
    GLuint videoTexture_ = 0;

    Mesh mesh_;
    GLuint meshVao_ = 0;
    GLuint meshVbo_ = 0;
    GLuint meshEbo_ = 0;
    GLuint modelTexture_ = 0;
    int selectedTriangle_ = -1;

    float modelScale_ = 1.0f;
    glm::vec3 modelRotationDeg_{0.0f, 0.0f, 0.0f};
    bool dragging_ = false;
    int dragStartX_ = 0;
    int dragStartY_ = 0;
    glm::vec3 dragStartRotation_{0.0f};
    PoseResult latestPose_;
    std::chrono::steady_clock::time_point fpsLastTime_{std::chrono::steady_clock::now()};
    int fpsFrames_ = 0;
    double fps_ = 0.0;
};
