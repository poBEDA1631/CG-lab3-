$ErrorActionPreference = "Stop"

# Locate Portable CMake
$cmakePath = "$PSScriptRoot/dependencies/cmake/cmake-3.28.1-windows-x86_64/bin/cmake.exe"

if (-not (Test-Path $cmakePath)) {
    Write-Error "CMake not found at $cmakePath. Please run setup_cmake.ps1 first."
}

Write-Host "1. Configuring..."
& $cmakePath -S . -B build

Write-Host "2. Building..."
& $cmakePath --build build --config Debug

Write-Host "3. Running..."
$exePath = "$PSScriptRoot/build/Debug/SolarSystem.exe"

if (Test-Path $exePath) {
    # Copy DLLs if needed (CMake post-build should handle glew32.dll, but let's be safe)
    if (-not (Test-Path "$PSScriptRoot/build/Debug/glew32.dll")) {
        Copy-Item "$PSScriptRoot/glew32.dll" -Destination "$PSScriptRoot/build/Debug/glew32.dll" -ErrorAction SilentlyContinue
    }
    
    # Run
    Start-Process $exePath -WorkingDirectory "$PSScriptRoot/build"
} else {
    Write-Error "Executable not found at $exePath"
}
