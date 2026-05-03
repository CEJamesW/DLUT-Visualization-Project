# OpenCV + OpenGL ArUco AR Demo

本项目是一个基于 C++ 的增强现实课程演示程序。程序使用 OpenCV 从视频或摄像头中检测 ArUco marker，估计 marker 位姿，再通过 OpenGL 3.3 shader 管线把带纹理的 OBJ 模型叠加渲染到画面中，用于展示相机标定、marker 跟踪、3D 变换、片元着色和交互拾取等可视化效果。

## 依赖

- Windows 10/11
- Visual Studio Build Tools 2019，包含 C++ 桌面开发组件和 Windows SDK
- CMake 3.21 或更高版本，并可在 `PATH` 中直接调用
- vcpkg，并设置 `VCPKG_ROOT`
- PowerShell 5 或更高版本

依赖库由 `vcpkg.json` 声明，主要包括 OpenCV 和 GLM。项目使用 C++17、Win32/WGL、OpenGL 3.3、GLSL shader、OpenCV ArUco 检测与位姿估计。

## 构建

首次构建前准备 vcpkg：

```powershell
git clone https://github.com/microsoft/vcpkg
.\vcpkg\bootstrap-vcpkg.bat
$env:VCPKG_ROOT = (Resolve-Path .\vcpkg).Path
```

在仓库根目录执行：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\build.ps1
```

构建脚本会使用 vcpkg toolchain 配置 `build-vs2019-x64`，并生成 Release 版本的 `ar_ar.exe` 和 `make_demo_video.exe`。

主程序路径：

```text
build-vs2019-x64\Release\ar_ar.exe
```

## 运行

使用默认视频文件：

```powershell
.\build-vs2019-x64\Release\ar_ar.exe --video assets\input.mp4
```

使用摄像头：

```powershell
.\build-vs2019-x64\Release\ar_ar.exe --camera 0
```

运行可复现的 marker 演示视频：

```powershell
.\build-vs2019-x64\Release\make_demo_video.exe output\demo_marker.avi
.\build-vs2019-x64\Release\ar_ar.exe --video output\demo_marker.avi --debug
```

常用参数：

```powershell
.\build-vs2019-x64\Release\ar_ar.exe --video assets\input.mp4 --marker-id 23 --marker-size 0.08 --debug
.\build-vs2019-x64\Release\ar_ar.exe --camera 0 --camera-config assets\camera.yml
.\build-vs2019-x64\Release\ar_ar.exe --save-marker assets\aruco_23.png --marker-id 23
.\build-vs2019-x64\Release\ar_ar.exe --video output\demo_marker.avi --capture output\shot_02_marker_detected.png --capture-frame 45 --capture-exit
```

## 交互

- `Esc`：退出程序
- `Space`：暂停或继续视频
- `D`：显示或隐藏调试叠加层
- `V`：开始或停止 AVI 录像
- `+` / `-`：缩放模型
- 鼠标滚轮：缩放模型，范围为 0.2 到 3.0
- 方向键：绕 X/Y 轴旋转模型
- `Q` / `E`：绕 Z 轴旋转模型
- `R`：重置模型变换与三角形选中状态
- 鼠标左键拖拽：旋转模型
- 鼠标右键：拾取并高亮模型上的三角形

## 录像

命令行启动录像：

```powershell
.\build-vs2019-x64\Release\ar_ar.exe --video output\demo_marker.avi --record output\recording.avi --record-fps 30
```

运行时按 `V` 可切换录像状态。快捷键录像会保存为 `output\recording_YYYYMMDD_HHMMSS.avi`。录像内容来自 OpenGL 合成窗口，包含视频背景、3D 模型、调试叠加层和 HUD。

## 文件结构

```text
assets/                         输入视频、相机参数、OBJ 模型、纹理和 marker 图片
output/                         演示视频、截图和运行输出
shaders/                        GLSL 顶点/片元 shader
src/                            主程序、OpenGL 渲染、位姿估计、OBJ/纹理加载代码
tools/                          演示视频生成工具
scripts/check_shader_compliance.ps1  shader 合规检查脚本
CMakeLists.txt                  CMake 构建配置
build.ps1                       Windows 一键构建脚本
vcpkg.json                      vcpkg 依赖声明
report.md                       课程报告正文
```

## 检查

检查 shader 是否满足课程约束：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\check_shader_compliance.ps1
```

预期输出：

```text
Shader compliance check passed.
```
