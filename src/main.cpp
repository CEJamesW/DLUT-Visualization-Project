#include <exception>
#include <iostream>
#include <string>

#include <opencv2/imgcodecs.hpp>
#include <opencv2/objdetect/aruco_detector.hpp>

#include "App.h"

namespace {

void printUsage() {
    std::cout
        << "Usage:\n"
        << "  ar_ar --video assets/input.mp4\n"
        << "  ar_ar --camera 0\n"
        << "Options:\n"
        << "  --video PATH            Video file input. Default: assets/input.mp4\n"
        << "  --camera INDEX          Live camera input.\n"
        << "  --camera-config PATH    OpenCV camera calibration YAML. Default: assets/camera.yml\n"
        << "  --marker-id ID          ArUco marker id. Default: 23\n"
        << "  --marker-size METERS    Physical marker size. Default: 0.08\n"
        << "  --model PATH            OBJ model path. Default: assets/model.obj\n"
        << "  --texture PATH          Texture path. Default: assets/model.png\n"
        << "  --debug                 Draw detection overlay on video background.\n"
        << "  --capture PATH          Save the OpenGL framebuffer to a PNG.\n"
        << "  --capture-frame N       Capture after N rendered frames. Default: 30\n"
        << "  --capture-exit          Exit after writing --capture.\n"
        << "  --record PATH           Record the OpenGL framebuffer to an AVI immediately.\n"
        << "  --record-fps N          Recording frame rate. Default: 30\n"
        << "  --demo-interaction      Apply visible scale/rotation and highlight one triangle.\n"
        << "  --save-marker PATH      Save marker id image and exit.\n"
        << "  --help                  Show this help.\n";
}

bool readValue(int argc, char** argv, int* index, std::string* out) {
    if (*index + 1 >= argc) {
        return false;
    }
    *out = argv[++(*index)];
    return true;
}

} // namespace

int main(int argc, char** argv) {
    AppOptions options;
    std::string markerOutputPath;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        std::string value;
        if (arg == "--help" || arg == "-h") {
            printUsage();
            return 0;
        }
        if (arg == "--video") {
            if (!readValue(argc, argv, &i, &options.videoPath)) {
                std::cerr << "--video requires a path\n";
                return 2;
            }
            options.useCamera = false;
        } else if (arg == "--camera") {
            if (!readValue(argc, argv, &i, &value)) {
                std::cerr << "--camera requires an index\n";
                return 2;
            }
            options.useCamera = true;
            options.cameraIndex = std::stoi(value);
        } else if (arg == "--camera-config") {
            if (!readValue(argc, argv, &i, &options.cameraConfig)) {
                std::cerr << "--camera-config requires a path\n";
                return 2;
            }
        } else if (arg == "--marker-id") {
            if (!readValue(argc, argv, &i, &value)) {
                std::cerr << "--marker-id requires an integer\n";
                return 2;
            }
            options.markerId = std::stoi(value);
        } else if (arg == "--marker-size") {
            if (!readValue(argc, argv, &i, &value)) {
                std::cerr << "--marker-size requires a value in meters\n";
                return 2;
            }
            options.markerSizeMeters = std::stof(value);
        } else if (arg == "--model") {
            if (!readValue(argc, argv, &i, &options.modelPath)) {
                std::cerr << "--model requires a path\n";
                return 2;
            }
        } else if (arg == "--texture") {
            if (!readValue(argc, argv, &i, &options.texturePath)) {
                std::cerr << "--texture requires a path\n";
                return 2;
            }
        } else if (arg == "--debug") {
            options.debugOverlay = true;
        } else if (arg == "--capture") {
            if (!readValue(argc, argv, &i, &options.capturePath)) {
                std::cerr << "--capture requires a path\n";
                return 2;
            }
        } else if (arg == "--capture-frame") {
            if (!readValue(argc, argv, &i, &value)) {
                std::cerr << "--capture-frame requires an integer\n";
                return 2;
            }
            options.captureFrame = std::stoi(value);
        } else if (arg == "--capture-exit") {
            options.captureAndExit = true;
        } else if (arg == "--record") {
            if (!readValue(argc, argv, &i, &options.recordPath)) {
                std::cerr << "--record requires a path\n";
                return 2;
            }
        } else if (arg == "--record-fps") {
            if (!readValue(argc, argv, &i, &value)) {
                std::cerr << "--record-fps requires an integer\n";
                return 2;
            }
            options.recordFps = std::stoi(value);
        } else if (arg == "--demo-interaction") {
            options.demoInteraction = true;
        } else if (arg == "--save-marker") {
            if (!readValue(argc, argv, &i, &markerOutputPath)) {
                std::cerr << "--save-marker requires a path\n";
                return 2;
            }
        } else {
            std::cerr << "Unknown argument: " << arg << "\n";
            printUsage();
            return 2;
        }
    }

    try {
        if (options.markerId < 0 || options.markerId >= 250) {
            std::cerr << "--marker-id must be in [0, 249] for DICT_6X6_250\n";
            return 2;
        }
        if (options.recordFps <= 0) {
            std::cerr << "--record-fps must be positive\n";
            return 2;
        }

        if (!markerOutputPath.empty()) {
            cv::Mat marker;
            const cv::aruco::Dictionary dictionary =
                cv::aruco::getPredefinedDictionary(cv::aruco::DICT_6X6_250);
            cv::aruco::generateImageMarker(dictionary, options.markerId, 800, marker, 1);
            if (!cv::imwrite(markerOutputPath, marker)) {
                std::cerr << "Failed to write marker image: " << markerOutputPath << "\n";
                return 1;
            }
            std::cout << "Saved marker image: " << markerOutputPath << "\n";
            return 0;
        }

        App app(options);
        return app.run();
    } catch (const std::exception& error) {
        std::cerr << "Fatal error: " << error.what() << "\n";
        return 1;
    }
}
