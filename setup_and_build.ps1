<#
.SYNOPSIS
    Downloads SDL2 and SDL2_ttf development libraries for Windows (x64),
    then builds the Chess Engine project.

.DESCRIPTION
    Run this script once to set up all dependencies and compile the project.
    Requirements:
      - CMake >= 3.16   (https://cmake.org/download/)
      - A C++17 compiler (MSVC via Visual Studio Build Tools, or MinGW/GCC)
      - PowerShell 5+

.EXAMPLE
    .\setup_and_build.ps1
#>

param(
    [string]$BuildType = "Release",
    [switch]$SkipDownload
)

$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $MyInvocation.MyCommand.Path

# ── SDL2 versions ────────────────────────────────────────────────────────────
$SDL2_VERSION     = "2.30.3"
$SDL2_TTF_VERSION = "2.22.0"

$SDL2_URL     = "https://github.com/libsdl-org/SDL/releases/download/release-$SDL2_VERSION/SDL2-devel-$SDL2_VERSION-VC.zip"
$SDL2_TTF_URL = "https://github.com/libsdl-org/SDL_ttf/releases/download/release-$SDL2_TTF_VERSION/SDL2_ttf-devel-$SDL2_TTF_VERSION-VC.zip"

$DepsDir  = Join-Path $Root "deps"
$SDL2Dir  = Join-Path $DepsDir "SDL2"
$TTFDir   = Join-Path $DepsDir "SDL2_ttf"
$BuildDir = Join-Path $Root "build"

function Download-And-Extract($url, $destFolder, $label) {
    $zip = Join-Path $DepsDir "$label.zip"
    Write-Host "[*] Downloading $label..." -ForegroundColor Cyan
    Invoke-WebRequest -Uri $url -OutFile $zip -UseBasicParsing
    Write-Host "[*] Extracting $label..." -ForegroundColor Cyan
    $tmp = Join-Path $DepsDir "${label}_tmp"
    Expand-Archive -Path $zip -DestinationPath $tmp -Force
    # The zip contains a single top-level folder — move its contents
    $inner = Get-ChildItem $tmp -Directory | Select-Object -First 1
    if ($inner) {
        if (Test-Path $destFolder) { Remove-Item $destFolder -Recurse -Force }
        Move-Item $inner.FullName $destFolder
    }
    Remove-Item $tmp  -Recurse -Force -ErrorAction SilentlyContinue
    Remove-Item $zip  -Force         -ErrorAction SilentlyContinue
    Write-Host "[+] $label ready at $destFolder" -ForegroundColor Green
}

# ── Create dirs ──────────────────────────────────────────────────────────────
New-Item -ItemType Directory -Force -Path $DepsDir  | Out-Null
New-Item -ItemType Directory -Force -Path $BuildDir | Out-Null

# ── Download SDL2 ─────────────────────────────────────────────────────────────
if (-not $SkipDownload) {
    if (-not (Test-Path (Join-Path $SDL2Dir "include"))) {
        Download-And-Extract $SDL2_URL $SDL2Dir "SDL2"
    } else {
        Write-Host "[=] SDL2 already present, skipping download." -ForegroundColor Yellow
    }

    if (-not (Test-Path (Join-Path $TTFDir "include"))) {
        Download-And-Extract $SDL2_TTF_URL $TTFDir "SDL2_ttf"
    } else {
        Write-Host "[=] SDL2_ttf already present, skipping download." -ForegroundColor Yellow
    }
}

# ── Also download freetype DLL (bundled with SDL2_ttf package on VC builds) ─
# (It's already in SDL2_ttf\lib\x64\ as freetype.dll in newer releases)

# ── Configure with CMake ─────────────────────────────────────────────────────
Write-Host "`n[*] Configuring CMake ($BuildType)..." -ForegroundColor Cyan
$cmakeArgs = @(
    "-S", $Root,
    "-B", $BuildDir,
    "-DCMAKE_BUILD_TYPE=$BuildType",
    "-DSDL2_ROOT=$SDL2Dir",
    "-DSDL2_TTF_ROOT=$TTFDir"
)

# Prefer 64-bit generator on Windows
$vs = Get-Command "msbuild" -ErrorAction SilentlyContinue
if ($vs) {
    $cmakeArgs += @("-G", "Visual Studio 17 2022", "-A", "x64")
}

& cmake @cmakeArgs
if ($LASTEXITCODE -ne 0) {
    Write-Host "[-] CMake configure failed!" -ForegroundColor Red; exit 1
}

# ── Build ─────────────────────────────────────────────────────────────────────
Write-Host "`n[*] Building..." -ForegroundColor Cyan
& cmake --build $BuildDir --config $BuildType --parallel
if ($LASTEXITCODE -ne 0) {
    Write-Host "[-] Build failed!" -ForegroundColor Red; exit 1
}

# ── Copy DLLs if not already handled by CMake POST_BUILD ─────────────────────
$exeDir = Join-Path $BuildDir $BuildType
if (-not (Test-Path $exeDir)) { $exeDir = $BuildDir }

$dlls = @(
    (Join-Path $SDL2Dir "lib\x64\SDL2.dll"),
    (Join-Path $TTFDir  "lib\x64\SDL2_ttf.dll")
)
# freetype might be a separate DLL in newer TTF packages
$ft = Join-Path $TTFDir "lib\x64\freetype.dll"
if (Test-Path $ft) { $dlls += $ft }

foreach ($dll in $dlls) {
    if (Test-Path $dll) {
        Write-Host "  Copying $dll -> $exeDir" -ForegroundColor DarkGray
        Copy-Item $dll $exeDir -Force
    }
}

# Copy assets
$assetsDir = Join-Path $Root "assets"
if (Test-Path $assetsDir) {
    Copy-Item $assetsDir $exeDir -Recurse -Force
}

Write-Host "`n[+] Build complete!" -ForegroundColor Green
Write-Host "    Executable: $(Join-Path $exeDir 'ChessEngine.exe')" -ForegroundColor Green
Write-Host "`n    Run: .\build\$BuildType\ChessEngine.exe" -ForegroundColor White
