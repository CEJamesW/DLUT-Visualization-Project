$ErrorActionPreference = "Stop"

# Python installs can place Scripts\reg.py before System32 in PATH. Several
# Windows build tools call `reg`; force the real registry utility to win.
$env:Path = "C:\Windows\System32;C:\Windows;$env:Path"
$env:PATHEXT = (($env:PATHEXT -split ";") | Where-Object { $_ -notin @(".PY", ".PYW") }) -join ";"

$internetSettings = Get-ItemProperty "HKCU:\Software\Microsoft\Windows\CurrentVersion\Internet Settings" -ErrorAction SilentlyContinue
if ($internetSettings -and $internetSettings.ProxyEnable -eq 1 -and $internetSettings.ProxyServer) {
    $proxy = $internetSettings.ProxyServer
    if ($proxy -notmatch "^[a-zA-Z]+://") {
        $proxy = "http://$proxy"
    }
    $env:HTTP_PROXY = $proxy
    $env:HTTPS_PROXY = $proxy
}

$cmake = Get-Command cmake -ErrorAction SilentlyContinue
if (-not $cmake) {
    Write-Error "cmake was not found in PATH. Install CMake first, then rerun this script."
}

$vcpkgRoot = $env:VCPKG_ROOT
if (-not $vcpkgRoot) {
    $commonRoots = @("C:\vcpkg", "D:\vcpkg", "$env:USERPROFILE\vcpkg")
    foreach ($root in $commonRoots) {
        if (Test-Path (Join-Path $root "scripts\buildsystems\vcpkg.cmake")) {
            $vcpkgRoot = $root
            break
        }
    }
}

if (-not $vcpkgRoot) {
    Write-Error "vcpkg was not found. Set VCPKG_ROOT or install vcpkg to C:\vcpkg."
}

$toolchain = Join-Path $vcpkgRoot "scripts\buildsystems\vcpkg.cmake"
if (-not (Test-Path $toolchain)) {
    Write-Error "vcpkg toolchain file not found: $toolchain"
}

cmake -S . -B build-vs2019-x64 `
    -G "Visual Studio 16 2019" -A x64 `
    -DCMAKE_TOOLCHAIN_FILE="$toolchain" `
    -DVCPKG_TARGET_TRIPLET=x64-windows
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

cmake --build build-vs2019-x64 --config Release --parallel
