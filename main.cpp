#include <stdio.h>
#include <string.h>
#include <vector>
#include <random>
#include <string>
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "Shader.h"
#include "Mesh.h"
#include "Camera.h"

// Window dimensions
const GLint WIDTH = 1280, HEIGHT = 720;

GLFWwindow* mainWindow;

// Camera
Camera camera;

// Timing
GLfloat deltaTime = 0.0f;
GLfloat lastTime = 0.0f;

// Input
bool keys[1024];
GLfloat lastX = WIDTH / 2.0f;
GLfloat lastY = HEIGHT / 2.0f;
bool firstMouse = true;
bool cursorDisabled = false;

// Meshes
Mesh* quadMesh;
Mesh* cubeMesh = nullptr;

// Framebuffers
unsigned int gBuffer;
unsigned int gPosition, gNormal, gAlbedoSpec;
unsigned int rboDepth;

unsigned int ssaoFBO, ssaoBlurFBO;
unsigned int ssaoColorBuffer, ssaoColorBufferBlur;
unsigned int noiseTexture;
std::vector<glm::vec3> ssaoKernel;

unsigned int cloudFBO;
unsigned int cloudColorBuffer;

// Shaders
Shader cloudShader;
Shader gBufferShader;
Shader ssaoShader;
Shader ssaoBlurShader;
Shader compositeShader;

// Lerp helper
float lerp(float a, float b, float f) {
    return a + f * (b - a);
}

void CreateQuad() {
    GLfloat vertices[] = {
        // Position          // TexCoord    // Normal
        -1.0f,  1.0f, 0.0f,  0.0f, 1.0f,   0.0f, 0.0f, 1.0f,
        -1.0f, -1.0f, 0.0f,  0.0f, 0.0f,   0.0f, 0.0f, 1.0f,
         1.0f, -1.0f, 0.0f,  1.0f, 0.0f,   0.0f, 0.0f, 1.0f,
         1.0f,  1.0f, 0.0f,  1.0f, 1.0f,   0.0f, 0.0f, 1.0f,
    };
    unsigned int indices[] = { 0, 1, 2, 2, 3, 0 };
    quadMesh = new Mesh();
    quadMesh->CreateMesh(vertices, indices, 32, 6);
}

void CreateCube() {
    // Standard unit cube with normals and texcoords
    float vertices[] = {
        // positions          // texcoords // normals
        // Back face
        -1.0f, -1.0f, -1.0f,  0.0f, 0.0f,  0.0f,  0.0f, -1.0f,
         1.0f,  1.0f, -1.0f,  1.0f, 1.0f,  0.0f,  0.0f, -1.0f,
         1.0f, -1.0f, -1.0f,  1.0f, 0.0f,  0.0f,  0.0f, -1.0f,
         1.0f,  1.0f, -1.0f,  1.0f, 1.0f,  0.0f,  0.0f, -1.0f,
        -1.0f, -1.0f, -1.0f,  0.0f, 0.0f,  0.0f,  0.0f, -1.0f,
        -1.0f,  1.0f, -1.0f,  0.0f, 1.0f,  0.0f,  0.0f, -1.0f,
        // Front face
        -1.0f, -1.0f,  1.0f,  0.0f, 0.0f,  0.0f,  0.0f,  1.0f,
         1.0f, -1.0f,  1.0f,  1.0f, 0.0f,  0.0f,  0.0f,  1.0f,
         1.0f,  1.0f,  1.0f,  1.0f, 1.0f,  0.0f,  0.0f,  1.0f,
         1.0f,  1.0f,  1.0f,  1.0f, 1.0f,  0.0f,  0.0f,  1.0f,
        -1.0f,  1.0f,  1.0f,  0.0f, 1.0f,  0.0f,  0.0f,  1.0f,
        -1.0f, -1.0f,  1.0f,  0.0f, 0.0f,  0.0f,  0.0f,  1.0f,
        // Left face
        -1.0f,  1.0f,  1.0f,  1.0f, 0.0f, -1.0f,  0.0f,  0.0f,
        -1.0f,  1.0f, -1.0f,  1.0f, 1.0f, -1.0f,  0.0f,  0.0f,
        -1.0f, -1.0f, -1.0f,  0.0f, 1.0f, -1.0f,  0.0f,  0.0f,
        -1.0f, -1.0f, -1.0f,  0.0f, 1.0f, -1.0f,  0.0f,  0.0f,
        -1.0f, -1.0f,  1.0f,  0.0f, 0.0f, -1.0f,  0.0f,  0.0f,
        -1.0f,  1.0f,  1.0f,  1.0f, 0.0f, -1.0f,  0.0f,  0.0f,
        // Right face
         1.0f,  1.0f,  1.0f,  1.0f, 0.0f,  1.0f,  0.0f,  0.0f,
         1.0f, -1.0f, -1.0f,  0.0f, 1.0f,  1.0f,  0.0f,  0.0f,
         1.0f,  1.0f, -1.0f,  1.0f, 1.0f,  1.0f,  0.0f,  0.0f,
         1.0f, -1.0f, -1.0f,  0.0f, 1.0f,  1.0f,  0.0f,  0.0f,
         1.0f,  1.0f,  1.0f,  1.0f, 0.0f,  1.0f,  0.0f,  0.0f,
         1.0f, -1.0f,  1.0f,  0.0f, 0.0f,  1.0f,  0.0f,  0.0f,
        // Bottom face
        -1.0f, -1.0f, -1.0f,  0.0f, 1.0f,  0.0f, -1.0f,  0.0f,
         1.0f, -1.0f, -1.0f,  1.0f, 1.0f,  0.0f, -1.0f,  0.0f,
         1.0f, -1.0f,  1.0f,  1.0f, 0.0f,  0.0f, -1.0f,  0.0f,
         1.0f, -1.0f,  1.0f,  1.0f, 0.0f,  0.0f, -1.0f,  0.0f,
        -1.0f, -1.0f,  1.0f,  0.0f, 0.0f,  0.0f, -1.0f,  0.0f,
        -1.0f, -1.0f, -1.0f,  0.0f, 1.0f,  0.0f, -1.0f,  0.0f,
        // Top face
        -1.0f,  1.0f, -1.0f,  0.0f, 1.0f,  0.0f,  1.0f,  0.0f,
         1.0f,  1.0f,  1.0f,  1.0f, 0.0f,  0.0f,  1.0f,  0.0f,
         1.0f,  1.0f, -1.0f,  1.0f, 1.0f,  0.0f,  1.0f,  0.0f,
         1.0f,  1.0f,  1.0f,  1.0f, 0.0f,  0.0f,  1.0f,  0.0f,
        -1.0f,  1.0f, -1.0f,  0.0f, 1.0f,  0.0f,  1.0f,  0.0f,
        -1.0f,  1.0f,  1.0f,  0.0f, 0.0f,  0.0f,  1.0f,  0.0f
    };
    unsigned int indices[36];
    for(int i=0; i<36; i++) indices[i] = i;

    cubeMesh = new Mesh();
    cubeMesh->CreateMesh(vertices, indices, 36, 36);
}

void InitGBuffer() {
    glGenFramebuffers(1, &gBuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, gBuffer);
    
    // Position Color Buffer
    glGenTextures(1, &gPosition);
    glBindTexture(GL_TEXTURE_2D, gPosition);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, WIDTH, HEIGHT, 0, GL_RGBA, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, gPosition, 0);
    
    // Normal Color Buffer
    glGenTextures(1, &gNormal);
    glBindTexture(GL_TEXTURE_2D, gNormal);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, WIDTH, HEIGHT, 0, GL_RGBA, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, gNormal, 0);

    // Tell OpenGL which color attachments we'll use (of this framebuffer) for rendering 
    unsigned int attachments[2] = { GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1 };
    glDrawBuffers(2, attachments);
    
    // Depth Buffer
    glGenRenderbuffers(1, &rboDepth);
    glBindRenderbuffer(GL_RENDERBUFFER, rboDepth);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT, WIDTH, HEIGHT);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, rboDepth);
    
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        printf("Framebuffer not complete!\n");
        
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void InitSSAO() {
    // 1. SSAO Kernel
    std::uniform_real_distribution<GLfloat> randomFloats(0.0, 1.0);
    std::default_random_engine generator;
    for (unsigned int i = 0; i < 64; ++i) {
        glm::vec3 sample(
            randomFloats(generator) * 2.0 - 1.0, 
            randomFloats(generator) * 2.0 - 1.0, 
            randomFloats(generator)
        );
        sample = glm::normalize(sample);
        sample *= randomFloats(generator);
        float scale = float(i) / 64.0; 
        
        // Scale samples to be cluster near the origin
        scale = lerp(0.1f, 1.0f, scale * scale);
        sample *= scale;
        ssaoKernel.push_back(sample);  
    }

    // 2. Noise Texture
    std::vector<glm::vec3> ssaoNoise;
    for (unsigned int i = 0; i < 16; i++) {
        glm::vec3 noise(
            randomFloats(generator) * 2.0 - 1.0, 
            randomFloats(generator) * 2.0 - 1.0, 
            0.0f
        ); 
        ssaoNoise.push_back(noise);
    }
    glGenTextures(1, &noiseTexture);
    glBindTexture(GL_TEXTURE_2D, noiseTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, 4, 4, 0, GL_RGB, GL_FLOAT, &ssaoNoise[0]);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    // 3. SSAO Framebuffer
    glGenFramebuffers(1, &ssaoFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, ssaoFBO);
    glGenTextures(1, &ssaoColorBuffer);
    glBindTexture(GL_TEXTURE_2D, ssaoColorBuffer);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, WIDTH, HEIGHT, 0, GL_RED, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, ssaoColorBuffer, 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        printf("SSAO Framebuffer not complete!\n");

    // 4. Blur Framebuffer
    glGenFramebuffers(1, &ssaoBlurFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, ssaoBlurFBO);
    glGenTextures(1, &ssaoColorBufferBlur);
    glBindTexture(GL_TEXTURE_2D, ssaoColorBufferBlur);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, WIDTH, HEIGHT, 0, GL_RED, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, ssaoColorBufferBlur, 0);
    
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void InitCloudFBO() {
    // FBO to store rendered cloud image
    glGenFramebuffers(1, &cloudFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, cloudFBO);
    glGenTextures(1, &cloudColorBuffer);
    glBindTexture(GL_TEXTURE_2D, cloudColorBuffer);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, WIDTH, HEIGHT, 0, GL_RGBA, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, cloudColorBuffer, 0);
    
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        printf("Cloud Framebuffer not complete!\n");
        
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void HandleKeys(GLFWwindow* window, int key, int code, int action, int mode) {
    if (key >= 0 && key < 1024) {
        if (action == GLFW_PRESS) {
            keys[key] = true;
            if (key == GLFW_KEY_TAB) {
                cursorDisabled = !cursorDisabled;
                glfwSetInputMode(window, GLFW_CURSOR, cursorDisabled ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
            }
            if (key == GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(window, GL_TRUE);
        } else if (action == GLFW_RELEASE) {
            keys[key] = false;
        }
    }
}

void HandleMouse(GLFWwindow* window, double xPos, double yPos) {
    if (firstMouse) { lastX = xPos; lastY = yPos; firstMouse = false; }
    GLfloat xOffset = xPos - lastX;
    GLfloat yOffset = lastY - yPos;
    lastX = xPos; lastY = yPos;
    camera.MouseControl(xOffset, yOffset);
}

// Scene Drawing Helper
void RenderScene(Shader& shader) {
    // Floor
    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(0.0f, -5.0f, 0.0f));
    model = glm::scale(model, glm::vec3(20.0f, 1.0f, 20.0f));
    glUniformMatrix4fv(glGetUniformLocation(shader.ID, "model"), 1, GL_FALSE, glm::value_ptr(model));
    cubeMesh->RenderMesh();
    
    // Cube 1
    model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(0.0f, 0.0f, -5.0f));
    model = glm::scale(model, glm::vec3(2.0f));
    glUniformMatrix4fv(glGetUniformLocation(shader.ID, "model"), 1, GL_FALSE, glm::value_ptr(model));
    cubeMesh->RenderMesh();
    
    // Cube 2
    model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(5.0f, 2.0f, 0.0f));
    glUniformMatrix4fv(glGetUniformLocation(shader.ID, "model"), 1, GL_FALSE, glm::value_ptr(model));
    cubeMesh->RenderMesh();
    
    // Cube 3
    model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(-3.0f, -2.0f, -2.0f));
    model = glm::rotate(model, glm::radians(45.0f), glm::vec3(1.0f, 0.0f, 1.0f));
    glUniformMatrix4fv(glGetUniformLocation(shader.ID, "model"), 1, GL_FALSE, glm::value_ptr(model));
    cubeMesh->RenderMesh();
}


int main() {
    // Init GLFW
    if (!glfwInit()) {
        printf("GLFW initialization failed!");
        glfwTerminate();
        return 1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
    glfwWindowHint(GLFW_RESIZABLE, GL_FALSE);
    
    mainWindow = glfwCreateWindow(WIDTH, HEIGHT, "Volumetric Clouds with SSAO", NULL, NULL);
    if (!mainWindow) {
        printf("GLFW window creation failed!");
        glfwTerminate();
        return 1;
    }
    
    glfwMakeContextCurrent(mainWindow);
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) {
        printf("GLEW initialization failed!");
        glfwDestroyWindow(mainWindow);
        glfwTerminate();
        return 1;
    }
    
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    // Callbacks
    glfwSetKeyCallback(mainWindow, HandleKeys);
    glfwSetCursorPosCallback(mainWindow, HandleMouse);
    glfwSetInputMode(mainWindow, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    
    // Camera
    camera = Camera(glm::vec3(0.0f, 0.0f, 5.0f), glm::vec3(0.0f, 1.0f, 0.0f), -90.0f, 0.0f, 5.0f, 0.5f);
    
    // Init Meshes and Buffers
    CreateQuad();
    CreateCube();
    InitGBuffer();
    InitSSAO();
    InitCloudFBO();
    
    printf("Loading Shaders...\n");
    // Load Shaders
    cloudShader.CreateFromFiles("shaders/volumetric_cloud.vert", "shaders/volumetric_cloud.frag");
    gBufferShader.CreateFromFiles("shaders/gbuffer.vert", "shaders/gbuffer.frag");
    ssaoShader.CreateFromFiles("shaders/quad.vert", "shaders/ssao.frag");
    ssaoBlurShader.CreateFromFiles("shaders/quad.vert", "shaders/ssao_blur.frag");
    compositeShader.CreateFromFiles("shaders/quad.vert", "shaders/composite.frag");
    
    // Shader Configuration
    ssaoShader.UseShader();
    glUniform1i(glGetUniformLocation(ssaoShader.ID, "gPosition"), 0);
    glUniform1i(glGetUniformLocation(ssaoShader.ID, "gNormal"), 1);
    glUniform1i(glGetUniformLocation(ssaoShader.ID, "texNoise"), 2);
    
    ssaoBlurShader.UseShader();
    glUniform1i(glGetUniformLocation(ssaoBlurShader.ID, "ssaoInput"), 0);
    
    compositeShader.UseShader();
    glUniform1i(glGetUniformLocation(compositeShader.ID, "gPosition"), 0);
    glUniform1i(glGetUniformLocation(compositeShader.ID, "gNormal"), 1);
    glUniform1i(glGetUniformLocation(compositeShader.ID, "ssao"), 2);
    glUniform1i(glGetUniformLocation(compositeShader.ID, "cloudTexture"), 3);

    // Main Loop
    while (!glfwWindowShouldClose(mainWindow)) {
        GLfloat now = glfwGetTime();
        deltaTime = now - lastTime;
        lastTime = now;
        
        glfwPollEvents();
        camera.KeyControl(keys, deltaTime);
        
        // Matrices
        glm::mat4 projection = glm::perspective(glm::radians(45.0f), (GLfloat)WIDTH / (GLfloat)HEIGHT, 0.1f, 100.0f);
        glm::mat4 view = camera.CalculateViewMatrix();
        
        // -------------------------
        // 1. Geometry Pass: Render Scene to G-Buffer
        // -------------------------
        glBindFramebuffer(GL_FRAMEBUFFER, gBuffer);
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        gBufferShader.UseShader();
        glUniformMatrix4fv(glGetUniformLocation(gBufferShader.ID, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
        glUniformMatrix4fv(glGetUniformLocation(gBufferShader.ID, "view"), 1, GL_FALSE, glm::value_ptr(view));
        RenderScene(gBufferShader);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        
        // -------------------------
        // 2. SSAO Pass: Generate SSAO Texture
        // -------------------------
        glBindFramebuffer(GL_FRAMEBUFFER, ssaoFBO);
        glClear(GL_COLOR_BUFFER_BIT);
        ssaoShader.UseShader();
        glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, gPosition);
        glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, gNormal);
        glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D, noiseTexture);
        
        // Send kernel + uniforms
        for (unsigned int i = 0; i < 64; ++i) {
             std::string name = "samples[" + std::to_string(i) + "]";
             glUniform3fv(glGetUniformLocation(ssaoShader.ID, name.c_str()), 1, &ssaoKernel[i][0]);
        }
        glUniformMatrix4fv(glGetUniformLocation(ssaoShader.ID, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
        glUniform2f(glGetUniformLocation(ssaoShader.ID, "noiseScale"), WIDTH/4.0f, HEIGHT/4.0f); // 4x4 scale
        quadMesh->RenderMesh();
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        
        // -------------------------
        // 3. SSAO Blur Pass
        // -------------------------
        glBindFramebuffer(GL_FRAMEBUFFER, ssaoBlurFBO);
        glClear(GL_COLOR_BUFFER_BIT);
        ssaoBlurShader.UseShader();
        glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, ssaoColorBuffer);
        quadMesh->RenderMesh();
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        
        // -------------------------
        // 4. Cloud Pass: Render Clouds to Texture
        // -------------------------
        glBindFramebuffer(GL_FRAMEBUFFER, cloudFBO);
        glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        // Important: Use existing cloud logic
        cloudShader.UseShader();
        // Set Cloud Uniforms
        glUniformMatrix4fv(glGetUniformLocation(cloudShader.ID, "inverseView"), 1, GL_FALSE, glm::value_ptr(glm::inverse(view)));
        glUniformMatrix4fv(glGetUniformLocation(cloudShader.ID, "inverseProjection"), 1, GL_FALSE, glm::value_ptr(glm::inverse(projection)));
        glUniform3fv(glGetUniformLocation(cloudShader.ID, "cameraPos"), 1, glm::value_ptr(camera.GetCameraPosition()));
        glUniform3f(glGetUniformLocation(cloudShader.ID, "lightDir"), 0.5f, -1.0f, -0.5f);
        glUniform3f(glGetUniformLocation(cloudShader.ID, "lightColor"), 1.0f, 0.95f, 0.8f);
        glUniform1f(glGetUniformLocation(cloudShader.ID, "time"), now);
        glUniform2f(glGetUniformLocation(cloudShader.ID, "resolution"), (GLfloat)WIDTH, (GLfloat)HEIGHT);
        
        quadMesh->RenderMesh();
        glBindFramebuffer(GL_FRAMEBUFFER, 0);

        // -------------------------
        // 5. Composite Pass: Combine
        // -------------------------
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        compositeShader.UseShader();
        glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, gPosition);
        glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, gNormal);
        glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D, ssaoColorBufferBlur);
        glActiveTexture(GL_TEXTURE3); glBindTexture(GL_TEXTURE_2D, cloudColorBuffer);
        
        // We also need basic light info for the geometry in composite
        glUniform3f(glGetUniformLocation(compositeShader.ID, "lightDir"), 0.5f, -1.0f, -0.5f);
        
        quadMesh->RenderMesh();
        
        
        // Check for OpenGL errors
        GLenum err = glGetError();
        if (err != GL_NO_ERROR) {
            // printf("OpenGL Error during rendering: %d\n", err); 
            // Suppress spam
        }

        glfwSwapBuffers(mainWindow);
    }
    return 0;
}
