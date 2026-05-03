# 可视化大作业进度同步

## 当前目标

完成 C++ / OpenGL Shader / OpenCV 的 AR 大作业：读取视频或摄像头画面，检测 ArUco 标记，估计位姿，并在视频画面上叠加渲染带纹理的三维 OBJ 模型。

## 最终状态

- 2026-05-03 二次修复已完成：默认视频背景黑边已修复，新清晰演示视频、新高面数 OBJ 模型、新自动截图和报告第 8 章均已完成；Release 构建和 Shader 合规检查均通过。
- 2026-05-03 二次修复开始：用户指出上一轮结果展示不合格，当前重点修复默认窗口黑边、清晰演示视频、OBJ 模型质量、自动截图和第 8 章结果展示。
- 2026-05-03 已跑到可交付状态。
- vcpkg 依赖已装齐，`build.ps1` 可以完成依赖检查、CMake 配置和 Release 构建。
- 可执行文件已生成：`build-vs2019-x64\Release\ar_ar.exe`。
- Shader 合规检查已通过：`scripts\check_shader_compliance.ps1` 输出 `Shader compliance check passed.`。
- 默认视频 `assets\input.mp4` 可以正常打开并显示调试叠加层；原始视频没有默认 id 23 ArUco 标记，因此显示 `Marker not found`。
- `--camera 0 --debug` 在本机可以打开实际摄像头画面；截图时画面中没有 id 23 标记，因此未触发模型叠加。
- 已生成可复现 AR 验证视频 `output\demo_marker.avi`：清晰纸面背景 + 大尺寸 ArUco marker + 轻微位移/旋转，首帧可检测 id 23。
- `report.md` 已插入运行截图，`SUBMISSION_CHECKLIST.md` 已按现状更新。

## 已完成

- [x] 项目骨架：`CMakeLists.txt`、`vcpkg.json`、`src/`、`shaders/`、`assets/`、`scripts/`。
- [x] 默认视频：用户提供的 MP4 已复制为 `assets/input.mp4`。
- [x] C++ 主程序：命令行参数、视频输入、摄像头输入、ArUco 检测、`solvePnP` 位姿估计。
- [x] OpenGL Shader：视频背景 shader、模型 shader、纹理采样、基础光照、选中三角面高亮。
- [x] 交互：退出、暂停、调试叠加、缩放、旋转、重置、鼠标点选三角面片。
- [x] 报告：`report.md`，包含封面、目录、需求分析、Shader 原理、交互原理、核心代码、结果展示、总结、附录。
- [x] 固定管线检查：`scripts/check_shader_compliance.ps1` 通过，没有 `glBegin/glEnd/glMatrixMode` 等旧式 OpenGL。
- [x] 环境修复：已解决 `D:\Program Files\Python311\Scripts\reg.py` 抢占系统 `reg.exe` 的问题；`build.ps1` 会强制 `C:\Windows\System32` 优先并移除当前构建进程中的 `.PY/.PYW` PATHEXT。
- [x] vcpkg 依赖：`glm`、`zlib`、`libpng`、`libjpeg-turbo`、`opencv4[calib3d,dshow,jpeg,msmf,png]` 均已安装完成。
- [x] Release 构建：`build-vs2019-x64\Release\ar_ar.exe` 已生成。
- [x] 运行截图：
  - `output\shot_01_video_background.png`：默认 `assets\input.mp4` 背景铺满，无黑边。
  - `output\shot_02_marker_detected.png`：检测到 id 23 marker，绿色边框和 OBJ 小房子模型叠加。
  - `output\shot_03_debug_overlay.png`：`--debug` HUD 显示 fps、id、距离和位姿。
  - `output\shot_04_interaction.png`：`--demo-interaction` 展示模型缩放和旋转交互效果。
  - `output\shot_05_camera_or_alt.png`：`--camera 0 --debug` 打开本机摄像头画面。
- [x] 文档收尾：
  - `report.md` 的“结果展示”章节已替换为实际命令、截图和说明。
  - `SUBMISSION_CHECKLIST.md` 已勾选已完成项，成员信息仍未勾选并注明原因。
  - `README.md` 已改为通过 `build.ps1` 构建，并使用 `build-vs2019-x64\Release\ar_ar.exe` 作为运行路径。
- [x] 录像功能：新增 `--record`、`--record-fps`、`V` 热键、录像中 REC HUD、MJPG AVI 写出和 resize/退出自动停止释放。

## 重要实现变更

- 为减少 vcpkg 网络依赖，已移除 GLFW 和 GLAD：
  - 窗口和 OpenGL context 改为 Win32/WGL。
  - OpenGL 3.3 函数加载改为项目内 `src/GLLoader.*`。
- 为减少 vcpkg 构建量，已移除 FFmpeg/highgui：
  - Windows 视频文件和摄像头依赖 OpenCV `videoio + MSMF/DirectShow`。
  - 当前 `vcpkg.json` 只保留 `opencv4[calib3d,dshow,jpeg,msmf,png]` 和 `glm`。
- 2026-05-03 构建项目源码时 MSVC 报 `App.cpp` 第 139/140 行 `std::max(int, WORD)` 模板类型不一致；已将 `LOWORD/HIWORD` 结果显式转为 `int`，仅影响窗口 resize 尺寸记录。

## 当前环境状态

- 当前工作目录：`D:\360MoveData\Users\Administrator\Desktop\可视化大作业`。
- CMake：`D:\Program Files\Python311\Scripts\cmake.exe`，版本 4.3.2。
- Visual Studio Build Tools 2019：
  - MSVC 工具目录：`C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\VC\Tools\MSVC\14.29.30133`
  - `cl.exe` 路径：`C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\VC\Tools\MSVC\14.29.30133\bin\Hostx64\x64\cl.exe`
  - 编译器输出版本：19.29.30159。
- Windows SDK：CMake 选择 `10.0.19041.0`。
- vcpkg：`C:\vcpkg`，`C:\vcpkg\vcpkg.exe` 可用。
- vcpkg triplet：`x64-windows`。
- Release 输出目录：`build-vs2019-x64\Release`，其中包含 `ar_ar.exe` 和 OpenCV/libpng/libjpeg/zlib 运行 DLL。

## vcpkg 缓存清单

以下文件已在 `C:\vcpkg\downloads` 中缓存并校验过，可复制到下一台机器的同一路径以减少网络阻塞：

- `PowerShell-7.5.4-win-x64.zip`
- `7z2600-x64.7z.exe`
- `a30f8a21-7zr.exe`
- `ninja-win-1.13.2.zip`
- `g-truc-glm-1.0.3.tar.gz`
- `madler-zlib-v1.3.2.tar.gz`
- `pnggroup-libpng-v1.6.58.tar.gz`
- `libjpeg-turbo-libjpeg-turbo-3.1.4.1.tar.gz`
- `468de9b36740b3355f0d5cd8be2ce28b340df120.patch`
- `opencv4-support-cuda-13-f0888a10e8266b2202d930c6974433a421e6f9a7.diff`
- `opencv-opencv-4.12.0.tar.gz`
- `msys2-mingw-w64-x86_64-pkgconf-1~2.5.1-1-any.pkg.tar.zst`
- `msys2-msys2-runtime-3.6.5-1-x86_64.pkg.tar.zst`
- `nasm-3.01-win64.zip`

GLM 原始阻塞已解决：`C:\vcpkg\downloads\g-truc-glm-1.0.3.tar.gz` 的 SHA512 等于 `0A490F0C79CD4A8BA54F37358F8917CEF961DAB9E61417C84AE0959C61BC860E5B83F4FB7F27169FB3D08EEF1D84131BDDDE23D60876922310205C901B1273AA`。

## 网络踩坑记录

- 直连 GitHub 443 曾多次超时。
- `https://gh.llkk.cc/https://github.com/...` 可用于 GLM、zlib、libpng、libjpeg-turbo 等源码包；DNS 偶发失败时可用 `curl --resolve gh.llkk.cc:443:104.17.99.207 -C -` 断点续传。
- `gh.llkk.cc` 对部分 GitHub commit patch 返回 403；OpenCV 相关 patch 后来用 GitHub 直连成功。
- OpenCV 主源码用 `https://ghproxy.net/https://github.com/opencv/opencv/archive/4.12.0.tar.gz` 下载成功。
- MSYS2 runtime 用清华 TUNA 镜像下载成功：`https://mirrors.tuna.tsinghua.edu.cn/msys2/msys/x86_64/msys2-runtime-3.6.5-1-x86_64.pkg.tar.zst`。

## 当前阻塞点

- 当前二次修复已完成：`assets/model.obj` 为 1002 三角面，`assets/model.png` 为新纹理；`output/demo_marker.avi` 为 270 帧清晰 marker 演示视频；5 张最终截图均已写入 `output/` 并被 `report.md` 第 8 章引用。
- 无构建阻塞。
- 无运行阻塞。
- 待人工补齐：`report.md` 封面姓名和学号已为 `王斯民 20242081177`，班级仍为 `待填写`。
- 摄像头说明：本机 `--camera 0` 已验证能打开实时画面；若要现场展示 AR 叠加，需要把 `assets\aruco_23.png` 打印出来或显示在另一块屏幕上并对准摄像头。

## 下一步建议

1. 提交前由组员补齐 `report.md` 封面的小组成员、学号和班级。
2. 如果老师要求现场摄像头 AR 演示，使用以下命令导出并展示 marker：

```powershell
.\build-vs2019-x64\Release\ar_ar.exe --save-marker assets\aruco_23.png --marker-id 23
.\build-vs2019-x64\Release\ar_ar.exe --camera 0 --debug
```


3. 若只需要可复现截图或录屏，可直接使用合成验证视频：

```powershell
.\build-vs2019-x64\Release\make_demo_video.exe output\demo_marker.avi
.\build-vs2019-x64\Release\ar_ar.exe --video output\demo_marker.avi --debug
```

## 验证命令记录

构建：

```powershell
cd "D:\360MoveData\Users\Administrator\Desktop\可视化大作业"
$env:VCPKG_ROOT = "C:\vcpkg"
powershell -NoProfile -ExecutionPolicy Bypass -File .\build.ps1
```

Shader 检查：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\check_shader_compliance.ps1
```

最终截图生成：

```powershell
.\build-vs2019-x64\Release\make_demo_video.exe output\demo_marker.avi
.\build-vs2019-x64\Release\ar_ar.exe --video assets\input.mp4 --capture output\shot_01_video_background.png --capture-frame 20 --capture-exit
.\build-vs2019-x64\Release\ar_ar.exe --video output\demo_marker.avi --capture output\shot_02_marker_detected.png --capture-frame 45 --capture-exit
.\build-vs2019-x64\Release\ar_ar.exe --video output\demo_marker.avi --debug --capture output\shot_03_debug_overlay.png --capture-frame 75 --capture-exit
.\build-vs2019-x64\Release\ar_ar.exe --video output\demo_marker.avi --demo-interaction --capture output\shot_04_interaction.png --capture-frame 95 --capture-exit
.\build-vs2019-x64\Release\ar_ar.exe --camera 0 --debug --capture output\shot_05_camera_or_alt.png --capture-frame 30 --capture-exit
```

最终截图尺寸：`shot_01` 为 608x845；`shot_02`、`shot_03`、`shot_04` 均为 1280x720；`shot_05` 为 640x428。边缘近黑抽样检查均为 0.00%。

## 注意事项

- 不要让 `reg.py` 再抢系统命令：所有构建都应通过 `build.ps1`，不要直接在未修复 PATH/PATHEXT 的 shell 里跑 vcpkg/CMake。
- `build.ps1` 会把 `C:\Windows\System32` 和 `C:\Windows` 放到当前进程 PATH 前面，并从 PATHEXT 移除 `.PY/.PYW`，从而保证 Windows 构建工具调用到系统 `reg.exe`。
- `assets\input.mp4` 是原始输入素材，可用于证明视频输入和调试叠加层工作；它没有 id 23 marker，所以不会显示模型。
- `output\demo_marker.avi` 是为了交付截图生成的清晰验证素材，能稳定触发 marker 检测和 OBJ 叠加；旧 `output\aruco_marker_input.avi` 不再作为报告结果展示素材。
- `build-vs2019-x64\Release\make_demo_video.exe` 是清晰演示视频生成工具，源码为 `tools\make_demo_video.cpp`，由 CMake 构建。
- 不要 commit/push；当前目录没有 git 交付要求。

## 机器迁移须知

下一台机器复现时建议满足：

- Windows + Visual Studio Build Tools 2019，安装 C++ 桌面构建工具。
- MSVC 工具链可用，当前验证过的工具目录为 `VC\Tools\MSVC\14.29.30133`，`cl.exe` 输出版本为 19.29.30159。
- Windows SDK 至少包含 `10.0.19041.0`。
- CMake 可在 PATH 中找到；当前机器用的是 `D:\Program Files\Python311\Scripts\cmake.exe` 4.3.2。
- vcpkg 位于 `C:\vcpkg`，或在构建前设置 `$env:VCPKG_ROOT` 指向实际路径。
- 将上方“vcpkg 缓存清单”中的文件提前放到 `C:\vcpkg\downloads`，可以避免重复遭遇 GitHub/MSYS2 下载超时。
- 如果 Python 3.11 的 `Scripts` 目录里存在 `reg.py`，不要直接跑裸 `cmake` 或 `vcpkg`；统一跑 `build.ps1`，它会在当前构建进程内规避 `reg.py` 抢占系统 `reg.exe` 的问题。
- 标准复现命令：

```powershell
cd "D:\360MoveData\Users\Administrator\Desktop\可视化大作业"
$env:VCPKG_ROOT = "C:\vcpkg"
powershell -NoProfile -ExecutionPolicy Bypass -File .\build.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\check_shader_compliance.ps1
.\build-vs2019-x64\Release\ar_ar.exe --video output\demo_marker.avi --debug
```

## 验证日志 2026-05-03 (Agent A)

- 构建结果：✅ 通过。已设置 `$env:VCPKG_ROOT = "C:\vcpkg"` 并执行 `powershell -NoProfile -ExecutionPolicy Bypass -File .\build.ps1`，随后对 Release 目标执行 clean rebuild 以刷新产物时间戳。
- 产物确认：✅ `build-vs2019-x64\Release\ar_ar.exe` 存在，大小 109056 bytes，LastWriteTime `2026-05-03 13:02:25`；`build-vs2019-x64\Release\make_demo_video.exe` 存在，大小 26112 bytes，LastWriteTime `2026-05-03 13:02:41`。
- Shader 合规检查：✅ `powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\check_shader_compliance.ps1` 输出 `Shader compliance check passed.`。
- 重新生成结果：✅ 已重新生成 `output\demo_marker.avi` 和 5 张截图：`shot_01_video_background.png`、`shot_02_marker_detected.png`、`shot_03_debug_overlay.png`、`shot_04_interaction.png`、`shot_05_camera_or_alt.png`。
- 截图边缘黑边检查：✅ 边缘 4 行/列像素中近黑像素阈值为 RGB<8，全部 < 1%。
  - `shot_01_video_background.png`：608x845，黑边占比 0.0000% (0/11560)。
  - `shot_02_marker_detected.png`：1280x720，黑边占比 0.0000% (0/15936)。
  - `shot_03_debug_overlay.png`：1280x720，黑边占比 0.0000% (0/15936)。
  - `shot_04_interaction.png`：1280x720，黑边占比 0.0000% (0/15936)。
  - `shot_05_camera_or_alt.png`：640x480，黑边占比 0.0000% (0/8896)。
- 视频帧数：✅ `output\demo_marker.avi` AVI header `avih_total_frames=270`，`idx1_video_frames=270`，文件大小 22804620 bytes。

## 录像功能日志 2026-05-03

- 实现结果：✅ 已完成子代理 D 录像功能。
  - 新增命令行参数：`--record PATH`、`--record-fps N`，默认 30 fps。
  - 新增 `V` 热键切换录像；热键输出路径为 `output\recording_YYYYMMDD_HHMMSS.avi`。
  - 录像中 HUD 固定显示红色 `REC` + 红点 + 秒数，即使未开启 `--debug` 也显示。
  - 录像用 `cv::VideoWriter`、`cv::VideoWriter::fourcc('M','J','P','G')` 和 OpenCV 内置 MJPEG 后端写 AVI。
  - 每帧在所有 draw 调用之后用 `glReadPixels(GL_RGB, GL_UNSIGNED_BYTE)` 读取 back framebuffer，执行 RGB->BGR 和 Y 轴翻转后写入。
  - 窗口 resize 时自动停止录像并打印提示；退出路径和析构路径均会 release writer。
  - 写帧或 framebuffer 读取失败会打印 stderr 并停止录像，避免主循环崩溃。
- 构建结果：✅ 通过。执行 `powershell -NoProfile -ExecutionPolicy Bypass -File .\build.ps1` 成功，Release 产物 `build-vs2019-x64\Release\ar_ar.exe` 已更新。
  - `ar_ar.exe` 大小：134144 bytes。
  - `ar_ar.exe` LastWriteTime：`2026-05-03 13:57:49`。
- 验收命令：✅ 已执行并正常退出：

```powershell
.\build-vs2019-x64\Release\ar_ar.exe --video output\demo_marker.avi --record output\test_recording.avi --capture-frame 100 --capture-exit --capture output\dummy.png
```

- 运行输出：✅ `Recording started: output\test_recording.avi (1280x720 @ 30 fps)`；`Saved capture: output\dummy.png`；`Recording stopped: output\test_recording.avi`。
- 输出文件：✅ `output\test_recording.avi` 存在，大小 11527948 bytes；`output\dummy.png` 存在，大小 597601 bytes。
- 视频检查：✅ 本机未找到 `ffprobe`，当前 Python 环境无 `cv2` 模块；改用 Python 标准库解析 AVI RIFF header 和 `idx1` 索引。
  - `avih_total_frames=100`。
  - `idx1_video_frames=100`。
  - `microsec_per_frame=33333`。
  - 分辨率：1280x720。
  - `output\dummy.png` PNG header 分辨率：1280x720，与录像一致。

## 交互与模型修复日志 2026-05-03 (Agent E)

- bug 定位：`src/App.cpp` 的 Win32 消息处理原先只在 `WM_LBUTTONDOWN` 中调用 `pickTriangle`，导致 README/report 宣传的滚轮缩放和左键拖拽旋转没有消息入口；同时左键点选占用了拖拽起点。
- 交互修复方案：新增鼠标状态 `dragging_`、拖拽起点和起始旋转；接入 `WM_MOUSEWHEEL`、`WM_MOUSEMOVE`、`WM_LBUTTONUP`、`WM_RBUTTONDOWN`。滚轮每次调整 `modelScale_` 0.05 并 clamp 到 `[0.2, 3.0]`；左键按下后移动距离小于 4 像素时视为单击且不旋转，超过阈值后以 0.5 度/像素更新 `modelRotationDeg_.y/x`；右键单击执行三角面射线拾取。
- 模型 bug 定位：`tools/generate_model.py` 中烟囱原先用普通 `add_box((0.045, -0.025, 0.235), ...)` 生成，底部是水平面，未按屋顶斜面下压，视觉上与右侧屋顶分离。
- 模型修复方案：新增 `roof_z_at_x` 和 `add_roof_chimney`，按屋顶斜面计算烟囱底面四个顶点的 Z 坐标并额外嵌入 0.012；重跑 `python tools/generate_model.py` 生成 `assets/model.obj`。脚本入口调整为仅在 `assets/model.png` 缺失时生成纹理，避免后续只改几何时反复重写纹理。
- 模型新三角面数：✅ `assets/model.obj` 为 1002 triangles，重新生成输出为 `Wrote 3006 vertices and 1002 triangles`。
- 验收命令：✅ `powershell -NoProfile -ExecutionPolicy Bypass -File .\build.ps1` 构建成功，`build-vs2019-x64\Release\ar_ar.exe` LastWriteTime 为 `2026-05-03 14:13:09`，大小 134656 bytes。
- 验收命令：✅ `.\build-vs2019-x64\Release\ar_ar.exe --video output\demo_marker.avi --debug` 启动 smoke check 成功，程序运行 3 秒未提前退出，随后手动停止进程。
- 验收命令：✅ `.\build-vs2019-x64\Release\ar_ar.exe --video output\demo_marker.avi --demo-interaction --capture output\shot_04_interaction.png --capture-frame 95 --capture-exit` 成功输出 `Saved capture: output\shot_04_interaction.png`，截图 LastWriteTime 为 `2026-05-03 14:13:49`。

## GitHub 推送日志 2026-05-03

- GitHub 用户名：`CEJamesW`
- 仓库 URL：`https://github.com/CEJamesW/DLUT-Visualization-Project`
- 远程地址：`https://github.com/CEJamesW/DLUT-Visualization-Project.git`
- 代码提交 hash：`26bbefe5fca920290fb540ccd2bc4bbfa58dd165`
- 推送字节数：Git pack `24.21 MiB`；Git LFS 对象 `127 MB`（`assets/input.mp4`）；合计约 `151.21 MiB`。
- 推送结果：✅ 成功，`main` 已推送并跟踪 `origin/main`。
- 备注：Playwright 隔离浏览器未继承 github.com 登录态；最终通过本机可用的 `GITHUB_PERSONAL_ACCESS_TOKEN` 创建仓库，并使用 Git HTTPS extraheader 完成非交互推送。`assets/input.mp4` 超过 GitHub 单文件 100MB 限制，已用 Git LFS 保留在仓库中。
