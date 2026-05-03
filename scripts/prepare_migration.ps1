param(
    [switch]$DryRun
)

$ErrorActionPreference = "Stop"

$ProjectRoot = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot "..")).ProviderPath
$DownloadsRoot = "C:\vcpkg\downloads"
$BundlePath = Join-Path $ProjectRoot "migration_bundle.zip"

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

function Get-RelativePath {
    param(
        [string]$BasePath,
        [string]$FullPath
    )

    $baseFull = [System.IO.Path]::GetFullPath($BasePath)
    if (-not $baseFull.EndsWith([System.IO.Path]::DirectorySeparatorChar)) {
        $baseFull = $baseFull + [System.IO.Path]::DirectorySeparatorChar
    }

    $fileFull = [System.IO.Path]::GetFullPath($FullPath)
    $baseUri = New-Object System.Uri($baseFull)
    $fileUri = New-Object System.Uri($fileFull)
    $relative = $baseUri.MakeRelativeUri($fileUri).ToString()
    return ([System.Uri]::UnescapeDataString($relative) -replace "/", "\")
}

function Test-ProjectFileIncluded {
    param(
        [string]$RelativePath
    )

    $rel = $RelativePath -replace "/", "\"
    $parts = $rel -split "\\"
    $first = $parts[0]
    $leaf = Split-Path -Leaf $rel

    if ($first -like "build*") {
        return $false
    }

    if ($first -ieq ".vs") {
        return $false
    }

    if ($rel -ieq "migration_bundle.zip") {
        return $false
    }

    if ($first -ieq "output") {
        $extension = [System.IO.Path]::GetExtension($leaf)
        if (($extension -ieq ".avi") -and ($leaf -ine "demo_marker.avi")) {
            return $false
        }
    }

    return $true
}

Write-Host "Project root: $ProjectRoot"
Write-Host "vcpkg downloads: $DownloadsRoot"
Write-Host ""
Write-Host "Checking vcpkg download cache manifest..."

$cacheRows = @()
$hasCacheProblem = $false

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
        $hasCacheProblem = $true
    }

    $cacheRows += [pscustomobject]@{
        Name = $item.Name
        ExpectedBytes = $item.Bytes
        ActualBytes = $actualBytes
        Status = $status
    }
}

$cacheRows | Format-Table -AutoSize

$projectFiles = @()
Get-ChildItem -LiteralPath $ProjectRoot -Recurse -File -Force | ForEach-Object {
    $relative = Get-RelativePath -BasePath $ProjectRoot -FullPath $_.FullName
    if (Test-ProjectFileIncluded -RelativePath $relative) {
        $entryName = $relative -replace "\\", "/"
        $projectFiles += [pscustomobject]@{
            Source = $_.FullName
            Entry = $entryName
            Bytes = $_.Length
        }
    }
}

$projectFiles = @($projectFiles | Sort-Object Entry)

Write-Host ""
Write-Host ("Project files selected for bundle: {0}" -f $projectFiles.Count)

if ($DryRun) {
    Write-Host ""
    Write-Host "DryRun requested; no zip will be created."
    Write-Host ""
    Write-Host "vcpkg cache entries that would be stored under .migration/vcpkg_downloads/:"
    $cacheRows | Select-Object Name,ExpectedBytes,ActualBytes,Status | Format-Table -AutoSize
    Write-Host ""
    Write-Host "Project entries that would be stored at zip root:"
    $projectFiles | Select-Object Entry,Bytes | Format-Table -AutoSize
    if ($hasCacheProblem) {
        Write-Warning "Fix missing or mismatched vcpkg cache files before creating the final bundle."
    }
    return
}

if ($hasCacheProblem) {
    throw "Cannot create migration bundle until every vcpkg cache file is present with the expected size."
}

Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem

if (Test-Path -LiteralPath $BundlePath -PathType Leaf) {
    Remove-Item -LiteralPath $BundlePath -Force
}

Write-Host ""
Write-Host "Creating bundle: $BundlePath"

$zip = [System.IO.Compression.ZipFile]::Open($BundlePath, [System.IO.Compression.ZipArchiveMode]::Create)
try {
    foreach ($item in $CacheManifest) {
        $source = Join-Path $DownloadsRoot $item.Name
        $entry = ".migration/vcpkg_downloads/$($item.Name)"
        [System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile(
            $zip,
            $source,
            $entry,
            [System.IO.Compression.CompressionLevel]::Optimal
        ) | Out-Null
    }

    foreach ($file in $projectFiles) {
        [System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile(
            $zip,
            $file.Source,
            $file.Entry,
            [System.IO.Compression.CompressionLevel]::Optimal
        ) | Out-Null
    }
} finally {
    $zip.Dispose()
}

$bundleItem = Get-Item -LiteralPath $BundlePath
$bundleHash = Get-FileHash -LiteralPath $BundlePath -Algorithm SHA256

Write-Host ""
Write-Host ("Bundle bytes: {0}" -f $bundleItem.Length)
Write-Host ("SHA256: {0}" -f $bundleHash.Hash)
Write-Host "Keep this SHA256 with the copied migration_bundle.zip for verification on the new machine."
