#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include <opencv2/core.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/objdetect/aruco_detector.hpp>
#include <opencv2/videoio.hpp>

int main(int argc, char** argv) {
    if (argc != 4) {
        std::cerr << "Usage: make_marker_video input.mp4 marker.png output.avi\n";
        return 2;
    }

    const std::string inputPath = argv[1];
    const std::string markerPath = argv[2];
    const std::string outputPath = argv[3];

    cv::VideoCapture capture(inputPath);
    if (!capture.isOpened()) {
        std::cerr << "Failed to open input video: " << inputPath << "\n";
        return 1;
    }

    cv::Mat markerGray = cv::imread(markerPath, cv::IMREAD_GRAYSCALE);
    if (markerGray.empty()) {
        std::cerr << "Failed to read marker image: " << markerPath << "\n";
        return 1;
    }

    cv::Mat markerBgr;
    cv::cvtColor(markerGray, markerBgr, cv::COLOR_GRAY2BGR);

    cv::Mat markerPanel(markerBgr.rows + 160, markerBgr.cols + 160, CV_8UC3, cv::Scalar(255, 255, 255));
    markerBgr.copyTo(markerPanel(cv::Rect(80, 80, markerBgr.cols, markerBgr.rows)));

    cv::Mat firstFrame;
    if (!capture.read(firstFrame) || firstFrame.empty()) {
        std::cerr << "Input video did not provide a frame\n";
        return 1;
    }

    const int width = firstFrame.cols;
    const int height = firstFrame.rows;
    const double fps = std::max(12.0, capture.get(cv::CAP_PROP_FPS));
    const int fourcc = cv::VideoWriter::fourcc('M', 'J', 'P', 'G');

    cv::VideoWriter writer(outputPath, fourcc, fps, cv::Size(width, height));
    if (!writer.isOpened()) {
        std::cerr << "Failed to open output video writer: " << outputPath << "\n";
        return 1;
    }

    const std::vector<cv::Point2f> src = {
        {0.0f, 0.0f},
        {static_cast<float>(markerPanel.cols - 1), 0.0f},
        {static_cast<float>(markerPanel.cols - 1), static_cast<float>(markerPanel.rows - 1)},
        {0.0f, static_cast<float>(markerPanel.rows - 1)},
    };

    int frameIndex = 0;
    cv::Mat frame = firstFrame;
    while (!frame.empty() && frameIndex < 180) {
        const float side = static_cast<float>(std::min(width, height)) * 0.42f;
        const float cx = static_cast<float>(width) * (0.55f + 0.03f * std::sin(frameIndex * 0.035f));
        const float cy = static_cast<float>(height) * (0.54f + 0.02f * std::cos(frameIndex * 0.030f));
        const float skew = 0.04f * side * std::sin(frameIndex * 0.025f);
        const float tilt = 0.03f * side * std::cos(frameIndex * 0.020f);
        const float half = side * 0.5f;

        const std::vector<cv::Point2f> dst = {
            {cx - half + skew, cy - half + tilt},
            {cx + half + skew * 0.35f, cy - half - tilt},
            {cx + half - skew, cy + half + tilt},
            {cx - half - skew * 0.25f, cy + half - tilt},
        };

        cv::Mat transform = cv::getPerspectiveTransform(src, dst);
        cv::Mat warped(frame.size(), frame.type(), cv::Scalar::all(0));
        cv::warpPerspective(markerPanel, warped, transform, frame.size(), cv::INTER_NEAREST, cv::BORDER_CONSTANT);

        cv::Mat markerMask(markerPanel.size(), CV_8UC1, cv::Scalar(255));
        cv::Mat warpedMask(frame.size(), CV_8UC1, cv::Scalar(0));
        cv::warpPerspective(markerMask, warpedMask, transform, frame.size(), cv::INTER_NEAREST, cv::BORDER_CONSTANT);
        warped.copyTo(frame, warpedMask);

        if (frameIndex == 0) {
            cv::aruco::ArucoDetector detector(
                cv::aruco::getPredefinedDictionary(cv::aruco::DICT_6X6_250),
                cv::aruco::DetectorParameters());
            std::vector<std::vector<cv::Point2f>> corners;
            std::vector<int> ids;
            detector.detectMarkers(frame, corners, ids);
            std::cout << "First generated frame detected " << ids.size() << " marker(s)";
            for (int id : ids) {
                std::cout << " id=" << id;
            }
            std::cout << "\n";
        }

        writer.write(frame);

        cv::Mat nextFrame;
        if (!capture.read(nextFrame) || nextFrame.empty()) {
            capture.set(cv::CAP_PROP_POS_FRAMES, 0.0);
            capture.read(nextFrame);
        }
        frame = nextFrame;
        ++frameIndex;
    }

    std::cout << "Wrote " << frameIndex << " frames to " << outputPath << "\n";
    return 0;
}
