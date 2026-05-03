#include "App.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <limits>
#include <filesystem>
#include <sstream>
#include <stdexcept>
#include <utility>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <opencv2/calib3d.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>

#include "GLLoader.h"
#include "Texture.h"

namespace {

constexpr float kNearPlane = 0.01f;
constexpr float kFarPlane = 100.0f;

struct Ray {
    glm::vec3 origin;
    glm::vec3 direction;
};

cv::Rect detectVisibleContentRect(const cv::Mat& frame) {
    if (frame.empty()) {
        return {};
    }

    cv::Mat gray;
    cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);

    int left = 0;
    int right = gray.cols - 1;
    int top = 0;
    int bottom = gray.rows - 1;
    const double threshold = 24.0;

    while (left < right) {
        const double meanValue = cv::mean(gray.col(left))[0];
        if (meanValue > threshold) {
            break;
        }
        ++left;
    }
    while (right > left) {
        const double meanValue = cv::mean(gray.col(right))[0];
        if (meanValue > threshold) {
            break;
        }
        --right;
    }
    while (top < bottom) {
        const double meanValue = cv::mean(gray.row(top))[0];
        if (meanValue > threshold) {
            break;
        }
        ++top;
    }
    while (bottom > top) {
        const double meanValue = cv::mean(gray.row(bottom))[0];
        if (meanValue > threshold) {
            break;
        }
        --bottom;
    }

    const int width = right - left + 1;
    const int height = bottom - top + 1;
    if (width < gray.cols / 5 || height < gray.rows / 5) {
        return cv::Rect(0, 0, gray.cols, gray.rows);
    }
    return cv::Rect(left, top, width, height);
}

bool rayIntersectsTriangle(const Ray& ray,
                           const glm::vec3& v0,
                           const glm::vec3& v1,
                           const glm::vec3& v2,
                           float* distance) {
    const float epsilon = 1.0e-6f;
    const glm::vec3 edge1 = v1 - v0;
    const glm::vec3 edge2 = v2 - v0;
    const glm::vec3 h = glm::cross(ray.direction, edge2);
    const float a = glm::dot(edge1, h);
    if (std::fabs(a) < epsilon) {
        return false;
    }

    const float f = 1.0f / a;
    const glm::vec3 s = ray.origin - v0;
    const float u = f * glm::dot(s, h);
    if (u < 0.0f || u > 1.0f) {
        return false;
    }

    const glm::vec3 q = glm::cross(s, edge1);
    const float v = f * glm::dot(ray.direction, q);
    if (v < 0.0f || u + v > 1.0f) {
        return false;
    }

    const float t = f * glm::dot(edge2, q);
    if (t <= epsilon) {
        return false;
    }

    *distance = t;
    return true;
}

} // namespace

App::App(AppOptions options) : options_(std::move(options)), recordFps_(std::max(1, options_.recordFps)) {}

App::~App() {
    stopRecording();
    backgroundShader_.reset();
    modelShader_.reset();
    if (modelTexture_ != 0) {
        glDeleteTextures(1, &modelTexture_);
    }
    if (videoTexture_ != 0) {
        glDeleteTextures(1, &videoTexture_);
    }
    if (meshEbo_ != 0) {
        glDeleteBuffers(1, &meshEbo_);
    }
    if (meshVbo_ != 0) {
        glDeleteBuffers(1, &meshVbo_);
    }
    if (meshVao_ != 0) {
        glDeleteVertexArrays(1, &meshVao_);
    }
    if (backgroundVbo_ != 0) {
        glDeleteBuffers(1, &backgroundVbo_);
    }
    if (backgroundVao_ != 0) {
        glDeleteVertexArrays(1, &backgroundVao_);
    }
    if (glrc_ != nullptr) {
        wglMakeCurrent(nullptr, nullptr);
        wglDeleteContext(glrc_);
    }
    if (hwnd_ != nullptr && hdc_ != nullptr) {
        ReleaseDC(hwnd_, hdc_);
    }
    if (hwnd_ != nullptr) {
        DestroyWindow(hwnd_);
    }
}

int App::run() {
    initVideo();
    initWindow();
    initOpenGLResources();
    initMarkerDetector();
    if (!options_.recordPath.empty()) {
        startRecording(options_.recordPath);
    }

    while (running_) {
        if (!processWindowMessages()) {
            break;
        }
        processFrame();
        draw();
        maybeCaptureFrame();
        recordFramebuffer();
        SwapBuffers(hdc_);
        updateFps();
    }

    stopRecording();

    return 0;
}

LRESULT CALLBACK App::windowProc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam) {
    auto* app = reinterpret_cast<App*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));

    if (message == WM_NCCREATE) {
        const auto* createStruct = reinterpret_cast<CREATESTRUCT*>(lparam);
        app = static_cast<App*>(createStruct->lpCreateParams);
        SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(app));
    }

    if (app == nullptr) {
        return DefWindowProc(hwnd, message, wparam, lparam);
    }

    switch (message) {
    case WM_CLOSE:
        app->running_ = false;
        return 0;
    case WM_SIZE:
        app->windowWidth_ = std::max(1, static_cast<int>(LOWORD(lparam)));
        app->windowHeight_ = std::max(1, static_cast<int>(HIWORD(lparam)));
        if (app->recording_ &&
            (app->windowWidth_ != app->recordWidth_ || app->windowHeight_ != app->recordHeight_)) {
            app->stopRecording("Window resized; recording stopped to keep AVI resolution fixed.");
        }
        if (app->hdc_ != nullptr) {
            glViewport(0, 0, app->windowWidth_, app->windowHeight_);
        }
        if (!app->currentFrameBgr_.empty()) {
            app->updateProjection(app->currentFrameBgr_.cols, app->currentFrameBgr_.rows);
        }
        return 0;
    case WM_KEYDOWN:
        app->handleKey(wparam);
        return 0;
    case WM_MOUSEWHEEL:
        app->handleMouseWheel(GET_WHEEL_DELTA_WPARAM(wparam));
        return 0;
    case WM_LBUTTONDOWN:
        app->dragging_ = true;
        app->dragStartX_ = GET_X_LPARAM(lparam);
        app->dragStartY_ = GET_Y_LPARAM(lparam);
        app->dragStartRotation_ = app->modelRotationDeg_;
        SetCapture(hwnd);
        return 0;
    case WM_MOUSEMOVE:
        app->handleMouseMove(GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam), wparam);
        return 0;
    case WM_LBUTTONUP:
        app->handleMouseUp();
        return 0;
    case WM_CAPTURECHANGED:
        app->dragging_ = false;
        return 0;
    case WM_RBUTTONDOWN:
        app->handleMouseButton(GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam));
        return 0;
    default:
        return DefWindowProc(hwnd, message, wparam, lparam);
    }
}

void App::initWindow() {
    if (!currentFrameBgr_.empty()) {
        const cv::Rect windowRect = displayCropRect_.empty()
            ? cv::Rect(0, 0, currentFrameBgr_.cols, currentFrameBgr_.rows)
            : displayCropRect_;
        windowWidth_ = windowRect.width;
        windowHeight_ = windowRect.height;
    }

    const HINSTANCE instance = GetModuleHandle(nullptr);
    const wchar_t* className = L"OpenCVOpenGLARWindow";

    WNDCLASSW wc{};
    wc.style = CS_OWNDC;
    wc.lpfnWndProc = App::windowProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = className;
    RegisterClassW(&wc);

    RECT rect{0, 0, windowWidth_, windowHeight_};
    AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE);
    hwnd_ = CreateWindowExW(0,
                            className,
                            L"OpenCV + OpenGL Shader AR",
                            WS_OVERLAPPEDWINDOW | WS_VISIBLE,
                            CW_USEDEFAULT,
                            CW_USEDEFAULT,
                            rect.right - rect.left,
                            rect.bottom - rect.top,
                            nullptr,
                            nullptr,
                            instance,
                            this);
    if (hwnd_ == nullptr) {
        throw std::runtime_error("Failed to create Win32 window");
    }

    initWglContext();
    syncViewportWithClient();
}

void App::initWglContext() {
    hdc_ = GetDC(hwnd_);
    if (hdc_ == nullptr) {
        throw std::runtime_error("Failed to get window device context");
    }

    PIXELFORMATDESCRIPTOR pfd{};
    pfd.nSize = sizeof(pfd);
    pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 32;
    pfd.cDepthBits = 24;
    pfd.cStencilBits = 8;
    pfd.iLayerType = PFD_MAIN_PLANE;

    const int pixelFormat = ChoosePixelFormat(hdc_, &pfd);
    if (pixelFormat == 0 || SetPixelFormat(hdc_, pixelFormat, &pfd) == FALSE) {
        throw std::runtime_error("Failed to set OpenGL pixel format");
    }

    glrc_ = wglCreateContext(hdc_);
    if (glrc_ == nullptr || wglMakeCurrent(hdc_, glrc_) == FALSE) {
        throw std::runtime_error("Failed to create WGL context");
    }

    if (!loadOpenGLFunctions()) {
        throw std::runtime_error("Failed to load OpenGL 3.3 functions");
    }

    glViewport(0, 0, windowWidth_, windowHeight_);
    glEnable(GL_DEPTH_TEST);
}

void App::initOpenGLResources() {
    backgroundShader_.loadFromFiles("shaders/background.vert", "shaders/background.frag");
    modelShader_.loadFromFiles("shaders/model.vert", "shaders/model.frag");

    const float quadVertices[] = {
        // position   texcoord
        -1.0f, -1.0f, 0.0f, 1.0f,
         1.0f, -1.0f, 1.0f, 1.0f,
        -1.0f,  1.0f, 0.0f, 0.0f,
         1.0f,  1.0f, 1.0f, 0.0f,
    };

    glGenVertexArrays(1, &backgroundVao_);
    glGenBuffers(1, &backgroundVbo_);
    glBindVertexArray(backgroundVao_);
    glBindBuffer(GL_ARRAY_BUFFER, backgroundVbo_);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), quadVertices, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), reinterpret_cast<void*>(0));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), reinterpret_cast<void*>(2 * sizeof(float)));
    glBindVertexArray(0);

    glGenTextures(1, &videoTexture_);
    glBindTexture(GL_TEXTURE_2D, videoTexture_);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    mesh_ = loadObj(options_.modelPath);
    modelTexture_ = loadTexture2D(options_.texturePath);
    if (options_.demoInteraction) {
        selectedTriangle_ = 90;
    }

    glGenVertexArrays(1, &meshVao_);
    glGenBuffers(1, &meshVbo_);
    glGenBuffers(1, &meshEbo_);

    glBindVertexArray(meshVao_);
    glBindBuffer(GL_ARRAY_BUFFER, meshVbo_);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(mesh_.vertices.size() * sizeof(Vertex)),
                 mesh_.vertices.data(),
                 GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, meshEbo_);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(mesh_.indices.size() * sizeof(unsigned int)),
                 mesh_.indices.data(),
                 GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, position)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, normal)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, texcoord)));
    glEnableVertexAttribArray(3);
    glVertexAttribIPointer(3, 1, GL_INT, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, triangleId)));
    glBindVertexArray(0);
}

void App::initVideo() {
    if (options_.useCamera) {
        if (!capture_.open(options_.cameraIndex)) {
            throw std::runtime_error("Failed to open camera index " + std::to_string(options_.cameraIndex));
        }
    } else {
        if (!capture_.open(options_.videoPath)) {
            throw std::runtime_error("Failed to open video file: " + options_.videoPath);
        }
    }

    if (!capture_.read(currentFrameBgr_) || currentFrameBgr_.empty()) {
        throw std::runtime_error("Input source opened but did not provide a frame");
    }
    displayCropRect_ = detectVisibleContentRect(currentFrameBgr_);

    calibrationLoaded_ = loadCameraCalibration(options_.cameraConfig, &calibration_);
    if (!calibrationLoaded_) {
        calibration_ = makeDefaultCalibration(currentFrameBgr_.cols, currentFrameBgr_.rows);
        std::cerr << "Camera calibration file not found or incomplete. Using approximate intrinsics.\n";
    }

    updateProjection(currentFrameBgr_.cols, currentFrameBgr_.rows);
}

void App::initMarkerDetector() {
    dictionary_ = cv::aruco::getPredefinedDictionary(cv::aruco::DICT_6X6_250);
    detectorParams_ = cv::aruco::DetectorParameters();
}

bool App::processWindowMessages() {
    MSG message{};
    while (PeekMessage(&message, nullptr, 0, 0, PM_REMOVE)) {
        if (message.message == WM_QUIT) {
            running_ = false;
            return false;
        }
        TranslateMessage(&message);
        DispatchMessage(&message);
    }
    return running_;
}

void App::processFrame() {
    if (!paused_ && !inputEnded_) {
        cv::Mat nextFrame;
        if (capture_.read(nextFrame) && !nextFrame.empty()) {
            currentFrameBgr_ = nextFrame;
        } else if (!options_.useCamera) {
            capture_.set(cv::CAP_PROP_POS_FRAMES, 0.0);
            if (capture_.read(nextFrame) && !nextFrame.empty()) {
                currentFrameBgr_ = nextFrame;
            } else {
                inputEnded_ = true;
            }
        } else {
            inputEnded_ = true;
        }
    }

    if (currentFrameBgr_.empty()) {
        return;
    }

    latestPose_ = estimateMarkerPose(currentFrameBgr_);

    displayCropRect_ = detectVisibleContentRect(currentFrameBgr_);
    cv::Mat frameForTexture = displayCropRect_.empty() ? currentFrameBgr_ : currentFrameBgr_(displayCropRect_);
    if (latestPose_.valid || options_.debugOverlay || recording_) {
        frameForTexture = frameForTexture.clone();
        if (latestPose_.valid) {
            std::vector<cv::Point> polyline;
            polyline.reserve(latestPose_.corners.size());
            for (const cv::Point2f& point : latestPose_.corners) {
                polyline.emplace_back(cv::Point(cvRound(point.x - displayCropRect_.x),
                                                cvRound(point.y - displayCropRect_.y)));
            }
            const std::vector<std::vector<cv::Point>> outlines{polyline};
            cv::polylines(frameForTexture, outlines, true, cv::Scalar(40, 220, 40), 3, cv::LINE_AA);
            cv::putText(frameForTexture,
                        "id " + std::to_string(options_.markerId),
                        polyline.front(),
                        cv::FONT_HERSHEY_SIMPLEX,
                        0.8,
                        cv::Scalar(40, 220, 40),
                        2,
                        cv::LINE_AA);
        }
    }

    if (options_.debugOverlay) {
        if (frameForTexture.data == currentFrameBgr_.data) {
            frameForTexture = frameForTexture.clone();
        }
        cv::rectangle(frameForTexture,
                      cv::Rect(12, 10, std::min(520, frameForTexture.cols - 24), latestPose_.valid ? 106 : 72),
                      cv::Scalar(36, 36, 36),
                      cv::FILLED,
                      cv::LINE_AA);
        cv::putText(frameForTexture,
                    latestPose_.valid ? "Marker tracked" : "Marker not found",
                    cv::Point(20, 36),
                    cv::FONT_HERSHEY_SIMPLEX,
                    0.9,
                    latestPose_.valid ? cv::Scalar(40, 220, 40) : cv::Scalar(40, 40, 220),
                    2,
                    cv::LINE_AA);
        std::ostringstream fpsLine;
        fpsLine << std::fixed << std::setprecision(1) << "fps " << fps_;
        cv::putText(frameForTexture,
                    fpsLine.str(),
                    cv::Point(20, 70),
                    cv::FONT_HERSHEY_SIMPLEX,
                    0.72,
                    cv::Scalar(255, 255, 255),
                    2,
                    cv::LINE_AA);
        if (latestPose_.valid) {
            std::ostringstream poseLine;
            poseLine << std::fixed << std::setprecision(3)
                     << "id " << options_.markerId
                     << " dist " << latestPose_.distanceMeters << "m"
                     << " t[" << latestPose_.tvec[0] << ", "
                     << latestPose_.tvec[1] << ", "
                     << latestPose_.tvec[2] << "]";
            cv::putText(frameForTexture,
                        poseLine.str(),
                        cv::Point(20, 104),
                        cv::FONT_HERSHEY_SIMPLEX,
                        0.62,
                        cv::Scalar(255, 255, 255),
                        2,
                        cv::LINE_AA);
        }
    }
    if (recording_) {
        drawRecordingHud(&frameForTexture);
    }

    updateVideoTexture(frameForTexture);
}

PoseResult App::estimateMarkerPose(const cv::Mat& frame) {
    PoseResult result;
    std::vector<int> ids;
    std::vector<std::vector<cv::Point2f>> corners;
    std::vector<std::vector<cv::Point2f>> rejected;
    cv::aruco::ArucoDetector detector(dictionary_, detectorParams_);
    detector.detectMarkers(frame, corners, ids, rejected);

    const auto found = std::find(ids.begin(), ids.end(), options_.markerId);
    if (found == ids.end()) {
        return result;
    }

    const std::size_t index = static_cast<std::size_t>(std::distance(ids.begin(), found));
    if (index >= corners.size() || corners[index].size() != 4) {
        return result;
    }

    const float half = options_.markerSizeMeters * 0.5f;
    const std::vector<cv::Point3f> objectPoints = {
        {-half,  half, 0.0f},
        { half,  half, 0.0f},
        { half, -half, 0.0f},
        {-half, -half, 0.0f},
    };

    cv::Mat rvec;
    cv::Mat tvec;
    const bool ok = cv::solvePnP(objectPoints,
                                 corners[index],
                                 calibration_.cameraMatrix,
                                 calibration_.distCoeffs,
                                 rvec,
                                 tvec,
                                 false,
                                 cv::SOLVEPNP_IPPE_SQUARE);
    if (!ok) {
        return result;
    }

    result.viewFromMarker = markerPoseToOpenGLView(rvec, tvec);
    result.corners = corners[index];
    result.rvec = cv::Vec3d(rvec.at<double>(0), rvec.at<double>(1), rvec.at<double>(2));
    result.tvec = cv::Vec3d(tvec.at<double>(0), tvec.at<double>(1), tvec.at<double>(2));
    result.distanceMeters = cv::norm(result.tvec);
    result.valid = true;
    return result;
}

void App::draw() {
    syncViewportWithClient();
    glClearColor(0.02f, 0.02f, 0.02f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    drawBackground();
    if (latestPose_.valid) {
        drawModel(latestPose_);
    }
}

void App::drawBackground() {
    glDisable(GL_DEPTH_TEST);
    backgroundShader_.use();
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, videoTexture_);
    backgroundShader_.setInt("uVideoFrame", 0);
    glBindVertexArray(backgroundVao_);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glBindVertexArray(0);
    glEnable(GL_DEPTH_TEST);
}

void App::drawModel(const PoseResult& pose) {
    const glm::mat4 model = buildInteractionTransform();
    const glm::mat4 view = pose.viewFromMarker;

    modelShader_.use();
    modelShader_.setMat4("uModel", model);
    modelShader_.setMat4("uView", view);
    modelShader_.setMat4("uProjection", projection_);
    modelShader_.setInt("uTexture", 0);
    modelShader_.setInt("uSelectedTriangle", selectedTriangle_);
    modelShader_.setVec3("uLightDir", glm::normalize(glm::vec3(-0.3f, -0.8f, -0.5f)));

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, modelTexture_);
    glBindVertexArray(meshVao_);
    glDrawElements(GL_TRIANGLES,
                   static_cast<GLsizei>(mesh_.indices.size()),
                   GL_UNSIGNED_INT,
                   nullptr);
    glBindVertexArray(0);
}

void App::updateVideoTexture(const cv::Mat& frame) {
    cv::cvtColor(frame, currentFrameRgb_, cv::COLOR_BGR2RGB);
    glBindTexture(GL_TEXTURE_2D, videoTexture_);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D,
                 0,
                 GL_RGB,
                 currentFrameRgb_.cols,
                 currentFrameRgb_.rows,
                 0,
                 GL_RGB,
                 GL_UNSIGNED_BYTE,
                 currentFrameRgb_.data);
}

void App::updateProjection(int frameWidth, int frameHeight) {
    if (frameWidth <= 0 || frameHeight <= 0) {
        return;
    }
    projection_ = cameraMatrixToOpenGLProjection(calibration_.cameraMatrix,
                                                 frameWidth,
                                                 frameHeight,
                                                 kNearPlane,
                                                 kFarPlane);
}

void App::syncViewportWithClient() {
    if (hwnd_ == nullptr || hdc_ == nullptr) {
        return;
    }

    RECT clientRect{};
    if (GetClientRect(hwnd_, &clientRect) == FALSE) {
        return;
    }

    const int clientWidth = std::max(1, static_cast<int>(clientRect.right - clientRect.left));
    const int clientHeight = std::max(1, static_cast<int>(clientRect.bottom - clientRect.top));
    windowWidth_ = clientWidth;
    windowHeight_ = clientHeight;
    glViewport(0, 0, windowWidth_, windowHeight_);
}

void App::saveFramebuffer(const std::string& path) {
    syncViewportWithClient();

    std::vector<unsigned char> pixels(static_cast<std::size_t>(windowWidth_) *
                                      static_cast<std::size_t>(windowHeight_) * 3U);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, windowWidth_, windowHeight_, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());

    cv::Mat rgb(windowHeight_, windowWidth_, CV_8UC3, pixels.data());
    cv::Mat bgr;
    cv::cvtColor(rgb, bgr, cv::COLOR_RGB2BGR);
    cv::flip(bgr, bgr, 0);
    if (!cv::imwrite(path, bgr)) {
        throw std::runtime_error("Failed to write capture: " + path);
    }
}

void App::maybeCaptureFrame() {
    ++renderedFrames_;
    if (options_.capturePath.empty()) {
        return;
    }

    if (renderedFrames_ >= std::max(1, options_.captureFrame)) {
        saveFramebuffer(options_.capturePath);
        std::cout << "Saved capture: " << options_.capturePath << "\n";
        if (options_.captureAndExit) {
            running_ = false;
        }
        options_.capturePath.clear();
    }
}

bool App::startRecording(const std::string& path) {
    if (path.empty()) {
        std::cerr << "Recording path is empty.\n";
        return false;
    }

    syncViewportWithClient();
    if (windowWidth_ <= 0 || windowHeight_ <= 0) {
        std::cerr << "Failed to start recording: invalid window size "
                  << windowWidth_ << "x" << windowHeight_ << "\n";
        return false;
    }

    if (recording_) {
        stopRecording();
    }

    const int fourcc = cv::VideoWriter::fourcc('M', 'J', 'P', 'G');
    const double fps = static_cast<double>(std::max(1, recordFps_));
    const cv::Size frameSize(windowWidth_, windowHeight_);
    bool opened = videoWriter_.open(path, cv::CAP_OPENCV_MJPEG, fourcc, fps, frameSize, true);
    if (!opened) {
        std::cerr << "Failed to open recording file: " << path << "\n";
        return false;
    }

    recording_ = true;
    recordPath_ = path;
    recordWidth_ = windowWidth_;
    recordHeight_ = windowHeight_;
    recordStartTime_ = std::chrono::steady_clock::now();
    std::cout << "Recording started: " << recordPath_ << " ("
              << recordWidth_ << "x" << recordHeight_ << " @ "
              << recordFps_ << " fps)\n";
    return true;
}

void App::stopRecording(const std::string& message, bool error) {
    if (!recording_ && !videoWriter_.isOpened()) {
        return;
    }

    if (videoWriter_.isOpened()) {
        videoWriter_.release();
    }
    recording_ = false;
    recordWidth_ = 0;
    recordHeight_ = 0;

    if (!message.empty()) {
        std::ostream& output = error ? std::cerr : std::cout;
        output << message << "\n";
    } else if (!recordPath_.empty()) {
        std::cout << "Recording stopped: " << recordPath_ << "\n";
    }
}

void App::toggleRecording() {
    if (recording_) {
        stopRecording();
        return;
    }
    startRecording(makeTimestampedRecordingPath());
}

std::string App::makeTimestampedRecordingPath() {
    const std::filesystem::path outputDir("output");
    std::error_code error;
    std::filesystem::create_directories(outputDir, error);
    if (error) {
        std::cerr << "Failed to create output directory for recording: "
                  << error.message() << "\n";
    }

    const std::time_t now = std::time(nullptr);
    std::tm localTime{};
    localtime_s(&localTime, &now);

    std::ostringstream name;
    name << "recording_" << std::put_time(&localTime, "%Y%m%d_%H%M%S") << ".avi";
    return (outputDir / name.str()).string();
}

void App::recordFramebuffer() {
    if (!recording_) {
        return;
    }

    syncViewportWithClient();
    if (windowWidth_ != recordWidth_ || windowHeight_ != recordHeight_) {
        stopRecording("Window resized; recording stopped to keep AVI resolution fixed.");
        return;
    }

    std::vector<unsigned char> pixels(static_cast<std::size_t>(recordWidth_) *
                                      static_cast<std::size_t>(recordHeight_) * 3U);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, recordWidth_, recordHeight_, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());

    const GLenum glError = glGetError();
    if (glError != GL_NO_ERROR) {
        std::ostringstream message;
        message << "Failed to read framebuffer for recording. OpenGL error: 0x"
                << std::hex << glError;
        stopRecording(message.str(), true);
        return;
    }

    cv::Mat rgb(recordHeight_, recordWidth_, CV_8UC3, pixels.data());
    cv::Mat bgr;
    cv::cvtColor(rgb, bgr, cv::COLOR_RGB2BGR);
    cv::flip(bgr, bgr, 0);

    try {
        videoWriter_.write(bgr);
    } catch (const cv::Exception& error) {
        stopRecording(std::string("Failed to write recording frame: ") + error.what(), true);
        return;
    }

    if (!videoWriter_.isOpened()) {
        stopRecording("Recording writer closed unexpectedly while writing frames.", true);
    }
}

void App::drawRecordingHud(cv::Mat* frame) const {
    if (frame == nullptr || frame->empty()) {
        return;
    }

    const auto now = std::chrono::steady_clock::now();
    const int seconds = static_cast<int>(
        std::chrono::duration_cast<std::chrono::seconds>(now - recordStartTime_).count());

    const double fontScale = 0.82;
    const int thickness = 2;
    int baseline = 0;
    const std::string recText = "REC";
    const std::string secondsText = std::to_string(seconds) + "s";
    const cv::Size recSize =
        cv::getTextSize(recText, cv::FONT_HERSHEY_SIMPLEX, fontScale, thickness, &baseline);
    const cv::Size secondsSize =
        cv::getTextSize(secondsText, cv::FONT_HERSHEY_SIMPLEX, fontScale, thickness, &baseline);
    const int textHeight = std::max(recSize.height, secondsSize.height);
    const cv::Point origin(20, std::max(44, textHeight + 18));
    const int dotRadius = 7;
    const int badgeWidth = recSize.width + secondsSize.width + 66;
    const int badgeHeight = textHeight + baseline + 22;
    const cv::Rect badge(12, 12, std::min(badgeWidth, frame->cols - 24), badgeHeight);

    if (badge.width > 0 && badge.height > 0) {
        cv::rectangle(*frame, badge, cv::Scalar(26, 26, 26), cv::FILLED, cv::LINE_AA);
    }
    cv::putText(*frame,
                recText,
                origin,
                cv::FONT_HERSHEY_SIMPLEX,
                fontScale,
                cv::Scalar(30, 30, 230),
                thickness,
                cv::LINE_AA);
    const int dotCenterX = origin.x + recSize.width + 18;
    cv::circle(*frame,
               cv::Point(dotCenterX, origin.y - recSize.height / 2),
               dotRadius,
               cv::Scalar(30, 30, 230),
               cv::FILLED,
               cv::LINE_AA);
    cv::putText(*frame,
                secondsText,
                cv::Point(dotCenterX + 18, origin.y),
                cv::FONT_HERSHEY_SIMPLEX,
                fontScale,
                cv::Scalar(255, 255, 255),
                thickness,
                cv::LINE_AA);
}

void App::updateFps() {
    ++fpsFrames_;
    const auto now = std::chrono::steady_clock::now();
    const std::chrono::duration<double> elapsed = now - fpsLastTime_;
    if (elapsed.count() >= 0.5) {
        fps_ = static_cast<double>(fpsFrames_) / elapsed.count();
        fpsFrames_ = 0;
        fpsLastTime_ = now;
    }
}

void App::handleKey(WPARAM key) {
    if (key == VK_ESCAPE) {
        running_ = false;
    } else if (key == VK_SPACE) {
        paused_ = !paused_;
    } else if (key == 'D') {
        options_.debugOverlay = !options_.debugOverlay;
    } else if (key == 'V') {
        toggleRecording();
    } else if (key == VK_OEM_PLUS || key == VK_ADD) {
        modelScale_ = std::min(3.0f, modelScale_ + 0.05f);
    } else if (key == VK_OEM_MINUS || key == VK_SUBTRACT) {
        modelScale_ = std::max(0.2f, modelScale_ - 0.05f);
    } else if (key == VK_UP) {
        modelRotationDeg_.x += 5.0f;
    } else if (key == VK_DOWN) {
        modelRotationDeg_.x -= 5.0f;
    } else if (key == VK_LEFT) {
        modelRotationDeg_.y += 5.0f;
    } else if (key == VK_RIGHT) {
        modelRotationDeg_.y -= 5.0f;
    } else if (key == 'Q') {
        modelRotationDeg_.z += 5.0f;
    } else if (key == 'E') {
        modelRotationDeg_.z -= 5.0f;
    } else if (key == 'R') {
        resetInteraction();
    }
}

void App::handleMouseButton(int x, int y) {
    if (!latestPose_.valid) {
        return;
    }
    pickTriangle(x, y);
}

void App::handleMouseWheel(int delta) {
    if (delta > 0) {
        modelScale_ = std::min(3.0f, modelScale_ + 0.05f);
    } else if (delta < 0) {
        modelScale_ = std::max(0.2f, modelScale_ - 0.05f);
    }
}

void App::handleMouseMove(int x, int y, WPARAM keys) {
    if (!dragging_ || (keys & MK_LBUTTON) == 0) {
        return;
    }

    const int dx = x - dragStartX_;
    const int dy = y - dragStartY_;
    if (dx * dx + dy * dy < 16) {
        modelRotationDeg_ = dragStartRotation_;
        return;
    }

    constexpr float rotationPerPixel = 0.5f;
    modelRotationDeg_.x = dragStartRotation_.x + static_cast<float>(dy) * rotationPerPixel;
    modelRotationDeg_.y = dragStartRotation_.y + static_cast<float>(dx) * rotationPerPixel;
    modelRotationDeg_.z = dragStartRotation_.z;
}

void App::handleMouseUp() {
    dragging_ = false;
    if (GetCapture() == hwnd_) {
        ReleaseCapture();
    }
}

void App::resetInteraction() {
    modelScale_ = 1.0f;
    modelRotationDeg_ = glm::vec3(0.0f);
    selectedTriangle_ = -1;
}

void App::pickTriangle(int mouseX, int mouseY) {
    const float ndcX = static_cast<float>((2.0 * mouseX) / windowWidth_ - 1.0);
    const float ndcY = static_cast<float>(1.0 - (2.0 * mouseY) / windowHeight_);

    const glm::mat4 model = buildInteractionTransform();
    const glm::mat4 view = latestPose_.viewFromMarker;
    const glm::mat4 inverseView = glm::inverse(view);
    const glm::mat4 inverseProjection = glm::inverse(projection_);

    glm::vec4 nearPoint = inverseProjection * glm::vec4(ndcX, ndcY, -1.0f, 1.0f);
    nearPoint /= nearPoint.w;
    glm::vec4 farPoint = inverseProjection * glm::vec4(ndcX, ndcY, 1.0f, 1.0f);
    farPoint /= farPoint.w;

    const glm::vec3 worldNear = glm::vec3(inverseView * nearPoint);
    const glm::vec3 worldFar = glm::vec3(inverseView * farPoint);
    Ray ray{worldNear, glm::normalize(worldFar - worldNear)};

    const glm::mat4 inverseModel = glm::inverse(model);
    Ray objectRay;
    objectRay.origin = glm::vec3(inverseModel * glm::vec4(ray.origin, 1.0f));
    objectRay.direction = glm::normalize(glm::vec3(inverseModel * glm::vec4(ray.direction, 0.0f)));

    int bestTriangle = -1;
    float bestDistance = std::numeric_limits<float>::max();
    for (std::size_t i = 0; i + 2 < mesh_.indices.size(); i += 3) {
        const glm::vec3 v0 = mesh_.vertices[mesh_.indices[i + 0]].position;
        const glm::vec3 v1 = mesh_.vertices[mesh_.indices[i + 1]].position;
        const glm::vec3 v2 = mesh_.vertices[mesh_.indices[i + 2]].position;
        float distance = 0.0f;
        if (rayIntersectsTriangle(objectRay, v0, v1, v2, &distance) && distance < bestDistance) {
            bestDistance = distance;
            bestTriangle = static_cast<int>(i / 3);
        }
    }

    selectedTriangle_ = bestTriangle;
}

glm::mat4 App::buildInteractionTransform() const {
    glm::mat4 model(1.0f);
    model = glm::translate(model, glm::vec3(0.0f, 0.0f, -0.01f));
    model = glm::scale(model, glm::vec3(0.26f));
    model = glm::rotate(model, glm::radians(modelRotationDeg_.x), glm::vec3(1.0f, 0.0f, 0.0f));
    model = glm::rotate(model, glm::radians(modelRotationDeg_.y), glm::vec3(0.0f, 1.0f, 0.0f));
    model = glm::rotate(model, glm::radians(modelRotationDeg_.z), glm::vec3(0.0f, 0.0f, 1.0f));
    if (options_.demoInteraction) {
        model = glm::rotate(model, glm::radians(-12.0f), glm::vec3(1.0f, 0.0f, 0.0f));
        model = glm::rotate(model, glm::radians(24.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        model = glm::scale(model, glm::vec3(1.32f));
    }
    model = glm::scale(model, glm::vec3(modelScale_));
    return model;
}

glm::mat4 App::markerPoseToOpenGLView(const cv::Mat& rvec, const cv::Mat& tvec) const {
    cv::Mat rotationCv;
    cv::Rodrigues(rvec, rotationCv);

    glm::mat4 view(1.0f);
    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 3; ++col) {
            view[col][row] = static_cast<float>(rotationCv.at<double>(row, col));
        }
    }
    view[3][0] = static_cast<float>(tvec.at<double>(0));
    view[3][1] = static_cast<float>(tvec.at<double>(1));
    view[3][2] = static_cast<float>(tvec.at<double>(2));

    const glm::mat4 cvToGl = glm::scale(glm::mat4(1.0f), glm::vec3(1.0f, -1.0f, -1.0f));
    return cvToGl * view;
}
