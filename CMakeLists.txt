cmake_minimum_required(VERSION 3.21)

project(OpenCVOpenGLAR LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(OpenCV REQUIRED COMPONENTS core imgproc videoio calib3d objdetect imgcodecs)
find_package(glm CONFIG REQUIRED)
find_package(OpenGL REQUIRED)

add_executable(ar_ar
    src/main.cpp
    src/App.cpp
    src/CameraCalibration.cpp
    src/ObjLoader.cpp
    src/GLLoader.cpp
    src/Shader.cpp
    src/Texture.cpp
)

add_executable(make_demo_video
    tools/make_demo_video.cpp
)

target_include_directories(ar_ar PRIVATE
    ${OpenCV_INCLUDE_DIRS}
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_include_directories(make_demo_video PRIVATE
    ${OpenCV_INCLUDE_DIRS}
)

target_link_libraries(ar_ar PRIVATE
    ${OpenCV_LIBS}
    glm::glm
    OpenGL::GL
)

target_link_libraries(make_demo_video PRIVATE
    ${OpenCV_LIBS}
)

if (WIN32)
    target_link_libraries(ar_ar PRIVATE user32 gdi32)
endif()

if (MSVC)
    target_compile_options(ar_ar PRIVATE /W4 /permissive-)
    target_compile_options(make_demo_video PRIVATE /W4 /permissive-)
else()
    target_compile_options(ar_ar PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(make_demo_video PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_custom_command(TARGET ar_ar POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/shaders
        $<TARGET_FILE_DIR:ar_ar>/shaders
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/assets
        $<TARGET_FILE_DIR:ar_ar>/assets
)
