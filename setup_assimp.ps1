$ErrorActionPreference = "Stop"

$depDir = "$PSScriptRoot/dependencies"
$assimpDir = "$depDir/assimp_src"
$installDir = "$depDir" # install directly to dependencies/include and dependencies/lib

# Check if we have cmake
$cmakePath = "$PSScriptRoot/dependencies/cmake/cmake-3.28.1-windows-x86_64/bin/cmake.exe"
if (-not (Test-Path $cmakePath)) {
    # Fallback to global cmake or error
    $cmakePath = "cmake"
}

Write-Host "Downloading Assimp Source (v5.3.1)..."
$zip = "$depDir/assimp.zip"
# Using 5.3.1
Invoke-WebRequest -Uri "https://github.com/assimp/assimp/archive/refs/tags/v5.3.1.zip" -OutFile $zip

Write-Host "Extracting..."
Expand-Archive -Path $zip -DestinationPath "$depDir" -Force
$srcDir = "$depDir/assimp-5.3.1"

if (-not (Test-Path $srcDir)) {
    Write-Error "Failed to extract assimp"
}

Write-Host "Configuring Assimp (this may take a minute)..."
# We build only the library, valid for Release
# -DASSIMP_BUILD_TESTS=OFF -DASSIMP_BUILD_ASSIMP_TOOLS=OFF -DBUILD_SHARED_LIBS=ON
$buildDir = "$srcDir/build"
New-Item -ItemType Directory -Force -Path $buildDir | Out-Null

& $cmakePath -S $srcDir -B $buildDir `
    -DASSIMP_BUILD_TESTS=OFF `
    -DASSIMP_BUILD_ASSIMP_TOOLS=OFF `
    -DASSIMP_BUILD_ZLIB=ON `
    -DCMAKE_INSTALL_PREFIX="$installDir"

Write-Host "Building Assimp (this WILL take several minutes, please wait)..."
& $cmakePath --build $buildDir --config Release --parallel 4

Write-Host "Installing Assimp..."
& $cmakePath --install $buildDir --config Release

Write-Host "Cleaning up source..."
Remove-Item $srcDir -Recurse -Force
Remove-Item $zip -Force

# Verify
if (Test-Path "$installDir/lib/assimp.lib") {
    Write-Host "Assimp installed successfully."
    # Copy DLL to root
    $dllSource = "$installDir/bin/assimp-vc143-mt.dll" 
    # The dll name might vary depending on compiler detection, we search for it
    $dll = Get-ChildItem "$installDir/bin" -Filter "assimp*.dll" | Select-Object -First 1
    if ($dll) {
        Copy-Item $dll.FullName -Destination "$PSScriptRoot" -Force
        Write-Host "Copied $($dll.Name) to project root."
    }
} else {
    Write-Warning "Could not find installed assimp.lib. Check output."
}
