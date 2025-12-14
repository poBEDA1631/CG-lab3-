$ErrorActionPreference = "Stop"

$depDir = "$PSScriptRoot/dependencies"
$cmakeDir = "$depDir/cmake"
$cmakeZip = "$depDir/cmake.zip"

Write-Host "CMake not found globally. Downloading portable CMake..."
New-Item -ItemType Directory -Force -Path $cmakeDir | Out-Null

# URL for CMake 3.28.1
$url = "https://github.com/Kitware/CMake/releases/download/v3.28.1/cmake-3.28.1-windows-x86_64.zip"

Invoke-WebRequest -Uri $url -OutFile $cmakeZip
Write-Host "Extracting CMake..."
Expand-Archive -Path $cmakeZip -DestinationPath $cmakeDir -Force

# Find the bin folder (it will be inside a subfolder like cmake-3.28.1-windows-x86_64)
$extractedRoot = Get-ChildItem -Path $cmakeDir | Select-Object -First 1
$cmakeBin = "$cmakeDir/$($extractedRoot.Name)/bin"

Write-Host "CMake installed to: $cmakeBin"
Write-Host "Adding to PATH for this session..."
$env:Path += ";$cmakeBin"

Write-Host "Verifying CMake..."
& "$cmakeBin/cmake" --version

Write-Host "------------------------------------------------"
Write-Host "You can now run build commands in THIS output terminal."
Write-Host "If you close this terminal, you will need to add '$cmakeBin' to your PATH manually or run this script again."
Write-Host "------------------------------------------------"

# Attempt to configure immediately to succeed
Write-Host "Running configuration step..."
& "$cmakeBin/cmake" -S . -B build
