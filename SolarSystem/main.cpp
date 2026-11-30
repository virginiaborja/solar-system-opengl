//  Virginia Borja
//  CSC 3503 Final Project
//  Solar System Simulation

//  Controls:
//    W/A/S/D        - Move camera
//    Q/E            - Move up / down
//    Mouse          - Look around
//    Scroll         - Zoom
//    +/-            - Speed up / slow down simulation
//    1-9, 0         - Focus camera on Sun (0) or planets 1-9
//    Tab            - Toggle planet labels overlay (console)
//    ESC            - Quit

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <iostream>
#include <vector>
#include <string>
#include <cmath>

#include "Shader.h"
#include "Camera.h"
#include "Sphere.h"
#include "Planet.h"
#include "TextureLoader.h"

// Window settings
const unsigned int SCR_WIDTH  = 1280;
const unsigned int SCR_HEIGHT = 720;

// Globals
Camera camera(glm::vec3(0.f, 10.f, 80.f));
float  lastX      = SCR_WIDTH  / 2.f;
float  lastY      = SCR_HEIGHT / 2.f;
bool   firstMouse = true;

float deltaTime   = 0.f;
float lastFrame   = 0.f;

float simSpeed    = 1.f;   // Multiplier — +/- keys
int   focusPlanet = -1;    // -1 = free camera
bool showET = false;       // Easter egg: ET

// GLFW callbacks
void framebuffer_size_callback(GLFWwindow*, int w, int h)
{
    glViewport(0, 0, w, h);
}

void mouse_callback(GLFWwindow*, double xposIn, double yposIn)
{
    float xpos = (float)xposIn;
    float ypos = (float)yposIn;

    if (firstMouse) {
        lastX = xpos; lastY = ypos;
        firstMouse = false;
    }

    float xoffset =  (xpos - lastX);
    float yoffset =  (lastY - ypos);  // Reversed: y goes bottom-to-top
    lastX = xpos;
    lastY = ypos;

    camera.ProcessMouseMovement(xoffset, yoffset);
}

void scroll_callback(GLFWwindow*, double, double yoffset)
{
    camera.ProcessMouseScroll((float)yoffset);
}

void processInput(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) camera.ProcessKeyboard(CameraMovement::FORWARD,  deltaTime);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) camera.ProcessKeyboard(CameraMovement::BACKWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) camera.ProcessKeyboard(CameraMovement::LEFT,     deltaTime);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) camera.ProcessKeyboard(CameraMovement::RIGHT,    deltaTime);
    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) camera.ProcessKeyboard(CameraMovement::DOWN,     deltaTime);
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) camera.ProcessKeyboard(CameraMovement::UP,       deltaTime);

    // Simulation speed
    static bool plusHeld  = false;
    static bool minusHeld = false;
    if (glfwGetKey(window, GLFW_KEY_EQUAL) == GLFW_PRESS && !plusHeld) {
        simSpeed = std::min(simSpeed * 2.f, 128.f);
        std::cout << "[Sim] Speed: " << simSpeed << "x\n";
        plusHeld = true;
    }
    if (glfwGetKey(window, GLFW_KEY_EQUAL) == GLFW_RELEASE) plusHeld  = false;
    if (glfwGetKey(window, GLFW_KEY_MINUS) == GLFW_PRESS && !minusHeld) {
        simSpeed = std::max(simSpeed / 2.f, 0.0625f);
        std::cout << "[Sim] Speed: " << simSpeed << "x\n";
        minusHeld = true;
    }
    if (glfwGetKey(window, GLFW_KEY_MINUS) == GLFW_RELEASE) minusHeld = false;
}

// Build a GPU mesh from SphereData
struct Mesh {
    unsigned int VAO, VBO, EBO;
    unsigned int indexCount;
};

Mesh uploadSphere(const SphereData& sd)
{
    Mesh m;
    m.indexCount = (unsigned int)sd.indices.size();

    glGenVertexArrays(1, &m.VAO);
    glGenBuffers(1, &m.VBO);
    glGenBuffers(1, &m.EBO);

    glBindVertexArray(m.VAO);

    glBindBuffer(GL_ARRAY_BUFFER, m.VBO);
    glBufferData(GL_ARRAY_BUFFER,
                 sd.vertices.size() * sizeof(float),
                 sd.vertices.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m.EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                 sd.indices.size() * sizeof(unsigned int),
                 sd.indices.data(), GL_STATIC_DRAW);

    // pos (3), normal (3), uv (2)  →  stride = 8 floats
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);
    return m;
}

// Build a flat ring quad (unit disc in XZ plane)
Mesh buildRingMesh()
{
    // A flat quad — the ring shader discards inner/outer fragments
    std::vector<float> verts = {
        // pos              normal          uv
        -1.f, 0.f, -1.f,   0.f,1.f,0.f,   0.f, 0.f,
         1.f, 0.f, -1.f,   0.f,1.f,0.f,   1.f, 0.f,
         1.f, 0.f,  1.f,   0.f,1.f,0.f,   1.f, 1.f,
        -1.f, 0.f,  1.f,   0.f,1.f,0.f,   0.f, 1.f
    };
    std::vector<unsigned int> idx = { 0,1,2, 2,3,0 };

    SphereData sd;
    sd.vertices = verts;
    sd.indices  = idx;
    return uploadSphere(sd);
}

// Skybox mesh (cube)
unsigned int buildSkyboxVAO()
{
    float skyVerts[] = {
        -1.f,  1.f, -1.f,  -1.f, -1.f, -1.f,   1.f, -1.f, -1.f,
         1.f, -1.f, -1.f,   1.f,  1.f, -1.f,  -1.f,  1.f, -1.f,
        -1.f, -1.f,  1.f,  -1.f, -1.f, -1.f,  -1.f,  1.f, -1.f,
        -1.f,  1.f, -1.f,  -1.f,  1.f,  1.f,  -1.f, -1.f,  1.f,
         1.f, -1.f, -1.f,   1.f, -1.f,  1.f,   1.f,  1.f,  1.f,
         1.f,  1.f,  1.f,   1.f,  1.f, -1.f,   1.f, -1.f, -1.f,
        -1.f, -1.f,  1.f,  -1.f,  1.f,  1.f,   1.f,  1.f,  1.f,
         1.f,  1.f,  1.f,   1.f, -1.f,  1.f,  -1.f, -1.f,  1.f,
        -1.f,  1.f, -1.f,   1.f,  1.f, -1.f,   1.f,  1.f,  1.f,
         1.f,  1.f,  1.f,  -1.f,  1.f,  1.f,  -1.f,  1.f, -1.f,
        -1.f, -1.f, -1.f,  -1.f, -1.f,  1.f,   1.f, -1.f, -1.f,
         1.f, -1.f, -1.f,  -1.f, -1.f,  1.f,   1.f, -1.f,  1.f
    };

    unsigned int skyVAO, skyVBO;
    glGenVertexArrays(1, &skyVAO);
    glGenBuffers(1, &skyVBO);
    glBindVertexArray(skyVAO);
    glBindBuffer(GL_ARRAY_BUFFER, skyVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(skyVerts), skyVerts, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
    return skyVAO;
}

// Orbit trail line VAO (circle in XZ plane)
unsigned int buildOrbitVAO(float a, float b, float inclinationDeg, int segments = 256)
{
    std::vector<float> pts;
    pts.reserve(segments * 3);
    const float PI = 3.14159265f;

    // Rotation matrix for inclination
    glm::mat4 rot(1.f);
    rot = glm::rotate(rot, glm::radians(inclinationDeg), glm::vec3(1.f, 0.f, 0.f));

    for (int i = 0; i < segments; ++i) {
        float t = 2.f * PI * i / (float)segments;

        glm::vec3 p(
            a * cosf(t),   // semi-major axis
            0.f,
            b * sinf(t)    // semi-minor axis
        );

        // Apply tilt
        p = glm::vec3(rot * glm::vec4(p, 1.f));

        pts.push_back(p.x);
        pts.push_back(p.y);
        pts.push_back(p.z);
    }

    unsigned int VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, pts.size() * sizeof(float), pts.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glBindVertexArray(0);
    return VAO;
}

// Simple orbit-line shader source (inline)
const char* orbitVertSrc = R"(
#version 330 core
layout(location=0) in vec3 aPos;
uniform mat4 MVP;
void main(){ gl_Position = MVP * vec4(aPos, 1.0); }
)";
const char* orbitFragSrc = R"(
#version 330 core
out vec4 FragColor;
void main(){ FragColor = vec4(1.0,1.0,1.0,0.12); }
)";

unsigned int buildOrbitShader()
{
    auto compile = [](GLenum type, const char* src) {
        unsigned int s = glCreateShader(type);
        glShaderSource(s, 1, &src, nullptr);
        glCompileShader(s);
        return s;
    };
    unsigned int v = compile(GL_VERTEX_SHADER,   orbitVertSrc);
    unsigned int f = compile(GL_FRAGMENT_SHADER, orbitFragSrc);
    unsigned int p = glCreateProgram();
    glAttachShader(p, v); glAttachShader(p, f);
    glLinkProgram(p);
    glDeleteShader(v); glDeleteShader(f);
    return p;
}

// Initialize all planet data
std::vector<Planet> initPlanets()
{
    // Scale notes:
    //   orbitRadius in "display AU" (1 unit ≈ 5 real AU for visual clarity)
    //   radii exaggerated so planets are visible
    //   orbitSpeed tuned for visual interest (not physically accurate)

    std::vector<Planet> planets;

    auto make = [](const std::string& name,
                   float radius, glm::vec3 color,
                   float orbitR, float orbitSpeed,
                   float rotSpeed, float tilt,
                   bool rings=false, bool sun=false,
                   bool moon=false,
                   float moonR=0.f, float moonOrbit=0.f, float moonSpeed=0.f) -> Planet
    {
        Planet p{};
        p.name          = name;
        p.radius        = radius;
        p.color         = color;
        p.orbitRadius   = orbitR;
        p.orbitSpeed    = orbitSpeed;
        p.orbitAngle    = 0.f;
        p.orbitSemiMajor = orbitR;
        p.orbitSemiMinor = orbitR * 0.92f;
        p.orbitInclination = 0.f;            // for ellipse support
        p.rotationSpeed = rotSpeed;
        p.rotationAngle = 0.f;
        p.axialTilt     = tilt;
        p.textureID     = 0;
        p.moonTextureID = 0;
        p.hasRings      = rings;
        p.isSun         = sun;
        p.hasMoon       = moon;
        p.moonRadius    = moonR;
        p.moonOrbitRadius = moonOrbit;
        p.moonOrbitSpeed  = moonSpeed;
        p.moonOrbitAngle  = 0.f;
        return p;
    };

    //                name        rad   color(r,g,b)          orbit  oSpd  rotSpd  tilt  rings  sun   moon  mR  mOrb  mSpd
    planets.push_back(make("Sun",      5.0f, {1.f,.8f,.2f},     0.f,  0.f,  0.05f,  0.f, false, true));
    planets.push_back(make("Mercury",  0.6f, {0.7f,.6f,.5f},    9.f,  0.41f, 0.01f,  0.f));
    planets.push_back(make("Venus",    0.9f, {.9f,.7f,.4f},    13.f,  0.32f, 0.008f,177.f));
    planets.push_back(make("Earth",    1.0f, {.3f,.5f,.9f},    18.f,  0.20f, 0.5f,  23.5f, false,false,true, 0.27f,2.5f,1.5f));
    planets.push_back(make("Mars",     0.7f, {.8f,.3f,.1f},    24.f,  0.15f, 0.48f, 25.f));
    planets.push_back(make("Jupiter",  2.5f, {.9f,.7f,.5f},    36.f,  0.08f, 1.2f,   3.f));
    planets.push_back(make("Saturn",   2.1f, {.9f,.8f,.5f},    48.f,  0.05f, 1.1f,  27.f, true));
    planets.push_back(make("Uranus",   1.4f, {.5f,.8f,.9f},    60.f,  0.03f, 0.8f,  98.f));
    planets.push_back(make("Neptune",  1.3f, {.3f,.4f,.9f},    70.f,  0.02f, 0.75f, 28.f));

    planets[1].orbitInclination = 7.0f;   // Mercury
    planets[2].orbitInclination = 3.4f;   // Venus
    planets[3].orbitInclination = 0.0f;   // Earth
    planets[4].orbitInclination = 1.8f;   // Mars
    planets[5].orbitInclination = 1.3f;   // Jupiter
    planets[6].orbitInclination = 2.5f;   // Saturn
    planets[7].orbitInclination = 0.8f;   // Uranus
    planets[8].orbitInclination = 1.8f;   // Neptune

    // Different ellipse shapes
    planets[1].orbitSemiMinor = planets[1].orbitSemiMajor * 0.90f;  // Mercury (more elliptical)
    planets[2].orbitSemiMinor = planets[2].orbitSemiMajor * 0.97f;  // Venus
    planets[3].orbitSemiMinor = planets[3].orbitSemiMajor * 0.98f;  // Earth (almost circular)
    planets[4].orbitSemiMinor = planets[4].orbitSemiMajor * 0.93f;  // Mars
    planets[5].orbitSemiMinor = planets[5].orbitSemiMajor * 0.99f;  // Jupiter (very circular)
    planets[6].orbitSemiMinor = planets[6].orbitSemiMajor * 0.98f;  // Saturn
    planets[7].orbitSemiMinor = planets[7].orbitSemiMajor * 0.99f;  // Uranus
    planets[8].orbitSemiMinor = planets[8].orbitSemiMajor * 0.99f;  // Neptune

    // Easter egg: ET on Neptune
    planets[8].hasMoon = true;          // reuse moon system
    planets[8].moonRadius = 0.3f;       // small alien
    planets[8].moonOrbitRadius = planets[8].radius + 0.5f; // sits near surface
    planets[8].moonOrbitSpeed = 0.0f;   // Does NOT orbit

    return planets;
}

// Load or generate textures for planets
void loadPlanetTextures(std::vector<Planet>& planets)
{
    // Try to load textures from a "textures/" folder next to the executable.
    // If files are not present, fall back to solid-color textures.
    // Place any NASA texture JPGs named below into textures/ to use them.

    std::vector<std::string> texFiles = {
        "textures/sun.jpg",
        "textures/mercury.jpg",
        "textures/venus.jpg",
        "textures/earth.jpg",
        "textures/mars.jpg",
        "textures/jupiter.jpg",
        "textures/saturn.jpg",
        "textures/uranus.jpg",
        "textures/neptune.jpg"
    };
    std::vector<std::string> moonTexFiles = {
        "", "", "",
        "textures/moon.jpg",  // Earth's moon (index 3)
        "", "", "", "", ""
    };

    for (int i = 0; i < (int)planets.size(); ++i) {
        unsigned int tid = loadTexture(texFiles[i].c_str());
        if (tid == 0) {
            unsigned char r = (unsigned char)(planets[i].color.r * 255);
            unsigned char g = (unsigned char)(planets[i].color.g * 255);
            unsigned char b = (unsigned char)(planets[i].color.b * 255);
            tid = makeColorTexture(r, g, b);
        }
        planets[i].textureID = tid;

        if (planets[i].hasMoon) {
            unsigned int mid = loadTexture(moonTexFiles[i].c_str());
            if (mid == 0) mid = makeColorTexture(180, 180, 180);
            planets[i].moonTextureID = mid;
        }
    }

    // Easter egg: make Neptune's "moon" green (ET)
    if (planets.size() > 8 && planets[8].hasMoon) {
        planets[8].moonTextureID = makeColorTexture(0, 255, 0);
    }
}

// Draw a sphere mesh
void drawSphere(const Mesh& mesh, Shader& shader,
                const glm::mat4& model,
                const glm::mat4& view,
                const glm::mat4& proj,
                unsigned int texID,
                const glm::vec3& lightPos,
                const glm::vec3& viewPos,
                bool isSun)
{
    shader.use();
    shader.setMat4("model",      model);
    shader.setMat4("view",       view);
    shader.setMat4("projection", proj);
    shader.setVec3("lightPos",   lightPos);
    shader.setVec3("viewPos",    viewPos);
    shader.setBool("isSun",      isSun);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texID);
    shader.setInt("uTexture", 0);

    glBindVertexArray(mesh.VAO);
    glDrawElements(GL_TRIANGLES, mesh.indexCount, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

// Easter Egg: ET on Neptune
void drawET(const Mesh& sphereMesh, Shader& planetShader,
    const glm::mat4& view, const glm::mat4& proj,
    const glm::vec3& neptunePos, float neptuneRadius,
    const glm::vec3& sunPos, const glm::vec3& camPos,
    unsigned int greenTex, unsigned int whiteTex, unsigned int darkTex)
{
    // ET stands on Neptune's surface
    glm::vec3 base = neptunePos + glm::vec3(0.f, neptuneRadius + 0.1f, 0.f);

    auto drawPart = [&](glm::vec3 offset, float scale, unsigned int tex) {
        glm::mat4 m = glm::mat4(1.f);
        m = glm::translate(m, base + offset);
        m = glm::scale(m, glm::vec3(scale));
        planetShader.use();
        planetShader.setMat4("model", m);
        planetShader.setMat4("view", view);
        planetShader.setMat4("projection", proj);
        planetShader.setVec3("lightPos", sunPos);
        planetShader.setVec3("viewPos", camPos);
        planetShader.setBool("isSun", false);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, tex);
        planetShader.setInt("uTexture", 0);
        glBindVertexArray(sphereMesh.VAO);
        glDrawElements(GL_TRIANGLES, sphereMesh.indexCount, GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);
        };

    // Body (small, squat)
    drawPart(glm::vec3(0.f, 0.20f, 0.f), 0.18f, greenTex);
    // Neck (thin, tall)
    drawPart(glm::vec3(0.f, 0.44f, 0.f), 0.08f, greenTex);
    // Head (big, round)
    drawPart(glm::vec3(0.f, 0.62f, 0.f), 0.22f, greenTex);
    // Left eye (big, white)
    drawPart(glm::vec3(-0.09f, 0.68f, 0.17f), 0.07f, whiteTex);
    // Right eye (big, white)
    drawPart(glm::vec3(0.09f, 0.68f, 0.17f), 0.07f, whiteTex);
    // Left pupil
    drawPart(glm::vec3(-0.09f, 0.68f, 0.23f), 0.035f, darkTex);
    // Right pupil
    drawPart(glm::vec3(0.09f, 0.68f, 0.23f), 0.035f, darkTex);
    // Left arm (reaching out)
    drawPart(glm::vec3(-0.28f, 0.30f, 0.f), 0.07f, greenTex);
    // Right arm
    drawPart(glm::vec3(0.28f, 0.30f, 0.f), 0.07f, greenTex);
    // Left hand (slightly lower)
    drawPart(glm::vec3(-0.36f, 0.22f, 0.f), 0.05f, greenTex);
    // Right hand (slightly raised — ET pointing)
    drawPart(glm::vec3(0.36f, 0.36f, 0.f), 0.05f, greenTex);
    // Glowing finger tip (white/bright)
    drawPart(glm::vec3(0.41f, 0.42f, 0.f), 0.035f, whiteTex);
    // Left leg
    drawPart(glm::vec3(-0.08f, 0.05f, 0.f), 0.07f, greenTex);
    // Right leg
    drawPart(glm::vec3(0.08f, 0.05f, 0.f), 0.07f, greenTex);
}

// main()
int main()
{
    // Init GLFW
    if (!glfwInit()) {
        std::cerr << "Failed to init GLFW\n";
        return -1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif
    glfwWindowHint(GLFW_SAMPLES, 4);  // MSAA x4

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT,
                                          "Solar System Simulation", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create GLFW window\n";
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    // GLEW
    glewExperimental = GL_TRUE;
    glewInit();

    // OpenGL state
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Load shaders
    Shader planetShader("shaders/planet.vert", "shaders/planet.frag");
    Shader sunShader   ("shaders/planet.vert", "shaders/sun.frag");
    Shader skyShader   ("shaders/skybox.vert", "shaders/skybox.frag");
    Shader ringShader  ("shaders/planet.vert", "shaders/ring.frag");

    // Build GPU meshes
    SphereData sd   = generateSphere(64, 64);
    Mesh sphereMesh = uploadSphere(sd);
    Mesh ringMesh   = buildRingMesh();
    unsigned int skyboxVAO = buildSkyboxVAO();

    // Planet data
    std::vector<Planet> planets = initPlanets();
    loadPlanetTextures(planets);

    // ET textures
    unsigned int etGreenTex = makeColorTexture(80, 120, 70);   // alien green
    unsigned int etWhiteTex = makeColorTexture(220, 220, 220);   // eye white
    unsigned int etDarkTex = makeColorTexture(20, 10, 30);   // dark pupil

    // Pre-build orbit VAOs
    std::vector<unsigned int> orbitVAOs;
    for (auto& p : planets) {
        if (!p.isSun)
            orbitVAOs.push_back(
                buildOrbitVAO(p.orbitSemiMajor, p.orbitSemiMinor, p.orbitInclination)
            );
        else
            orbitVAOs.push_back(0);
    }
    unsigned int orbitShaderProg = buildOrbitShader();

    const glm::vec3 sunPos(0.f);

    // Key state for planet focus
    int prevFocusKey = GLFW_RELEASE;

    std::cout << "\n=== Solar System Simulation ===\n";
    std::cout << "WASD  - Move  |  Mouse - Look  |  Scroll - Zoom\n";
    std::cout << "+/-   - Sim speed  |  0-9 - Focus planet  |  ESC - Quit\n\n";

    // Render loop
    while (!glfwWindowShouldClose(window))
    {
        float currentFrame = (float)glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        processInput(window);

        // Update orbital angles
        for (auto& p : planets) {
            if (!p.isSun) {
                p.orbitAngle    += p.orbitSpeed    * deltaTime * simSpeed;
                p.moonOrbitAngle += p.moonOrbitSpeed * deltaTime * simSpeed;
            }
            p.rotationAngle += p.rotationSpeed * deltaTime * simSpeed;
        }

        // Planet focus: keys 0-9
        // Key 0: Sun
        if (glfwGetKey(window, GLFW_KEY_0) == GLFW_PRESS) {
            focusPlanet = 0;
            showET = false;
            std::cout << "[Focus] Sun\n";
        }
        // Keys 1-8: planets (Mercury through Neptune)
        for (int k = GLFW_KEY_1; k <= GLFW_KEY_8; ++k) {
            if (glfwGetKey(window, k) == GLFW_PRESS) {
                int idx = k - GLFW_KEY_1 + 1;  // key 1=index 1 (Mercury) ... key 8=index 8 (Neptune)
                if (idx < (int)planets.size()) {
                    focusPlanet = idx;
                    showET = false;
                    std::cout << "[Focus] " << planets[idx].name << "\n";
                }
            }
        }
        // Key 9: ET easter egg on Neptune
        if (glfwGetKey(window, GLFW_KEY_9) == GLFW_PRESS) {
            focusPlanet = 8;
            showET = true;
            std::cout << "[Focus] ET on Neptune!\n";
        }
        // Any mouse movement cancels focus
        // (handled implicitly since camera already updated)

        // Clear
        glClearColor(0.f, 0.f, 0.f, 1.f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Matrices
        glm::mat4 view = camera.GetViewMatrix();
        glm::mat4 proj = glm::perspective(glm::radians(camera.Zoom),
                                          (float)SCR_WIDTH / (float)SCR_HEIGHT,
                                          0.1f, 500.f);

        // Draw skybox
        glDepthMask(GL_FALSE);
        skyShader.use();
        // Remove translation from view for skybox
        glm::mat4 skyView = glm::mat4(glm::mat3(view));
        skyShader.setMat4("view",       skyView);
        skyShader.setMat4("projection", proj);
        glBindVertexArray(skyboxVAO);
        glDrawArrays(GL_TRIANGLES, 0, 36);
        glBindVertexArray(0);
        glDepthMask(GL_TRUE);

        // Draw orbit trails
        glEnable(GL_BLEND);
        glUseProgram(orbitShaderProg);
        int mvpLoc = glGetUniformLocation(orbitShaderProg, "MVP");
        glm::mat4 mvp = proj * view;
        glUniformMatrix4fv(mvpLoc, 1, GL_FALSE, &mvp[0][0]);
        for (int i = 0; i < (int)planets.size(); ++i) {
            if (!planets[i].isSun && orbitVAOs[i] != 0) {
                glBindVertexArray(orbitVAOs[i]);
                glDrawArrays(GL_LINE_LOOP, 0, 256);
                glBindVertexArray(0);
            }
        }

        // Draw planets
        for (auto& p : planets)
        {
            // Compute world position
            glm::vec3 pos(0.f);
            if (!p.isSun) {
                glm::vec3 localPos(
                    p.orbitSemiMajor * cosf(p.orbitAngle),
                    0.f,
                    p.orbitSemiMinor * sinf(p.orbitAngle)
                );

                // Apply orbital inclination (tilt)
                glm::mat4 orbitRot(1.f);
                orbitRot = glm::rotate(orbitRot,
                    glm::radians(p.orbitInclination),
                    glm::vec3(1.f, 0.f, 0.f));

                pos = glm::vec3(orbitRot * glm::vec4(localPos, 1.f));
            }

            // Model matrix
            glm::mat4 model = glm::mat4(1.f);
            model = glm::translate(model, pos);
            model = glm::rotate(model, glm::radians(p.axialTilt), glm::vec3(0.f, 0.f, 1.f));
            model = glm::rotate(model, p.rotationAngle, glm::vec3(0.f, 1.f, 0.f));
            model = glm::scale(model, glm::vec3(p.radius));

            if (p.isSun) {
                sunShader.use();
                sunShader.setMat4("model",      model);
                sunShader.setMat4("view",       view);
                sunShader.setMat4("projection", proj);
                sunShader.setVec3("viewPos",    camera.Position);
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, p.textureID);
                sunShader.setInt("uTexture", 0);
            } else {
                planetShader.use();
                planetShader.setMat4("model",      model);
                planetShader.setMat4("view",       view);
                planetShader.setMat4("projection", proj);
                planetShader.setVec3("lightPos",   sunPos);
                planetShader.setVec3("viewPos",    camera.Position);
                planetShader.setBool("isSun",      false);
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, p.textureID);
                planetShader.setInt("uTexture", 0);
            }

            glBindVertexArray(sphereMesh.VAO);
            glDrawElements(GL_TRIANGLES, sphereMesh.indexCount, GL_UNSIGNED_INT, 0);
            glBindVertexArray(0);

            // Saturn's rings
            if (p.hasRings) {
                glDisable(GL_CULL_FACE);
                float ringScale = p.radius * 2.5f;
                glm::mat4 ringModel = glm::mat4(1.f);
                ringModel = glm::translate(ringModel, pos);
                ringModel = glm::rotate(ringModel, glm::radians(p.axialTilt), glm::vec3(0.f, 0.f, 1.f));
                ringModel = glm::scale(ringModel, glm::vec3(ringScale));

                ringShader.use();
                ringShader.setMat4("model",      ringModel);
                ringShader.setMat4("view",       view);
                ringShader.setMat4("projection", proj);
                ringShader.setVec3("lightPos",   sunPos);
                ringShader.setVec3("viewPos",    camera.Position);

                glBindVertexArray(ringMesh.VAO);
                glDrawElements(GL_TRIANGLES, ringMesh.indexCount, GL_UNSIGNED_INT, 0);
                glBindVertexArray(0);
                glEnable(GL_CULL_FACE);
            }

            // Earth's Moon
            if (p.hasMoon) {
                if (p.name == "Neptune") {
                    // Only draw ET when focused on Neptune (press 9)
                    if (showET) {
                        drawET(sphereMesh, planetShader,
                            view, proj,
                            pos, p.radius,
                            sunPos, camera.Position,
                            etGreenTex, etWhiteTex, etDarkTex);
                    }
                }
                else {
                    // Normal moon (Earth)
                    glm::vec3 moonPos = pos;
                    moonPos.x += p.moonOrbitRadius * cosf(p.moonOrbitAngle);
                    moonPos.z += p.moonOrbitRadius * sinf(p.moonOrbitAngle);

                    glm::mat4 moonModel = glm::translate(glm::mat4(1.f), moonPos);
                    moonModel = glm::scale(moonModel, glm::vec3(p.moonRadius));

                    planetShader.use();
                    planetShader.setMat4("model", moonModel);
                    planetShader.setMat4("view", view);
                    planetShader.setMat4("projection", proj);
                    planetShader.setVec3("lightPos", sunPos);
                    planetShader.setVec3("viewPos", camera.Position);
                    planetShader.setBool("isSun", false);
                    glActiveTexture(GL_TEXTURE0);
                    glBindTexture(GL_TEXTURE_2D, p.moonTextureID);
                    planetShader.setInt("uTexture", 0);

                    glBindVertexArray(sphereMesh.VAO);
                    glDrawElements(GL_TRIANGLES, sphereMesh.indexCount, GL_UNSIGNED_INT, 0);
                    glBindVertexArray(0);
                }
            }
        }

        // Auto-follow focused planet
        if (focusPlanet >= 0 && focusPlanet < (int)planets.size()) {
            Planet& fp = planets[focusPlanet];
            glm::vec3 fpos(0.f);
            if (!fp.isSun) {
                glm::vec3 localPos(
                    fp.orbitSemiMajor * cosf(fp.orbitAngle),
                    0.f,
                    fp.orbitSemiMinor * sinf(fp.orbitAngle)
                );
                glm::mat4 orbitRot(1.f);
                orbitRot = glm::rotate(orbitRot,
                    glm::radians(fp.orbitInclination),
                    glm::vec3(1.f, 0.f, 0.f));
                fpos = glm::vec3(orbitRot * glm::vec4(localPos, 1.f));
            }

            // For Neptune (ET), zoom in close so ET is visible
            float zoomDist = (showET)
                ? fp.radius * 3.f + 2.f    // close up for ET
                : fp.radius * 5.f + 5.f;   // normal distance

            glm::vec3 target = fpos + glm::vec3(0.f, fp.radius * 2.f, zoomDist);
            camera.Position = glm::mix(camera.Position, target, 0.02f);
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // Cleanup
    for (auto& p : planets) {
        glDeleteTextures(1, &p.textureID);
        if (p.hasMoon) glDeleteTextures(1, &p.moonTextureID);
    }

    glfwTerminate();
    return 0;
}