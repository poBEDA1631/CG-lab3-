cmake_minimum_required(VERSION 3.10)
project(SolarSystemLab)

set(CMAKE_CXX_STANDARD 17)

# Setup dependencies locations (Change these if your libs are elsewhere)
# Assuming standard installation or local 'dependencies' folder
# Add preprocessor definition so that included windef.h (via tiny_gltf) doesn't define min/max macros
add_definitions(-DNOMINMAX -DTINYGLTF_NO_STB_IMAGE_WRITE)

include_directories(dependencies/include)
link_directories(dependencies/lib)

# find_package(glfw3 3.3 REQUIRED) - disabled, we use local manual linking
# Since we manually downloaded libs, we just link them directly
include_directories(dependencies/include)
include_directories(dependencies/include/nlohmann)
link_directories(dependencies/lib)
list(APPEND CMAKE_PREFIX_PATH "${CMAKE_SOURCE_DIR}/dependencies")

add_executable(SolarSystem src/main.cpp src/tiny_gltf_impl.cpp src/tiny_obj_loader_impl.cpp)

# Link GLEW and GLFW
target_link_libraries(SolarSystem 
    glfw3 
    glew32
    opengl32
)

# Copy glew32.dll to the executable directory so it runs from terminal
add_custom_command(TARGET SolarSystem POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
    "${CMAKE_SOURCE_DIR}/glew32.dll"
    "$<TARGET_FILE_DIR:SolarSystem>"
)
# On Linux need also: dl, pthread, etc.
if(UNIX)
    target_link_libraries(SolarSystem dl pthread X11 Xrandr Xi)
endif()
