# OpenGL Shader + OpenCV AR Visualization

This project is a C++ course assignment demo that combines OpenCV video capture with OpenGL shader rendering. It detects an ArUco marker in the camera or video stream, estimates the marker pose, and renders a textured OBJ model into the video frame.

## Environment

The verified environment is Windows + Visual Studio Build Tools 2019 + CMake + vcpkg.

Required tools:

- Windows 10/11.
- Visual Studio Build Tools 2019 with the C++ desktop build workload and Windows SDK.
- CMake available in `PATH`.
- vcpkg, preferably installed at `C:\vcpkg`.
- PowerShell 5 or later.

The project uses C++17, native Win32/WGL for the OpenGL window, OpenGL 3.3 shader pipeline, OpenCV, and GLM. Dependencies are declared in `vcpkg.json`: `opencv4[calib3d,dshow,jpeg,msmf,png]` and `glm`.

## vcpkg Preparation

If vcpkg is already installed at `C:\vcpkg`, no extra setup is needed. Otherwise set `VCPKG_ROOT` before building:

```powershell
$env:VCPKG_ROOT = "D:\path\to\vcpkg"
```

For a fresh machine, a typical vcpkg setup is:

```powershell
git clone https://github.com/microsoft/vcpkg C:\vcpkg
C:\vcpkg\bootstrap-vcpkg.bat
$env:VCPKG_ROOT = "C:\vcpkg"
```

`build.ps1` passes the vcpkg toolchain file to CMake and uses the `x64-windows` triplet.

## Build From Scratch

Run from the repository root:

```powershell
cd "D:\360MoveData\Users\Administrator\Desktop\可视化大作业"
$env:VCPKG_ROOT = "C:\vcpkg"
powershell -NoProfile -ExecutionPolicy Bypass -File .\build.ps1
```

The script will:

- prioritize `C:\Windows\System32` and `C:\Windows` in the current process `PATH`;
- remove `.PY` and `.PYW` from the current process `PATHEXT` to avoid `reg.py` intercepting `reg.exe`;
- reuse the Windows proxy settings if one is configured;
- configure `build-vs2019-x64` with Visual Studio 2019 x64;
- build the Release targets `ar_ar.exe` and `make_demo_video.exe`.

After a successful build, the main executable is:

```text
build-vs2019-x64\Release\ar_ar.exe
```

## Run

Default video input:

```powershell
.\build-vs2019-x64\Release\ar_ar.exe --video assets\input.mp4
```

Live camera:

```powershell
.\build-vs2019-x64\Release\ar_ar.exe --camera 0 --debug
```

Generate and run the reproducible marker demo video:

```powershell
.\build-vs2019-x64\Release\make_demo_video.exe output\demo_marker.avi
.\build-vs2019-x64\Release\ar_ar.exe --video output\demo_marker.avi --debug
```

Useful options:

```powershell
.\build-vs2019-x64\Release\ar_ar.exe --video assets\input.mp4 --marker-id 23 --marker-size 0.08 --debug
.\build-vs2019-x64\Release\ar_ar.exe --camera 0 --camera-config assets\camera.yml
.\build-vs2019-x64\Release\ar_ar.exe --save-marker assets\aruco_23.png --marker-id 23
.\build-vs2019-x64\Release\ar_ar.exe --video output\demo_marker.avi --capture output\shot_02_marker_detected.png --capture-frame 45 --capture-exit
```

## Recording

Record the composited OpenGL window, including the camera/video background, 3D model, and HUD:

```powershell
.\build-vs2019-x64\Release\ar_ar.exe --video output\demo_marker.avi --record output\recording.avi --record-fps 30
```

During runtime, press `V` to toggle recording. Hotkey recordings are saved as `output\recording_YYYYMMDD_HHMMSS.avi`. Recording uses MJPG AVI and stops automatically if the window is resized so the video resolution stays fixed.

## Controls

- `Esc`: quit
- `Space`: pause or resume video
- `D`: toggle debug overlay
- `V`: start or stop AVI recording
- `+` / `-`: scale model
- Mouse wheel: scale model in 0.05 steps, clamped to 0.2-3.0
- Arrow keys: rotate model around X/Y
- `Q` / `E`: rotate model around Z
- `R`: reset model transform and selected triangle
- Left mouse drag: rotate model around Y/X; click without dragging is ignored
- Right mouse button: pick and highlight a triangle on the rendered model

## Verification

Shader compliance check:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\check_shader_compliance.ps1
```

Expected output:

```text
Shader compliance check passed.
```

Final screenshots can be regenerated with:

```powershell
.\build-vs2019-x64\Release\make_demo_video.exe output\demo_marker.avi
.\build-vs2019-x64\Release\ar_ar.exe --video assets\input.mp4 --capture output\shot_01_video_background.png --capture-frame 20 --capture-exit
.\build-vs2019-x64\Release\ar_ar.exe --video output\demo_marker.avi --capture output\shot_02_marker_detected.png --capture-frame 45 --capture-exit
.\build-vs2019-x64\Release\ar_ar.exe --video output\demo_marker.avi --debug --capture output\shot_03_debug_overlay.png --capture-frame 75 --capture-exit
.\build-vs2019-x64\Release\ar_ar.exe --video output\demo_marker.avi --demo-interaction --capture output\shot_04_interaction.png --capture-frame 95 --capture-exit
.\build-vs2019-x64\Release\ar_ar.exe --camera 0 --debug --capture output\shot_05_camera_or_alt.png --capture-frame 30 --capture-exit
```

## 故障排查

### `reg.py` 抢占 Windows `reg.exe`

Some Python installations put `Scripts\reg.py` before `C:\Windows\System32` in `PATH`. Visual Studio, vcpkg, or CMake may then call the Python script instead of the Windows registry utility.

Use `build.ps1` for builds. It forces `C:\Windows\System32` and `C:\Windows` to the front of `PATH` for the current process and removes `.PY/.PYW` from `PATHEXT`.

### GitHub 直连超时

vcpkg may need to download packages from GitHub or MSYS2 mirrors. If direct GitHub 443 connections time out, rerun `build.ps1` after network recovery or prefill `C:\vcpkg\downloads` with cached archives from a machine that has already built successfully.

For this project, the largest expected downloads are OpenCV and its support packages. If a proxy is configured in Windows Internet Settings, `build.ps1` exports it to `HTTP_PROXY` and `HTTPS_PROXY` for the current build process.

### demo 视频再生成

If `output\demo_marker.avi` is missing or stale, regenerate it from the built tool:

```powershell
.\build-vs2019-x64\Release\make_demo_video.exe output\demo_marker.avi
```

Then run:

```powershell
.\build-vs2019-x64\Release\ar_ar.exe --video output\demo_marker.avi --debug
```

## Notes

The application uses a native Win32/WGL OpenGL 3.3 context, VAO/VBO/EBO, GLSL shaders, and dynamic textures. It does not use fixed-function OpenGL or Unity Shader.
