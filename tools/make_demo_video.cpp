#include <cmath>
#include <iostream>
#include <string>

#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/objdetect/aruco_detector.hpp>
#include <opencv2/videoio.hpp>

namespace {

cv::Mat makePaperBackground(int width, int height, int frameIndex) {
    cv::Mat frame(height, width, CV_8UC3);
    for (int y = 0; y < height; ++y) {
        const float yf = static_cast<float>(y) / static_cast<float>(height - 1);
        for (int x = 0; x < width; ++x) {
            const float xf = static_cast<float>(x) / static_cast<float>(width - 1);
            const float fiber =
                4.0f * std::sin((xf * 32.0f + yf * 18.0f + frameIndex * 0.025f) * 3.1415926f) +
                2.5f * std::sin((xf * 115.0f + frameIndex * 0.013f) * 3.1415926f);
            frame.at<cv::Vec3b>(y, x) = cv::Vec3b(
                cv::saturate_cast<uchar>(196 + 10 * xf - 4 * yf + fiber),
                cv::saturate_cast<uchar>(214 + 12 * xf - 6 * yf + fiber),
                cv::saturate_cast<uchar>(224 + 14 * xf - 8 * yf + fiber));
        }
    }

    cv::rectangle(frame, cv::Point(60, 54), cv::Point(width - 60, height - 52), cv::Scalar(218, 233, 238), 6, cv::LINE_AA);
    cv::line(frame, cv::Point(120, 122), cv::Point(1160, 112), cv::Scalar(164, 186, 196), 2, cv::LINE_AA);
    cv::line(frame, cv::Point(130, 610), cv::Point(1140, 620), cv::Scalar(164, 186, 196), 2, cv::LINE_AA);
    cv::putText(frame,
                "AR marker plane",
                cv::Point(82, 92),
                cv::FONT_HERSHEY_SIMPLEX,
                0.85,
                cv::Scalar(86, 102, 110),
                2,
                cv::LINE_AA);
    return frame;
}

cv::Mat makeMarkerPanel(int markerId, int markerSize) {
    const cv::aruco::Dictionary dictionary = cv::aruco::getPredefinedDictionary(cv::aruco::DICT_6X6_250);
    cv::Mat markerGray;
    cv::aruco::generateImageMarker(dictionary, markerId, markerSize, markerGray, 1);

    cv::Mat markerBgr;
    cv::cvtColor(markerGray, markerBgr, cv::COLOR_GRAY2BGR);

    const int margin = markerSize / 8;
    cv::Mat panel(markerSize + margin * 2, markerSize + margin * 2, CV_8UC3, cv::Scalar(245, 245, 245));
    markerBgr.copyTo(panel(cv::Rect(margin, margin, markerSize, markerSize)));
    cv::rectangle(panel, cv::Rect(0, 0, panel.cols, panel.rows), cv::Scalar(210, 218, 218), 3, cv::LINE_AA);
    return panel;
}

void pasteMarker(cv::Mat& frame, const cv::Mat& panel, cv::Point2f center, float angleDegrees, float scale) {
    const cv::Size scaledSize(std::max(1, static_cast<int>(panel.cols * scale)),
                              std::max(1, static_cast<int>(panel.rows * scale)));
    cv::Mat scaled;
    cv::resize(panel, scaled, scaledSize, 0.0, 0.0, cv::INTER_NEAREST);

    cv::Mat rotation = cv::getRotationMatrix2D(cv::Point2f(scaled.cols * 0.5f, scaled.rows * 0.5f), angleDegrees, 1.0);
    const double cosValue = std::abs(rotation.at<double>(0, 0));
    const double sinValue = std::abs(rotation.at<double>(0, 1));
    const int boundWidth = static_cast<int>(scaled.rows * sinValue + scaled.cols * cosValue);
    const int boundHeight = static_cast<int>(scaled.rows * cosValue + scaled.cols * sinValue);
    rotation.at<double>(0, 2) += boundWidth * 0.5 - scaled.cols * 0.5;
    rotation.at<double>(1, 2) += boundHeight * 0.5 - scaled.rows * 0.5;

    cv::Mat rotated;
    cv::warpAffine(scaled,
                   rotated,
                   rotation,
                   cv::Size(boundWidth, boundHeight),
                   cv::INTER_NEAREST,
                   cv::BORDER_CONSTANT,
                   cv::Scalar(235, 232, 220));

    const int x0 = static_cast<int>(center.x - boundWidth * 0.5f);
    const int y0 = static_cast<int>(center.y - boundHeight * 0.5f);
    if (x0 < 0 || y0 < 0 || x0 + boundWidth > frame.cols || y0 + boundHeight > frame.rows) {
        return;
    }

    const int shadowOffset = 14;
    if (x0 + shadowOffset + boundWidth <= frame.cols && y0 + shadowOffset + boundHeight <= frame.rows) {
        cv::Mat shadow(frame, cv::Rect(x0 + shadowOffset, y0 + shadowOffset, boundWidth, boundHeight));
        cv::Mat dark(rotated.size(), rotated.type(), cv::Scalar(40, 48, 55));
        cv::addWeighted(dark, 0.18, shadow, 0.82, 0.0, shadow);
    }

    rotated.copyTo(frame(cv::Rect(x0, y0, boundWidth, boundHeight)));
}

bool verifyFirstFrame(const cv::Mat& frame, int markerId) {
    cv::aruco::ArucoDetector detector(cv::aruco::getPredefinedDictionary(cv::aruco::DICT_6X6_250),
                                      cv::aruco::DetectorParameters());
    std::vector<std::vector<cv::Point2f>> corners;
    std::vector<int> ids;
    detector.detectMarkers(frame, corners, ids);
    for (int id : ids) {
        if (id == markerId) {
            return true;
        }
    }
    return false;
}

} // namespace

int main(int argc, char** argv) {
    const std::string outputPath = argc >= 2 ? argv[1] : "output/demo_marker.avi";
    constexpr int markerId = 23;
    constexpr int width = 1280;
    constexpr int height = 720;
    constexpr int fps = 30;
    constexpr int totalFrames = fps * 9;

    cv::VideoWriter writer(outputPath, cv::VideoWriter::fourcc('M', 'J', 'P', 'G'), fps, cv::Size(width, height));
    if (!writer.isOpened()) {
        std::cerr << "Failed to open output video writer: " << outputPath << "\n";
        return 1;
    }

    const cv::Mat markerPanel = makeMarkerPanel(markerId, 430);
    bool firstFrameDetected = false;
    for (int i = 0; i < totalFrames; ++i) {
        cv::Mat frame = makePaperBackground(width, height, i);
        const float t = static_cast<float>(i) / static_cast<float>(totalFrames);
        const float cx = width * 0.5f + 26.0f * std::sin(2.0f * 3.1415926f * t * 1.3f);
        const float cy = height * 0.52f + 18.0f * std::cos(2.0f * 3.1415926f * t * 1.7f);
        const float angle = 4.5f * std::sin(2.0f * 3.1415926f * t * 1.1f);
        const float scale = 0.90f + 0.025f * std::sin(2.0f * 3.1415926f * t * 1.6f);
        pasteMarker(frame, markerPanel, cv::Point2f(cx, cy), angle, scale);

        if (i == 0) {
            firstFrameDetected = verifyFirstFrame(frame, markerId);
            std::cout << "First generated frame marker id " << markerId
                      << (firstFrameDetected ? " detected" : " not detected") << "\n";
        }
        writer.write(frame);
    }

    writer.release();
    std::cout << "Wrote " << totalFrames << " frames to " << outputPath << "\n";
    return firstFrameDetected ? 0 : 1;
}
