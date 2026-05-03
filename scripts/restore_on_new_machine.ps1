param(
    [string]$BundlePath = "",
    [string]$VcpkgRoot = "C:\vcpkg"
)

$ErrorActionPreference = "Stop"

$ProjectRoot = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot "..")).ProviderPath
if (-not $BundlePath -or $BundlePath.Trim().Length -eq 0) {
    $BundlePath = Join-Path $ProjectRoot "migration_bundle.zip"
} elseif (-not [System.IO.Path]::IsPathRooted($BundlePath)) {
    $BundlePath = Join-Path $ProjectRoot $BundlePath
}

$CacheManifest = @(
    [pscustomobject]@{ Name = "PowerShell-7.5.4-win-x64.zip"; Bytes = [int64]115200099 },
    [pscustomobject]@{ Name = "7z2600-x64.7z.exe"; Bytes = [int64]1655627 },
    [pscustomobject]@{ Name = "a30f8a21-7zr.exe"; Bytes = [int64]601088 },
    [pscustomobject]@{ Name = "ninja-win-1.13.2.zip"; Bytes = [int64]291570 },
    [pscustomobject]@{ Name = "g-truc-glm-1.0.3.tar.gz"; Bytes = [int64]4597748 },
    [pscustomobject]@{ Name = "madler-zlib-v1.3.2.tar.gz"; Bytes = [int64]1566911 },
    [pscustomobject]@{ Name = "pnggroup-libpng-v1.6.58.tar.gz"; Bytes = [int64]1592190 },
    [pscustomobject]@{ Name = "libjpeg-turbo-libjpeg-turbo-3.1.4.1.tar.gz"; Bytes = [int64]2528617 },
    [pscustomobject]@{ Name = "468de9b36740b3355f0d5cd8be2ce28b340df120.patch"; Bytes = [int64]2312 },
    [pscustomobject]@{ Name = "opencv4-support-cuda-13-f0888a10e8266b2202d930c6974433a421e6f9a7.diff"; Bytes = [int64]4892 },
    [pscustomobject]@{ Name = "opencv-opencv-4.12.0.tar.gz"; Bytes = [int64]95254890 },
    [pscustomobject]@{ Name = "msys2-mingw-w64-x86_64-pkgconf-1~2.5.1-1-any.pkg.tar.zst"; Bytes = [int64]102496 },
    [pscustomobject]@{ Name = "msys2-msys2-runtime-3.6.5-1-x86_64.pkg.tar.zst"; Bytes = [int64]1987651 },
    [pscustomobject]@{ Name = "nasm-3.01-win64.zip"; Bytes = [int64]594502 }
)

function New-CheckResult {
    param(
        [bool]$Ok,
        [string]$Detail
    )

    return [pscustomobject]@{
        Ok = $Ok
        Detail = $Detail
    }
}

function Write-CheckResult {
    param(
        [string]$Name,
        [object]$Result
    )

    if ($Result.Ok) {
        Write-Host ("[OK] {0}: {1}" -f $Name, $Result.Detail)
    } else {
        Write-Warning ("[WARN] {0}: {1}" -f $Name, $Result.Detail)
    }
}

function Test-VS2019BuildTools {
    $programFilesX86 = ${env:ProgramFiles(x86)}
    if (-not $programFilesX86) {
        $programFilesX86 = "C:\Program Files (x86)"
    }

    $vswhere = Join-Path $programFilesX86 "Microsoft Visual Studio\Installer\vswhere.exe"
    $vsPath = $null

    if (Test-Path -LiteralPath $vswhere -PathType Leaf) {
        $vsPath = & $vswhere -version "[16.0,17.0)" -products Microsoft.VisualStudio.Product.BuildTools -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath 2>$null | Select-Object -First 1
        if (-not $vsPath) {
            $vsPath = & $vswhere -version "[16.0,17.0)" -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath 2>$null | Select-Object -First 1
        }
    }

    if ($vsPath) {
        return New-CheckResult -Ok $true -Detail $vsPath
    }

    $commonBuildTools = "C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools"
    $vcvars = Join-Path $commonBuildTools "VC\Auxiliary\Build\vcvarsall.bat"
    if (Test-Path -LiteralPath $vcvars -PathType Leaf) {
        return New-CheckResult -Ok $true -Detail $commonBuildTools
    }

    return New-CheckResult -Ok $false -Detail "VS2019 Build Tools with C++ workload was not found."
}

function Test-WindowsSdk {
    $minSdk = [version]"10.0.19041.0"
    $roots = @()
    $keys = @(
        "HKLM:\SOFTWARE\Microsoft\Windows Kits\Installed Roots",
        "HKLM:\SOFTWARE\WOW6432Node\Microsoft\Windows Kits\Installed Roots"
    )

    foreach ($key in $keys) {
        $item = Get-ItemProperty -LiteralPath $key -ErrorAction SilentlyContinue
        if ($item -and $item.KitsRoot10) {
            $roots += $item.KitsRoot10
        }
    }

    $versions = @()
    foreach ($root in ($roots | Select-Object -Unique)) {
        $includePath = Join-Path $root "Include"
        if (Test-Path -LiteralPath $includePath -PathType Container) {
            Get-ChildItem -LiteralPath $includePath -Directory -ErrorAction SilentlyContinue | ForEach-Object {
                if ($_.Name -match "^\d+\.\d+\.\d+\.\d+$") {
                    try {
                        $versions += [version]$_.Name
                    } catch {
                    }
                }
            }
        }
    }

    if ($versions.Count -eq 0) {
        return New-CheckResult -Ok $false -Detail "Windows 10 SDK was not found."
    }

    $best = $versions | Sort-Object -Descending | Select-Object -First 1
    if ($best -ge $minSdk) {
        return New-CheckResult -Ok $true -Detail ("best installed SDK {0}" -f $best.ToString())
    }

    return New-CheckResult -Ok $false -Detail ("best installed SDK {0}; need 10.0.19041.0 or newer" -f $best.ToString())
}

function Test-CMake {
    $cmd = Get-Command cmake -ErrorAction SilentlyContinue
    if (-not $cmd) {
        return New-CheckResult -Ok $false -Detail "cmake was not found in PATH."
    }

    $line = & $cmd.Source --version 2>$null | Select-Object -First 1
    if ($line -match "version\s+([0-9.]+)") {
        return New-CheckResult -Ok $true -Detail ("{0} ({1})" -f $Matches[1], $cmd.Source)
    }

    return New-CheckResult -Ok $true -Detail $cmd.Source
}

function Test-PowerShell7 {
    if ($PSVersionTable.PSVersion.Major -ge 7) {
        return New-CheckResult -Ok $true -Detail ("current shell {0}" -f $PSVersionTable.PSVersion.ToString())
    }

    $cmd = Get-Command pwsh -ErrorAction SilentlyContinue
    if (-not $cmd) {
        return New-CheckResult -Ok $false -Detail "pwsh was not found in PATH."
    }

    $versionText = & $cmd.Source -NoLogo -NoProfile -Command '$PSVersionTable.PSVersion.ToString()' 2>$null | Select-Object -First 1
    try {
        $version = [version]$versionText
        if ($version.Major -ge 7) {
            return New-CheckResult -Ok $true -Detail ("{0} ({1})" -f $version.ToString(), $cmd.Source)
        }
    } catch {
    }

    return New-CheckResult -Ok $false -Detail ("pwsh exists but version could not be confirmed as 7+: {0}" -f $cmd.Source)
}

function Write-ReproCommands {
    Write-Host ""
    Write-Host "Standard reproduction commands:"
    Write-Host ('cd "{0}"' -f $ProjectRoot)
    Write-Host ('$env:VCPKG_ROOT = "{0}"' -f $VcpkgRoot)
    Write-Host 'powershell -NoProfile -ExecutionPolicy Bypass -File .\build.ps1'
    Write-Host 'powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\check_shader_compliance.ps1'
    Write-Host '.\build-vs2019-x64\Release\ar_ar.exe --video output\demo_marker.avi --debug'
}

Write-Host "Project root: $ProjectRoot"
Write-Host "Bundle path: $BundlePath"
Write-Host ""
Write-Host "Checking target machine prerequisites..."
Write-CheckResult -Name "VS2019 Build Tools" -Result (Test-VS2019BuildTools)
Write-CheckResult -Name "Windows SDK 10.0.19041+" -Result (Test-WindowsSdk)
Write-CheckResult -Name "CMake" -Result (Test-CMake)
Write-CheckResult -Name "PowerShell 7+" -Result (Test-PowerShell7)

if (-not (Test-Path -LiteralPath $VcpkgRoot -PathType Container)) {
    Write-Warning "$VcpkgRoot does not exist. Install vcpkg manually before restoring the cache."
    Write-Host ""
    Write-Host "Suggested vcpkg setup commands:"
    Write-Host ("git clone https://github.com/microsoft/vcpkg.git {0}" -f $VcpkgRoot)
    Write-Host ("{0}" -f (Join-Path $VcpkgRoot "bootstrap-vcpkg.bat"))
    Write-ReproCommands
    exit 1
}

$toolchain = Join-Path $VcpkgRoot "scripts\buildsystems\vcpkg.cmake"
if (-not (Test-Path -LiteralPath $toolchain -PathType Leaf)) {
    Write-Warning "vcpkg exists, but the toolchain file was not found: $toolchain"
}

if (-not (Test-Path -LiteralPath $BundlePath -PathType Leaf)) {
    Write-Error "Bundle not found. Copy migration_bundle.zip here or pass -BundlePath with its full path."
}

$DownloadsRoot = Join-Path $VcpkgRoot "downloads"
if (-not (Test-Path -LiteralPath $DownloadsRoot -PathType Container)) {
    New-Item -ItemType Directory -Path $DownloadsRoot | Out-Null
}

Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem

Write-Host ""
Write-Host "Restoring vcpkg download cache from migration_bundle.zip..."

$zip = [System.IO.Compression.ZipFile]::OpenRead($BundlePath)
try {
    foreach ($item in $CacheManifest) {
        $entryName = ".migration/vcpkg_downloads/$($item.Name)"
        $entry = $zip.GetEntry($entryName)
        if (-not $entry) {
            throw "Missing cache entry in bundle: $entryName"
        }

        $destination = Join-Path $DownloadsRoot $item.Name
        if (Test-Path -LiteralPath $destination -PathType Leaf) {
            Remove-Item -LiteralPath $destination -Force
        }

        [System.IO.Compression.ZipFileExtensions]::ExtractToFile($entry, $destination)
    }
} finally {
    $zip.Dispose()
}

$rows = @()
$hasProblem = $false
foreach ($item in $CacheManifest) {
    $path = Join-Path $DownloadsRoot $item.Name
    $actualBytes = $null
    $status = "Missing"

    if (Test-Path -LiteralPath $path -PathType Leaf) {
        $actualBytes = (Get-Item -LiteralPath $path).Length
        if ([int64]$actualBytes -eq [int64]$item.Bytes) {
            $status = "OK"
        } else {
            $status = "SizeMismatch"
        }
    }

    if ($status -ne "OK") {
        $hasProblem = $true
    }

    $rows += [pscustomobject]@{
        Name = $item.Name
        ExpectedBytes = $item.Bytes
        ActualBytes = $actualBytes
        Status = $status
    }
}

Write-Host ""
Write-Host "Restored cache verification:"
$rows | Format-Table -AutoSize

if ($hasProblem) {
    throw "Restored cache has missing or size-mismatched files."
}

Write-ReproCommands
