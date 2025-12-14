#ifndef MODEL_H
#define MODEL_H

#include <GL/glew.h> 
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "stb_image.h"

// Define implementation in one .cpp or just make it inline via macro?
// Usually header only libs need IMPLEMENTATION macro in one file.
// We will assume define TINYOBJLOADER_IMPLEMENTATION is in main.cpp or we put it here guarded.
// But tiny_obj_loader does not use the STB style always, wait. 
// Standard tiny_obj_loader.h has implementation inside if TINYOBJLOADER_IMPLEMENTATION is defined.
// To be safe, we will put the implementation in this header but guarded to be included once or just assume user includes it properly.
// Easier: create src/tiny_obj_loader_impl.cpp.
#include "tiny_gltf.h"
#include "tiny_obj_loader.h"
#include "Mesh.h"
#include "Shader.h"

#include <string>
#include <fstream>
#include <sstream>
#include <iostream>
#include <map>
#include <vector>

using namespace std;

unsigned int TextureFromFile(const char *path, const string &directory);
unsigned int TextureFromTinyGLTFImage(const tinygltf::Image &image);

class Model 
{
public:
    vector<Texture> textures_loaded; 
    vector<Mesh>    meshes;
    string directory;
    bool gammaCorrection;

    Model(string const &path, bool gamma = false) : gammaCorrection(gamma)
    {
        loadModel(path);
    }

    void Draw(Shader &shader)
    {
        for(unsigned int i = 0; i < meshes.size(); i++)
            meshes[i].Draw(shader);
    }
    
private:
    void loadModel(string const &path)
    {
        string ext = path.substr(path.find_last_of(".") + 1);
        if (ext == "glb" || ext == "gltf") {
            loadGLTF(path);
        } else {
            loadOBJ(path);
        }
    }

    void loadOBJ(string const &path) {
        // ... (Existing OBJ loading logic, moved here)
        // Copy existing implementation of loadModel content here
        tinyobj::ObjReaderConfig reader_config;
        
        // Handle both forward and backward slashes for directory extraction
        size_t lastSlash = path.find_last_of("/\\");
        string dirPath;
        if (lastSlash != string::npos) {
            dirPath = path.substr(0, lastSlash + 1);
        } else {
             dirPath = "./";
        }
        
        reader_config.mtl_search_path = dirPath; 
        
        tinyobj::ObjReader reader;

        if (!reader.ParseFromFile(path, reader_config)) {
            if (!reader.Error().empty()) {
                cerr << "TinyObjReader Error: " << reader.Error();
            }
            return;
        }

        if (!reader.Warning().empty()) {
            cout << "TinyObjReader Warning: " << reader.Warning();
        }

        auto& attrib = reader.GetAttrib();
        auto& shapes = reader.GetShapes();
        auto& materials = reader.GetMaterials();
        
        directory = dirPath;
        if (!directory.empty() && (directory.back() == '/' || directory.back() == '\\')) {
             directory.pop_back(); 
        }

        for (size_t s = 0; s < shapes.size(); s++) {
            vector<Vertex> vertices;
            vector<unsigned int> indices;
            vector<Texture> textures;

            size_t index_offset = 0;
            for (size_t f = 0; f < shapes[s].mesh.num_face_vertices.size(); f++) {
                size_t fv = size_t(shapes[s].mesh.num_face_vertices[f]); 

                // Process Vertices
                for (size_t v = 0; v < fv; v++) {
                    tinyobj::index_t idx = shapes[s].mesh.indices[index_offset + v];
                    Vertex vertex;
                    
                    vertex.Position.x = attrib.vertices[3 * size_t(idx.vertex_index) + 0];
                    vertex.Position.y = attrib.vertices[3 * size_t(idx.vertex_index) + 1];
                    vertex.Position.z = attrib.vertices[3 * size_t(idx.vertex_index) + 2];

                    if (idx.normal_index >= 0) {
                        vertex.Normal.x = attrib.normals[3 * size_t(idx.normal_index) + 0];
                        vertex.Normal.y = attrib.normals[3 * size_t(idx.normal_index) + 1];
                        vertex.Normal.z = attrib.normals[3 * size_t(idx.normal_index) + 2];
                    } else {
                         vertex.Normal = glm::vec3(0.0f, 1.0f, 0.0f); 
                    }

                    if (idx.texcoord_index >= 0) {
                        vertex.TexCoords.x = attrib.texcoords[2 * size_t(idx.texcoord_index) + 0];
                        vertex.TexCoords.y = attrib.texcoords[2 * size_t(idx.texcoord_index) + 1];
                    } else {
                        vertex.TexCoords = glm::vec2(0.0f);
                    }

                    vertices.push_back(vertex);
                    indices.push_back(indices.size()); 
                }
                index_offset += fv;
            }

            glm::vec3 diffuseColor = glm::vec3(1.0f); 

            if (!materials.empty() && shapes[s].mesh.material_ids[0] >= 0) {
                const tinyobj::material_t& mat = materials[shapes[s].mesh.material_ids[0]];
                
                diffuseColor = glm::vec3(mat.diffuse[0], mat.diffuse[1], mat.diffuse[2]);

                if (!mat.diffuse_texname.empty()) {
                    Texture diffuse;
                    diffuse.id = TextureFromFile(mat.diffuse_texname.c_str(), directory);
                    diffuse.type = "texture_diffuse";
                    diffuse.path = mat.diffuse_texname;
                    textures.push_back(diffuse);
                    
                    if (glm::length(diffuseColor) < 0.001f) { // Only override if essentially black
                         diffuseColor = glm::vec3(1.0f); 
                    }
                }
                if (!mat.specular_texname.empty()) {
                    Texture spec;
                    spec.id = TextureFromFile(mat.specular_texname.c_str(), directory);
                    spec.type = "texture_specular";
                    spec.path = mat.specular_texname;
                    textures.push_back(spec);
                }
            }

            if (textures.empty()) {
                Texture defaultTex;
                defaultTex.id = TextureFromFile("fallback_white_dummy", directory); 
                defaultTex.type = "texture_diffuse";
                defaultTex.path = "fallback_white_dummy";
                textures.push_back(defaultTex);
            }

            meshes.push_back(Mesh(vertices, indices, textures, diffuseColor));
        }
    }

    void loadGLTF(string const &path) {
        tinygltf::Model model;
        tinygltf::TinyGLTF loader;
        string err;
        string warn;

        bool ret = false;
        if (path.find(".glb") != string::npos) {
            ret = loader.LoadBinaryFromFile(&model, &err, &warn, path);
        } else {
            ret = loader.LoadASCIIFromFile(&model, &err, &warn, path);
        }

        if (!warn.empty()) {
            cout << "GLTF Warn: " << warn << endl;
        }
        if (!err.empty()) {
            cerr << "GLTF Err: " << err << endl;
        }
        if (!ret) {
            cerr << "Failed to load GLTF: " << path << endl;
            return;
        }

        // Iterate over meshes
        for (const auto& mesh : model.meshes) {
            for (const auto& primitive : mesh.primitives) {
                vector<Vertex> vertices;
                vector<unsigned int> indices;
                vector<Texture> textures;
                
                // Get Attributes
                const float* positionBuffer = nullptr;
                const float* normalBuffer = nullptr;
                const float* texCoordBuffer = nullptr;
                size_t vertexCount = 0;

                // Position
                if (primitive.attributes.find("POSITION") != primitive.attributes.end()) {
                    const tinygltf::Accessor& accessor = model.accessors[primitive.attributes.at("POSITION")];
                    const tinygltf::BufferView& bufferView = model.bufferViews[accessor.bufferView];
                    positionBuffer = reinterpret_cast<const float*>(&model.buffers[bufferView.buffer].data[bufferView.byteOffset + accessor.byteOffset]);
                    vertexCount = accessor.count;
                }

                // Normal
                if (primitive.attributes.find("NORMAL") != primitive.attributes.end()) {
                    const tinygltf::Accessor& accessor = model.accessors[primitive.attributes.at("NORMAL")];
                    const tinygltf::BufferView& bufferView = model.bufferViews[accessor.bufferView];
                    normalBuffer = reinterpret_cast<const float*>(&model.buffers[bufferView.buffer].data[bufferView.byteOffset + accessor.byteOffset]);
                }

                // TexCoord
                if (primitive.attributes.find("TEXCOORD_0") != primitive.attributes.end()) {
                    const tinygltf::Accessor& accessor = model.accessors[primitive.attributes.at("TEXCOORD_0")];
                    const tinygltf::BufferView& bufferView = model.bufferViews[accessor.bufferView];
                    texCoordBuffer = reinterpret_cast<const float*>(&model.buffers[bufferView.buffer].data[bufferView.byteOffset + accessor.byteOffset]);
                }

                // Build Vertices
                for (size_t v = 0; v < vertexCount; ++v) {
                    Vertex vertex;
                    if (positionBuffer) {
                        vertex.Position = glm::vec3(positionBuffer[v * 3], positionBuffer[v * 3 + 1], positionBuffer[v * 3 + 2]);
                    }
                    if (normalBuffer) {
                        vertex.Normal = glm::vec3(normalBuffer[v * 3], normalBuffer[v * 3 + 1], normalBuffer[v * 3 + 2]);
                    } else {
                        vertex.Normal = glm::vec3(0.0f, 1.0f, 0.0f);
                    }
                    if (texCoordBuffer) {
                        vertex.TexCoords = glm::vec2(texCoordBuffer[v * 2], texCoordBuffer[v * 2 + 1]);
                    } else {
                        vertex.TexCoords = glm::vec2(0.0f);
                    }
                    vertices.push_back(vertex);
                }

                // Indices
                if (primitive.indices >= 0) {
                    const tinygltf::Accessor& accessor = model.accessors[primitive.indices];
                    const tinygltf::BufferView& bufferView = model.bufferViews[accessor.bufferView];
                    const tinygltf::Buffer& buffer = model.buffers[bufferView.buffer];

                    // Indices can be different types
                    if (accessor.componentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT) {
                         const unsigned short* buf = reinterpret_cast<const unsigned short*>(&buffer.data[bufferView.byteOffset + accessor.byteOffset]);
                         for (size_t i = 0; i < accessor.count; ++i) indices.push_back(buf[i]);
                    } else if (accessor.componentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT) {
                         const unsigned int* buf = reinterpret_cast<const unsigned int*>(&buffer.data[bufferView.byteOffset + accessor.byteOffset]);
                         for (size_t i = 0; i < accessor.count; ++i) indices.push_back(buf[i]);
                    } else if (accessor.componentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_BYTE) {
                         const unsigned char* buf = reinterpret_cast<const unsigned char*>(&buffer.data[bufferView.byteOffset + accessor.byteOffset]);
                         for (size_t i = 0; i < accessor.count; ++i) indices.push_back(buf[i]);
                    }
                }

                // Materials & Textures
                glm::vec3 diffuseColor(1.0f);
                if (primitive.material >= 0) {
                    const tinygltf::Material& mat = model.materials[primitive.material];
                    
                    // PBR Base Color
                    if (mat.pbrMetallicRoughness.baseColorFactor.size() == 4) {
                         diffuseColor = glm::vec3(
                             (float)mat.pbrMetallicRoughness.baseColorFactor[0],
                             (float)mat.pbrMetallicRoughness.baseColorFactor[1],
                             (float)mat.pbrMetallicRoughness.baseColorFactor[2]
                         );
                    }

                    int texIndex = mat.pbrMetallicRoughness.baseColorTexture.index;
                    // If no base color texture, try emissive texture (for skyboxes)
                    if (texIndex < 0) {
                        texIndex = mat.emissiveTexture.index;
                    }

                    if (texIndex >= 0) {
                         const tinygltf::Texture& tex = model.textures[texIndex];
                         if (tex.source >= 0) {
                             const tinygltf::Image& img = model.images[tex.source];
                             Texture t;
                             t.id = TextureFromTinyGLTFImage(img);
                             t.type = "texture_diffuse";
                             t.path = "embedded_glb_tex"; 
                             textures.push_back(t);
                         }
                    }

                    // Add Emissive factor to diffuse color (hacky but handles unlit materials)
                    if (mat.emissiveFactor.size() == 3) {
                        diffuseColor += glm::vec3(
                            (float)mat.emissiveFactor[0],
                            (float)mat.emissiveFactor[1],
                            (float)mat.emissiveFactor[2]
                        );
                    }
                }

                 // Fallback: If no textures loaded, add a default white texture
                if (textures.empty()) {
                    Texture defaultTex;
                    defaultTex.id = TextureFromFile("fallback_white_dummy", ""); 
                    defaultTex.type = "texture_diffuse";
                    defaultTex.path = "fallback_white_dummy";
                    textures.push_back(defaultTex);
                }

                meshes.push_back(Mesh(vertices, indices, textures, diffuseColor));
            }
        }
    }
};

unsigned int TextureFromTinyGLTFImage(const tinygltf::Image &image) {
    unsigned int textureID;
    glGenTextures(1, &textureID);

    GLenum format;
    if (image.component == 1) format = GL_RED;
    else if (image.component == 3) format = GL_RGB;
    else if (image.component == 4) format = GL_RGBA;
    else format = GL_RGBA;

    glBindTexture(GL_TEXTURE_2D, textureID);
    glTexImage2D(GL_TEXTURE_2D, 0, format, image.width, image.height, 0, format, GL_UNSIGNED_BYTE, &image.image[0]);
    glGenerateMipmap(GL_TEXTURE_2D);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    return textureID;
}

unsigned int TextureFromFile(const char *path, const string &directory)
{
    // ... (Existing TextureFromFile implementation)
    // Keep implementation same as before
    string filename = string(path);
    string fullPath;
    
    if (filename.find(":") != string::npos)
        fullPath = filename;
    else
        fullPath = directory + "/" + filename;

    unsigned int textureID;
    glGenTextures(1, &textureID);

    int width, height, nrComponents;
    unsigned char *data = stbi_load(fullPath.c_str(), &width, &height, &nrComponents, 0);
    
    if (!data && filename.find("textures/") == string::npos && filename.find("fallback_") == string::npos)
    {
         string altPath = directory + "/textures/" + filename;
         data = stbi_load(altPath.c_str(), &width, &height, &nrComponents, 0);
    }

    if (data)
    {
        GLenum format;
        if (nrComponents == 1) format = GL_RED;
        if (nrComponents == 3) format = GL_RGB;
        if (nrComponents == 4) format = GL_RGBA; 

        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); 
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        stbi_image_free(data);
    }
    else
    {
        if(string(path).find("fallback_") == string::npos)
             cout << "Texture failed to load at path: " << fullPath << endl;
             
        unsigned char white[] = {255, 255, 255};
        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 1, 1, 0, GL_RGB, GL_UNSIGNED_BYTE, white);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    }

    return textureID;
}

#endif
