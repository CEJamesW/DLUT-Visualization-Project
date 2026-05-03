# OpenGL 三维模型可视化与 OpenCV 视频融合 AR 系统

## 封面

**题目：** OpenGL 三维模型可视化和 OpenCV 视频融合的 AR 效果实现

**课程：** 可视化大作业

**小组成员：**

| 姓名 | 学号 | 班级 | 分工 |
| --- | --- | --- | --- |
| 王斯民 | 20242081177 | 软2404 | C++/OpenGL/OpenCV 实现、报告与测试 |

**提交内容：** 程序源码、演示视频素材、Markdown 大作业报告

## 目录

- [1. 题目说明](#1-题目说明)
- [2. 需求分析](#2-需求分析)
- [3. 系统设计](#3-系统设计)
- [4. Shader 原理](#4-shader-原理)
- [5. OpenCV 视频融合与 AR 位姿估计](#5-opencv-视频融合与-ar-位姿估计)
- [6. 核心代码](#6-核心代码)
- [7. 交互原理](#7-交互原理)
- [8. 结果展示](#8-结果展示)
- [9. 总结](#9-总结)
- [附录 A：点选三角面片原理和核心代码](#附录-a点选三角面片原理和核心代码)
- [附录 B：纹理贴图原理和核心代码](#附录-b纹理贴图原理和核心代码)

## 1. 题目说明

本大作业要求将 OpenGL 三维模型可视化与 OpenCV 视频处理融合，达到在拍摄视频或实时摄像头画面中显示三维模型的 AR 效果。程序必须使用 C++、OpenGL Shader 和 OpenCV 完成，不能使用 Unity Shader，也不能采用原始 OpenGL 固定管线模式。

本项目实现了一个基于 ArUco 标记的 AR 可视化程序：OpenCV 读取视频帧并检测画面中的 ArUco 方形标记，利用相机内参和标记四个角点估计标记在相机坐标系下的位置与姿态；OpenGL 使用 GLSL Shader 将视频帧绘制为背景，再根据估计出的位姿矩阵在标记平面上渲染带纹理的 OBJ 三维模型。

## 2. 需求分析

本系统需要满足以下功能需求：

- 视频输入：支持默认视频文件 `assets/input.mp4`，也支持 `--camera 0` 打开实时摄像头。
- AR 跟踪：检测指定 ArUco 标记，默认字典为 `DICT_6X6_250`，默认标记 id 为 `23`。
- 位姿估计：根据标记实际边长、相机内参和图像角点求解 `rvec/tvec`。
- 三维渲染：加载 OBJ 模型和纹理图片，通过 OpenGL 3.3 Core Profile 的 VAO/VBO/EBO 与 GLSL Shader 完成渲染。
- 视频融合：将 OpenCV 视频帧上传为 OpenGL 动态纹理，先绘制为全屏背景，再叠加三维模型。
- 交互控制：支持暂停、调试信息显示、模型缩放、旋转、重置和鼠标点选三角面片。

非功能需求包括：

- 程序主体语言为 C++17。
- OpenGL 必须使用 Shader 管线，不使用 `glBegin/glEnd`、`glMatrixMode` 等固定管线接口。
- 工程使用 CMake + vcpkg 管理依赖，便于在 Windows 机器上复现构建。

## 3. 系统设计

系统运行流程如下：

1. 解析命令行参数，确定视频文件输入或摄像头输入。
2. 使用 `cv::VideoCapture` 读取第一帧，加载相机标定文件 `assets/camera.yml`；如果标定文件不可用，则根据图像尺寸生成近似内参。
3. 初始化 Win32/WGL 窗口和 OpenGL 3.3 上下文，通过项目内 `GLLoader` 加载 OpenGL 函数，并创建 Shader 程序、背景 quad、模型 VAO/VBO/EBO 和纹理。
4. 主循环中读取视频帧，使用 OpenCV ArUco 检测标记，调用 `solvePnP` 求取位姿。
5. OpenCV 帧从 BGR 转 RGB 后上传到 OpenGL 纹理，背景 Shader 进行显示。
6. 如果当前帧检测到标记，则将 OpenCV 位姿转换为 OpenGL view 矩阵，并绘制三维模型。
7. 响应键盘和鼠标输入，实现模型姿态调整和三角面片拾取。

## 4. Shader 原理

项目包含两个 Shader 程序，分别负责视频背景绘制和三维模型绘制。四个 Shader 文件均使用 `#version 330 core`，对应 OpenGL 3.3 Core Profile。

### 4.1 背景 Shader

背景顶点着色器 `shaders/background.vert` 的输入为：

| 变量 | 类型 | 含义 |
| --- | --- | --- |
| `layout(location = 0) in vec2 aPosition` | `vec2` | 全屏矩形顶点的 NDC 坐标，范围为 `[-1, 1]`。 |
| `layout(location = 1) in vec2 aTexCoord` | `vec2` | 与顶点对应的视频纹理坐标。 |

输出为 `out vec2 vTexCoord`，直接传递给片段着色器；`gl_Position = vec4(aPosition, 0.0, 1.0)`，因此背景不经过模型、视图和投影矩阵。

背景片段着色器 `shaders/background.frag` 的输入为插值后的 `vTexCoord`，uniform 为 `sampler2D uVideoFrame`，输出为 `out vec4 FragColor`。核心映射关系为：

```text
u = (x_ndc + 1) / 2
v = 1 - (y_ndc + 1) / 2
FragColor = texture(uVideoFrame, vec2(u, v))
```

实际程序在 `src/App.cpp:296` 到 `src/App.cpp:302` 直接写入四个全屏顶点及其纹理坐标，其中下方顶点对应 `v = 1`、上方顶点对应 `v = 0`，用于适配 OpenCV 图像以左上角为原点的内存顺序。每帧视频经 `cv::cvtColor` 从 BGR 转为 RGB 后上传到 `uVideoFrame` 对应的 OpenGL 纹理。

### 4.2 模型 Shader

模型顶点着色器 `shaders/model.vert` 的输入为：

| 变量 | 类型 | 含义 |
| --- | --- | --- |
| `layout(location = 0) in vec3 aPosition` | `vec3` | OBJ 局部坐标系中的顶点位置。 |
| `layout(location = 1) in vec3 aNormal` | `vec3` | OBJ 法线，用于光照计算。 |
| `layout(location = 2) in vec2 aTexCoord` | `vec2` | 模型纹理坐标。 |
| `layout(location = 3) in int aTriangleId` | `int` | CPU 加载 OBJ 时写入的三角面编号。 |

输出为 `vNormal`、`vTexCoord` 和 `flat out int vTriangleId`。其中 `flat` 保证同一三角形内的三个片段都使用同一个面编号，不会被光栅化插值破坏。

模型顶点从局部空间到裁剪空间的 MVP 公式为：

```text
p_clip = uProjection * uView * uModel * vec4(aPosition, 1.0)
N_world = normalize(transpose(inverse(mat3(uModel))) * aNormal)
```

`uModel` 来自交互矩阵，包含固定贴近标记平面的平移、基础缩放和用户旋转/缩放；`uView` 来自 ArUco `solvePnP` 的 `rvec/tvec`，程序先用 `cv::Rodrigues` 得到旋转矩阵，再乘以 `diag(1, -1, -1)` 将 OpenCV 相机坐标系转换为 OpenGL 视图坐标系；`uProjection` 由相机内参构造，关键元素为：

```text
P00 = 2 * fx / width
P11 = 2 * fy / height
P20 = 1 - 2 * cx / width
P21 = 2 * cy / height - 1
P22 = -(far + near) / (far - near)
P32 = -2 * far * near / (far - near)
```

模型片段着色器 `shaders/model.frag` 的输入为 `vNormal`、`vTexCoord` 和 `flat in int vTriangleId`，uniform 为 `sampler2D uTexture`、`vec3 uLightDir`、`int uSelectedTriangle`，输出为 `FragColor`。光照按 Phong 模型的分量拆分可写为：

```text
C_ambient = k_a * C_tex
C_diffuse = k_d * max(dot(normalize(N), normalize(L)), 0) * C_tex
C_specular = k_s * pow(max(dot(R, V), 0), shininess)
C = C_ambient + C_diffuse + C_specular
```

当前代码为了保留纹理细节，只启用了环境光和漫反射两项，相当于 `k_a = 0.32`、`k_d = 0.68`、`k_s = 0`：

```text
baseColor = texture(uTexture, vTexCoord).rgb
diffuse = max(dot(normalize(vNormal), -normalize(uLightDir)), 0.0)
color = baseColor * (0.32 + 0.68 * diffuse)
```

### 4.3 选中三角面的 barycentric 判定

鼠标点选不在 Shader 中直接完成，而是在 CPU 侧用射线与三角形相交计算得到 `uSelectedTriangle`，再由模型片段着色器高亮该编号。相交判定使用 Moller-Trumbore 算法，其核心是求解射线命中点的重心坐标：

```text
P = O + tD
P = (1 - u - v) * V0 + u * V1 + v * V2
inside = (u >= 0) && (v >= 0) && (u + v <= 1) && (t > epsilon)
```

当 `inside` 成立且 `t` 为当前最近距离时，该三角面成为候选选中面。渲染时 `vTriangleId == uSelectedTriangle` 的片段执行：

```text
color = mix(color, vec3(1.0, 0.9, 0.05), 0.65)
```

因此点选结果表现为黄色混合高亮，同时不改变模型本身的顶点数据和纹理数据。

## 5. OpenCV 视频融合与 AR 位姿估计

视频融合的核心是共享图像内容而不共享渲染管线。OpenCV 负责读取和分析图像，OpenGL 负责显示图像和渲染三维模型。OpenCV 读取到的图像是 BGR 排列，OpenGL 纹理通常使用 RGB/RGBA 排列，因此每帧需要先执行颜色空间转换。

ArUco 位姿估计流程如下：

1. 使用 `cv::aruco::ArucoDetector::detectMarkers` 检测画面中的所有标记角点和 id。
2. 查找目标 id，默认 id 为 `23`。
3. 根据标记实际边长构造四个三维点，位于 `z = 0` 的标记平面上。
4. 调用 `cv::solvePnP`，由三维点、二维角点、相机内参和畸变参数求解旋转向量 `rvec` 与平移向量 `tvec`。
5. 使用 `cv::Rodrigues` 将旋转向量转换为旋转矩阵，再组合为 4x4 矩阵。
6. 将 OpenCV 相机坐标系转换到 OpenGL 视图坐标系，使模型能稳定贴合到视频中的标记位置。

## 6. 核心代码

本章代码块已按 `src/` 中当前实现核对，下面给出的文件和行号对应当前源码。

### 6.1 视频帧上传到 OpenGL 纹理

对应 `src/App.cpp:583`。该函数每帧将 OpenCV 的 BGR 图像转为 RGB，再用 `glTexImage2D` 更新背景纹理。

```cpp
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
```

### 6.2 ArUco 标记检测与位姿估计

对应 `src/App.cpp:494`。当前代码使用 OpenCV 新接口 `cv::aruco::ArucoDetector`，而不是旧的静态 `detectMarkers` 调用。

```cpp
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
```

### 6.3 模型 Shader 渲染矩阵

对应 `src/App.cpp:561`。模型渲染时同时传入交互矩阵、由 marker 位姿转换来的视图矩阵、相机投影矩阵、纹理单元、选中三角面编号和方向光。

```cpp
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
```

### 6.4 三角面点选

对应 `src/App.cpp:712`。代码先把鼠标屏幕坐标转为 NDC，再反投影生成射线，最后把射线变换到模型局部坐标系并遍历三角面。

```cpp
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
```

## 7. 交互原理

程序交互由 Win32 消息分发进入 `App::handleKey`、`App::handleMouseWheel`、`App::handleMouseMove` 和 `App::handleMouseButton`。键盘和鼠标操作只修改应用状态或模型局部变换，不修改 OpenCV 估计出的 marker 位姿；因此 AR 跟踪矩阵保持稳定，用户交互作为额外的 `uModel` 叠加到标记坐标系中。

| 按键/鼠标 | 功能 | 实现要点 |
| --- | --- | --- |
| `Esc` | 退出程序 | 将 `running_` 置为 `false`，主循环结束。 |
| `Space` | 暂停/继续视频 | 切换 `paused_`，暂停时保留当前帧和当前位姿。 |
| `D` | 切换调试叠加 | 切换 `options_.debugOverlay`，在视频纹理上传前用 OpenCV 绘制 HUD。 |
| `+` / `-` | 放大/缩小模型 | 调整 `modelScale_`，范围限制为 `0.2` 到 `3.0`。 |
| 鼠标滚轮 | 放大/缩小模型 | 每个滚轮消息调整 `modelScale_` 约 `0.05`，范围限制为 `0.2` 到 `3.0`。 |
| 方向键 | 绕 X/Y 轴旋转模型 | 每次按键改变 `modelRotationDeg_.x/y` 约 5 度。 |
| `Q` / `E` | 绕 Z 轴旋转模型 | 每次按键改变 `modelRotationDeg_.z` 约 5 度。 |
| `R` | 重置模型和选中面片 | 恢复缩放、旋转，并将 `selectedTriangle_` 置为 `-1`。 |
| 鼠标左键拖拽 | 绕 Y/X 轴旋转模型 | 按下记录起点和初始旋转，移动超过 4 像素后按 `0.5` 度/像素更新 `modelRotationDeg_.y/x`。 |
| 鼠标右键 | 点选并高亮三角面片 | 在检测到 marker 后执行射线拾取，命中后把三角面编号传入 Shader。 |

鼠标点选三角面的实现要点如下：

1. `WM_RBUTTONDOWN` 取得鼠标屏幕坐标，只有 `latestPose_.valid` 为真时才进入点选流程；`WM_LBUTTONDOWN` 则进入拖拽旋转流程。
2. 将屏幕坐标转换为 NDC：`ndcX = 2x / width - 1`，`ndcY = 1 - 2y / height`。
3. 用 `inverse(uProjection)` 将近平面点 `z = -1` 和远平面点 `z = 1` 反投影到视图空间，再用 `inverse(uView)` 得到世界射线。
4. 用 `inverse(uModel)` 把射线变换到模型局部坐标系，使三角面顶点可以直接使用 OBJ 加载后的局部坐标。
5. 对所有三角面执行 Moller-Trumbore 相交测试，选择 `t` 最小的命中面片，将其编号保存到 `selectedTriangle_`。
6. 模型片段着色器通过 `flat in int vTriangleId` 和 `uniform int uSelectedTriangle` 比较面编号，对被选中的三角面执行黄色混合高亮。

## 8. 结果展示

本机最终构建输出位于 `build-vs2019-x64/Release/ar_ar.exe`。依赖安装、CMake 配置和 Release 构建均通过 `build.ps1` 完成；Shader 合规检查脚本 `scripts/check_shader_compliance.ps1` 已通过。程序新增 `--capture` 参数，可直接从 OpenGL framebuffer 保存 PNG，下面 5 张结果图均由程序运行时自动截取。

### 8.1 默认视频背景

```powershell
.\build-vs2019-x64\Release\ar_ar.exe --video assets\input.mp4 --capture output\shot_01_video_background.png --capture-frame 20 --capture-exit
```

默认视频 `assets/input.mp4` 可以正常作为背景打开。该图主要验证背景 Shader 的动态纹理采样链路：OpenCV 帧经 BGR 到 RGB 转换后上传到 `uVideoFrame`，再由全屏 quad 铺满窗口。程序会裁剪输入视频中编码自带的近黑边，因此截图中没有左半屏黑边或可见黑色边带。

![默认启动纯视频背景，无黑边](output/shot_01_video_background.png)

### 8.2 Marker 检测与模型叠加

为了得到清晰、可复现的 AR 演示素材，使用 OpenCV 合成了 `output/demo_marker.avi`：画面为纸面/桌面背景，中心放置大尺寸清晰 ArUco marker，并带轻微位移和旋转模拟手持拍摄。演示视频生成命令如下：

```powershell
.\build-vs2019-x64\Release\make_demo_video.exe output\demo_marker.avi
.\build-vs2019-x64\Release\ar_ar.exe --video output\demo_marker.avi --capture output\shot_02_marker_detected.png --capture-frame 45 --capture-exit
```

检测到 id 为 23 的 ArUco 标记后，程序绘制绿色边框和 id 文本，并在标记平面上叠加高面数带纹理小房子 OBJ 模型。该图同时展示了 `solvePnP` 位姿估计、相机投影矩阵构造、模型 MVP 变换以及模型 Shader 的纹理采样和漫反射光照效果。

![检测到 marker 后叠加细节 OBJ 模型](output/shot_02_marker_detected.png)

### 8.3 调试 HUD

```powershell
.\build-vs2019-x64\Release\ar_ar.exe --video output\demo_marker.avi --debug --capture output\shot_03_debug_overlay.png --capture-frame 75 --capture-exit
```

开启 `--debug` 后，左上角 HUD 显示 marker 跟踪状态、FPS、marker id、距离和位姿平移向量。HUD 在视频纹理上传前由 OpenCV 画到帧图像上，因此该截图验证了检测结果可视化、调试叠加层和背景纹理更新能够在同一渲染流程中工作。

![调试 HUD 显示 fps、id、距离和位姿数值](output/shot_03_debug_overlay.png)

### 8.4 交互效果

```powershell
.\build-vs2019-x64\Release\ar_ar.exe --video output\demo_marker.avi --demo-interaction --capture output\shot_04_interaction.png --capture-frame 95 --capture-exit
```

交互模式对模型施加了明显的缩放和旋转，并预置一个被选中的三角面，用于展示局部模型矩阵与 marker 位姿矩阵可以独立组合。画面中模型仍贴合 marker 平面，说明用户缩放/旋转只影响 `uModel`，不会破坏 OpenCV 求得的 `uView` 跟踪关系。

![模型旋转和缩放后的交互展示](output/shot_04_interaction.png)

### 8.5 摄像头输入

```powershell
.\build-vs2019-x64\Release\ar_ar.exe --camera 0 --debug --capture output\shot_05_camera_or_alt.png --capture-frame 30 --capture-exit
```

本机 `--camera 0` 分支可以打开实际摄像头并显示实时画面。截图时摄像头画面中没有 id 为 23 的 marker，因此 HUD 显示 `Marker not found`；这张图用于证明摄像头输入、实时帧上传和调试 HUD 分支可运行，将 `assets/aruco_23.png` 打印或显示在另一块屏幕上对准摄像头即可进入同一套跟踪和模型叠加流程。

![摄像头输入分支运行截图](output/shot_05_camera_or_alt.png)

## 9. 总结

本项目完成了 OpenCV 和 OpenGL Shader 的融合：OpenCV 负责视频输入、标记检测和位姿估计；OpenGL 负责视频背景绘制和三维模型渲染。通过相机投影矩阵和坐标系转换，三维模型能够与视频画面中的 ArUco 标记建立稳定的空间关系，实现基础 AR 效果。

本系统的主要特点是：

- 使用 C++ 和 OpenGL Shader 完成，不依赖 Unity。
- 使用 Core Profile 渲染管线，符合现代 OpenGL 编程方式。
- 支持视频文件和实时摄像头两种输入。
- 支持模型纹理、光照和交互控制。
- 报告附录补充了点选三角面片和纹理贴图两个上机课知识点。

已知局限：

- `assets/camera.yml` 目前是占位标定文件；未使用真实相机标定时，模型贴合精度依赖近似内参。
- 当前 AR 叠加依赖单个 ArUco marker，marker 被遮挡、过小或运动模糊时会显示 `Marker not found`。
- 渲染没有实现真实遮挡关系，虚拟模型始终绘制在可见 marker 上方，不能被真实物体正确遮挡。

未来工作：

- 使用棋盘格或 Charuco 板重新标定摄像头，并把真实 `camera_matrix` 和畸变参数写入 `assets/camera.yml`。
- 增加 marker 位姿滤波和丢失短时预测，降低抖动并改善快速移动时的稳定性。
- 扩展模型加载能力，例如支持更多材质参数、法线贴图或 glTF 格式，并加入更完整的 Phong/Blinn-Phong 镜面高光。

## 附录 A：点选三角面片原理和核心代码

点选三角面片的核心思想是射线拾取。鼠标点击发生在屏幕坐标系中，程序先将屏幕坐标转换为标准化设备坐标 NDC，再通过投影矩阵和视图矩阵的逆矩阵反投影到三维空间，得到一条从相机出发的射线。随后将射线变换到模型局部坐标系中，与模型所有三角面片做相交测试，距离最近的相交三角面即为被选中的面片。

本项目使用 Moller-Trumbore 算法进行射线与三角形相交测试。算法通过叉乘和点乘求解射线在三角形重心坐标中的参数，若参数满足三角形内部条件且射线距离为正，则说明射线击中了该三角形。

核心代码：

```cpp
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
```

反投影生成射线并遍历三角面片：

```cpp
glm::vec4 nearPoint = inverseProjection * glm::vec4(ndcX, ndcY, -1.0f, 1.0f);
nearPoint /= nearPoint.w;
glm::vec4 farPoint = inverseProjection * glm::vec4(ndcX, ndcY, 1.0f, 1.0f);
farPoint /= farPoint.w;

const glm::vec3 worldNear = glm::vec3(inverseView * nearPoint);
const glm::vec3 worldFar = glm::vec3(inverseView * farPoint);
Ray ray{worldNear, glm::normalize(worldFar - worldNear)};

for (std::size_t i = 0; i + 2 < mesh_.indices.size(); i += 3) {
    const glm::vec3 v0 = mesh_.vertices[mesh_.indices[i + 0]].position;
    const glm::vec3 v1 = mesh_.vertices[mesh_.indices[i + 1]].position;
    const glm::vec3 v2 = mesh_.vertices[mesh_.indices[i + 2]].position;
    float distance = 0.0f;
    if (rayIntersectsTriangle(objectRay, v0, v1, v2, &distance) &&
        distance < bestDistance) {
        bestDistance = distance;
        bestTriangle = static_cast<int>(i / 3);
    }
}
```

## 附录 B：纹理贴图原理和核心代码

纹理贴图是将二维图像映射到三维模型表面的过程。OBJ 模型中每个顶点除了位置和法线外，还包含纹理坐标 `vt`。OpenGL 顶点着色器将纹理坐标传递给片段着色器，片段着色器使用 `texture` 函数根据插值后的纹理坐标采样图片颜色。

本项目中模型纹理来自 `assets/model.png`，加载后上传为 OpenGL 纹理对象，并绑定到模型 Shader 的 `uTexture`。

纹理加载核心代码：

```cpp
cv::Mat image = cv::imread(path, cv::IMREAD_UNCHANGED);
cv::Mat rgba;
if (image.channels() == 4) {
    cv::cvtColor(image, rgba, cv::COLOR_BGRA2RGBA);
} else if (image.channels() == 3) {
    cv::cvtColor(image, rgba, cv::COLOR_BGR2RGBA);
} else if (image.channels() == 1) {
    cv::cvtColor(image, rgba, cv::COLOR_GRAY2RGBA);
}

GLuint texture = 0;
glGenTextures(1, &texture);
glBindTexture(GL_TEXTURE_2D, texture);
glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
glTexImage2D(GL_TEXTURE_2D,
             0,
             GL_RGBA,
             rgba.cols,
             rgba.rows,
             0,
             GL_RGBA,
             GL_UNSIGNED_BYTE,
             rgba.data);
glGenerateMipmap(GL_TEXTURE_2D);
```

片段着色器采样核心代码：

```glsl
#version 330 core

in vec3 vNormal;
in vec2 vTexCoord;
flat in int vTriangleId;

out vec4 FragColor;

uniform sampler2D uTexture;
uniform vec3 uLightDir;
uniform int uSelectedTriangle;

void main() {
    vec3 baseColor = texture(uTexture, vTexCoord).rgb;
    float diffuse = max(dot(normalize(vNormal), -normalize(uLightDir)), 0.0);
    vec3 color = baseColor * (0.32 + 0.68 * diffuse);

    if (vTriangleId == uSelectedTriangle) {
        color = mix(color, vec3(1.0, 0.9, 0.05), 0.65);
    }

    FragColor = vec4(color, 1.0);
}
```
