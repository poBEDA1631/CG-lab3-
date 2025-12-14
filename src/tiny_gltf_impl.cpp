#define TINYGLTF_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
// #define STB_IMAGE_WRITE_IMPLEMENTATION
// Define these to avoid tinygltf including stb headers again if we wanted to enforce order, 
// but tinygltf usually includes them inside the implementation block check.
// However, since we are defining STB_IMAGE_IMPLEMENTATION here, we are providing the implementation for the whole project.

#include "tiny_gltf.h"
