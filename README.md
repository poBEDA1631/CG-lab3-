# OpenGL Solar System (Lab 3)

This project implements a comprehensive 3D Solar System simulation using **OpenGL (Modern Core Profile)** and **C++**. It demonstrates key computer graphics concepts including matrix transformations, 3D camera systems, model loading, texturing, and multi-source lighting.

## implemented Features

### Core Requirements
-   **3D Camera**: A fully functional fly-camera (FPS style) allowing movement (WASD) and looking around (Mouse).
-   **Textures**: Textures are loaded and applied to 3D models using `stb_image`.
-   **Models**: Support for loading and rendering 3D models in both **.obj** and **.glb** (glTF 2.0) formats.
    -   *Main Entities*: Rooster Biker (Planets), Egg (Satellites), Turkey Leg (Moons).
-   **Transformation Matrices**: Hierarchical scene graph implementation.
    -   Objects orbit the central sun.
    -   Satellites orbit their parent planets (creating a complex hierarchy of motion).
-   **Lighting**: Multiple dynamic point light sources:
    -   **Sun**: Central warm/white light source at `(0,0,0)`.
    -   **Blue Star**: Distant bright blue light source at `(15,5,15)` with a visual marker.

### Optional Technologies
-   **Cubemap (Skybox)**: A seamless background space environment.
    -   Implemented a custom **Cubemap Loader** that slices a single "cross-layout" image (`pngegg.png`) into 6 individual GL textures.
    -   Correctly handles alpha channels (RGBA) and texture mapping coordinates.

## Controls

-   **W, A, S, D**: Move Camera (Forward, Left, Backward, Right)
-   **Mouse**: Look around (Pitch/Yaw)
-   **Scroll**: Zoom (Adjust FOV)
-   **ESC**: Close Application

## Project Structure

-   `src/`: C++ Source code (`main.cpp`, `Camera.h`, `Model.h`, `Mesh.h`).
-   `shaders/`: GLSL Shader files (`vertex_core.glsl`, `fragment_core.glsl`, etc.).
-   `obj/`: 3D Models (`.glb`, `.obj`) and Texture assets.
-   `dependencies/`: External libraries (GLFW, GLEW, GLM, etc.).

## Build and Run

The project uses **CMake**. A helper PowerShell script is provided to automate the build process.

### Windows (PowerShell)
Simply run the following command in the project root:
```powershell
.\build_and_run.ps1
```
This script will:
1.  Configure the project with CMake.
2.  Build the executable in `Debug` mode.
3.  Automatically launch the application.

## Dependencies

-   **GLEW**: OpenGL Extension Wrangler.
-   **GLFW**: Window management and input.
-   **GLM**: OpenGL Mathematics library.
-   **TinyGLTF**: Loading `.glb`/`.gltf` models.
-   **TinyOBJLoader**: Loading `.obj` models.
-   **stb_image**: Image loading for textures.
