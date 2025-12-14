# Solar System OpenGL Lab

This project implements a 3D Solar System simulation using **OpenGL** and **C++**.

## Requirements

You need the following libraries installed or available in your include path:
1.  **GLFW** (Windowing)
2.  **GLEW**
3.  **GLM** (Mathematics)
4.  **stb_image** (Included implementation in `src/stb_image_impl.cpp`, but you need `stb_image.h`)

## Setup Instructions

### 2. Textures
The application expects textures in the `textures/` folder.
Please add the following images (or similar naming):
- `textures/sun.jpg`
- `textures/earth.jpg`
- `textures/moon.jpg`
- `textures/mars.jpg`

And Skybox textures in `textures/skybox/`:
- `right.jpg`, `left.jpg`, `top.jpg`, `bottom.jpg`, `front.jpg`, `back.jpg`

### 3. Build with CMake
Ensure you have CMake installed.
```bash
mkdir build
cd build
cmake ..
cmake --build .
```

### 4. Run
Run the generated executable `SolarSystem` from the build directory. Ensure it can find the `shaders` and `textures` (you might need to copy them to build folder or run from project root).

## Controls
- **WASD**: Move Camera
- **Mouse**: Look around
- **Scroll**: Zoom
- **ESC**: Exit
