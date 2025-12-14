$ErrorActionPreference = "Stop"

$depDir = "$PSScriptRoot/dependencies"
$includeDir = "$depDir/include"
$libDir = "$depDir/lib"

# Create directories
New-Item -ItemType Directory -Force -Path $includeDir | Out-Null
New-Item -ItemType Directory -Force -Path $libDir | Out-Null

Write-Host "Downloading GLM..."
$glmZip = "$depDir/glm.zip"
Invoke-WebRequest -Uri "https://github.com/g-truc/glm/archive/refs/tags/0.9.9.8.zip" -OutFile $glmZip
Expand-Archive -Path $glmZip -DestinationPath "$depDir/temp_glm" -Force
# Move glm folder
if (Test-Path "$depDir/temp_glm/glm-0.9.9.8/glm") {
    Copy-Item -Path "$depDir/temp_glm/glm-0.9.9.8/glm" -Destination "$includeDir" -Recurse -Force
    Write-Host "GLM installed."
} else {
    Write-Error "Failed to extract GLM structure."
}
Remove-Item "$depDir/temp_glm" -Recurse -Force
Remove-Item $glmZip -Force

Write-Host "Downloading GLFW (Windows 64-bit)..."
$glfwZip = "$depDir/glfw.zip"
# Using 3.3.8 as it is very stable
Invoke-WebRequest -Uri "https://github.com/glfw/glfw/releases/download/3.3.8/glfw-3.3.8.bin.WIN64.zip" -OutFile $glfwZip
Expand-Archive -Path $glfwZip -DestinationPath "$depDir/temp_glfw" -Force

# Move Headers
if (Test-Path "$depDir/temp_glfw/glfw-3.3.8.bin.WIN64/include/GLFW") {
    Copy-Item -Path "$depDir/temp_glfw/glfw-3.3.8.bin.WIN64/include/GLFW" -Destination "$includeDir" -Recurse -Force
}

# Move Libs (detecting VS version is hard, defaulting to lib-vc2022 which works for VS2019/2022)
# If user uses MinGW, they might need the other libs, but let's assume MSVC for VS Code usually, or provide MinGW libs too?
# Let's copy lib-vc2022 as glfw3.lib
if (Test-Path "$depDir/temp_glfw/glfw-3.3.8.bin.WIN64/lib-vc2022/glfw3.lib") {
    Copy-Item -Path "$depDir/temp_glfw/glfw-3.3.8.bin.WIN64/lib-vc2022/glfw3.lib" -Destination "$libDir/glfw3.lib" -Force
    # Also copy glfw3.dll just in case they need dynamic linking later, though lib is usually static
}

Write-Host "GLFW installed."
Remove-Item "$depDir/temp_glfw" -Recurse -Force
Remove-Item $glfwZip -Force

Write-Host "--------------------------------------------------------"
Write-Host "AUTOMATION COMPLETE"
Write-Host "--------------------------------------------------------"
Write-Host "Creating 'glad' is the ONLY manual step remaining."
Write-Host "1. Go to https://glad.dav1d.de/"
Write-Host "2. Select C/C++, OpenGL, Version 3.3 (Core)"
Write-Host "3. Generate -> Download Zip"
Write-Host "4. Extract 'include/glad' and 'include/KHR' to: $includeDir"
Write-Host "5. Extract 'src/glad.c' to: $PSScriptRoot/src/"
