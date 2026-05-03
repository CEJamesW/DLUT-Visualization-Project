# Submission Checklist

- [x] C++ source code under `src/`. Evidence: `src/App.cpp`, `src/main.cpp`, `src/ObjLoader.cpp`, `src/Texture.cpp`.
- [x] OpenGL shader files under `shaders/`. Evidence: `shaders/background.vert`, `shaders/background.frag`, `shaders/model.vert`, `shaders/model.frag`.
- [x] Default input video at `assets/input.mp4`. Evidence: `AGENT.md` “最终状态” notes the default video opens normally.
- [x] OBJ model and texture under `assets/`. Evidence: `AGENT.md` “当前阻塞点” records `assets/model.obj` and `assets/model.png`.
- [x] Camera calibration placeholder at `assets/camera.yml`. Evidence: `report.md` section 3 and README “Run” reference `assets/camera.yml`.
- [x] Markdown report at `report.md`. Evidence: `report.md` contains cover, contents, chapters 1-9, and appendices A/B.
- [x] Progress notes at `AGENT.md`. Evidence: `AGENT.md` records final status, environment, verification commands, and migration notes.
- [x] Fixed-function OpenGL compliance script at `scripts/check_shader_compliance.ps1`. Evidence: `AGENT.md` “最终状态” records `Shader compliance check passed.`.
- [x] Build and run on a machine with CMake, vcpkg, and Visual Studio Build Tools. Evidence: `AGENT.md` “当前环境状态” and “验证命令记录”.
- [ ] Fill class info in `report.md`. Evidence: `report.md` cover keeps `王斯民 20242081177` and class is still `待填写`; this is intentionally left as a manual item.
- [x] Clear demo marker video at `output/demo_marker.avi`. Evidence: `AGENT.md` “最终状态” records the generated reproducible AR verification video.
- [x] Detailed OBJ model at `assets/model.obj` has more than 100 triangles and uses `assets/model.png`. Evidence: `AGENT.md` “当前阻塞点” records `assets/model.obj` has 1002 triangles and `assets/model.png` is the texture.
- [x] Final screenshots are regenerated under `output/shot_01_video_background.png` through `output/shot_05_camera_or_alt.png`. Evidence: `AGENT.md` “运行截图” lists all five output screenshots.
- [x] Capture final AR screenshots after running the program and add them to the result section. Evidence: `report.md` section 8 references `output/shot_01_video_background.png` through `output/shot_05_camera_or_alt.png` with capture commands and explanations.
