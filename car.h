
#ifndef CAR_H
#define CAR_H

// ============================================================
// Car System
// - Cube-based low-poly car model (body, roof, wheels, hood)
// - Press F near car to enter / exit
// - When occupied: WASD drives car, camera follows car
// - Player rendering is suppressed externally via g_inCar flag
// - Does NOT touch any existing rendering code
// ============================================================

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>
#include "shader.h"
#include "draw_utils.h"

// ---- How close the player must be to enter/exit a car ----
static const float CAR_ENTER_RADIUS = 4.5f;

struct CarInstance {
    // World state
    glm::vec3 position;   // centre-bottom of car
    float     yaw;        // degrees, same convention as Camera::Yaw
    float     speed;

    /// Signed forward speed along car facing (world units/sec), for headlights / audio.
    float     forwardSpeed = 0.0f;

    // State
    bool      isOccupied;

    // Color palette
    glm::vec3 colBody    { 0.80f, 0.15f, 0.10f }; // red body
    glm::vec3 colRoof    { 0.65f, 0.10f, 0.08f }; // darker red roof
    glm::vec3 colGlass   { 0.55f, 0.80f, 0.95f }; // light-blue glass
    glm::vec3 colWheel   { 0.15f, 0.15f, 0.15f }; // dark rubber
    glm::vec3 colHub     { 0.70f, 0.70f, 0.72f }; // silver hub
    glm::vec3 colHeadlt  { 1.00f, 0.98f, 0.82f }; // headlight
    glm::vec3 colBumper  { 0.55f, 0.55f, 0.58f }; // chrome bumper

    // Wheel animation (degrees), frame-rate independent via forwardSpeed
    float     wheelRotation = 0.0f;

    CarInstance()
        : position(10.0f, 0.0f, 15.0f)
        , yaw(0.0f)
        , speed(14.0f)
        , isOccupied(false)
    {}

    CarInstance(glm::vec3 pos, float initYaw, glm::vec3 bodyColor)
        : position(pos)
        , yaw(initYaw)
        , speed(14.0f)
        , isOccupied(false)
        , colBody(bodyColor)
        , colRoof(bodyColor * 0.80f)
    {}

    // ---- Update: only moves when occupied ----
    // fwd / right: -1, 0, +1   (from processInput)
    void update(float fwd, float right, float dt) {
        if (!isOccupied) {
            forwardSpeed = 0.0f;
            return;
        }

        // Steering applies even when not accelerating (slow crawl turns)
        yaw += right * 60.0f * dt;

        float rad = glm::radians(yaw);
        glm::vec3 facing(cos(rad), 0.0f, sin(rad));

        if (fwd != 0.0f) {
            position += facing * fwd * speed * dt;
        }

        forwardSpeed = fwd * speed;

        // Wheel roll: distance/sec ~ |forwardSpeed|, sign = forward/back
        const float rotationFactor = 20.0f;
        wheelRotation += forwardSpeed * dt * rotationFactor;
        wheelRotation = std::fmod(wheelRotation, 360.0f);
        if (wheelRotation < 0.0f) wheelRotation += 360.0f;
    }

    // ---- Draw: full low-poly car ----
    void draw(Shader& shader) const {
        // Root: translate to car position, rotated by yaw around Y
        glm::mat4 root = glm::mat4(1.0f);
        root = glm::translate(root, position);
        root = glm::rotate(root, glm::radians(yaw - 90.0f), glm::vec3(0, 1, 0));
        // Lower, longer body shell
        {
            glm::mat4 m = glm::translate(root, glm::vec3(0.0f, 0.58f, 0.0f));
            m = glm::scale(m, glm::vec3(2.10f, 0.58f, 5.20f));
            drawCube(shader, m, colBody);
        }
        {
            glm::mat4 m = glm::translate(root, glm::vec3(0.0f, 0.92f, 0.08f));
            m = glm::scale(m, glm::vec3(1.92f, 0.22f, 4.70f));
            drawCube(shader, m, colBody * 1.04f);
        }

        // Cabin
        {
            glm::mat4 m = glm::translate(root, glm::vec3(0.0f, 1.22f, 0.12f));
            m = glm::scale(m, glm::vec3(1.55f, 0.58f, 2.75f));
            drawCube(shader, m, colRoof);
        }

        // Rounded edge strips
        for (float sx : { -0.92f, 0.92f }) {
            glm::mat4 m = glm::translate(root, glm::vec3(sx, 0.72f, -0.10f));
            m = glm::scale(m, glm::vec3(0.18f, 0.44f, 4.75f));
            drawCube(shader, m, colRoof * 0.95f);
        }
        for (float sz : { -2.35f, 2.35f }) {
            glm::mat4 m = glm::translate(root, glm::vec3(0.0f, 0.70f, sz));
            m = glm::scale(m, glm::vec3(1.70f, 0.34f, 0.20f));
            drawCube(shader, m, colRoof * 0.92f);
        }

        // Hood and trunk
        {
            glm::mat4 m = glm::translate(root, glm::vec3(0.0f, 0.92f, 2.05f));
            m = glm::scale(m, glm::vec3(1.82f, 0.16f, 1.05f));
            drawCube(shader, m, colBody * 1.02f);
        }
        {
            glm::mat4 m = glm::translate(root, glm::vec3(0.0f, 0.92f, -2.00f));
            m = glm::scale(m, glm::vec3(1.82f, 0.16f, 0.95f));
            drawCube(shader, m, colBody * 0.94f);
        }

        // Glass band
        {
            glm::mat4 m = glm::translate(root, glm::vec3(0.0f, 1.26f, 1.46f));
            m = glm::scale(m, glm::vec3(1.46f, 0.42f, 0.10f));
            drawCube(shader, m, colGlass);
        }
        {
            glm::mat4 m = glm::translate(root, glm::vec3(0.0f, 1.26f, -1.22f));
            m = glm::scale(m, glm::vec3(1.46f, 0.42f, 0.10f));
            drawCube(shader, m, colGlass);
        }
        for (float sx : { -0.80f, 0.80f }) {
            glm::mat4 m = glm::translate(root, glm::vec3(sx, 1.20f, 0.05f));
            m = glm::scale(m, glm::vec3(0.08f, 0.40f, 2.05f));
            drawCube(shader, m, colGlass * 0.92f);
        }

        // Bumpers
        {
            glm::mat4 m = glm::translate(root, glm::vec3(0.0f, 0.34f, 2.63f));
            m = glm::scale(m, glm::vec3(2.16f, 0.24f, 0.20f));
            drawCube(shader, m, colBumper);
        }
        {
            glm::mat4 m = glm::translate(root, glm::vec3(0.0f, 0.34f, -2.63f));
            m = glm::scale(m, glm::vec3(2.16f, 0.24f, 0.20f));
            drawCube(shader, m, colBumper * 0.95f);
        }

        // Lights
        for (float sx : { -0.62f, 0.62f }) {
            glm::mat4 m = glm::translate(root, glm::vec3(sx, 0.70f, 2.68f));
            m = glm::scale(m, glm::vec3(0.32f, 0.18f, 0.08f));
            drawCube(shader, m, colHeadlt);
        }
        glm::vec3 tailCol(0.90f, 0.10f, 0.10f);
        for (float sx : { -0.62f, 0.62f }) {
            glm::mat4 m = glm::translate(root, glm::vec3(sx, 0.70f, -2.68f));
            m = glm::scale(m, glm::vec3(0.30f, 0.16f, 0.08f));
            drawCube(shader, m, tailCol);
        }

        // Wheel arches
        for (float sx : { -1.02f, 1.02f }) {
            for (float sz : { -1.85f, 1.85f }) {
                glm::mat4 m = glm::translate(root, glm::vec3(sx, 0.58f, sz));
                m = glm::scale(m, glm::vec3(0.30f, 0.24f, 1.05f));
                drawCube(shader, m, colBody * 0.88f);
            }
        }

        // Subtle side skirts help tuck the wheels into the body.
        for (float sx : { -0.92f, 0.92f }) {
            glm::mat4 m = glm::translate(root, glm::vec3(sx, 0.34f, 0.0f));
            m = glm::scale(m, glm::vec3(0.16f, 0.14f, 4.10f));
            drawCube(shader, m, colBody * 0.80f);
        }

        struct WheelPos { float wx, wy, wz; };
        WheelPos wheels[4] = {
            { -1.14f, 0.36f,  1.72f },
            {  1.14f, 0.36f,  1.72f },
            { -1.14f, 0.36f, -1.72f },
            {  1.14f, 0.36f, -1.72f },
        };

        for (auto& w : wheels) {
            // Wheel base transform: translate to wheel position, then tilt cylinder onto its side (90° Z)
            // After this rotation, the local Y-axis is the wheel's roll/axle axis.
            glm::mat4 wheelBase = glm::translate(root, glm::vec3(w.wx, w.wy, w.wz));
            wheelBase = glm::rotate(wheelBase, glm::radians(90.0f), glm::vec3(0.0f, 0.0f, 1.0f));

            // Rolling animation around local Y (after 90° Z tilt)
            glm::mat4 wheelRoll = glm::rotate(wheelBase, glm::radians(wheelRotation), glm::vec3(0.0f, 1.0f, 0.0f));

            // Outer tread ring (slightly wider, darker rubber)
            glm::mat4 tread = glm::scale(wheelRoll, glm::vec3(0.68f, 0.16f, 0.68f));
            drawCylinder(shader, tread, glm::vec3(0.05f, 0.05f, 0.05f), 10.0f);

            // Tyre sidewall body
            glm::mat4 sidewall = glm::scale(wheelRoll, glm::vec3(0.60f, 0.24f, 0.60f));
            drawCylinder(shader, sidewall, colWheel, 14.0f);

            // Rim disc (no roll — looks better static for hub)
            glm::mat4 rim = glm::scale(wheelBase, glm::vec3(0.42f, 0.26f, 0.42f));
            drawCylinder(shader, rim, colHub, 34.0f);

            // Spokes — rotate with the wheel
            for (float spokeRot : { 0.0f, 60.0f, 120.0f }) {
                glm::mat4 spoke = glm::rotate(wheelRoll, glm::radians(spokeRot), glm::vec3(0.0f, 1.0f, 0.0f));
                spoke = glm::scale(spoke, glm::vec3(0.06f, 0.44f, 0.06f));
                drawCube(shader, spoke, glm::vec3(0.82f, 0.82f, 0.84f), 40.0f);
            }

            // Hub centre cap (static)
            glm::mat4 hubCore = glm::translate(root, glm::vec3(w.wx, w.wy, w.wz));
            hubCore = glm::scale(hubCore, glm::vec3(0.14f, 0.14f, 0.14f));
            drawSphere(shader, hubCore, glm::vec3(0.70f, 0.70f, 0.72f), 40.0f);
        }
    }

    // ---- Distance check for enter/exit ----
    float distanceTo(glm::vec3 p) const {
        return glm::length(position - p);
    }
};

// ---- Global car list (defined once, used in main.cpp) ----
// Declare as extern; define in main.cpp via:
//   std::vector<CarInstance> g_cars = initCars();
inline std::vector<CarInstance> initCars() {
    std::vector<CarInstance> cars;

    // Car 1 â€“ red, near spawn
    cars.emplace_back(glm::vec3(10.0f, 0.0f, 15.0f), 0.0f,  glm::vec3(0.80f, 0.15f, 0.10f));

    // Car 2 â€“ green, parked on cross road beside CSE/SWC blocks
    CarInstance c2(glm::vec3(30.0f, 0.0f, -9.0f), 0.0f, glm::vec3(0.10f, 0.55f, 0.20f));
    c2.colRoof = glm::vec3(0.08f, 0.42f, 0.15f);
    cars.push_back(c2);

    return cars;
}

#endif // CAR_H
