// ============================================================
// KUET Campus 3D Open World  Mini GTA Edition
// OpenGL 3.3 | GLFW | GLAD | GLM
//
// Systems:
// - Buildings, roads, trees, pond (original)
// - Player (third-person) + animated pedestrians/vehicles
// - Car system        (F to enter/exit,  WASD to drive)
// - Shooting          (Left-click fires bullet)
// - Interactive NPCs  (health, patrol, death animation)
// - Mission System    (N to start, 3 missions)
// - HUD               (objective, crosshair, enemy count)
// ============================================================

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <vector>
#include <algorithm>
#include <cmath>

#include "shader.h"
#include "camera.h"
#include "projection.h"
#include "draw_utils.h"
#define STB_IMAGE_IMPLEMENTATION
#include "textured_objects.h"
#include "scene_textures.h"
#include "buildings.h"
#include "environment.h"
#include "animation.h"
#include "lights.h"
#include "player.h"   // Player system
#include "car.h"      // Car system
#include "bullet.h"   // Shooting system
#include "npc.h"      // Interactive NPC system
#include "mission.h"  // Mission state machine
#include "hud.h"      // HUD + pixel-font renderer
#include "sound_manager.h"
#include "admin_interior.h"
#include "cse_interior.h"
#include "dsw_interior.h"
#include "medical_interior.h"
#include "mosque_interior.h"
#include "interior_controller.h"

// Forward declaration to keep IntelliSense symbol resolution stable.
inline void drawAdminBuilding(Shader& shader, glm::vec3 base);

// ============================================================
// Window settings
// ============================================================
unsigned int SCR_WIDTH  = 1280;
unsigned int SCR_HEIGHT = 720;

// ============================================================
// Camera
// ============================================================
Camera camera(glm::vec3(0.0f, 8.0f, 30.0f));
float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;
bool firstMouse = true;

// ============================================================
// Timing
// ============================================================
float deltaTime = 0.0f;
float lastFrame = 0.0f;
float fanAngle = 0.0f;
bool mosqueDoorOpen = false;

int currentRenderMode = 4; // 0=material only,1=texture only,2=blend,3=Phong,4=Gouraud
int currentTextureMode = 2;

SceneTextures g_sceneTex;

unsigned int containerTex, landscapeTex;

DirectionalLight sunLight;
std::vector<PointLight> g_pointLights;
SpotLight g_spotLight;
bool g_pointLightsOn = true;
bool g_globalAmbientOn = true;
bool g_emissiveMarkersOn = false;
bool g_quadViewportMode = false;
bool g_shadowsEnabled   = true;   // toggle with key 6

// Shadow mapping
unsigned int g_shadowFBO = 0;
unsigned int g_shadowMap = 0;
const unsigned int SHADOW_WIDTH  = 2048;
const unsigned int SHADOW_HEIGHT = 2048;
glm::mat4 g_lightSpaceMatrix(1.0f);

// Automatic door state struct
struct DoorState {
    glm::vec3  pivotPos;      // hinge position in world
    float      openAngle = 0.0f;   // current angle (deg)
    float      targetAngle = 0.0f;
    float      speed = 90.0f;      // deg/sec
    float      triggerRadius = 4.5f;
};
DoorState g_adminDoor;    // admin building door
DoorState g_mosqueDoor;   // mosque door
DoorState g_medicalDoor;  // medical building door
DoorState g_swcDoor;      // DSW/SWC building door
DoorState g_cseDoor;      // CSE building door

// Animations (passive, from animation.h unchanged)
std::vector<Vehicle>    vehicles;
std::vector<Pedestrian> pedestrians;

// ============================================================
// Player
// ============================================================
Player g_player;
// Movement input accumulators (set in processInput, consumed in update)
float g_moveForward = 0.0f;
float g_moveRight   = 0.0f;

// ============================================================
// Car system
// ============================================================
std::vector<CarInstance> g_cars;
bool   g_inCar  = false;   // true while player is inside a car
int    g_carIdx = -1;      // index into g_cars of current car

// ============================================================
// Bullet / Shooting system
// ============================================================
std::vector<Bullet> g_bullets;

// ============================================================
// Interactive NPCs (ambient)
// ============================================================
std::vector<NPC> g_npcs;

struct RectCollider {
    glm::vec2 min;
    glm::vec2 max;
};

std::vector<RectCollider> g_staticColliders;

// Collision radii (circle / capsule footprint in XZ)
static const float PLAYER_COLLIDE_R = 0.55f;
static const float CAR_COLLIDE_R     = 2.05f;
static const float HEADLIGHT_SPEED_THRESHOLD = 0.35f;

struct InteriorSpace {
    glm::vec3 center;
    glm::vec3 halfSize;
    glm::vec3 doorPos;
    float doorTriggerRadius;
    glm::vec3 cameraOffset;
};

enum InteriorId {
    INTERIOR_NONE = -1,
    INTERIOR_ROOM = 0,
    INTERIOR_MOSQUE = 1
};

InteriorSpace g_roomInterior {
    glm::vec3(56.0f, 1.2f, -28.0f),
    glm::vec3(6.0f, 1.45f, 6.0f),
    glm::vec3(56.0f, 0.0f, -22.5f),
    2.6f,
    glm::vec3(0.0f, 1.4f, 6.0f)
};

InteriorSpace g_mosqueInterior {
    glm::vec3(-56.0f, 1.2f, -28.0f),
    glm::vec3(4.6f, 1.2f, 4.6f),
    glm::vec3(-56.0f, 0.0f, -22.2f),
    2.8f,
    glm::vec3(0.0f, 1.6f, 5.2f)
};

int g_activeInterior = INTERIOR_NONE;

const float WORLD_MIN_X = -78.0f;
const float WORLD_MAX_X =  78.0f;
const float WORLD_MIN_Z = -68.0f;
const float WORLD_MAX_Z =  68.0f;


// ============================================================
// Mission system
// ============================================================
MissionSystem g_mission;
bool isMissionActive = false;
bool isMissionMusicPlaying = false;

// ============================================================
// HUD
// ============================================================
HUD g_hud;
SoundManager g_sound;

// Tracks approximate remaining ammo for HUD display
int g_ammoCount = 30;
float g_lastFireTime = -10.0f;
const float FIRE_COOLDOWN = 0.16f;

// ============================================================
// Function declarations
// ============================================================
void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void mouse_button_callback(GLFWwindow* window, int button, int action, int mods);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods);
void processInput(GLFWwindow* window);
void printControls();
void renderScene(Shader& shader, const glm::mat4& view, const glm::mat4& projection, const glm::vec3& eyePos, bool shadowPass = false);
void renderHUD();
void fireCurrentWeapon();
glm::mat4 makeProjectionForViewport(int width, int height);
glm::mat4 makeViewFromPose(const glm::vec3& pos, const glm::vec3& target);
void initStaticColliders();
bool collidesForPlayer(const glm::vec3& pos);
bool collidesForCar(const glm::vec3& pos, int selfCarIdx);
bool playerInsideInteriorBounds(const glm::vec3& pos, const InteriorSpace& interior);
void drawInteriorAndLandmarks(Shader& shader, const glm::vec3& eyePos);
void drawDrinkingFountain(Shader& shader, const glm::vec3& base, float t);
void resolvePlayerXZ(glm::vec3& pos);
void resolveCarXZ(glm::vec3& pos, int selfCarIdx);
void drawMosqueInteriorDetailed(Shader& shader, const InteriorSpace& interior);

// ============================================================
// MAIN
// ============================================================
int main() {
    printControls();

    // --- GLFW init ---
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4); // MSAA anti-aliasing

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "KUET Campus 3D - OpenGL", NULL, NULL);
    if (window == NULL) {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetMouseButtonCallback(window, mouse_button_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetKeyCallback(window, key_callback);

    // --- GLAD init ---
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    g_sound.init();

    // --- OpenGL state ---
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);

    // --- Load shaders ---
    Shader sceneShader("scene.vs", "scene.fs");
    Shader shadowShader("shadow.vs", "shadow.fs");

    // --- Init HUD (loads hud.vs / hud.fs) ---
    g_hud.init();

    // --- Load textures (environment + buildings use g_sceneTex.*) ---
    g_sceneTex.grass         = loadTexture("../codes/grass.jpg");
    g_sceneTex.road          = loadTexture("../codes/road.jpg");
    g_sceneTex.water         = loadTexture("../codes/poddo_pukur.jpg");
    g_sceneTex.sky           = loadTexture("../codes/sky.jpg");
    g_sceneTex.boundaryWall  = loadTexture("../codes/boundary_wall.jpg");
    g_sceneTex.wall          = loadTexture("../codes/wall.jpg");
    g_sceneTex.window        = loadTexture("../codes/window.jpg");
    g_sceneTex.mosque        = loadTexture("../codes/mosque.jpg");
    g_sceneTex.medical       = loadTexture("../codes/medical.jpg");
    g_sceneTex.kuetWood      = loadTexture("../codes/kuet_wood.jpg");
    g_sceneTex.clock         = loadTexture("../codes/clock.jpg");
    g_sceneTex.shahidMinar   = loadTexture("../codes/shahid_minar.jpg");
    g_sceneTex.wood          = loadTexture("../codes/wood.jpg");
    g_sceneTex.doorTex       = loadTexture("../codes/door.jpg");
    g_sceneTex.carpet        = loadTexture("../codes/carpet.jpg");
    g_sceneTex.mosqueCarpet  = loadTexture("../codes/carpet2.jpg");
    if (g_sceneTex.mosqueCarpet == 0) {
        g_sceneTex.mosqueCarpet = g_sceneTex.carpet;
    }
    g_sceneTex.washroomTile  = loadTexture("../codes/washroom-tile.jpg");

    containerTex  = loadTexture("../codes/container2.png");
    landscapeTex  = loadTexture("../codes/landscape.jpg");

    // Animated passive objects (animation.h unchanged)
    vehicles    = createVehicles();
    pedestrians = createPedestrians();

    // Game systems
    g_cars  = initCars();
    g_npcs  = initNPCs();
    // Simple interior NPCs (admin building)
    g_npcs.emplace_back(glm::vec3(-2.8f, 0.0f, -41.0f), 90.0f, 0.8f,
                        glm::vec3(0.22f, 0.52f, 0.72f), glm::vec3(0.18f, 0.20f, 0.30f),
                        "Admin-Staff-A");
    g_npcs.back().speed = 0.45f;
    g_npcs.emplace_back(glm::vec3(2.6f, 0.0f, -39.2f), 270.0f, 0.6f,
                        glm::vec3(0.72f, 0.45f, 0.18f), glm::vec3(0.16f, 0.18f, 0.26f),
                        "Admin-Staff-B");
    g_npcs.back().speed = 0.20f;
    g_npcs.emplace_back(glm::vec3(54.2f, 0.0f, -26.0f), 200.0f, 1.0f,
                        glm::vec3(0.92f, 0.94f, 0.96f), glm::vec3(0.32f, 0.34f, 0.38f),
                        "Medic-Staff-A");
    g_npcs.back().speed = 0.35f;
    g_npcs.emplace_back(glm::vec3(57.5f, 0.0f, -29.0f), 110.0f, 0.75f,
                        glm::vec3(0.25f, 0.55f, 0.38f), glm::vec3(0.22f, 0.24f, 0.30f),
                        "Patient-Walk-A");
    g_npcs.back().speed = 0.28f;
    initStaticColliders();

    // Scene point lights (street-lamp style)
    g_pointLights.clear();
    g_pointLightsOn = true;
    g_globalAmbientOn = true;
    g_emissiveMarkersOn = false;
    sunLight.enabled = true;
    g_spotLight.enabled = true;
    // DSW auditorium interior lights
    g_pointLights.push_back(PointLight(glm::vec3(35.0f, 6.0f, -20.0f), glm::vec3(0.05f), glm::vec3(0.95f, 0.93f, 0.88f), glm::vec3(1.0f), 1.0f, 0.06f, 0.012f));
    g_pointLights.push_back(PointLight(glm::vec3(27.0f, 6.0f, -15.0f), glm::vec3(0.04f), glm::vec3(0.92f, 0.90f, 0.84f), glm::vec3(1.0f), 1.0f, 0.06f, 0.012f));
    g_pointLights.push_back(PointLight(glm::vec3(43.0f, 6.0f, -15.0f), glm::vec3(0.04f), glm::vec3(0.92f, 0.90f, 0.84f), glm::vec3(1.0f), 1.0f, 0.06f, 0.012f));
    // Existing campus accent lights
    g_pointLights.push_back(PointLight(glm::vec3(-42.0f, 4.2f, -14.0f), glm::vec3(0.05f), glm::vec3(0.95f, 0.88f, 0.75f), glm::vec3(1.0f), 1.0f, 0.05f, 0.008f));
    g_pointLights.push_back(PointLight(glm::vec3(42.0f,  4.2f, -14.0f), glm::vec3(0.05f), glm::vec3(0.95f, 0.88f, 0.75f), glm::vec3(1.0f), 1.0f, 0.05f, 0.008f));
    g_pointLights.push_back(PointLight(glm::vec3(-4.0f,  4.2f,  0.0f), glm::vec3(0.04f), glm::vec3(0.95f, 0.88f, 0.75f), glm::vec3(1.0f), 1.0f, 0.055f, 0.010f));
    g_pointLights.push_back(PointLight(glm::vec3(-20.0f, 4.2f, 10.0f), glm::vec3(0.04f), glm::vec3(0.95f, 0.88f, 0.75f), glm::vec3(1.0f), 1.0f, 0.055f, 0.010f));
    // Admin building front light
    g_pointLights.push_back(PointLight(glm::vec3(0.0f, 5.0f, -38.0f),  glm::vec3(0.04f), glm::vec3(1.00f, 0.96f, 0.80f), glm::vec3(1.0f), 1.0f, 0.06f, 0.012f));
    // Admin interior warm ceiling lights (3)
    g_pointLights.push_back(PointLight(glm::vec3(-5.5f, 5.6f, -42.2f), glm::vec3(0.03f), glm::vec3(1.0f, 0.9f, 0.7f), glm::vec3(1.0f), 1.0f, 0.08f, 0.022f));
    g_pointLights.push_back(PointLight(glm::vec3( 0.0f, 5.8f, -40.2f), glm::vec3(0.03f), glm::vec3(1.0f, 0.9f, 0.7f), glm::vec3(1.0f), 1.0f, 0.08f, 0.022f));
    g_pointLights.push_back(PointLight(glm::vec3( 5.5f, 5.6f, -42.2f), glm::vec3(0.03f), glm::vec3(1.0f, 0.9f, 0.7f), glm::vec3(1.0f), 1.0f, 0.08f, 0.022f));
    g_pointLights.push_back(PointLight(glm::vec3( 0.0f, 4.0f, -40.0f), glm::vec3(0.03f), glm::vec3(1.0f, 0.9f, 0.7f), glm::vec3(1.0f), 1.0f, 0.09f, 0.024f));
    g_pointLights.push_back(PointLight(glm::vec3(56.0f, 5.5f, -27.0f), glm::vec3(0.06f, 0.05f, 0.04f), glm::vec3(0.92f, 0.88f, 0.78f), glm::vec3(0.85f), 1.0f, 0.07f, 0.028f));
    g_pointLights.push_back(PointLight(glm::vec3(-35.0f, 4.6f, 25.5f), glm::vec3(0.05f), glm::vec3(0.95f, 0.88f, 0.74f), glm::vec3(0.9f), 1.0f, 0.08f, 0.030f));
    g_pointLights.push_back(PointLight(glm::vec3(-35.0f, 4.8f, -20.3f), glm::vec3(0.08f, 0.08f, 0.075f), glm::vec3(0.88f, 0.88f, 0.84f), glm::vec3(0.95f), 1.0f, 0.085f, 0.028f));
    g_pointLights.push_back(PointLight(glm::vec3(-56.0f, 4.5f, -28.0f), glm::vec3(0.06f, 0.055f, 0.045f), glm::vec3(0.85f, 0.72f, 0.52f), glm::vec3(0.75f), 1.0f, 0.09f, 0.035f));

    sunLight.direction = glm::vec3(-0.3f, -1.0f, -0.2f);
    sunLight.ambient   = glm::vec3(0.20f, 0.18f, 0.15f);
    sunLight.diffuse   = glm::vec3(1.0f, 0.95f, 0.8f);
    sunLight.specular  = glm::vec3(1.0f, 0.96f, 0.90f);

    for (auto& light : g_pointLights) {
        light.k_c = 1.0f;
        light.k_l = 0.09f;
        light.k_q = 0.032f;
    }

    // ---- Setup Shadow Mapping FBO ----
    glGenFramebuffers(1, &g_shadowFBO);
    glGenTextures(1, &g_shadowMap);
    glBindTexture(GL_TEXTURE_2D, g_shadowMap);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, SHADOW_WIDTH, SHADOW_HEIGHT, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    float borderColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);
    glBindFramebuffer(GL_FRAMEBUFFER, g_shadowFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, g_shadowMap, 0);
    glDrawBuffer(GL_NONE); glReadBuffer(GL_NONE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    // ---- Door pivot positions ----
    g_adminDoor.pivotPos      = glm::vec3(-1.5f, 0.0f, -32.4f); // admin front door hinge
    g_adminDoor.triggerRadius = 8.0f;
    g_mosqueDoor.pivotPos      = glm::vec3(-56.0f, 0.0f, -20.8f);
    g_mosqueDoor.triggerRadius = 3.5f;
    g_medicalDoor.pivotPos      = glm::vec3(56.0f, 0.0f, -22.7f);
    g_medicalDoor.triggerRadius = 3.8f;
    g_swcDoor.pivotPos      = glm::vec3(33.0f, 0.0f, -12.9f);
    g_swcDoor.triggerRadius = 7.0f;
    g_cseDoor.pivotPos      = glm::vec3(-36.8f, 0.0f, -13.9f);
    g_cseDoor.triggerRadius = 7.0f;

    g_spotLight.cutOff = glm::cos(glm::radians(12.0f));
    g_spotLight.outerCutOff = glm::cos(glm::radians(18.0f));
    g_spotLight.ambient = glm::vec3(0.03f, 0.03f, 0.03f);
    g_spotLight.diffuse = glm::vec3(1.0f, 0.98f, 0.90f);
    g_spotLight.specular = glm::vec3(1.0f);
    g_spotLight.k_l = 0.06f;
    g_spotLight.k_q = 0.012f;

    // --- Render loop ---
    while (!glfwWindowShouldClose(window)) {
        float currentFrame = (float)glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;
        fanAngle = std::fmod(fanAngle + 200.0f * deltaTime, 360.0f);

        static float smoothedDt = 1.0f / 60.0f;
        smoothedDt = glm::mix(smoothedDt, deltaTime, 0.10f);
        float simDt = glm::clamp(smoothedDt, 0.0f, 1.0f / 30.0f);

        processInput(window);

        // ---- Player / Car Movement --------------------------------------
        glm::vec3 prevPlayerPos = g_player.position;
        glm::vec3 prevCarPos(0.0f);
        if (g_inCar && g_carIdx >= 0) {
            prevCarPos = g_cars[g_carIdx].position;
        }

        if (g_inCar && g_carIdx >= 0) {
            g_cars[g_carIdx].update(g_moveForward, g_moveRight, simDt);
            glm::vec3 carTarget = g_cars[g_carIdx].position;
            float carDistXZ = glm::length(glm::vec2(carTarget.x - prevCarPos.x, carTarget.z - prevCarPos.z));
            int carSteps = (int)std::ceil(carDistXZ / 0.85f);
            if (carSteps < 1) carSteps = 1;
            if (carSteps > 12) carSteps = 12;
            bool carHit = false;
            for (int s = 1; s <= carSteps; ++s) {
                glm::vec3 test = glm::mix(prevCarPos, carTarget, (float)s / (float)carSteps);
                if (collidesForCar(test, g_carIdx)) {
                    g_cars[g_carIdx].position = glm::mix(prevCarPos, carTarget, (float)(s - 1) / (float)carSteps);
                    resolveCarXZ(g_cars[g_carIdx].position, g_carIdx);
                    carHit = true;
                    break;
                }
            }
            if (!carHit) {
                g_cars[g_carIdx].position = carTarget;
                resolveCarXZ(g_cars[g_carIdx].position, g_carIdx);
            }
            if (collidesForCar(g_cars[g_carIdx].position, g_carIdx)) {
                g_cars[g_carIdx].position = prevCarPos;
            }
        } else {
            g_player.update(g_moveForward, g_moveRight, simDt, camera.TPYaw);
            if (g_activeInterior == INTERIOR_NONE) {
                glm::vec3 desired = g_player.position;
                glm::vec3 delta = desired - prevPlayerPos;
                float moveXZ = glm::length(glm::vec2(delta.x, delta.z));
                int pSteps = (int)std::ceil(moveXZ / (PLAYER_COLLIDE_R * 0.42f));
                if (pSteps < 1) pSteps = 1;
                if (pSteps > 16) pSteps = 16;
                g_player.position = prevPlayerPos;
                for (int s = 1; s <= pSteps; ++s) {
                    g_player.position += delta / (float)pSteps;
                    resolvePlayerXZ(g_player.position);
                }
            }
            if (collidesForPlayer(g_player.position)) {
                glm::vec3 candidate = g_player.position;
                glm::vec3 testX(prevPlayerPos.x, prevPlayerPos.y, candidate.z);
                glm::vec3 testZ(candidate.x, prevPlayerPos.y, prevPlayerPos.z);
                if (!collidesForPlayer(testX)) {
                    g_player.position = testX;
                } else if (!collidesForPlayer(testZ)) {
                    g_player.position = testZ;
                } else {
                    g_player.position = prevPlayerPos;
                }
            }
        }

        if (g_inCar && g_carIdx >= 0) {
            g_sound.updateCarEngine(true, std::fabs(g_cars[g_carIdx].forwardSpeed));
        } else {
            g_sound.updateCarEngine(false, 0.0f);
        }
        //Used later by player/car
        g_moveForward = 0.0f;
        g_moveRight   = 0.0f;

        // Camera tracking 
        if (camera.Mode == CAM_THIRD_PERSON) {
            if (g_activeInterior != INTERIOR_NONE) {
                const InteriorSpace& interior = (g_activeInterior == INTERIOR_ROOM) ? g_roomInterior : g_mosqueInterior;
                glm::vec3 desiredPos = g_player.position + interior.cameraOffset;
                camera.Position = glm::mix(camera.Position, desiredPos, 0.20f);
                camera.TPTarget = g_player.position;
                camera.Front = glm::normalize(g_player.position + glm::vec3(0.0f, 1.0f, 0.0f) - camera.Position);
                camera.Right = glm::normalize(glm::cross(camera.Front, camera.WorldUp));
                camera.Up = glm::normalize(glm::cross(camera.Right, camera.Front));
            } else {
                glm::vec3 camTarget = g_inCar && g_carIdx >= 0
                    ? g_cars[g_carIdx].position + glm::vec3(0, 0.8f, 0)
                    : g_player.position;
                camera.UpdateThirdPerson(camTarget);
            }
        }

        // Passive animation (animation.h unchanged)
        for (auto& v : vehicles)    v.update(simDt);
        for (auto& p : pedestrians) p.update(simDt);

        //Bullets 
        for (auto& b : g_bullets) b.update(simDt);

        //Ambient interactive NPCs 
        for (auto& n : g_npcs) n.update(simDt);

        //Mission system 
        {
            glm::vec3 playerPos = g_player.position;
            glm::vec3 carPos    = (g_inCar && g_carIdx >= 0)
                                  ? g_cars[g_carIdx].position
                                  : playerPos;
            g_mission.update(simDt, playerPos, g_inCar, carPos);
        }

        bool missionRunning = g_mission.isStarted() && !g_mission.isComplete();
        isMissionActive = missionRunning;
        if (missionRunning && !isMissionMusicPlaying) {
            g_sound.stopBackgroundMusic();
            g_sound.playMissionMusic();
            isMissionMusicPlaying = true;
        } else if (!missionRunning && isMissionMusicPlaying) {
            g_sound.stopMissionMusic();
            isMissionMusicPlaying = false;
            g_sound.playBackgroundMusic();
        }

        // Bullet NPC collision (distance + AABB, both pools) 
        for (auto& b : g_bullets) {
            if (!b.alive) continue;

            // 1. Ambient NPCs
            for (auto& n : g_npcs) {
                if (!n.alive) continue;
                if (n.hitTestDistance(b.position) || n.hitTest(b.position)) {
                    b.alive = false;
                    bool wasAlive = n.alive;
                    n.takeDamage(34);
                    if (wasAlive && !n.alive) {
                        g_ammoCount += 10;
                    }
                    g_sound.playHit();
                    break;
                }
            }
            if (!b.alive) continue;

            // 2. Mission enemy NPCs
            bool missionKill = false;
            if (g_mission.checkBulletHit(b.position, &missionKill)) {
                b.alive = false;
                if (missionKill) {
                    g_ammoCount += 10;
                }
                g_sound.playHit();
            }
        }
        pruneBullets(g_bullets);

        // ---- Door smooth animation update ----
        auto updateDoor = [&](DoorState& door, glm::vec3 nearPos) {
            float dist = glm::length(glm::vec2(nearPos.x - door.pivotPos.x, nearPos.z - door.pivotPos.z));
            door.targetAngle = (dist < door.triggerRadius) ? 85.0f : 0.0f;
            float delta = door.targetAngle - door.openAngle;
            float step  = door.speed * simDt;
            if (std::fabs(delta) < step) door.openAngle = door.targetAngle;
            else door.openAngle += (delta > 0 ? step : -step);
        };
        glm::vec3 nearObserver = camera.Position;
        updateDoor(g_adminDoor,  nearObserver);
        updateDoor(g_medicalDoor, nearObserver);
        updateDoor(g_swcDoor, nearObserver);
        updateDoor(g_cseDoor, nearObserver);

        float mosqueDoorDistPlayer = glm::length(glm::vec2(g_player.position.x - g_mosqueDoor.pivotPos.x,
                                                            g_player.position.z - g_mosqueDoor.pivotPos.z));
        float mosqueDoorDistCamera = glm::length(glm::vec2(camera.Position.x - g_mosqueDoor.pivotPos.x,
                                                            camera.Position.z - g_mosqueDoor.pivotPos.z));
        float mosqueDoorDist = (mosqueDoorDistPlayer < mosqueDoorDistCamera) ? mosqueDoorDistPlayer : mosqueDoorDistCamera;
        if (g_inCar && g_carIdx >= 0) {
            float mosqueDoorDistCar = glm::length(glm::vec2(g_cars[g_carIdx].position.x - g_mosqueDoor.pivotPos.x,
                                                            g_cars[g_carIdx].position.z - g_mosqueDoor.pivotPos.z));
            mosqueDoorDist = (mosqueDoorDist < mosqueDoorDistCar) ? mosqueDoorDist : mosqueDoorDistCar;
        }
        mosqueDoorOpen = (mosqueDoorDist < 4.0f);
        g_mosqueDoor.targetAngle = mosqueDoorOpen ? 85.0f : 0.0f;
        float mosqueDelta = g_mosqueDoor.targetAngle - g_mosqueDoor.openAngle;
        float mosqueStep = g_mosqueDoor.speed * simDt;
        if (std::fabs(mosqueDelta) < mosqueStep) g_mosqueDoor.openAngle = g_mosqueDoor.targetAngle;
        else g_mosqueDoor.openAngle += (mosqueDelta > 0 ? mosqueStep : -mosqueStep);

        // ---- Compute shadow light-space matrix (from sun direction) ----
        {
            glm::vec3 lightDir = glm::normalize(glm::vec3(-0.3f, -1.0f, -0.5f));
            glm::vec3 lightPos = -lightDir * 80.0f; // far enough to cover scene
            float orthoRadius  = 90.0f;
            glm::mat4 lightProj  = glm::ortho(-orthoRadius, orthoRadius, -orthoRadius, orthoRadius, 1.0f, 300.0f);
            glm::mat4 lightView  = glm::lookAt(lightPos, glm::vec3(0.0f), glm::vec3(0,1,0));
            g_lightSpaceMatrix   = lightProj * lightView;
        }

        // ---- Shadow depth pre-pass ----
        if (g_shadowsEnabled) {
            glViewport(0, 0, SHADOW_WIDTH, SHADOW_HEIGHT);
            glBindFramebuffer(GL_FRAMEBUFFER, g_shadowFBO);
            glClear(GL_DEPTH_BUFFER_BIT);
            glm::mat4 view       = camera.GetViewMatrix();
            glm::mat4 projection = makeProjectionForViewport(SCR_WIDTH, SCR_HEIGHT);
            renderScene(shadowShader, view, projection, camera.Position, true);
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
        }

        glViewport(0, 0, SCR_WIDTH, SCR_HEIGHT);
        glClearColor(0.75f, 0.88f, 0.98f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Bind shadow map to texture unit 1 for scene shader
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, g_shadowMap);
        sceneShader.use();
        sceneShader.setInt("shadowMap", 1);
        sceneShader.setMat4("lightSpaceMatrix", g_lightSpaceMatrix);
        sceneShader.setBool("shadowsEnabled", g_shadowsEnabled);

        if (!g_quadViewportMode) {
            glViewport(0, 0, SCR_WIDTH, SCR_HEIGHT);
            glm::mat4 view = camera.GetViewMatrix();
            glm::mat4 projection = makeProjectionForViewport(SCR_WIDTH, SCR_HEIGHT);
            renderScene(sceneShader, view, projection, camera.Position);
        } else {
            int halfW = SCR_WIDTH / 2;
            int halfH = SCR_HEIGHT / 2;

            // Top-left: active gameplay camera
            glViewport(0, halfH, halfW, halfH);
            renderScene(sceneShader,
                camera.GetViewMatrix(),
                makeProjectionForViewport(halfW, halfH),
                camera.Position);

            // Top-right: aerial overview
            glm::vec3 camAerial(0.0f, 95.0f, 0.1f);
            glm::vec3 targetAerial(0.0f, 0.0f, 0.0f);
            glViewport(halfW, halfH, halfW, halfH);
            renderScene(sceneShader,
                makeViewFromPose(camAerial, targetAerial),
                makeProjectionForViewport(halfW, halfH),
                camAerial);

            // Bottom-left: street-side cinematic
            glm::vec3 camStreet(-58.0f, 8.0f, 12.0f);
            glm::vec3 targetStreet(0.0f, 1.5f, 0.0f);
            glViewport(0, 0, halfW, halfH);
            renderScene(sceneShader,
                makeViewFromPose(camStreet, targetStreet),
                makeProjectionForViewport(halfW, halfH),
                camStreet);

            // Bottom-right: front gate view
            glm::vec3 camGate(0.0f, 12.0f, 72.0f);
            glm::vec3 targetGate(0.0f, 2.0f, 12.0f);
            glViewport(halfW, 0, halfW, halfH);
            renderScene(sceneShader,
                makeViewFromPose(camGate, targetGate),
                makeProjectionForViewport(halfW, halfH),
                camGate);
        }

        // HUD (rendered after 3-D scene, before swap) 
        renderHUD();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    g_sound.shutdown();
    glfwTerminate();

    return 0;
}

glm::mat4 makeProjectionForViewport(int width, int height) {
    float safeH = (height <= 0) ? 1.0f : (float)height;
    float aspect = (float)width / safeH;
    return myPerspective(glm::radians(camera.Zoom), aspect, 0.1f, 300.0f);
}

glm::mat4 makeViewFromPose(const glm::vec3& pos, const glm::vec3& target) {
    return glm::lookAt(pos, target, glm::vec3(0.0f, 1.0f, 0.0f));
}

bool playerInsideInteriorBounds(const glm::vec3& pos, const InteriorSpace& interior) {
    glm::vec3 minP = interior.center - interior.halfSize;
    glm::vec3 maxP = interior.center + interior.halfSize;
    const float margin = 0.30f;
    return pos.x >= minP.x + margin && pos.x <= maxP.x - margin &&
           pos.z >= minP.z + margin && pos.z <= maxP.z - margin;
}

void drawInteriorAndLandmarks(Shader& shader, const glm::vec3& eyePos) {
    (void)eyePos;
    glm::mat4 model;

    // Road connections from main cross-road (z=-10) to new medical/mosque entries.
    model = buildModelMatrix(glm::vec3(56.0f, 0.07f, -16.4f), glm::vec3(4.8f, 0.08f, 12.8f));
    drawTexturedCube(shader, model, glm::vec3(1.0f), 1, g_sceneTex.road, glm::vec2(1.2f, 3.2f));
    model = buildModelMatrix(glm::vec3(-56.0f, 0.07f, -16.4f), glm::vec3(4.8f, 0.08f, 12.8f));
    drawTexturedCube(shader, model, glm::vec3(1.0f), 1, g_sceneTex.road, glm::vec2(1.2f, 3.2f));
    // Stop bars near both entrances.
    model = buildModelMatrix(glm::vec3(56.0f, 0.11f, -22.5f), glm::vec3(2.2f, 0.02f, 0.35f));
    drawCube(shader, model, glm::vec3(0.92f, 0.92f, 0.92f));
    model = buildModelMatrix(glm::vec3(-56.0f, 0.11f, -22.5f), glm::vec3(2.2f, 0.02f, 0.35f));
    drawCube(shader, model, glm::vec3(0.92f, 0.92f, 0.92f));

    // ---------------------------------------------------------------------
    // 3D Medical block: base + plinth + roof + front columns + clock tower.
    // ---------------------------------------------------------------------
    {
        const glm::vec3 medBase(56.0f, 2.0f, -28.0f);
        const float medW = 10.0f;
        const float medH = 5.4f;
        const float medD = 10.0f;
        const float wallT = 0.32f;
        const float entryW = 2.80f;
        const float entryTopY = 2.25f;

        // Medical shell with real front opening
        // Keep back wall hidden while the entrance is open so doorway view is not blocked.
        if (g_medicalDoor.openAngle < 8.0f) {
            model = buildModelMatrix(medBase + glm::vec3(0.0f, 0.0f, -medD * 0.5f + wallT * 0.5f), glm::vec3(medW, medH, wallT));
            drawTexturedCube(shader, model, glm::vec3(1.0f), currentTextureMode, g_sceneTex.wall, glm::vec2(1.5f, 1.0f));
        }

        model = buildModelMatrix(medBase + glm::vec3(-medW * 0.5f + wallT * 0.5f, 0.0f, 0.0f), glm::vec3(wallT, medH, medD));
        drawTexturedCube(shader, model, glm::vec3(1.0f), currentTextureMode, g_sceneTex.wall, glm::vec2(1.5f, 1.0f));
        model = buildModelMatrix(medBase + glm::vec3( medW * 0.5f - wallT * 0.5f, 0.0f, 0.0f), glm::vec3(wallT, medH, medD));
        drawTexturedCube(shader, model, glm::vec3(1.0f), currentTextureMode, g_sceneTex.wall, glm::vec2(1.5f, 1.0f));

        // Front wall pieces around the entrance: hidden when door opens to
        // prevent overlap / Z-fighting with the interior geometry behind them.
        const bool showMedFrontWall = (g_medicalDoor.openAngle < 10.0f);

        const float entryCenterX = 0.0f;
        const float sideFrontW = (medW - entryW) * 0.5f;

        if (showMedFrontWall) {
            // Left front segment
            model = buildModelMatrix(medBase + glm::vec3(entryCenterX - (entryW * 0.5f + sideFrontW * 0.5f), 0.0f, medD * 0.5f - wallT * 0.5f),
                                     glm::vec3(sideFrontW, medH, wallT));
            drawTexturedCube(shader, model, glm::vec3(1.0f), currentTextureMode, g_sceneTex.wall, glm::vec2(1.5f, 1.0f));

            // Right front segment
            model = buildModelMatrix(medBase + glm::vec3(entryCenterX + (entryW * 0.5f + sideFrontW * 0.5f), 0.0f, medD * 0.5f - wallT * 0.5f),
                                     glm::vec3(sideFrontW, medH, wallT));
            drawTexturedCube(shader, model, glm::vec3(1.0f), currentTextureMode, g_sceneTex.wall, glm::vec2(1.5f, 1.0f));

            // Lintel above entrance
            const float lintelCenterY = (entryTopY + medH) * 0.5f;
            model = buildModelMatrix(medBase + glm::vec3(entryCenterX, lintelCenterY - medH * 0.5f, medD * 0.5f - wallT * 0.5f),
                                     glm::vec3(entryW, medH - entryTopY, wallT));
            drawTexturedCube(shader, model, glm::vec3(1.0f), currentTextureMode, g_sceneTex.wall, glm::vec2(1.0f, 1.0f));
        }
    }
    model = buildModelMatrix(glm::vec3(56.0f, 0.4f, -28.0f), glm::vec3(11.0f, 0.8f, 11.0f));
    drawCube(shader, model, glm::vec3(0.72f, 0.72f, 0.70f));
    model = buildModelMatrix(glm::vec3(56.0f, 4.95f, -28.0f), glm::vec3(10.4f, 0.5f, 10.4f));
    drawCube(shader, model, glm::vec3(0.26f, 0.27f, 0.29f));

    // Front medical sign panel (single mapped texture, avoids repeated overlap look)
    model = buildModelMatrix(glm::vec3(56.0f, 3.25f, -22.86f), glm::vec3(6.6f, 1.1f, 0.08f));
    drawTexturedCube(shader, model, glm::vec3(1.0f), currentTextureMode, g_sceneTex.medical, glm::vec2(1.0f, 1.0f));

    for (float x : {52.4f, 54.8f, 57.2f, 59.6f}) {
        model = buildModelMatrix(glm::vec3(x, 1.65f, -22.9f), glm::vec3(0.40f, 2.9f, 0.40f));
        drawCylinder(shader, model, glm::vec3(0.92f, 0.92f, 0.90f), 24.0f);
    }
    // Medical entrance frame (open center so interior is visible from outside).
    model = buildModelMatrix(glm::vec3(55.02f, 1.15f, -22.96f), glm::vec3(0.24f, 2.4f, 0.34f));
    drawCube(shader, model, glm::vec3(0.90f, 0.90f, 0.90f));
    model = buildModelMatrix(glm::vec3(56.98f, 1.15f, -22.96f), glm::vec3(0.24f, 2.4f, 0.34f));
    drawCube(shader, model, glm::vec3(0.90f, 0.90f, 0.90f));
    model = buildModelMatrix(glm::vec3(56.0f, 2.25f, -22.96f), glm::vec3(2.80f, 0.22f, 0.34f));
    drawCube(shader, model, glm::vec3(0.90f, 0.90f, 0.90f));
    // Auto-opening medical double door (camera proximity)
    {
        const float leafW = 0.98f;
        const float leafH = 1.9f;
        const float leafT = 0.12f;

        // Left leaf (hinge at left outer edge)
        glm::mat4 leftDoor = glm::mat4(1.0f);
        leftDoor = glm::translate(leftDoor, glm::vec3(55.48f - leafW * 0.5f, 1.0f, -22.76f));
        leftDoor = glm::rotate(leftDoor, glm::radians(g_medicalDoor.openAngle), glm::vec3(0.0f, 1.0f, 0.0f));
        leftDoor = glm::translate(leftDoor, glm::vec3(leafW * 0.5f, 0.0f, 0.0f));
        leftDoor = glm::scale(leftDoor, glm::vec3(leafW, leafH, leafT));
        drawCube(shader, leftDoor, glm::vec3(0.35f, 0.20f, 0.08f));

        // Right leaf (hinge at right outer edge)
        glm::mat4 rightDoor = glm::mat4(1.0f);
        rightDoor = glm::translate(rightDoor, glm::vec3(56.52f + leafW * 0.5f, 1.0f, -22.76f));
        rightDoor = glm::rotate(rightDoor, glm::radians(-g_medicalDoor.openAngle), glm::vec3(0.0f, 1.0f, 0.0f));
        rightDoor = glm::translate(rightDoor, glm::vec3(-leafW * 0.5f, 0.0f, 0.0f));
        rightDoor = glm::scale(rightDoor, glm::vec3(leafW, leafH, leafT));
        drawCube(shader, rightDoor, glm::vec3(0.35f, 0.20f, 0.08f));
    }
    model = buildModelMatrix(glm::vec3(56.0f, 2.25f, -22.80f), glm::vec3(2.8f, 0.14f, 0.12f));
    drawCube(shader, model, glm::vec3(0.18f, 0.18f, 0.18f));
    model = buildModelMatrix(glm::vec3(56.78f, 1.0f, -22.68f), glm::vec3(0.06f, 0.06f, 0.06f));
    drawSphere(shader, model, glm::vec3(0.85f, 0.80f, 0.30f));

    // Always render medical interior behind entrance for visible room depth.
    drawMedicalInterior(shader, glm::vec3(g_roomInterior.center.x, 0.0f, g_roomInterior.center.z));


    // Clock tower removed from medical building -- now on mosque (see below)


    // ---------------------------------------------------------------------
    // 3D Mosque: shell with real entrance opening for visible interior.
    // ---------------------------------------------------------------------
    {
        const glm::vec3 mosqueBase(-56.0f, 2.0f, -28.0f);
        const float mW = 11.0f;
        const float mH = 4.0f;
        const float mD = 11.0f;
        const float wallT = 0.32f;
        const float entryW = 2.8f;
        const float entryTopY = 2.3f;

        model = buildModelMatrix(mosqueBase + glm::vec3(0.0f, 0.0f, -mD * 0.5f + wallT * 0.5f), glm::vec3(mW, mH, wallT));
        drawTexturedCube(shader, model, glm::vec3(1.0f), currentTextureMode, g_sceneTex.wall, glm::vec2(1.0f, 1.0f));

        model = buildModelMatrix(mosqueBase + glm::vec3(-mW * 0.5f + wallT * 0.5f, 0.0f, 0.0f), glm::vec3(wallT, mH, mD));
        drawTexturedCube(shader, model, glm::vec3(1.0f), currentTextureMode, g_sceneTex.wall, glm::vec2(1.0f, 1.0f));
        model = buildModelMatrix(mosqueBase + glm::vec3( mW * 0.5f - wallT * 0.5f, 0.0f, 0.0f), glm::vec3(wallT, mH, mD));
        drawTexturedCube(shader, model, glm::vec3(1.0f), currentTextureMode, g_sceneTex.wall, glm::vec2(1.0f, 1.0f));

        const float sideFrontW = (mW - entryW) * 0.5f;
        model = buildModelMatrix(mosqueBase + glm::vec3(-(entryW * 0.5f + sideFrontW * 0.5f), 0.0f, mD * 0.5f - wallT * 0.5f),
                                 glm::vec3(sideFrontW, mH, wallT));
        drawTexturedCube(shader, model, glm::vec3(1.0f), currentTextureMode, g_sceneTex.mosque, glm::vec2(1.0f, 1.0f));
        model = buildModelMatrix(mosqueBase + glm::vec3((entryW * 0.5f + sideFrontW * 0.5f), 0.0f, mD * 0.5f - wallT * 0.5f),
                                 glm::vec3(sideFrontW, mH, wallT));
        drawTexturedCube(shader, model, glm::vec3(1.0f), currentTextureMode, g_sceneTex.mosque, glm::vec2(1.0f, 1.0f));

        const float lintelCenterY = (entryTopY + mH) * 0.5f;
        model = buildModelMatrix(mosqueBase + glm::vec3(0.0f, lintelCenterY - mH * 0.5f, mD * 0.5f - wallT * 0.5f),
                                 glm::vec3(entryW, mH - entryTopY, wallT));
        drawTexturedCube(shader, model, glm::vec3(1.0f), currentTextureMode, g_sceneTex.mosque, glm::vec2(1.0f, 1.0f));
    }
    model = buildModelMatrix(glm::vec3(-56.0f, 0.4f, -28.0f), glm::vec3(12.0f, 0.8f, 12.0f));
    drawCube(shader, model, glm::vec3(0.76f, 0.74f, 0.70f));
    model = buildModelMatrix(glm::vec3(-56.0f, 4.25f, -28.0f), glm::vec3(11.4f, 0.5f, 11.4f));
    drawCube(shader, model, glm::vec3(0.32f, 0.34f, 0.35f));

    model = buildModelMatrix(glm::vec3(-56.0f, 5.65f, -28.0f), glm::vec3(4.8f, 2.5f, 4.8f));
    drawSphere(shader, model, glm::vec3(0.86f, 0.90f, 0.84f), 36.0f);

    // 3D Clock tower on mosque (above dome)
    {
        // Tower body
        model = buildModelMatrix(glm::vec3(-56.0f, 8.6f, -28.0f), glm::vec3(2.0f, 3.5f, 2.0f));
        drawCube(shader, model, glm::vec3(0.86f, 0.88f, 0.84f));
        model = buildModelMatrix(glm::vec3(-56.0f, 10.5f, -28.0f), glm::vec3(2.5f, 0.30f, 2.5f));
        drawCube(shader, model, glm::vec3(0.30f, 0.32f, 0.33f));
        // Clock face (front face, facing south)
        glm::mat4 cDial = glm::mat4(1.0f);
        cDial = glm::translate(cDial, glm::vec3(-56.0f, 9.3f, -26.92f));
        cDial = glm::rotate(cDial, glm::radians(90.0f), glm::vec3(1, 0, 0));
        cDial = glm::scale(cDial, glm::vec3(0.82f, 0.08f, 0.82f));
        drawCylinder(shader, cDial, glm::vec3(0.95f, 0.95f, 0.93f), 28.0f);
        glm::mat4 cFace = buildModelMatrix(glm::vec3(-56.0f, 9.3f, -26.84f), glm::vec3(1.35f, 1.35f, 0.03f));
        drawTexturedCube(shader, cFace, glm::vec3(1.0f), currentTextureMode, g_sceneTex.clock, glm::vec2(1.0f, 1.0f));
        // Tick marks
        for (int i = 0; i < 12; ++i) {
            float a = glm::radians(i * 30.0f);
            float cx = -56.0f + std::cos(a) * 0.62f;
            float cy = 9.3f + std::sin(a) * 0.62f;
            float tickH = (i % 3 == 0) ? 0.14f : 0.09f;
            model = buildModelMatrix(glm::vec3(cx, cy, -26.79f), glm::vec3(0.04f, tickH, 0.03f));
            drawCube(shader, model, glm::vec3(0.20f, 0.20f, 0.22f));
        }
        // Animated hands (second, minute, hour)
        float ct = (float)glfwGetTime();
        float cSecAngle  = -glm::radians(std::fmod(ct * 6.0f, 360.0f));
        float cMinAngle  = -glm::radians(std::fmod(ct * 0.1f, 360.0f));
        float cHourAngle = -glm::radians(std::fmod(ct * (1.0f / 120.0f), 360.0f));
        glm::mat4 cBase = glm::translate(glm::mat4(1.0f), glm::vec3(-56.0f, 9.3f, -26.78f));
        glm::mat4 cHSec = glm::rotate(cBase, cSecAngle, glm::vec3(0, 0, 1));
        cHSec = glm::scale(cHSec, glm::vec3(0.035f, 0.74f, 0.03f));
        drawCube(shader, cHSec, glm::vec3(0.82f, 0.15f, 0.12f));
        glm::mat4 cHMin = glm::rotate(cBase, cMinAngle,  glm::vec3(0, 0, 1));
        cHMin = glm::scale(cHMin, glm::vec3(0.055f, 0.60f, 0.03f));
        drawCube(shader, cHMin, glm::vec3(0.22f, 0.22f, 0.25f));
        glm::mat4 cHHr = glm::rotate(cBase, cHourAngle, glm::vec3(0, 0, 1));
        cHHr = glm::scale(cHHr, glm::vec3(0.075f, 0.36f, 0.03f));
        drawCube(shader, cHHr, glm::vec3(0.22f, 0.22f, 0.25f));
        // Centre pip
        model = buildModelMatrix(glm::vec3(-56.0f, 9.3f, -26.76f), glm::vec3(0.045f));
        drawSphere(shader, model, glm::vec3(0.35f));
    }


    for (glm::vec2 corner : { glm::vec2(-60.6f, -32.6f), glm::vec2(-51.4f, -32.6f), glm::vec2(-60.6f, -23.4f), glm::vec2(-51.4f, -23.4f) }) {
        model = buildModelMatrix(glm::vec3(corner.x, 3.0f, corner.y), glm::vec3(0.8f, 6.0f, 0.8f));
        drawCylinder(shader, model, glm::vec3(0.88f, 0.90f, 0.86f), 22.0f);
        model = buildModelMatrix(glm::vec3(corner.x, 6.35f, corner.y), glm::vec3(1.05f, 0.5f, 1.05f));
        drawCube(shader, model, glm::vec3(0.30f, 0.31f, 0.32f));
        model = buildModelMatrix(glm::vec3(corner.x, 7.15f, corner.y), glm::vec3(0.45f, 1.1f, 0.45f));
        drawCone(shader, model, glm::vec3(0.80f, 0.85f, 0.80f), 24.0f);
    }

    if (!mosqueDoorOpen) {
        model = buildModelMatrix(glm::vec3(-56.0f, 1.0f, -22.0f), glm::vec3(4.8f, 2.0f, 1.2f));
        drawCube(shader, model, glm::vec3(0.90f, 0.90f, 0.88f));
    }

    // Front frame + wall section around the entrance.
    model = buildModelMatrix(glm::vec3(-57.28f, 1.15f, -23.08f), glm::vec3(0.24f, 2.3f, 0.22f));
    drawCube(shader, model, glm::vec3(0.92f, 0.92f, 0.90f));
    model = buildModelMatrix(glm::vec3(-54.72f, 1.15f, -23.08f), glm::vec3(0.24f, 2.3f, 0.22f));
    drawCube(shader, model, glm::vec3(0.92f, 0.92f, 0.90f));
    model = buildModelMatrix(glm::vec3(-56.0f, 2.15f, -23.08f), glm::vec3(2.8f, 0.30f, 0.22f));
    drawCube(shader, model, glm::vec3(0.92f, 0.92f, 0.90f));

    // Mosque front door panel: hidden when player is close (< 4.0f).
    if (!mosqueDoorOpen) {
        model = buildModelMatrix(glm::vec3(-56.0f, 1.0f, -22.80f), glm::vec3(2.2f, 2.0f, 0.12f));
        drawCube(shader, model, glm::vec3(0.32f, 0.20f, 0.10f));
        model = buildModelMatrix(glm::vec3(-55.2f, 1.0f, -22.70f), glm::vec3(0.08f, 0.08f, 0.08f));
        drawSphere(shader, model, glm::vec3(0.85f, 0.80f, 0.30f));
    }

    // Mosque entrance gate with hidden panel while open.
    drawMosqueGate(shader, glm::vec3(-56.0f, 0.0f, -28.0f), g_mosqueDoor.openAngle, !mosqueDoorOpen);

    if (mosqueDoorOpen) {
        drawMosqueInterior(shader, glm::vec3(-56.0f, 0.0f, -28.0f), currentTextureMode);
    }
}

static glm::vec3 bezierCurve(glm::vec3 p0, glm::vec3 p1, glm::vec3 p2, float t) {
    float u = 1.0f - t;
    return u * u * p0 + 2.0f * u * t * p1 + t * t * p2;
}

void drawDrinkingFountain(Shader& shader, const glm::vec3& base, float t) {
    glm::mat4 model;

    const glm::vec3 stoneDark(0.36f, 0.33f, 0.28f);
    const glm::vec3 stoneLight(0.70f, 0.66f, 0.58f);
    const glm::vec3 waterMain(0.28f, 0.58f, 0.86f);
    const glm::vec3 waterBright(0.64f, 0.84f, 0.98f);

    // Base basin and rim
    model = buildModelMatrix(base + glm::vec3(0.0f, 0.25f, 0.0f), glm::vec3(5.2f, 0.50f, 5.2f));
    drawCylinder(shader, model, stoneDark, 18.0f);
    model = buildModelMatrix(base + glm::vec3(0.0f, 0.42f, 0.0f), glm::vec3(4.5f, 0.16f, 4.5f));
    drawCylinder(shader, model, stoneLight, 24.0f);

    // Lower water pool
    model = buildModelMatrix(base + glm::vec3(0.0f, 0.46f, 0.0f), glm::vec3(4.0f, 0.06f, 4.0f));
    drawCylinder(shader, model, waterMain, 64.0f);

    // Fountain body
    model = buildModelMatrix(base + glm::vec3(0.0f, 1.0f, 0.0f), glm::vec3(0.65f, 1.2f, 0.65f));
    drawCylinder(shader, model, stoneLight, 22.0f);

    model = buildModelMatrix(base + glm::vec3(0.0f, 1.75f, 0.0f), glm::vec3(2.7f, 0.28f, 2.7f));
    drawCylinder(shader, model, stoneDark, 20.0f);
    model = buildModelMatrix(base + glm::vec3(0.0f, 1.85f, 0.0f), glm::vec3(2.2f, 0.10f, 2.2f));
    drawCylinder(shader, model, waterMain, 64.0f);

    model = buildModelMatrix(base + glm::vec3(0.0f, 2.35f, 0.0f), glm::vec3(0.45f, 0.9f, 0.45f));
    drawCylinder(shader, model, stoneLight, 22.0f);
    model = buildModelMatrix(base + glm::vec3(0.0f, 2.95f, 0.0f), glm::vec3(1.35f, 0.22f, 1.35f));
    drawCylinder(shader, model, stoneDark, 20.0f);

    // Dynamic center jet
    float centerJetH = 0.75f + 0.22f * std::sin(t * 3.1f);
    model = buildModelMatrix(base + glm::vec3(0.0f, 3.25f + centerJetH * 0.5f, 0.0f), glm::vec3(0.12f, centerJetH, 0.12f));
    drawCylinder(shader, model, waterBright, 90.0f);

    // Curved water streams (quadratic Bézier), instanced as small spheres along t
    const float twoPi = 6.2831853f;
    const float dtStream = 0.05f;
    for (int i = 0; i < 8; ++i) {
        float a = twoPi * (float)i / 8.0f + t * 0.22f;
        float ox = std::cos(a);
        float oz = std::sin(a);
        glm::vec3 p0 = base + glm::vec3(ox * 0.95f, 2.92f, oz * 0.95f);
        glm::vec3 p1 = base + glm::vec3(ox * 1.55f + 0.35f * std::sin(t * 1.7f + i),
                                        1.65f + 0.12f * std::sin(t * 2.4f + i),
                                        oz * 1.55f + 0.35f * std::cos(t * 1.5f + i));
        glm::vec3 p2 = base + glm::vec3(ox * 2.15f, 0.52f, oz * 2.15f);
        for (float s = 0.0f; s <= 1.001f; s += dtStream) {
            glm::vec3 pt = bezierCurve(p0, p1, p2, s);
            float wobble = 0.04f * std::sin(t * 5.5f + s * 12.0f + (float)i);
            pt.y += wobble;
            float alpha = 1.0f - s * 0.85f;
            glm::vec3 c = glm::mix(waterMain, waterBright, alpha);
            float r = 0.055f * (0.65f + 0.35f * std::sin(t * 6.0f + s * 20.0f + i));
            model = buildModelMatrix(pt, glm::vec3(r));
            drawSphere(shader, model, c);
        }
    }

    for (int i = 0; i < 6; ++i) {
        float a = twoPi * (float)i / 6.0f - t * 0.14f;
        float ox = std::cos(a);
        float oz = std::sin(a);
        glm::vec3 p0 = base + glm::vec3(ox * 1.82f, 1.78f, oz * 1.82f);
        glm::vec3 p1 = base + glm::vec3(ox * 2.25f + 0.22f * std::sin(t * 1.9f + i),
                                        1.05f,
                                        oz * 2.25f + 0.22f * std::cos(t * 1.6f + i));
        glm::vec3 p2 = base + glm::vec3(ox * 2.65f, 0.48f, oz * 2.65f);
        for (float s = 0.0f; s <= 1.001f; s += dtStream) {
            glm::vec3 pt = bezierCurve(p0, p1, p2, s);
            pt.y += 0.03f * std::sin(t * 4.8f + s * 14.0f + (float)i);
            glm::vec3 c = glm::mix(waterMain, waterBright, 0.25f + 0.55f * s);
            float r = 0.065f * (0.7f + 0.3f * std::sin(t * 5.2f + s * 18.0f));
            model = buildModelMatrix(pt, glm::vec3(r));
            drawSphere(shader, model, c);
        }
    }

    // Spreading ripples on base pool
    for (int r = 0; r < 3; ++r) {
        float phase = std::fmod(t * 0.9f + r * 0.33f, 1.0f);
        float radius = 0.8f + phase * 2.9f;
        float intensity = 0.45f + 0.35f * (1.0f - phase);
        glm::vec3 rippleColor = glm::mix(waterMain, waterBright, intensity);

        model = buildModelMatrix(base + glm::vec3(0.0f, 0.50f + r * 0.002f, 0.0f), glm::vec3(radius, 0.01f, radius));
        drawCylinder(shader, model, rippleColor, 96.0f);
    }
}

void drawMosqueInteriorDetailed(Shader& shader, const InteriorSpace& interior) {
    glm::mat4 model;

    glm::vec3 minP = interior.center - interior.halfSize;
    glm::vec3 maxP = interior.center + interior.halfSize;
    float wallT = 0.18f;
    float roomH = interior.halfSize.y * 2.0f;

    // Softer interior mood (less harsh highlights); slot 15 reserved for mosque interior fill.
    shader.setVec3("globalAmbient", glm::vec3(0.40f));
    shader.setVec3("pointLights[15].position", interior.center + glm::vec3(0.0f, roomH - 0.35f, 0.0f));
    shader.setVec3("pointLights[15].ambient",  glm::vec3(0.08f, 0.07f, 0.05f));
    shader.setVec3("pointLights[15].diffuse",  glm::vec3(0.80f, 0.68f, 0.48f));
    shader.setVec3("pointLights[15].specular", glm::vec3(0.55f, 0.50f, 0.42f));
    shader.setFloat("pointLights[15].k_c", 1.0f);
    shader.setFloat("pointLights[15].k_l", 0.09f);
    shader.setFloat("pointLights[15].k_q", 0.032f);

    // Prayer floor: carpet from ../codes/carpet.jpg (full span, strong UV repeat for readable pattern)
    {
        const float innerX = interior.halfSize.x * 2.0f - wallT * 2.2f;
        const float innerZ = interior.halfSize.z * 2.0f - wallT * 2.2f;
        model = buildModelMatrix(glm::vec3(interior.center.x, minP.y + 0.07f, interior.center.z),
                                 glm::vec3(innerX, 0.12f, innerZ));
        drawTexturedCube(shader, model, glm::vec3(1.0f), currentTextureMode, g_sceneTex.carpet,
                         glm::vec2(innerX * 0.42f, innerZ * 0.42f));
    }

    // Walls
    model = buildModelMatrix(glm::vec3(interior.center.x, minP.y + roomH * 0.5f, minP.z + wallT * 0.5f), glm::vec3(interior.halfSize.x * 2.0f, roomH, wallT));
    drawCube(shader, model, glm::vec3(0.95f, 0.85f, 0.85f), 10.0f);
    model = buildModelMatrix(glm::vec3(interior.center.x, minP.y + roomH * 0.5f, maxP.z - wallT * 0.5f), glm::vec3(interior.halfSize.x * 2.0f, roomH, wallT));
    drawCube(shader, model, glm::vec3(0.95f, 0.85f, 0.85f), 10.0f);
    model = buildModelMatrix(glm::vec3(minP.x + wallT * 0.5f, minP.y + roomH * 0.5f, interior.center.z), glm::vec3(wallT, roomH, interior.halfSize.z * 2.0f));
    drawCube(shader, model, glm::vec3(0.95f, 0.85f, 0.85f), 10.0f);
    model = buildModelMatrix(glm::vec3(maxP.x - wallT * 0.5f, minP.y + roomH * 0.5f, interior.center.z), glm::vec3(wallT, roomH, interior.halfSize.z * 2.0f));
    drawCube(shader, model, glm::vec3(0.95f, 0.85f, 0.85f), 10.0f);

    // Wall depth trims
    model = buildModelMatrix(glm::vec3(interior.center.x, minP.y + 0.45f, minP.z + wallT + 0.03f), glm::vec3(interior.halfSize.x * 1.8f, 0.10f, 0.06f));
    drawCube(shader, model, glm::vec3(0.86f, 0.76f, 0.76f), 6.0f);
    model = buildModelMatrix(glm::vec3(interior.center.x, minP.y + 0.45f, maxP.z - wallT - 0.03f), glm::vec3(interior.halfSize.x * 1.8f, 0.10f, 0.06f));
    drawCube(shader, model, glm::vec3(0.86f, 0.76f, 0.76f), 6.0f);

    // Ceiling
    model = buildModelMatrix(glm::vec3(interior.center.x, maxP.y - 0.08f, interior.center.z), glm::vec3(interior.halfSize.x * 2.0f, 0.16f, interior.halfSize.z * 2.0f));
    drawCube(shader, model, glm::vec3(0.92f, 0.87f, 0.83f), 8.0f);

    // Front prayer wall (mihrab style)
    model = buildModelMatrix(glm::vec3(interior.center.x, minP.y + 1.7f, minP.z + wallT + 0.06f), glm::vec3(3.8f, 3.2f, 0.12f));
    drawCube(shader, model, glm::vec3(0.70f, 0.20f, 0.20f), 12.0f);
    model = buildModelMatrix(glm::vec3(interior.center.x, minP.y + 1.7f, minP.z + wallT + 0.12f), glm::vec3(1.8f, 2.4f, 0.10f));
    drawCube(shader, model, glm::vec3(0.90f, 0.80f, 0.74f), 10.0f);

    // Prayer row stripes (just above carpet top)
    for (int i = 0; i < 4; ++i) {
        float z = minP.z + 1.1f + i * 0.95f;
        model = buildModelMatrix(glm::vec3(interior.center.x, minP.y + 0.135f, z), glm::vec3(interior.halfSize.x * 1.62f, 0.01f, 0.10f));
        drawCube(shader, model, glm::vec3(0.82f, 0.74f, 0.28f));
    }

    // Interior pillars
    for (int i = -2; i <= 2; i += 2) {
        float x = interior.center.x + i;
        model = buildModelMatrix(glm::vec3(x, minP.y + (roomH - 0.4f) * 0.5f, interior.center.z), glm::vec3(0.42f, roomH - 0.4f, 0.42f));
        drawCylinder(shader, model, glm::vec3(0.90f, 0.90f, 0.88f), 16.0f);
    }

    // Warm ceiling lamp
    shader.setBool("emissiveOn", true);
    shader.setVec3("emissiveColor", glm::vec3(1.0f, 0.92f, 0.72f));
    shader.setFloat("emissiveStrength", 1.0f);
    model = buildModelMatrix(glm::vec3(interior.center.x, maxP.y - 0.22f, interior.center.z), glm::vec3(0.24f));
    drawSphere(shader, model, glm::vec3(1.0f));
    shader.setBool("emissiveOn", false);
    shader.setFloat("emissiveStrength", 0.0f);
    shader.setVec3("globalAmbient", glm::vec3(0.30f));
}

static void addRectCollider(float minX, float minZ, float maxX, float maxZ) {
    RectCollider c;
    c.min = glm::vec2(minX, minZ);
    c.max = glm::vec2(maxX, maxZ);
    g_staticColliders.push_back(c);
}

static bool circleIntersectsRectXZ(const glm::vec3& pos, float radius, const RectCollider& rect) {
    float nearestX = glm::clamp(pos.x, rect.min.x, rect.max.x);
    float nearestZ = glm::clamp(pos.z, rect.min.y, rect.max.y);
    float dx = pos.x - nearestX;
    float dz = pos.z - nearestZ;
    return (dx * dx + dz * dz) < (radius * radius);
}

static void clampCampusCircleXZ(glm::vec3& pos, float radius) {
    const float gateHalfWidth = 8.5f;
    float x = pos.x, z = pos.z;
    if (x - radius < WORLD_MIN_X) x = WORLD_MIN_X + radius;
    if (x + radius > WORLD_MAX_X) x = WORLD_MAX_X - radius;
    if (z - radius < WORLD_MIN_Z) z = WORLD_MIN_Z + radius;
    if (z + radius > WORLD_MAX_Z) {
        if (std::fabs(x) > gateHalfWidth) {
            z = WORLD_MAX_Z - radius;
        }
    }
    pos.x = x;
    pos.z = z;
}

static void pushOutCircleRectXZ(glm::vec3& pos, float radius, const RectCollider& rect) {
    float nx = glm::clamp(pos.x, rect.min.x, rect.max.x);
    float nz = glm::clamp(pos.z, rect.min.y, rect.max.y);
    float dx = pos.x - nx;
    float dz = pos.z - nz;
    float dist2 = dx * dx + dz * dz;
    float r2 = radius * radius;
    if (dist2 >= r2 - 1e-6f) return;
    float dist = std::sqrt(std::max(dist2, 1e-12f));
    float push = radius - dist;
    if (dist < 1e-5f) {
        float penL = pos.x - rect.min.x;
        float penR = rect.max.x - pos.x;
        float penN = pos.z - rect.min.y;
        float penS = rect.max.y - pos.z;
        float m = std::min(std::min(penL, penR), std::min(penN, penS));
        if (m == penL) pos.x = rect.min.x - radius;
        else if (m == penR) pos.x = rect.max.x + radius;
        else if (m == penN) pos.z = rect.min.y - radius;
        else pos.z = rect.max.y + radius;
        return;
    }
    pos.x += (dx / dist) * push;
    pos.z += (dz / dist) * push;
}

void resolvePlayerXZ(glm::vec3& pos) {
    for (int iter = 0; iter < 5; ++iter) {
        clampCampusCircleXZ(pos, PLAYER_COLLIDE_R);
        for (const auto& rc : g_staticColliders) {
            if (circleIntersectsRectXZ(pos, PLAYER_COLLIDE_R, rc))
                pushOutCircleRectXZ(pos, PLAYER_COLLIDE_R, rc);
        }
        for (size_t i = 0; i < g_cars.size(); ++i) {
            glm::vec2 d(pos.x - g_cars[i].position.x, pos.z - g_cars[i].position.z);
            float minD = 2.15f + PLAYER_COLLIDE_R;
            float d2 = glm::dot(d, d);
            if (d2 < minD * minD && d2 > 1e-10f) {
                float len = std::sqrt(d2);
                glm::vec2 n = d / len;
                pos.x += n.x * (minD - len);
                pos.z += n.y * (minD - len);
            }
        }
        for (size_t i = 0; i < g_npcs.size(); ++i) {
            if (!g_npcs[i].alive) continue;
            glm::vec2 d(pos.x - g_npcs[i].position.x, pos.z - g_npcs[i].position.z);
            float minD = 1.15f + PLAYER_COLLIDE_R;
            float d2 = glm::dot(d, d);
            if (d2 < minD * minD && d2 > 1e-10f) {
                float len = std::sqrt(d2);
                glm::vec2 n = d / len;
                pos.x += n.x * (minD - len);
                pos.z += n.y * (minD - len);
            }
        }
    }
}

void resolveCarXZ(glm::vec3& pos, int selfCarIdx) {
    for (int iter = 0; iter < 6; ++iter) {
        clampCampusCircleXZ(pos, CAR_COLLIDE_R);
        for (const auto& rc : g_staticColliders) {
            if (circleIntersectsRectXZ(pos, CAR_COLLIDE_R, rc))
                pushOutCircleRectXZ(pos, CAR_COLLIDE_R, rc);
        }
        for (int i = 0; i < (int)g_cars.size(); ++i) {
            if (i == selfCarIdx) continue;
            glm::vec2 d(pos.x - g_cars[i].position.x, pos.z - g_cars[i].position.z);
            float minD = CAR_COLLIDE_R * 2.0f + 0.15f;
            float d2 = glm::dot(d, d);
            if (d2 < minD * minD && d2 > 1e-10f) {
                float len = std::sqrt(d2);
                glm::vec2 n = d / len;
                pos.x += n.x * (minD - len);
                pos.z += n.y * (minD - len);
            }
        }
        for (size_t i = 0; i < g_npcs.size(); ++i) {
            if (!g_npcs[i].alive) continue;
            glm::vec2 d(pos.x - g_npcs[i].position.x, pos.z - g_npcs[i].position.z);
            float minD = 2.25f + CAR_COLLIDE_R;
            float d2 = glm::dot(d, d);
            if (d2 < minD * minD && d2 > 1e-10f) {
                float len = std::sqrt(d2);
                glm::vec2 n = d / len;
                pos.x += n.x * (minD - len);
                pos.z += n.y * (minD - len);
            }
        }
    }
}

static bool collidesCampusBoundary(const glm::vec3& pos, float radius) {
    const float westX = WORLD_MIN_X;
    const float eastX = WORLD_MAX_X;
    const float northZ = WORLD_MIN_Z;
    const float southZ = WORLD_MAX_Z;
    const float gateHalfWidth = 19.0f;

    if (pos.x - radius < westX || pos.x + radius > eastX || pos.z - radius < northZ) {
        return true;
    }

    if (pos.z + radius > southZ && std::fabs(pos.x) > gateHalfWidth) {
        return true;
    }

    return false;
}

void initStaticColliders() {
    g_staticColliders.clear();

    // Main buildings
    addRectCollider(-46.0f, -26.0f, -24.0f, -14.0f); // CSE
    addRectCollider(22.5f, -27.0f, 47.5f, -13.0f);   // SWC
    // Fazlul wing-1 split to leave front center doorway corridor open
    addRectCollider(-47.0f, 21.0f, -37.0f, 29.0f);   // Fazlul wing-1 left block
    addRectCollider(-33.0f, 21.0f, -23.0f, 29.0f);   // Fazlul wing-1 right block
    addRectCollider(-37.0f, 21.0f, -33.0f, 27.2f);   // Fazlul wing-1 back core
    addRectCollider(-47.0f, 25.0f, -39.0f, 41.0f);   // Fazlul wing-2
    addRectCollider(25.0f, -25.0f, 35.0f, -15.0f);   // New building

    // Road-adjacent blocks
    addRectCollider(6.75f, -20.0f, 17.25f, -12.0f);  // Library
    addRectCollider(-17.5f, -20.1f, -6.5f, -11.9f);  // Cafeteria
    addRectCollider(-17.4f, 32.0f, -6.6f, 40.0f);    // Admin
    addRectCollider(6.6f, 32.0f, 17.4f, 40.0f);      // Hostel

    // Other major obstacles
    addRectCollider(24.0f, 16.0f, 46.0f, 34.0f);     // Shahid Minar plaza
    addRectCollider(-50.2f, -51.2f, -29.8f, -38.8f); // Pond basin
    addRectCollider(-17.6f, 79.6f, -12.4f, 84.4f);   // Drinking fountain near gate
    addRectCollider(-6.6f, 85.4f, -5.4f, 86.6f);     // Left gate pillar
    addRectCollider(5.4f, 85.4f, 6.6f, 86.6f);       // Right gate pillar
    addRectCollider(50.5f, -33.8f, 61.5f, -22.2f);   // Medical block
    addRectCollider(-62.0f, -34.2f, -50.0f, -21.8f); // Mosque block
}

bool collidesForPlayer(const glm::vec3& pos) {
    const float playerRadius = PLAYER_COLLIDE_R;
    if (g_activeInterior == INTERIOR_ROOM) {
        return !playerInsideInteriorBounds(pos, g_roomInterior);
    }
    if (g_activeInterior == INTERIOR_MOSQUE) {
        return !playerInsideInteriorBounds(pos, g_mosqueInterior);
    }

    if (collidesCampusBoundary(pos, playerRadius)) {
        return true;
    }

    for (size_t i = 0; i < g_staticColliders.size(); ++i) {
        if (circleIntersectsRectXZ(pos, playerRadius, g_staticColliders[i])) {
            return true;
        }
    }

    const float pcSum = CAR_COLLIDE_R + PLAYER_COLLIDE_R;
    const float pcSum2 = pcSum * pcSum;
    for (size_t i = 0; i < g_cars.size(); ++i) {
        glm::vec2 d = glm::vec2(pos.x - g_cars[i].position.x, pos.z - g_cars[i].position.z);
        if (glm::dot(d, d) < pcSum2) {
            return true;
        }
    }

    for (size_t i = 0; i < g_npcs.size(); ++i) {
        if (!g_npcs[i].alive) continue;
        glm::vec2 d = glm::vec2(pos.x - g_npcs[i].position.x, pos.z - g_npcs[i].position.z);
        if (glm::dot(d, d) < (1.15f * 1.15f)) {
            return true;
        }
    }

    return false;
}

bool collidesForCar(const glm::vec3& pos, int selfCarIdx) {
    const float carRadius = CAR_COLLIDE_R;
    if (collidesCampusBoundary(pos, carRadius)) {
        return true;
    }

    for (size_t i = 0; i < g_staticColliders.size(); ++i) {
        if (circleIntersectsRectXZ(pos, carRadius, g_staticColliders[i])) {
            return true;
        }
    }

    const float carPair = CAR_COLLIDE_R * 2.0f;
    const float carPair2 = carPair * carPair;
    for (int i = 0; i < (int)g_cars.size(); ++i) {
        if (i == selfCarIdx) continue;
        glm::vec2 d = glm::vec2(pos.x - g_cars[i].position.x, pos.z - g_cars[i].position.z);
        if (glm::dot(d, d) < carPair2) {
            return true;
        }
    }

    for (size_t i = 0; i < g_npcs.size(); ++i) {
        if (!g_npcs[i].alive) continue;
        glm::vec2 d = glm::vec2(pos.x - g_npcs[i].position.x, pos.z - g_npcs[i].position.z);
        float npcBlock = 2.25f + CAR_COLLIDE_R;
        if (glm::dot(d, d) < (npcBlock * npcBlock)) {
            return true;
        }
    }

    return false;
}

// ============================================================
// Render entire scene
// ============================================================
void renderScene(Shader& shader, const glm::mat4& view, const glm::mat4& projection, const glm::vec3& eyePos, bool shadowPass)
{
	shader.use();

    // ---- Shadow depth pass: minimal setup, model matrix only ----
    if (shadowPass) {
        shader.setMat4("lightSpaceMatrix", g_lightSpaceMatrix);
        // Draw just geometry (no lighting setup needed)
        drawGround(shader);
        drawRoads(shader);
        drawCSEBuilding(shader);
        drawCSEDoor(shader, glm::vec3(-35.0f, 0.0f, -20.0f), g_cseDoor.openAngle);
        drawSWC(shader);
        drawSWCDoor(shader, glm::vec3(35.0f, 0.0f, -20.0f), g_swcDoor.openAngle);
        drawFazlulHaqueHall(shader);
        drawShahidMinar(shader);
        drawPond(shader);
        drawNewBuilding(shader);
        drawLibraryBlock(shader);
        drawCafeteriaBlock(shader);
        drawAdminBlock(shader);
        drawHostelBlock(shader);
        drawAdminBuilding(shader, glm::vec3(0.0f, 0.0f, -40.0f));  // matches geometry pass
        drawBDFlag(shader, glm::vec3(0.0f, 0.0f, -40.0f) + glm::vec3(5.0f, 0.0f, 13.0f), (float)glfwGetTime());
        drawAllStreetLamps(shader);
        drawDrinkingFountain(shader, glm::vec3(20.0f, 0.0f, 8.0f), (float)glfwGetTime());
        return;
    }

    shader.setInt("textureMode", currentTextureMode);
    shader.setInt("renderMode", currentRenderMode);
    shader.setVec2("texScale", glm::vec2(1.0f, 1.0f));
    shader.setVec3("viewPos", eyePos);
    shader.setBool("isSkybox", false);
    shader.setFloat("skyGradientMix", 0.0f);
    shader.setBool("globalAmbientOn", g_globalAmbientOn);
    shader.setVec3("globalAmbient", glm::vec3(0.30f));
    shader.setBool("emissiveOn", false);
    shader.setVec3("emissiveColor", glm::vec3(0.0f));
    shader.setFloat("emissiveStrength", 0.0f);

    int pointCount = (int)std::min<size_t>(g_pointLights.size(), 16);
    shader.setInt("numPointLights", pointCount);
    for (int i = 0; i < pointCount; ++i) {
        bool prev = g_pointLights[i].enabled;
        g_pointLights[i].enabled = g_pointLightsOn && prev;
        g_pointLights[i].setUp(shader, i);
        g_pointLights[i].enabled = prev;
    }

    const glm::vec3 csePos(-35.0f, 0.0f, -20.0f);
    const glm::vec3 cseDoorPos = csePos + glm::vec3(0.0f, 0.0f, 6.0f);
    const bool insideCSEByDoor =
        std::fabs(eyePos.x - cseDoorPos.x) < 3.2f &&
        eyePos.y > 0.0f && eyePos.y < 5.2f &&
        eyePos.z < (cseDoorPos.z - 0.6f);

    // CSE interior uses dedicated point light slot 14 (warm classroom wash through doorway).
    if (pointCount > 14) {
        float lightBoost = insideCSEByDoor ? 1.0f : 0.82f;
        shader.setVec3("pointLights[14].position", csePos + glm::vec3(0.0f, 4.0f, -0.4f));
        shader.setVec3("pointLights[14].ambient",  glm::vec3(0.10f, 0.10f, 0.10f) * lightBoost);
        shader.setVec3("pointLights[14].diffuse",  glm::vec3(0.85f, 0.85f, 0.82f) * lightBoost);
        shader.setVec3("pointLights[14].specular", glm::vec3(0.90f, 0.90f, 0.88f));
        shader.setFloat("pointLights[14].k_c", 1.0f);
        shader.setFloat("pointLights[14].k_l", 0.09f);
        shader.setFloat("pointLights[14].k_q", 0.030f);
    }

    // Camera / car headlights (spot): in car, only when moving; intensity scales with speed
    glm::vec3 spotAmbSave = g_spotLight.ambient;
    glm::vec3 spotDiffSave = g_spotLight.diffuse;
    glm::vec3 spotSpecSave = g_spotLight.specular;
    bool      spotEnSave   = g_spotLight.enabled;

    if (g_inCar && g_carIdx >= 0) {
        float spd = std::fabs(g_cars[g_carIdx].forwardSpeed);
        float moveBlend = glm::clamp((spd - HEADLIGHT_SPEED_THRESHOLD) / 10.0f, 0.0f, 1.0f);
        bool  headlights  = spd > HEADLIGHT_SPEED_THRESHOLD;
        g_spotLight.enabled = spotEnSave && headlights;
        float boost = 0.30f + 0.70f * moveBlend;
        g_spotLight.ambient  = spotAmbSave * boost;
        g_spotLight.diffuse  = spotDiffSave * boost;
        g_spotLight.specular = spotSpecSave * boost;

        float rad = glm::radians(g_cars[g_carIdx].yaw);
        glm::vec3 dir = glm::normalize(glm::vec3(cos(rad), -0.08f, sin(rad)));
        g_spotLight.position = g_cars[g_carIdx].position + glm::vec3(0.0f, 1.05f, 0.0f) + dir * 1.9f;
        g_spotLight.direction = dir;
    } else {
        g_spotLight.position = eyePos;
        g_spotLight.direction = camera.Front;
        g_spotLight.enabled = spotEnSave;
        g_spotLight.ambient  = spotAmbSave;
        g_spotLight.diffuse  = spotDiffSave;
        g_spotLight.specular = spotSpecSave;
    }
    g_spotLight.setUp(shader);

    g_spotLight.enabled   = spotEnSave;
    g_spotLight.ambient   = spotAmbSave;
    g_spotLight.diffuse   = spotDiffSave;
    g_spotLight.specular  = spotSpecSave;

    // Directional light (sun)
    //Ambient + Diffuse + Specular
    sunLight.setUp(shader);

    shader.setMat4("view", view);
    shader.setMat4("projection", projection);
    shader.setMat4("lightSpaceMatrix", g_lightSpaceMatrix);
    glm::vec3 adminPos = glm::vec3(0, 0, -40);

    // draw building
    drawAdminBuilding(shader, adminPos);
    drawBDFlag(shader, adminPos + glm::vec3(5.0f, 0.0f, 13.0f), (float)glfwGetTime());

    bool insideAdminInterior = (eyePos.x > -13.0f && eyePos.x < 13.0f &&
                                eyePos.z > -47.0f && eyePos.z < -33.0f);
    bool showAdminInterior = insideAdminInterior || (g_adminDoor.openAngle > 8.0f);

    // Skybox
    drawSkybox(shader, g_sceneTex.sky, eyePos, 1);

    // BIG OUTER GROUND (FIX FOR FLOATING ISSUE)
    glm::mat4 model;
    model = buildModelMatrix(
        glm::vec3(0.0f, -0.05f, 0.0f),
        glm::vec3(400.0f, 0.1f, 400.0f)
    );

    drawTexturedCube(shader,
        model,
        glm::vec3(1.0f),
        1,
        g_sceneTex.grass,
        glm::vec2(80.0f, 80.0f)
    );

    // INNER CAMPUS 
    //Each function builds part of campus
    drawGround(shader);
    // Admin interior + door after campus ground so decorative slabs near z≈-48 do not depth-overwrite the room.
    if (showAdminInterior)
        drawAdminInterior(shader, adminPos);
    drawAdminDoor(shader, adminPos, g_adminDoor.openAngle);

    drawRoads(shader);
    drawAllStreetLamps(shader);
    drawCSEBuilding(shader);
    drawCSEDoor(shader, csePos, g_cseDoor.openAngle);
    drawCSEInterior(shader, csePos + glm::vec3(0.0f, 0.0f, -1.15f));
    drawSWC(shader);
    drawSWCDoor(shader, glm::vec3(35.0f, 0.0f, -20.0f), g_swcDoor.openAngle);
    drawDSWInterior(shader, glm::vec3(35.0f, 0.0f, -20.0f) + glm::vec3(0.0f, 0.0f, -1.85f));
    drawFazlulHaqueHall(shader);
    drawShahidMinar(shader);
    drawPond(shader);
    drawNewBuilding(shader);
    drawLibraryBlock(shader);
    drawCafeteriaBlock(shader);
    drawAdminBlock(shader);
    drawHostelBlock(shader);
    drawAllTrees(shader);
    drawInteriorAndLandmarks(shader, eyePos);

    // Passive animated vehicles and pedestrians (animation.h)
    for (auto& v : vehicles)    v.draw(shader);
    for (auto& p : pedestrians) p.draw(shader);

    // PLAYER (hidden when inside a car) 
    if (!g_inCar) {
        drawShadowBlob(shader, g_player.position, 0.85f, 0.60f);
        g_player.draw(shader);
    }

    // CARS
    for (auto& c : g_cars) {
        drawShadowBlob(shader, c.position, 1.20f, 2.25f, 0.03f, glm::vec3(0.10f, 0.10f, 0.10f));
        c.draw(shader);
    }

    // BULLETS 
    for (auto& b : g_bullets) b.draw(shader);

    // INTERACTIVE NPCs 
    for (auto& n : g_npcs) {
        drawShadowBlob(shader, n.position, 0.78f, 0.52f);
        n.draw(shader);
    }

    // MISSION ENEMIES 
    g_mission.drawEnemies(shader);

    // BOUNDARY WALLS 
    const glm::vec3 capColor(0.52f, 0.46f, 0.36f);

    // North
    //model = buildModelMatrix(position, scale);
    //Model matrix = Translation + Rotation + Scaling, Places object in world
    model = buildModelMatrix(glm::vec3(0.0f, 1.8f, -70.0f), glm::vec3(160.0f, 3.6f, 1.2f));
    drawTexturedCube(shader, model, glm::vec3(1.0f), 1, g_sceneTex.boundaryWall, glm::vec2(26.0f, 0.85f));

    // South wall split for gate opening (matches gate pylons, no side gaps)
    model = buildModelMatrix(glm::vec3(-44.25f, 1.8f, 70.0f), glm::vec3(71.5f, 3.6f, 1.2f));
    drawTexturedCube(shader, model, glm::vec3(1.0f), 1, g_sceneTex.boundaryWall, glm::vec2(10.0f, 0.85f));
    model = buildModelMatrix(glm::vec3(44.25f, 1.8f, 70.0f), glm::vec3(71.5f, 3.6f, 1.2f));
    drawTexturedCube(shader, model, glm::vec3(1.0f), 1, g_sceneTex.boundaryWall, glm::vec2(10.0f, 0.85f));

    // West
    model = buildModelMatrix(glm::vec3(-80.0f, 1.8f, 0.0f), glm::vec3(1.2f, 3.6f, 140.0f));
    drawTexturedCube(shader, model, glm::vec3(1.0f), 1, g_sceneTex.boundaryWall, glm::vec2(24.0f, 0.85f));

    // East
    model = buildModelMatrix(glm::vec3(80.0f, 1.8f, 0.0f), glm::vec3(1.2f, 3.6f, 140.0f));
    drawTexturedCube(shader, model, glm::vec3(1.0f), 1, g_sceneTex.boundaryWall, glm::vec2(24.0f, 0.85f));

    // Cap strips
    model = buildModelMatrix(glm::vec3(0.0f, 3.75f, -70.0f), glm::vec3(160.0f, 0.30f, 1.5f));
    drawCube(shader, model, capColor);

    model = buildModelMatrix(glm::vec3(-44.25f, 3.75f, 70.0f), glm::vec3(71.5f, 0.30f, 1.5f));
    drawCube(shader, model, capColor);
    model = buildModelMatrix(glm::vec3(44.25f, 3.75f, 70.0f), glm::vec3(71.5f, 0.30f, 1.5f));
    drawCube(shader, model, capColor);

    model = buildModelMatrix(glm::vec3(-80.0f, 3.75f, 0.0f), glm::vec3(1.5f, 0.30f, 140.0f));
    drawCube(shader, model, capColor);

    model = buildModelMatrix(glm::vec3(80.0f, 3.75f, 0.0f), glm::vec3(1.5f, 0.30f, 140.0f));
    drawCube(shader, model, capColor);

    // TEXTURED OBJECTS 
    //Fetch color from image sampling

    // Globe
    model = buildModelMatrix(glm::vec3(-18.0f, 0.6f, 8.0f), glm::vec3(1.4f, 1.2f, 1.4f));
    drawCube(shader, model, glm::vec3(0.78f, 0.74f, 0.66f));

    model = buildModelMatrix(glm::vec3(-18.0f, 2.2f, 8.0f), glm::vec3(0.7f, 2.4f, 0.7f));
    drawCube(shader, model, glm::vec3(0.82f, 0.79f, 0.72f));

    model = buildModelMatrix(glm::vec3(-18.0f, 3.6f, 8.0f), glm::vec3(1.6f, 0.22f, 1.6f));
    drawCube(shader, model, glm::vec3(0.60f, 0.55f, 0.46f));

    model = buildModelMatrix(glm::vec3(-18.0f, 5.3f, 8.0f), glm::vec3(3.2f, 3.2f, 3.2f));
    drawTexturedSphere(shader, model, glm::vec3(1.0f), currentTextureMode, landscapeTex);

    // Ground-level KUET monument (built from multiple cubes, not floating)
    {
        const glm::vec3 letterColor(0.94f, 0.94f, 0.92f);
        const glm::vec3 baseColor(0.10f, 0.10f, 0.10f);
        const glm::vec3 moundColor(0.26f, 0.50f, 0.18f);
        const float stepX = 0.56f;
        const float stepY = 0.62f;
        const glm::vec3 cellSize(0.50f, 0.58f, 0.55f);
        const glm::vec3 monumentBase(18.5f, 0.0f, 60.5f);
        const float monumentYaw = glm::radians(-30.0f); // clockwise around +Y

        auto buildMonumentModel = [&](const glm::vec3& localPos, const glm::vec3& scale) {
            glm::mat4 mm(1.0f);
            mm = glm::translate(mm, monumentBase);
            mm = glm::rotate(mm, monumentYaw, glm::vec3(0.0f, 1.0f, 0.0f));
            mm = glm::translate(mm, localPos);
            mm = glm::scale(mm, scale);
            return mm;
        };

        model = buildMonumentModel(glm::vec3(0.0f, 0.08f, 0.0f), glm::vec3(24.0f, 0.16f, 5.0f));
        drawCube(shader, model, moundColor);

        auto drawLetter = [&](glm::vec3 baseLocal, const std::vector<glm::ivec2>& cells) {
            for (const auto& c : cells) {
                glm::vec3 pLocal = baseLocal + glm::vec3(c.x * stepX, c.y * stepY + cellSize.y * 0.5f, 0.0f);
                glm::mat4 lm = buildMonumentModel(pLocal, cellSize);
                drawCube(shader, lm, letterColor);
            }
        };

        // K
        drawLetter(glm::vec3(-8.6f, 0.0f, 0.0f), {
            {0,0},{0,1},{0,2},{0,3},{0,4},{0,5},
            {1,2},{2,1},{3,0},
            {1,3},{2,4},{3,5}
        });

        // U
        drawLetter(glm::vec3(-3.9f, 0.0f, 0.0f), {
            {0,1},{0,2},{0,3},{0,4},{0,5},
            {4,1},{4,2},{4,3},{4,4},{4,5},
            {1,0},{2,0},{3,0}
        });

        // E
        drawLetter(glm::vec3(1.0f, 0.0f, 0.0f), {
            {0,0},{0,1},{0,2},{0,3},{0,4},{0,5},
            {1,5},{2,5},{3,5},
            {1,3},{2,3},
            {1,0},{2,0},{3,0}
        });

        // T
        drawLetter(glm::vec3(5.7f, 0.0f, 0.0f), {
            {0,5},{1,5},{2,5},{3,5},{4,5},
            {2,0},{2,1},{2,2},{2,3},{2,4}
        });

        // Short black pedestals to match KUET monument feel
        model = buildMonumentModel(glm::vec3(-7.9f, 0.12f, 0.0f), glm::vec3(0.9f, 0.24f, 0.62f));
        drawCube(shader, model, baseColor);
        model = buildMonumentModel(glm::vec3(-1.7f, 0.12f, 0.0f), glm::vec3(0.9f, 0.24f, 0.62f));
        drawCube(shader, model, baseColor);
        model = buildMonumentModel(glm::vec3(3.1f, 0.12f, 0.0f), glm::vec3(0.9f, 0.24f, 0.62f));
        drawCube(shader, model, baseColor);
        model = buildMonumentModel(glm::vec3(7.1f, 0.12f, 0.0f), glm::vec3(0.9f, 0.24f, 0.62f));
        drawCube(shader, model, baseColor);
    }

    // Dynamic drinking fountain moved to old cone position
    drawDrinkingFountain(shader, glm::vec3(20.0f, 0.0f, 8.0f), (float)glfwGetTime());

    // Emissive markers for point lights
    if (g_emissiveMarkersOn) {
        shader.setBool("emissiveOn", true);
        shader.setFloat("emissiveStrength", 1.6f);
        for (int i = 0; i < pointCount; ++i) {
            shader.setVec3("emissiveColor", g_pointLights[i].diffuse);
            model = buildModelMatrix(g_pointLights[i].position, glm::vec3(0.48f, 0.48f, 0.48f));
            drawSphere(shader, model, glm::vec3(1.0f));
        }
        shader.setBool("emissiveOn", false);
        shader.setFloat("emissiveStrength", 0.0f);
    }

    
}

// ============================================================
// Render HUD overlay  (called each frame after renderScene)
// ============================================================
void renderHUD() {
    // Console objective log (printed only when text changes) 
    static std::string lastObj, lastStat;
    if (g_mission.objectiveLine != lastObj || g_mission.statusLine != lastStat) {
        lastObj  = g_mission.objectiveLine;
        lastStat = g_mission.statusLine;
        std::cout << "[HUD] " << lastObj << "  |  " << lastStat << "\n";
    }

    // MISSION COMPLETE: flash to console once 
    static bool shownComplete = false;
    if (g_mission.isComplete() && !shownComplete) {
        shownComplete = true;
        std::cout << "\n";
        std::cout << "=========================================\n";
        std::cout << "          *** MISSION COMPLETE ***       \n";
        std::cout << "   Press N to start the next mission.   \n";
        std::cout << "=========================================\n\n";
    }
    if (!g_mission.isComplete()) shownComplete = false;

    // Screen-space HUD via g_hud 
    int alive = g_mission.aliveEnemyCount();
    int total = g_mission.totalEnemies;
    g_hud.draw(
        SCR_WIDTH, SCR_HEIGHT,
        g_mission.objectiveLine,
        g_mission.statusLine,
        g_mission.isComplete(),
        g_mission.isStarted(),
        alive, total,
        g_inCar,
        g_ammoCount
    );
}

// ============================================================
// Process continuous keyboard input
// ============================================================
void processInput(GLFWwindow* window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    const float cameraTurnSpeed = 110.0f; // degrees/second
    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
        camera.ProcessKeyboardTurn(-cameraTurnSpeed * deltaTime);
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
        camera.ProcessKeyboardTurn(cameraTurnSpeed * deltaTime);

    if (g_inCar || camera.Mode == CAM_THIRD_PERSON) {
        // WASD drives the player OR the car, depending on g_inCar
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) g_moveForward =  1.0f;
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) g_moveForward = -1.0f;
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) g_moveRight   =  1.0f;
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) g_moveRight   = -1.0f;

    } else {
        // Original free-camera movement
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
            camera.ProcessKeyboard(FORWARD, deltaTime);
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
            camera.ProcessKeyboard(BACKWARD, deltaTime);
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
            camera.ProcessKeyboard(LEFT, deltaTime);
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
            camera.ProcessKeyboard(RIGHT, deltaTime);
        if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS)
            camera.ProcessKeyboard(UP, deltaTime);
        if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
            camera.ProcessKeyboard(DOWN, deltaTime);
    }
}

void fireCurrentWeapon() {
    if (g_ammoCount <= 0) return;

    float now = (float)glfwGetTime();
    if (now - g_lastFireTime < FIRE_COOLDOWN) return;
    g_lastFireTime = now;

    if (g_inCar && g_carIdx >= 0) {
        const CarInstance& car = g_cars[g_carIdx];
        float rad = glm::radians(car.yaw);
        glm::vec3 dir(cos(rad), 0.1f, sin(rad));
        glm::vec3 origin = car.position + glm::vec3(0.0f, 1.0f, 0.0f) + glm::normalize(glm::vec3(cos(rad), 0.0f, sin(rad))) * 2.45f;
        spawnBullet(g_bullets, origin, dir);
    } else {
        glm::vec3 origin = g_player.getGunBarrelWorldPosition();
        glm::vec3 dir    = camera.Front;
        spawnBullet(g_bullets, origin, dir);
        g_player.triggerRecoil();
    }

    g_sound.playGunshot();
    g_ammoCount--;
}

// ============================================================
// Mouse button callback disabled for shooting (J key only)
// ============================================================
void mouse_button_callback(GLFWwindow* /*window*/, int button, int action, int /*mods*/) {
    (void)button;
    (void)action;
}

// ============================================================
// Discrete key events (toggles)
// ============================================================
void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (action != GLFW_PRESS) return;

    switch (key) {

        // MATERIAL ONLY
    case GLFW_KEY_M:
        currentRenderMode = 0;
        currentTextureMode = 0;
        std::cout << "Mode: Material only\n";
        break;

        // TEXTURE ONLY
    case GLFW_KEY_T:
        currentRenderMode = 1;
        currentTextureMode = 1;
        std::cout << "Mode: Texture only\n";
        break;

        // MATERIAL + TEXTURE
    case GLFW_KEY_U:
        currentRenderMode = 2;
        currentTextureMode = 2;
        std::cout << "Mode: Material + Texture\n";
        break;

        // PHONG SHADING
    case GLFW_KEY_P:
        currentRenderMode = 3;
        std::cout << "Mode: Phong shading\n";
        break;

        // GOURAUD SHADING
    case GLFW_KEY_G:
        currentRenderMode = 4;
        std::cout << "Mode: Gouraud shading\n";
        break;

    case GLFW_KEY_V:
        g_quadViewportMode = !g_quadViewportMode;
        std::cout << (g_quadViewportMode ? "Viewport: Quad (4-way)\n" : "Viewport: Single\n");
        break;

    case GLFW_KEY_1:
        sunLight.toggle();
        std::cout << "Directional light: " << (sunLight.enabled ? "ON\n" : "OFF\n");
        break;

    case GLFW_KEY_2:
        g_pointLightsOn = !g_pointLightsOn;
        std::cout << "Point lights: " << (g_pointLightsOn ? "ON\n" : "OFF\n");
        break;

    case GLFW_KEY_3:
        g_spotLight.toggle();
        std::cout << "Spot light: " << (g_spotLight.enabled ? "ON\n" : "OFF\n");
        break;

    case GLFW_KEY_4:
        g_globalAmbientOn = !g_globalAmbientOn;
        std::cout << "Global ambient: " << (g_globalAmbientOn ? "ON\n" : "OFF\n");
        break;

    case GLFW_KEY_5:
        g_emissiveMarkersOn = !g_emissiveMarkersOn;
        std::cout << "Emissive markers: " << (g_emissiveMarkersOn ? "ON\n" : "OFF\n");
        break;

    case GLFW_KEY_E:
        if (camera.Mode != CAM_THIRD_PERSON || g_inCar) break;
        if (g_activeInterior == INTERIOR_NONE) {
            float dRoom = glm::length(glm::vec2(g_player.position.x - g_roomInterior.doorPos.x, g_player.position.z - g_roomInterior.doorPos.z));
            if (dRoom <= g_roomInterior.doorTriggerRadius) {
                g_activeInterior = INTERIOR_ROOM;
                g_player.position = g_roomInterior.center + glm::vec3(0.0f, 0.0f, 1.8f);
                std::cout << "[Interior] Entered medical room.\n";
            }
        } else {
            if (g_activeInterior == INTERIOR_ROOM) {
                g_player.position = g_roomInterior.doorPos + glm::vec3(0.0f, 0.0f, 1.8f);
            }
            g_activeInterior = INTERIOR_NONE;
            std::cout << "[Interior] Exited interior.\n";
        }
        break;

        // F  Enter / Exit car
    case GLFW_KEY_F:
        if (camera.Mode != CAM_THIRD_PERSON) break; // only in TP mode
        if (g_activeInterior != INTERIOR_NONE) break;

        if (g_inCar) {
            // Exit car: drop player at car position
            g_player.position = g_cars[g_carIdx].position;
            g_cars[g_carIdx].isOccupied = false;
            g_inCar  = false;
            g_carIdx = -1;
            g_sound.stopEngine();
            std::cout << "[Car] Exited. On foot.\n";
        } else {
            // Find the nearest car within reach
            float minDist = CAR_ENTER_RADIUS;
            int   nearest = -1;
            for (int i = 0; i < (int)g_cars.size(); i++) {
                float d = g_cars[i].distanceTo(g_player.position);
                if (d < minDist) {
                    minDist = d;
                    nearest = i;
                }
            }
            if (nearest >= 0) {
                g_inCar  = true;
                g_carIdx = nearest;
                g_cars[nearest].isOccupied = true;
                // Sync car yaw to camera so player doesn't teleport
                g_cars[nearest].yaw = camera.TPYaw + 90.0f;
                std::cout << "[Car] Entered car #" << nearest << "\n";
            } else {
                std::cout << "[Car] No car nearby (get within " << CAR_ENTER_RADIUS << " units).\n";
            }
        }
        break;

        // Camera presets
    case GLFW_KEY_F1:
        if (camera.Mode == CAM_THIRD_PERSON) {
            camera.Mode = CAM_FREE;
            camera.setThirdPerson();
            std::cout << "Camera: Free-fly\n";
        } else {
            camera.Mode = CAM_THIRD_PERSON;
            camera.TPYaw = -90.0f;
            camera.TPPitch = 20.0f;
            camera.TPDistance = 8.0f;
            glm::vec3 camTarget = g_inCar && g_carIdx >= 0
                ? g_cars[g_carIdx].position
                : g_player.position;
            camera.UpdateThirdPerson(camTarget);
            std::cout << "Camera: Third-Person\n";
        }
        break;
    case GLFW_KEY_F2:
        camera.setAerial();
        std::cout << "Camera: Aerial View\n";
        break;
    case GLFW_KEY_F3:
        camera.setStreetLevel();
        std::cout << "Camera: Street Level\n";
        break;
    case GLFW_KEY_F4:
        camera.setIsometric();
        std::cout << "Camera: Isometric\n";
        break;
    case GLFW_KEY_F5:
        camera.setTopView();
        std::cout << "Camera: Top View\n";
        break;
    case GLFW_KEY_F6:
        camera.setFrontView();
        std::cout << "Camera: Front View\n";
        break;
    case GLFW_KEY_F7:
        camera.setInsideView();
        std::cout << "Camera: Inside View\n";
        break;

        // N  Start / stop mission
    case GLFW_KEY_N:
        if (isMissionActive) {
            g_mission.abortMission();
            isMissionActive = false;
            if (isMissionMusicPlaying) {
                g_sound.stopMissionMusic();
                isMissionMusicPlaying = false;
            }
            g_sound.playBackgroundMusic();
            std::cout << "[Mission] Aborted by player\n";
        } else {
            g_mission.startMission(0);
            if (g_mission.isStarted() && !g_mission.isComplete()) {
                isMissionActive = true;
                g_sound.stopBackgroundMusic();
                g_sound.playMissionMusic();
                isMissionMusicPlaying = true;
            }
            // Refill ammo each mission start
            g_ammoCount = 30;
            std::cout << "[Mission] Started: "
                      << g_mission.missions[g_mission.missionIdx].title << "\n";
        }
        break;

        // B   Skip drive phase (debug / demo shortcut)
    case GLFW_KEY_B:
        g_mission.skipToFight();
        std::cout << "[Mission] Skipped to fight phase\n";
        break;

    case GLFW_KEY_J:
        fireCurrentWeapon();
        break;
    }
}

// ============================================================
// Mouse movement callback
// ============================================================
void mouse_callback(GLFWwindow* window, double xposIn, double yposIn) {
    float xpos = (float)xposIn;
    float ypos = (float)yposIn;

    if (firstMouse) {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos; // reversed: y goes bottom to top
    lastX = xpos;
    lastY = ypos;

    camera.ProcessMouseMovement(xoffset, yoffset);
}

// ============================================================
// Scroll callback
// ============================================================
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
    camera.ProcessMouseScroll((float)yoffset);
}

// ============================================================
// Framebuffer resize callback
// ============================================================
void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    SCR_WIDTH  = width;
    SCR_HEIGHT = height;
    glViewport(0, 0, width, height);
}

// ============================================================
// Print all controls to console
// ============================================================
void printControls() {
    std::cout << "========================================================\n";
    std::cout << "       KUET Campus 3D  Mini GTA Edition              \n";
    std::cout << "       CSE 4208 Computer Graphics Project               \n";
    std::cout << "========================================================\n\n";

    std::cout << "  MOVEMENT (Free-cam mode):\n";
    std::cout << "    W/A/S/D   - Move camera\n";
    std::cout << "    E / Q     - Move camera up / down\n";
    std::cout << "    Mouse     - Look around\n";
    std::cout << "    Scroll    - Zoom in / out\n\n";

    std::cout << "  PLAYER (Third-Person mode, press F1 to toggle):\n";
    std::cout << "    W/A/S/D   - Move player (camera-relative)\n";
    std::cout << "    Mouse     - Orbit camera around player\n";
    std::cout << "    Left/Right- Rotate camera\n";
    std::cout << "    Scroll    - Adjust camera distance\n\n";
    std::cout << "    E         - Enter / exit interior near door\n\n";

    std::cout << "  CAR SYSTEM:\n";
    std::cout << "    F         - Enter / Exit nearby car (within 4.5 units)\n";
    std::cout << "    W/S       - Drive forward / reverse (while in car)\n";
    std::cout << "    A/D       - Steer left / right (while in car)\n\n";

    std::cout << "  SHOOTING:\n";
    std::cout << "    J         - Fire bullet\n";
    std::cout << "    Hits ambient NPCs  AND  mission enemies\n";
    std::cout << "    3 hits = NPC falls (death animation)\n\n";

    std::cout << "  MISSION SYSTEM:\n";
    std::cout << "    N         - Start mission / stop active mission\n";
    std::cout << "    B         - Skip drive phase (jump to combat)\n";
    std::cout << "    Flow: walk to marker -> enter car -> drive to zone\n";
    std::cout << "          -> enemies spawn -> shoot all -> MISSION COMPLETE\n\n";

    std::cout << "  RENDER MODES:\n";
    std::cout << "    M  - Material only   T  - Texture only\n";
    std::cout << "    U  - Material+Tex    P  - Phong   G  - Gouraud\n\n";

    std::cout << "  LIGHTING / VIEWPORT:\n";
    std::cout << "    V  - Toggle single/quad viewport\n";
    std::cout << "    1  - Directional light on/off\n";
    std::cout << "    2  - Point lights on/off\n";
    std::cout << "    3  - Spot light on/off\n";
    std::cout << "    4  - Global ambient on/off\n";
    std::cout << "    5  - Emissive light markers on/off\n\n";

    std::cout << "  CAMERA PRESETS:\n";
    std::cout << "    F1  - Third Person    F2  - Aerial\n";
    std::cout << "    F3  - Street Level   F4  - Isometric\n";
    std::cout << "    F5  - Top View       F6  - Front View\n";
    std::cout << "    F7  - Inside View\n\n";

    std::cout << "    ESC - Exit\n";
    std::cout << "========================================================\n\n";
}
