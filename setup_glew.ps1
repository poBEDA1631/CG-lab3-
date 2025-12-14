$ErrorActionPreference = "Stop"

$depDir = "$PSScriptRoot/dependencies"
$includeDir = "$depDir/include"
$libDir = "$depDir/lib"

# Create directories if not exist
New-Item -ItemType Directory -Force -Path "$includeDir/GL" | Out-Null
New-Item -ItemType Directory -Force -Path $libDir | Out-Null

Write-Host "Downloading GLEW 2.2.0..."
$glewZip = "$depDir/glew.zip"
Invoke-WebRequest -Uri "https://github.com/nigels-com/glew/releases/download/glew-2.2.0/glew-2.2.0-win32.zip" -OutFile $glewZip
Expand-Archive -Path $glewZip -DestinationPath "$depDir/temp_glew" -Force

# Move Headers
if (Test-Path "$depDir/temp_glew/glew-2.2.0/include/GL") {
    Copy-Item -Path "$depDir/temp_glew/glew-2.2.0/include/GL/*" -Destination "$includeDir/GL" -Force
    Write-Host "GLEW Headers installed."
}

# Move Libs (x64 Release)
if (Test-Path "$depDir/temp_glew/glew-2.2.0/lib/Release/x64/glew32s.lib") {
    # Using Static lib usually avoids DLL hell, but requires defining GLEW_STATIC
    # Let's use dynamic for simplicity with VS, or static. 
    # Let's copy both.
    Copy-Item -Path "$depDir/temp_glew/glew-2.2.0/lib/Release/x64/glew32.lib" -Destination "$libDir/glew32.lib" -Force
    Copy-Item -Path "$depDir/temp_glew/glew-2.2.0/lib/Release/x64/glew32s.lib" -Destination "$libDir/glew32s.lib" -Force
    
    # Also grab the DLL and put it in project root so it runs
    Copy-Item -Path "$depDir/temp_glew/glew-2.2.0/bin/Release/x64/glew32.dll" -Destination "$PSScriptRoot/glew32.dll" -Force
    
    Write-Host "GLEW Libs installed."
}

Remove-Item "$depDir/temp_glew" -Recurse -Force
Remove-Item $glewZip -Force
Write-Host "GLEW setup complete."
