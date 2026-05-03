$ErrorActionPreference = "Stop"

$forbidden = @(
    "glBegin",
    "glEnd",
    "glMatrixMode",
    "glLoadIdentity",
    "glTranslatef",
    "glRotatef",
    "glScalef",
    "GL_MODELVIEW",
    "GL_PROJECTION"
)

$files = Get-ChildItem -Path src,shaders -Recurse -File
$failed = $false

foreach ($pattern in $forbidden) {
    $matches = $files | Select-String -Pattern $pattern -SimpleMatch
    if ($matches) {
        $failed = $true
        Write-Host "Forbidden fixed-function OpenGL pattern found: $pattern" -ForegroundColor Red
        $matches | ForEach-Object {
            Write-Host "  $($_.Path):$($_.LineNumber): $($_.Line.Trim())"
        }
    }
}

if ($failed) {
    exit 1
}

Write-Host "Shader compliance check passed." -ForegroundColor Green
