# 机器迁移说明

本文档用于把当前项目从旧机器迁移到新的主力机器。

旧机器背景：

- Windows 10。
- Visual Studio 2019 Build Tools。
- vcpkg 位于 `C:\vcpkg`。
- Python 3.11 `reg.py` 抢占系统 `reg.exe` 的问题已在 `build.ps1` 中规避。
- vcpkg 下载缓存已集中记录在 `AGENT.md` 的“vcpkg 缓存清单”。

迁移产物：

- `migration_bundle.zip`。
- zip 内包含当前项目文件。
- zip 内包含 `.migration/vcpkg_downloads/` 下的 vcpkg 下载缓存。
- zip 排除 `build*`、`.vs`、`migration_bundle.zip`。
- zip 排除 `output\*.avi`，但保留 `output\demo_marker.avi`。
- zip 保留 `output\*.png`，用于报告截图复核。

## 1. 导出：旧机器

在旧机器的项目根目录执行：

```powershell
cd "D:\360MoveData\Users\Administrator\Desktop\可视化大作业"
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\prepare_migration.ps1 -DryRun
```

先看 `DryRun` 输出。

重点确认：

- `C:\vcpkg\downloads` 中清单文件都存在。
- 每个清单文件大小都为 `OK`。
- 项目文件列表没有包含 `build`、`build-vs2019-x64`、`.vs`。
- `output\demo_marker.avi` 被保留。
- 其他 `output\*.avi` 没有被打包。

如果 `DryRun` 报缺失或大小不一致，先补齐 `C:\vcpkg\downloads` 中的文件。

确认无误后再执行正式导出：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\prepare_migration.ps1
```

脚本会在项目根目录生成：

```text
migration_bundle.zip
```

脚本末尾会打印 `SHA256`。

把这个 `SHA256` 记下来，迁移到新机器后用于确认 zip 没有损坏。

旧机器导出阶段不要删除原项目。

## 2. 拷贝 zip

把 `migration_bundle.zip` 拷贝到新机器。

推荐先放到一个临时目录，例如：

```powershell
D:\migration\migration_bundle.zip
```

在新机器上复核 SHA256：

```powershell
Get-FileHash -LiteralPath D:\migration\migration_bundle.zip -Algorithm SHA256
```

确认输出的哈希和旧机器导出时一致。

然后展开项目：

```powershell
New-Item -ItemType Directory -Force -Path "D:\workspace\可视化大作业" | Out-Null
Expand-Archive -LiteralPath D:\migration\migration_bundle.zip -DestinationPath "D:\workspace\可视化大作业" -Force
```

## 3. 还原：新机器

新机器建议满足：

- Visual Studio Build Tools 2019，安装 C++ 桌面构建工具。
- Windows SDK 至少包含 `10.0.19041.0`。
- CMake 可在 `PATH` 中找到。
- PowerShell 7+ 可通过 `pwsh` 找到。
- vcpkg 位于 `C:\vcpkg`。

进入展开后的项目目录：

```powershell
cd "D:\workspace\可视化大作业"
```

运行还原脚本：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\restore_on_new_machine.ps1 -BundlePath D:\migration\migration_bundle.zip
```

脚本会检查 VS2019 Build Tools、Windows SDK、CMake、PowerShell 7+。

如果 `C:\vcpkg` 不存在，脚本只会打印建议命令，不会自动执行 `git clone` 或 `bootstrap`。

需要手动安装 vcpkg 时执行：

```powershell
git clone https://github.com/microsoft/vcpkg.git C:\vcpkg
C:\vcpkg\bootstrap-vcpkg.bat
```

然后重新运行 `restore_on_new_machine.ps1`。

还原脚本会把 zip 中 `.migration/vcpkg_downloads/` 的文件复制到：

```text
C:\vcpkg\downloads
```

复制后会再次按文件大小校验缓存。

## 4. 构建验证

按 `AGENT.md` 末尾的标准复现命令执行：

```powershell
cd "D:\workspace\可视化大作业"
$env:VCPKG_ROOT = "C:\vcpkg"
powershell -NoProfile -ExecutionPolicy Bypass -File .\build.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\check_shader_compliance.ps1
.\build-vs2019-x64\Release\ar_ar.exe --video output\demo_marker.avi --debug
```

构建成功后应生成：

- `build-vs2019-x64\Release\ar_ar.exe`。
- `build-vs2019-x64\Release\make_demo_video.exe`。

运行演示时应能看到 `output\demo_marker.avi` 触发 marker 检测和 OBJ 叠加。

如果需要重新生成截图，可继续使用 `AGENT.md` 的“最终截图生成”命令。

## Troubleshooting

### reg.py 抢占 reg.exe

现象：

- CMake 或 vcpkg 调用注册表查询时行为异常。
- Python 3.11 `Scripts` 目录中的 `reg.py` 被当成 `reg` 执行。

处理：

- 不要直接裸跑 `cmake` 或 `vcpkg`。
- 统一运行 `powershell -NoProfile -ExecutionPolicy Bypass -File .\build.ps1`。
- `build.ps1` 会把 `C:\Windows\System32` 和 `C:\Windows` 放到当前进程 `PATH` 前面。
- `build.ps1` 会从当前进程 `PATHEXT` 中移除 `.PY` 和 `.PYW`。

### GitHub 超时

现象：

- vcpkg 下载 GitHub 源码包或 patch 超时。
- OpenCV、GLM、zlib、libpng、libjpeg-turbo 下载失败。

处理：

- 先确认 `restore_on_new_machine.ps1` 已把缓存复制到 `C:\vcpkg\downloads`。
- 如果 vcpkg 仍尝试联网，检查缺失文件名是否在 `DryRun` 或还原校验中显示为 `Missing`。
- GLM、zlib、libpng、libjpeg-turbo 可参考 `AGENT.md` 中的 `gh.llkk.cc` 代理记录。
- OpenCV 主源码曾通过 `ghproxy.net` 下载成功。
- MSYS2 runtime 曾通过清华 TUNA 镜像下载成功。

### vcpkg triplet 不匹配

现象：

- CMake 找不到 OpenCV 或 GLM。
- 构建目录里出现非 `x64-windows` 的依赖路径。
- Release 可执行文件链接到错误架构的库。

处理：

- 本项目固定使用 `x64-windows`。
- `build.ps1` 已传入 `-DVCPKG_TARGET_TRIPLET=x64-windows`。
- 不要在同一个构建目录混用其他 triplet。
- 如已混用，删除新机器上的 `build-vs2019-x64` 后重新运行 `build.ps1`。
- 如设置过 `VCPKG_DEFAULT_TRIPLET`，确认它不是 `x86-windows` 或其他 triplet。
