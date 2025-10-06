#include <vector>
#include <iostream>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "Libs/Mesh.h"
#include "Window.h"
#include "Shader.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include <GLFW/glfw3.h>

Window mainWindow(1280, 720, 3, 3);

// Mesh
Mesh* suzanneMesh = nullptr;
Mesh* lightCubeMesh = nullptr;

// Suzanne transforms (หลายหัวตามที่จัดวางไว้ก่อนหน้า)
std::vector<glm::mat4> modelMats;

// Texture + Shaders
GLuint texID = 0;
Shader objectShader;   // Phong lighting
Shader lightShader;    // emissive cube

/* ---------- Orbit Camera ---------- */
float g_radius    = 14.0f;
float g_azimuth   = 0.0f;
float g_elevation = 0.0f;
double g_prevTime = 0.0;

static void updateOrbitCamera(GLFWwindow* win) {
    double now = glfwGetTime();
    float dt = float(now - g_prevTime);
    g_prevTime = now;

    const float rotSpeed  = 1.5f;
    const float zoomSpeed = 6.0f;
    const float minR = 4.0f, maxR = 30.0f;
    const float minEl = -1.2f, maxEl = 1.2f;

    if (glfwGetKey(win, GLFW_KEY_LEFT)  == GLFW_PRESS) g_azimuth   -= rotSpeed * dt;
    if (glfwGetKey(win, GLFW_KEY_RIGHT) == GLFW_PRESS) g_azimuth   += rotSpeed * dt;
    if (glfwGetKey(win, GLFW_KEY_UP)    == GLFW_PRESS) g_elevation += rotSpeed * dt;
    if (glfwGetKey(win, GLFW_KEY_DOWN)  == GLFW_PRESS) g_elevation -= rotSpeed * dt;
    if (glfwGetKey(win, GLFW_KEY_LEFT_BRACKET)  == GLFW_PRESS) g_radius -= zoomSpeed * dt;
    if (glfwGetKey(win, GLFW_KEY_RIGHT_BRACKET) == GLFW_PRESS) g_radius += zoomSpeed * dt;

    g_radius    = glm::clamp(g_radius,    minR, maxR);
    g_elevation = glm::clamp(g_elevation, minEl, maxEl);
}

/* ---------- Texture Loader ---------- */
static GLuint LoadTexture2D(const char* path, bool flipY = true) {
    stbi_set_flip_vertically_on_load(flipY);
    int w,h,comp;
    unsigned char* data = stbi_load(path, &w,&h,&comp, 4);
    if (!data) { std::cerr << "Failed to load texture: " << path << "\n"; return 0; }
    GLuint id; glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glBindTexture(GL_TEXTURE_2D, 0);
    stbi_image_free(data);
    return id;
}

/* ---------- Layout วางหัวซูซานน์หลายอัน (ไม่หมุนโมเดล) ---------- */
void CreateSuzannes() {
    suzanneMesh = new Mesh();
    if (!suzanneMesh->CreateMeshFromOBJ("Models/suzanne.obj", false)) {
        std::cerr << "Failed to load Models/suzanne.obj\n";
        return;
    }

    struct Item { float x, y, s; };
    const Item items[] = {
        {-4.0f,  2.8f, 0.95f},
        { 0.0f,  3.2f, 0.55f},
        { 4.0f,  3.0f, 0.95f},
        {-5.0f, -0.2f, 0.70f},
        {-1.5f, -0.6f, 1.25f},
        { 2.0f, -0.4f, 1.15f},
        {-3.0f, -3.2f, 0.55f},
        { 1.0f, -3.4f, 0.95f},
    };

    for (auto &it : items) {
        glm::mat4 M(1.0f);
        M = glm::translate(M, glm::vec3(it.x, it.y, 0.0f));
        M = glm::scale(M, glm::vec3(it.s));
        modelMats.push_back(M);
    }
}

/* ---------- โหลดลูกบาศก์สำหรับ “ไฟ” ---------- */
void CreateLightCube() {
    lightCubeMesh = new Mesh();
    if (!lightCubeMesh->CreateMeshFromOBJ("Models/cube.obj", false)) {
        std::cerr << "Failed to load Models/cube.obj\n";
        return;
    }
}

/* ---------- Init helpers ---------- */
void CreateTexture() { texID = LoadTexture2D("Textures/uvmap.png", true); }
void CreateShaders() {
    objectShader.CreateFromFiles("Shaders/vertex.glsl", "Shaders/fragment.glsl");  // Phong
    lightShader.CreateFromFiles("Shaders/light.vert", "Shaders/light.frag");        // Emissive
}

/* ---------- main ---------- */
int main() {
    mainWindow.initialise();
    glEnable(GL_DEPTH_TEST);

    CreateSuzannes();
    CreateLightCube();
    CreateTexture();
    CreateShaders();

    glm::mat4 projection = glm::perspective(glm::radians(60.0f),
        (float)mainWindow.getBufferWidth() / (float)mainWindow.getBufferHeight(),
        0.1f, 100.0f);

    g_prevTime = glfwGetTime();
    GLFWwindow* gw = glfwGetCurrentContext();

    // ค่าสีไฟ (จะไปคูณใน Phong)
    glm::vec3 lightColour(1.0f, 1.0f, 1.0f); // แนะนำใช้ขาวเวลาอยากให้ “เห็นทิศทางแสงชัด”
    // ถ้าอยากคุมสีไฟ ลอง (0,1,1) = cyan ก็ได้

    while (!mainWindow.getShouldClose()) {
        glfwPollEvents();
        updateOrbitCamera(gw);

        glViewport(0,0, mainWindow.getBufferWidth(), mainWindow.getBufferHeight());
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // กล้อง
        float cx = g_radius * cosf(g_elevation) * sinf(g_azimuth);
        float cy = g_radius * sinf(g_elevation);
        float cz = g_radius * cosf(g_elevation) * cosf(g_azimuth);
        glm::vec3 camPos(cx, cy, cz);
        glm::mat4 view = glm::lookAt(camPos, glm::vec3(0,0,0), glm::vec3(0,1,0));

        // --- อัปเดตตำแหน่งไฟ: โคจรรอบหน้าลิง ---
        float t = (float)glfwGetTime();
        float R = 6.0f;                 // รัศมีวงไฟ
        glm::vec3 lightPos(
            R * cosf(t * 0.8f),         // xo
            2.0f + sinf(t * 0.6f),      // สูงต่ำเล็กน้อย
            R * sinf(t * 0.8f)          // zo
        );

        /* ---------- วาดซูซานน์ด้วย Phong ---------- */
        objectShader.UseShader();
        glUniformMatrix4fv(glGetUniformLocation(objectShader.GetShaderID(), "view"), 1, GL_FALSE, &view[0][0]);
        glUniformMatrix4fv(glGetUniformLocation(objectShader.GetShaderID(), "projection"), 1, GL_FALSE, &projection[0][0]);
        glUniform3fv(glGetUniformLocation(objectShader.GetShaderID(), "viewPos"), 1, &camPos[0]);
        glUniform3fv(glGetUniformLocation(objectShader.GetShaderID(), "lightPos"), 1, &lightPos[0]);
        glUniform3fv(glGetUniformLocation(objectShader.GetShaderID(), "lightColour"), 1, &lightColour[0]);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texID);
        glUniform1i(glGetUniformLocation(objectShader.GetShaderID(), "uTex"), 0);

        GLint locModelObj = glGetUniformLocation(objectShader.GetShaderID(), "model");
        for (const auto& M : modelMats) {
            glUniformMatrix4fv(locModelObj, 1, GL_FALSE, &M[0][0]);
            if (suzanneMesh) suzanneMesh->RenderMesh();
        }

        /* ---------- วาด “ลูกบาศก์ไฟ” แบบ emissive ---------- */
        // สเกลเล็ก ๆ ให้ดูเป็นหลอดไฟ
        glm::mat4 Mlight(1.0f);
        Mlight = glm::translate(Mlight, lightPos);
        Mlight = glm::scale(Mlight, glm::vec3(0.25f)); // ขนาดหลอดไฟ

        lightShader.UseShader();
        glUniformMatrix4fv(glGetUniformLocation(lightShader.GetShaderID(), "view"), 1, GL_FALSE, &view[0][0]);
        glUniformMatrix4fv(glGetUniformLocation(lightShader.GetShaderID(), "projection"), 1, GL_FALSE, &projection[0][0]);
        glUniformMatrix4fv(glGetUniformLocation(lightShader.GetShaderID(), "model"), 1, GL_FALSE, &Mlight[0][0]);
        glUniform3fv(glGetUniformLocation(lightShader.GetShaderID(), "lightColour"), 1, &lightColour[0]);

        if (lightCubeMesh) lightCubeMesh->RenderMesh();

        glUseProgram(0);
        mainWindow.swapBuffers();
    }

    if (suzanneMesh)   { suzanneMesh->ClearMesh();   delete suzanneMesh; }
    if (lightCubeMesh) { lightCubeMesh->ClearMesh(); delete lightCubeMesh; }
    if (texID) glDeleteTextures(1, &texID);
    glfwTerminate();
    return 0;
}
