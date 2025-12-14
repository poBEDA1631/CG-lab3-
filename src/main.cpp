#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include "stb_image.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "Shader.h"
#include "Camera.h"

#include <iostream>
#include <vector>

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void processInput(GLFWwindow *window);
unsigned int loadTexture(const char *path);
unsigned int loadCubemap(std::vector<std::string> faces);
unsigned int loadCubemapFromCross(const char *path);


// settings
const unsigned int SCR_WIDTH = 1280;
const unsigned int SCR_HEIGHT = 720;

// camera
Camera camera(glm::vec3(0.0f, 10.0f, 18.0f));
float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;
bool firstMouse = true;

// timing
float deltaTime = 0.0f;
float lastFrame = 0.0f;

// sphere generation removed
#include "Model.h"

int main()
{
    // glfw: initialize and configure
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // glfw window creation
    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Lab 3: Solar System (Chicken Edition)", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);

    // tell GLFW to capture our mouse
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    // glew initialization
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK)
    {
        std::cout << "Failed to initialize GLEW" << std::endl;
        return -1;
    }

    // configure global opengl state
    glEnable(GL_DEPTH_TEST);

    // build and compile shaders
    Shader curShader("../shaders/vertex_core.glsl", "../shaders/fragment_core.glsl");
    Shader skyboxShader("../shaders/vertex_skybox.glsl", "../shaders/fragment_skybox.glsl");

    // Load Models using Assimp
    // Note: Paths are relative to the executable in build/Debug, so ../../obj might be needed if build/Debug structure
    // But usually we run from build root, let's assume ../obj works or try variations.
    // If run from build/, then ../obj is correct.
    std::cout << "Loading Models... This might take a moment." << std::endl;
    
    // Sun -> RedHotChicken (The Boss)
    Model sunModel("../obj/RedHotChicken.obj");
    
    // Earth -> SAOChicken (Now Reaper/Rooster Biker)
    Model earthModel("../obj/rooster_biker.glb");
    
    // Moon -> Chicken Leg
    Model moonModel("../obj/turkey_leg.obj");

    // Wing -> Fried Chicken Wing
    Model wingModel("../obj/fried_chicken_wing.glb");
    
    // Mars -> Egg
    Model marsModel("../obj/egg.glb");

    // load skybox (using cross layout image)
    unsigned int cubemapTexture = loadCubemapFromCross("d:/VS Code lib/Cg(lab3)/obj/pngegg.png");
    float skyboxVertices[] = {
        // positions          
        -1.0f,  1.0f, -1.0f,
        -1.0f, -1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,
         1.0f,  1.0f, -1.0f,
        -1.0f,  1.0f, -1.0f,

        -1.0f, -1.0f,  1.0f,
        -1.0f, -1.0f, -1.0f,
        -1.0f,  1.0f, -1.0f,
        -1.0f,  1.0f, -1.0f,
        -1.0f,  1.0f,  1.0f,
        -1.0f, -1.0f,  1.0f,

         1.0f, -1.0f, -1.0f,
         1.0f, -1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f,  1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,

        -1.0f, -1.0f,  1.0f,
        -1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f, -1.0f,  1.0f,
        -1.0f, -1.0f,  1.0f,

        // Top face
        -1.0f,  1.0f, -1.0f,
         1.0f,  1.0f, -1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
        -1.0f,  1.0f,  1.0f,
        -1.0f,  1.0f, -1.0f,

        // Bottom face
        -1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f,  1.0f,
         1.0f, -1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f,  1.0f,
         1.0f, -1.0f,  1.0f
    };
    unsigned int skyboxVAO, skyboxVBO;
    glGenVertexArrays(1, &skyboxVAO);
    glGenBuffers(1, &skyboxVBO);
    glBindVertexArray(skyboxVAO);
    glBindBuffer(GL_ARRAY_BUFFER, skyboxVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(skyboxVertices), &skyboxVertices, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);

    // shader configuration
    curShader.use();
    curShader.setInt("texture_diffuse1", 0);

    skyboxShader.use();
    skyboxShader.setInt("skybox", 0);

    // light position (Sun at 0,0,0)
    glm::vec3 lightPos(0.0f, 0.0f, 0.0f);

    // render loop
    while (!glfwWindowShouldClose(window))
    {
        // per-frame time logic
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        // input
        processInput(window);

        // render
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // 1. Render Scene
        curShader.use();
        
        // view/projection transformations
        // view/projection transformations
        // Increase Far Plane to 1000.0f to see the skybox
        glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 1000.0f);
        glm::mat4 view = camera.GetViewMatrix();
        curShader.setMat4("projection", projection);
        curShader.setMat4("view", view);
        curShader.setVec3("viewPos", camera.Position);

        // Light properties
        // Light 0: Sun (Warm/White)
        curShader.setVec3("pointLights[0].position", lightPos);
        curShader.setVec3("pointLights[0].ambient", 0.05f, 0.05f, 0.05f);
        curShader.setVec3("pointLights[0].diffuse", 1.8f, 1.8f, 1.8f);
        curShader.setVec3("pointLights[0].specular", 1.0f, 1.0f, 1.0f);
        curShader.setFloat("pointLights[0].constant", 1.0f);
        curShader.setFloat("pointLights[0].linear", 0.045f);
        curShader.setFloat("pointLights[0].quadratic", 0.0075f);

        // Light 1: Blue Light
        glm::vec3 lightPosBlue(15.0f, 5.0f, 15.0f); // Moved further away from Sun
        curShader.setVec3("pointLights[1].position", lightPosBlue);
        curShader.setVec3("pointLights[1].ambient", 0.05f, 0.05f, 0.1f);
        curShader.setVec3("pointLights[1].diffuse", 0.1f, 0.1f, 5.0f); // Bright Blue
        curShader.setVec3("pointLights[1].specular", 0.5f, 0.5f, 1.0f);
        curShader.setFloat("pointLights[1].constant", 1.0f);
        curShader.setFloat("pointLights[1].linear", 0.045f); // Reduced attenuation for longer range
        curShader.setFloat("pointLights[1].quadratic", 0.0075f);

        // Light 2: Disabled (Zero intensity)
        curShader.setVec3("pointLights[2].ambient", 0.0f, 0.0f, 0.0f);
        curShader.setVec3("pointLights[2].diffuse", 0.0f, 0.0f, 0.0f);
        curShader.setVec3("pointLights[2].specular", 0.0f, 0.0f, 0.0f);

        // Render Blue Light Marker (Egg)
        // Hack: Override ambient of first light (which affects everything) to make object glow
        curShader.setVec3("pointLights[0].ambient", 0.0f, 0.0f, 10.0f); // Make it glow BLUE
        curShader.setVec3("pointLights[0].diffuse", 0.0f, 0.0f, 0.0f);  // Disable diffuse for marker

        glm::mat4 modelLightBlue = glm::mat4(1.0f);
        modelLightBlue = glm::translate(modelLightBlue, lightPosBlue);
        modelLightBlue = glm::scale(modelLightBlue, glm::vec3(0.5f)); // Slightly larger so we can see it at distance
        curShader.setMat4("model", modelLightBlue);
        marsModel.Draw(curShader); 

        // RESTORE Light 0 (Sun) properties for the rest of the scene
        curShader.setVec3("pointLights[0].ambient", 0.05f, 0.05f, 0.05f);
        curShader.setVec3("pointLights[0].diffuse", 1.8f, 1.8f, 1.8f);

        // Third light (Green/Toxic glow from below)
        curShader.setVec3("pointLights[2].position", 20.0f, -10.0f, 20.0f);
        curShader.setVec3("pointLights[2].ambient", 0.0f, 0.0f, 0.0f);
        curShader.setVec3("pointLights[2].diffuse", 0.0f, 1.0f, 0.2f); // Green
        curShader.setVec3("pointLights[2].specular", 0.5f, 0.5f, 0.5f);
        curShader.setFloat("pointLights[2].constant", 1.0f);
        curShader.setFloat("pointLights[2].linear", 0.14f);
        curShader.setFloat("pointLights[2].quadratic", 0.07f);


        float time = (float)glfwGetTime();

        // ==========================================
        //         THE SUN (RedHotChicken)
        // ==========================================
        glm::mat4 modelSun = glm::mat4(1.0f);
        modelSun = glm::translate(modelSun, glm::vec3(0.0f)); 
        modelSun = glm::rotate(modelSun, time * 0.2f, glm::vec3(0.0f, 1.0f, 0.0f)); 
        modelSun = glm::scale(modelSun, glm::vec3(1.2f)); // MASSIVE CHICKEN
        curShader.setMat4("model", modelSun);
        
        // Emulate "Self-Illumination" for the Sun by maxing out ambient light temporarily
        curShader.setVec3("pointLights[0].ambient", 1.0f, 1.0f, 1.0f); 
        curShader.setVec3("pointLights[0].diffuse", 0.0f, 0.0f, 0.0f); // Disable diffuse self-shadowing
        curShader.setVec3("pointLights[0].specular", 0.0f, 0.0f, 0.0f);

        sunModel.Draw(curShader);

        // Reset lighting for the rest of the solar system (Lit by the sun)
        curShader.setVec3("pointLights[0].position", glm::vec3(0.0f, 0.0f, 0.0f));
        curShader.setVec3("pointLights[0].ambient", 0.1f, 0.1f, 0.1f); // Reset to dim ambient
        curShader.setVec3("pointLights[0].diffuse", 1.5f, 1.5f, 1.5f); // Bright diffuse
        curShader.setVec3("pointLights[0].specular", 1.0f, 1.0f, 1.0f);



        // ==========================================
        //      PLANET 1: EGG (Mercury-like)
        // ==========================================
        float p1_dist = 5.0f;
        float p1_speed = 1.5f;
        float p1_angle = time * p1_speed;
        
        glm::mat4 modelP1 = glm::mat4(1.0f);
        modelP1 = glm::rotate(modelP1, p1_angle, glm::vec3(0.0f, 1.0f, 0.0f)); // Orbit rotation (around Sun)
        modelP1 = glm::translate(modelP1, glm::vec3(p1_dist, 0.0f, 0.0f));     // Move to orbit radius
        
        // Render Planet 1
        glm::mat4 modelP1_Draw = modelP1;
        modelP1_Draw = glm::rotate(modelP1_Draw, time * 3.0f, glm::vec3(0.0f, 1.0f, 0.0f)); // Self rotation (Fast spin)
        modelP1_Draw = glm::scale(modelP1_Draw, glm::vec3(0.08f));
        curShader.setMat4("model", modelP1_Draw);
        marsModel.Draw(curShader); // Egg


        // ==========================================
        //    PLANET 2: SAOChicken (Venus/Earth-like)
        // ==========================================
        float p2_dist = 8.0f;
        float p2_speed = 1.0f;
        float p2_angle = time * p2_speed;

        glm::mat4 modelP2 = glm::mat4(1.0f);
        modelP2 = glm::rotate(modelP2, p2_angle, glm::vec3(0.0f, 1.0f, 0.0f)); // Orbit
        modelP2 = glm::translate(modelP2, glm::vec3(p2_dist, 0.0f, 0.0f));
        
        // Render Planet 2
        glm::mat4 modelP2_Draw = modelP2;
        modelP2_Draw = glm::rotate(modelP2_Draw, glm::radians(45.0f), glm::vec3(0.0f, 1.0f, 0.0f)); 
        modelP2_Draw = glm::rotate(modelP2_Draw, time * 2.0f, glm::vec3(0.0f, 1.0f, 0.0f)); 
        modelP2_Draw = glm::rotate(modelP2_Draw, glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f)); // Fix orientation (Feet down)
        modelP2_Draw = glm::scale(modelP2_Draw, glm::vec3(0.35f)); // Scaled up Rooster Biker
        curShader.setMat4("model", modelP2_Draw);
        earthModel.Draw(curShader); // SAOChicken

            // --- MOON 1: Chicken Leg (Orbiting SAO #1) ---
            glm::mat4 modelM1 = modelP2; // Start from Parent's center
            float m1_dist = 1.5f; // Closer Moon
            float m1_speed = 3.0f;
            modelM1 = glm::rotate(modelM1, time * m1_speed, glm::vec3(0.0f, 1.0f, 0.0f)); // Orbit around Planet
            modelM1 = glm::translate(modelM1, glm::vec3(m1_dist, 0.0f, 0.0f));
            
            // Render Moon 1
            modelM1 = glm::rotate(modelM1, time * 4.0f, glm::vec3(1.0f, 0.0f, 0.0f)); // Self Spin
            modelM1 = glm::scale(modelM1, glm::vec3(4.0f)); // SCALED UP for Turkey Leg
            curShader.setMat4("model", modelM1);
            moonModel.Draw(curShader); // Leg

            // --- MOON 2: Fried Chicken Wing (Orbiting SAO #1 too) ---
            glm::mat4 modelWing = modelP2; // Start from Parent's center
            float wing_dist = 2.5f; // Different distance
            float wing_speed = 2.0f;
            modelWing = glm::rotate(modelWing, time * wing_speed + 2.0f, glm::vec3(0.5f, 1.0f, 0.0f)); // Tilted orbit
            modelWing = glm::translate(modelWing, glm::vec3(wing_dist, 0.0f, 0.0f));
            
            // Render Wing
            modelWing = glm::rotate(modelWing, time * 2.0f, glm::vec3(1.0f, 0.0f, 1.0f)); // Self Spin
            modelWing = glm::scale(modelWing, glm::vec3(0.01f)); // Scale it up a bit so it's visible
            curShader.setMat4("model", modelWing);
            wingModel.Draw(curShader);


        // ==========================================
        //      PLANET 3: EGG (Mars-like)
        // ==========================================
        float p3_dist = 12.0f;
        float p3_speed = 0.7f;
        float p3_angle = time * p3_speed + 1.0f; 

        glm::mat4 modelP3 = glm::mat4(1.0f);
        modelP3 = glm::rotate(modelP3, p3_angle, glm::vec3(0.0f, 1.0f, 0.0f)); // Orbit
        modelP3 = glm::translate(modelP3, glm::vec3(p3_dist, 0.0f, 0.0f));

        // Render Planet 3
        glm::mat4 modelP3_Draw = modelP3;
        modelP3_Draw = glm::rotate(modelP3_Draw, time * 1.5f, glm::vec3(1.0f, 1.0f, 0.0f)); // Self Tumble
        modelP3_Draw = glm::scale(modelP3_Draw, glm::vec3(0.1f));
        curShader.setMat4("model", modelP3_Draw);
        marsModel.Draw(curShader); // Egg


        // ==========================================
        //    PLANET 4: SAOChicken (Jupiter-like)
        // ==========================================
        float p4_dist = 17.0f;
        float p4_speed = 0.4f;
        float p4_angle = time * p4_speed + 3.14f;

        glm::mat4 modelP4 = glm::mat4(1.0f);
        modelP4 = glm::rotate(modelP4, p4_angle, glm::vec3(0.0f, 1.0f, 0.0f)); // Orbit
        modelP4 = glm::translate(modelP4, glm::vec3(p4_dist, 0.0f, 0.0f));

        // Render Planet 4
        glm::mat4 modelP4_Draw = modelP4;
        modelP4_Draw = glm::rotate(modelP4_Draw, glm::radians(45.0f), glm::vec3(0.0f, 1.0f, 0.0f)); 
        modelP4_Draw = glm::rotate(modelP4_Draw, time * 1.0f, glm::vec3(0.0f, 1.0f, 0.0f)); 
        modelP4_Draw = glm::rotate(modelP4_Draw, glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f)); // Fix orientation (Feet down)
        modelP4_Draw = glm::scale(modelP4_Draw, glm::vec3(0.45f)); // Big Rooster Biker
        curShader.setMat4("model", modelP4_Draw);
        earthModel.Draw(curShader); // SAOChicken

            // --- MOON 2: Chicken Leg (Orbiting SAO #2) ---
            glm::mat4 modelM2 = modelP4; // Start from Parent
            float m2_dist = 3.5f; // Distance from Planet 4
            float m2_speed = 2.0f;
            modelM2 = glm::rotate(modelM2, time * m2_speed, glm::vec3(0.0f, 0.0f, 1.0f)); // Vertical orbit
            modelM2 = glm::translate(modelM2, glm::vec3(m2_dist, 0.0f, 0.0f));
            
            // Render Moon 2
            modelM2 = glm::rotate(modelM2, time * 5.0f, glm::vec3(0.0f, 1.0f, 0.0f)); // Spin
            modelM2 = glm::scale(modelM2, glm::vec3(5.0f)); // SCALED UP for Turkey Leg
            curShader.setMat4("model", modelM2);
            moonModel.Draw(curShader); 

            // --- MOON 2 of PLANET 4: Fried Chicken Wing ---
            glm::mat4 modelWing2 = modelP4; // Start from Parent's center
            float wing2_dist = 4.5f; // Further out
            float wing2_speed = 1.5f;
            modelWing2 = glm::rotate(modelWing2, time * wing2_speed + 1.0f, glm::vec3(0.0f, 1.0f, 0.5f)); // Tilted orbit
            modelWing2 = glm::translate(modelWing2, glm::vec3(wing2_dist, 0.0f, 0.0f));
            
            // Render Wing
            modelWing2 = glm::rotate(modelWing2, time * 3.0f, glm::vec3(1.0f, 1.0f, 0.0f)); // Self Spin
            modelWing2 = glm::scale(modelWing2, glm::vec3(0.01f)); // Scale it up a bit so it's visible (0.01f matches user previous edit)
            curShader.setMat4("model", modelWing2);
            wingModel.Draw(curShader); 


        // ==========================================
        //      PLANET 5: EGG (Saturn-like)
        // ==========================================
        float p5_dist = 25.0f;
        float p5_speed = 0.2f; 
        float p5_angle = time * p5_speed + 2.0f;

        glm::mat4 modelP5 = glm::mat4(1.0f);
        modelP5 = glm::rotate(modelP5, p5_angle, glm::vec3(0.0f, 1.0f, 0.0f)); // Orbit
        modelP5 = glm::translate(modelP5, glm::vec3(p5_dist, 0.0f, 0.0f));

        // Render Planet 5
        glm::mat4 modelP5_Draw = modelP5;
        modelP5_Draw = glm::rotate(modelP5_Draw, time * 0.8f, glm::vec3(0.0f, 1.0f, 1.0f)); // Slow Tumble
        modelP5_Draw = glm::scale(modelP5_Draw, glm::vec3(0.15f)); // Giant Egg
        curShader.setMat4("model", modelP5_Draw);
        marsModel.Draw(curShader); // Egg

        // 2. Render Nebula Skybox (as a huge model)
        // We render it last or turn off depth writing to ensure it's "behind" everything
        // But since it's a model, we can just make it huge.
        
        // -----------------------------------------------------------------------------------------
        // VERTICAL ORBIT WINGS (3 Large Wings orbiting Sun)
        // Orbiting in YZ plane (Rotation around X axis)
        float verticalOrbitRadius = 35.0f; // Increased to 35.0f to clear Planet 5 (Egg) at 25.0f
        for(int i = 0; i < 3; i++)
        {
            glm::mat4 modelVWing = glm::mat4(1.0f);
            
            // 120 degrees offset + animation
            float angleOffset = glm::radians(120.0f * i);
            float vertAngle = (float)glfwGetTime() * 0.5f + angleOffset;

            float y = cos(vertAngle) * verticalOrbitRadius;
            float z = sin(vertAngle) * verticalOrbitRadius;
            float x = 0.0f; // Centered on X

            modelVWing = glm::translate(modelVWing, glm::vec3(x, y, z));
            
            // Scale slightly smaller as requested (0.2f)
            modelVWing = glm::scale(modelVWing, glm::vec3(0.2f));

            // Tumble rotation
            modelVWing = glm::rotate(modelVWing, (float)glfwGetTime(), glm::vec3(1.0f, 0.5f, 0.0f));

            curShader.setMat4("model", modelVWing);
            wingModel.Draw(curShader);
        }
        // -----------------------------------------------------------------------------------------

        // 2. Render Skybox
        glDepthFunc(GL_LEQUAL); 
        skyboxShader.use();
        view = glm::mat4(glm::mat3(camera.GetViewMatrix())); 
        skyboxShader.setMat4("view", view);
        skyboxShader.setMat4("projection", projection);
        glBindVertexArray(skyboxVAO);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_CUBE_MAP, cubemapTexture);
        glDrawArrays(GL_TRIANGLES, 0, 36);
        glBindVertexArray(0);
        glDepthFunc(GL_LESS);

        // Restore lighting (though loop restarts anyway, but good practice if more draws followed)
        curShader.setVec3("pointLights[0].ambient", 0.1f, 0.1f, 0.1f);
        curShader.setVec3("pointLights[0].diffuse", 1.5f, 1.5f, 1.5f);
        curShader.setVec3("pointLights[0].specular", 1.0f, 1.0f, 1.0f);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteVertexArrays(1, &skyboxVAO);
    glDeleteBuffers(1, &skyboxVBO);

    glfwTerminate();
    return 0;
}

// process all input: query GLFW whether relevant keys are pressed/released this frame and react accordingly
void processInput(GLFWwindow *window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        camera.ProcessKeyboard(FORWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        camera.ProcessKeyboard(BACKWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        camera.ProcessKeyboard(LEFT, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        camera.ProcessKeyboard(RIGHT, deltaTime);
}

// glfw: whenever the window size changed (by OS or user resize) this callback function executes
void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

// glfw: whenever the mouse moves, this callback is called
void mouse_callback(GLFWwindow* window, double xpos, double ypos)
{
    if (firstMouse)
    {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos; // reversed since y-coordinates go from bottom to top

    lastX = xpos;
    lastY = ypos;

    camera.ProcessMouseMovement(xoffset, yoffset);
}

// glfw: whenever the mouse scroll wheel scrolls, this callback is called
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset)
{
    camera.ProcessMouseScroll(yoffset);
}

// Sphere generation code removed

unsigned int loadTexture(const char *path)
{
    unsigned int textureID;
    glGenTextures(1, &textureID);

    int width, height, nrComponents;
    unsigned char *data = stbi_load(path, &width, &height, &nrComponents, 0);
    if (data)
    {
        GLenum format;
        if (nrComponents == 1)
            format = GL_RED;
        else if (nrComponents == 3)
            format = GL_RGB;
        else if (nrComponents == 4)
            format = GL_RGBA;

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
        std::cout << "WARNING: Texture failed to load at path: " << path << ". Using fallback." << std::endl;
        // Fallback: 1x1 White Texture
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
unsigned int loadCubemapFromCross(const char *path)
{
    unsigned int textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_CUBE_MAP, textureID);

    int width, height, nrChannels;
    unsigned char *data = stbi_load(path, &width, &height, &nrChannels, 0);
    
    if (data)
    {
        int faceW = width / 4;
        int faceH = height / 3;
        
        // Standard Horizontal Cross Layout:
        //     Top
        // Left Front Right Back
        //     Bottom
        //
        // Grid (x, y):
        // Top:    1, 0
        // Left:   0, 1
        // Front:  1, 1
        // Right:  2, 1
        // Back:   3, 1
        // Bottom: 1, 2
        
        // OpenGL Cubemap Order:
        // GL_TEXTURE_CUBE_MAP_POSITIVE_X = Right
        // GL_TEXTURE_CUBE_MAP_NEGATIVE_X = Left
        // GL_TEXTURE_CUBE_MAP_POSITIVE_Y = Top
        // GL_TEXTURE_CUBE_MAP_NEGATIVE_Y = Bottom
        // GL_TEXTURE_CUBE_MAP_POSITIVE_Z = Back  (Note: OpenGL defines +Z as coming OUT of screen, often Back face)
        // GL_TEXTURE_CUBE_MAP_NEGATIVE_Z = Front 
        
        // Note on Front/Back: It often depends on coordinate system. 
        // Typically +Z is Back, -Z is Front in OpenGL.
        
        struct Face {
            GLenum target;
            int x, y; // Grid coords
        };

        Face faces[] = {
            { GL_TEXTURE_CUBE_MAP_POSITIVE_X, 2, 1 }, // Right
            { GL_TEXTURE_CUBE_MAP_NEGATIVE_X, 0, 1 }, // Left
            { GL_TEXTURE_CUBE_MAP_POSITIVE_Y, 1, 0 }, // Top
            { GL_TEXTURE_CUBE_MAP_NEGATIVE_Y, 1, 2 }, // Bottom
            { GL_TEXTURE_CUBE_MAP_POSITIVE_Z, 1, 1 }, // Front (was Back 3,1) - Swap to check match
            { GL_TEXTURE_CUBE_MAP_NEGATIVE_Z, 3, 1 }  // Back (was Front 1,1)
        };

        GLenum format = GL_RGB;
        if (nrChannels == 4) format = GL_RGBA;

        for (int i = 0; i < 6; i++) {
            int startX = faces[i].x * faceW;
            int startY = faces[i].y * faceH;
            
            // Extract sub-image
            unsigned char *faceData = new unsigned char[faceW * faceH * nrChannels];
            
            for (int y = 0; y < faceH; y++) {
                // Determine source row in main image
                int srcY = startY + y;
                // Copy row
                // Destination: faceData row y
                // Source: data row srcY, offset startX
                unsigned char *dstRow = faceData + (y * faceW * nrChannels);
                unsigned char *srcRow = data + ((srcY * width + startX) * nrChannels);
                memcpy(dstRow, srcRow, faceW * nrChannels);
            }

            glTexImage2D(faces[i].target, 
                         0, format, faceW, faceH, 0, format, GL_UNSIGNED_BYTE, faceData
            );
            
            delete[] faceData;
        }

        stbi_image_free(data);
    }
    else
    {
        std::cout << "Cubemap Cross failed to load at path: " << path << std::endl;
    }

    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    return textureID;
}

unsigned int loadCubemap(std::vector<std::string> faces)
{
    unsigned int textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_CUBE_MAP, textureID);

    int width, height, nrChannels;
    for (unsigned int i = 0; i < faces.size(); i++)
    {
        unsigned char *data = stbi_load(faces[i].c_str(), &width, &height, &nrChannels, 0);
        if (data)
        {
            GLenum format = GL_RGB;
            if (nrChannels == 4) format = GL_RGBA;

            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 
                         0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data
            );
            stbi_image_free(data);
        }
        else
        {
            std::cout << "WARNING: Cubemap tex failed to load at path: " << faces[i] << ". Using fallback." << std::endl;
            // Fallback: 1x1 Red Texture for skybox failure
            unsigned char color[] = {50, 0, 0}; 
            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 
                         0, GL_RGB, 1, 1, 0, GL_RGB, GL_UNSIGNED_BYTE, color
            );
        }
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    return textureID;
}
