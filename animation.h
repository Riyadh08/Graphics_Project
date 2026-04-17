#ifndef ANIMATION_H
#define ANIMATION_H

#include "draw_utils.h"
#include "shader.h"
#include "buildings.h" // for Colors
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <vector>
#include <cmath>

// ============================================================
// Animation: Vehicles and Pedestrians with advanced movement
// Path-following, walking animation, wheel rotation
// ============================================================

const float PI = 3.14159265f;

// -----------------------------------------------------------
// PATH — Sequence of waypoints for objects to follow
// -----------------------------------------------------------
struct Path {
    std::vector<glm::vec3> points;
    bool loop = true;

    // Get total length of path
    float totalLength() const {
        float len = 0.0f;
        for (size_t i = 0; i + 1 < points.size(); i++) {
            len += glm::length(points[i + 1] - points[i]);
        }
        if (loop && points.size() > 1)
            len += glm::length(points[0] - points.back());
        return len;
    }

    // Get position along path at distance 'd' from start
    glm::vec3 getPosition(float d) const {
        float total = totalLength();
        if (total < 0.001f) return points.empty() ? glm::vec3(0) : points[0];

        // wrap d
        if (loop) {
            d = fmod(d, total);
            if (d < 0) d += total;
        }
        else {
            d = glm::clamp(d, 0.0f, total);
        }

        float accumulated = 0.0f;
        size_t n = points.size();
        size_t segments = loop ? n : n - 1;

        for (size_t i = 0; i < segments; i++) {
            size_t next = (i + 1) % n;
            float segLen = glm::length(points[next] - points[i]);
            if (accumulated + segLen >= d) {
                float t = (d - accumulated) / segLen;
                return glm::mix(points[i], points[next], t);
            }
            accumulated += segLen;
        }
        return points.back();
    }

    // Get forward direction at distance 'd'
    glm::vec3 getDirection(float d) const {
        float eps = 0.1f;
        glm::vec3 p1 = getPosition(d);
        glm::vec3 p2 = getPosition(d + eps);
        glm::vec3 dir = p2 - p1;
        if (glm::length(dir) < 0.0001f) return glm::vec3(0, 0, 1);
        return glm::normalize(dir);
    }
};

// -----------------------------------------------------------
// Create circular path for the roundabout
// -----------------------------------------------------------
inline Path createCircularPath(float radius, int segments, float y = 0.0f) {
    Path p;
    p.loop = true;
    for (int i = 0; i < segments; i++) {
        float angle = i * (2.0f * PI / segments);
        p.points.push_back(glm::vec3(cos(angle) * radius, y, sin(angle) * radius));
    }
    return p;
}

// -----------------------------------------------------------
// VEHICLE — Car or Bus that follows a path
// -----------------------------------------------------------
class Vehicle {
public:
    Path path;
    float speed;         // units per second
    float distance;      // distance traveled along path
    glm::vec3 bodyColor;
    float wheelRotation; // accumulated wheel rotation angle
    bool isBus;          // true = draw as bus, false = draw as car

    Vehicle() : speed(5.0f), distance(0.0f), bodyColor(0.8f, 0.1f, 0.1f),
        wheelRotation(0.0f), isBus(false) {
    }

    void update(float deltaTime) {
        distance += speed * deltaTime;
        wheelRotation += speed * deltaTime * 120.0f; // wheel spins proportional to speed
        if (wheelRotation > 360.0f) wheelRotation -= 360.0f;
    }

    void draw(Shader& shader) {
        using namespace Colors;
        glm::vec3 pos = path.getPosition(distance);
        glm::vec3 dir = path.getDirection(distance);

        // Calculate rotation to face direction
        float yaw = atan2(dir.x, dir.z);

        glm::mat4 base = glm::mat4(1.0f);
        base = glm::translate(base, pos);
        base = glm::rotate(base, yaw, glm::vec3(0, 1, 0));

        if (isBus) {
            drawBus(shader, base);
        }
        else {
            drawCar(shader, base);
        }
    }

private:
    void drawCar(Shader& shader, glm::mat4 base) {
        using namespace Colors;
        glm::mat4 m;

        // Body
        m = glm::scale(glm::translate(base, glm::vec3(0.0f, 0.6f, 0.0f)), glm::vec3(1.6f, 0.7f, 2.8f));
        drawCube(shader, m, bodyColor);

        // Roof/cabin
        m = glm::scale(glm::translate(base, glm::vec3(0.0f, 1.15f, -0.1f)), glm::vec3(1.4f, 0.6f, 1.6f));
        drawCube(shader, m, bodyColor * 0.85f);

        // Windshield (front)
        m = glm::scale(glm::translate(base, glm::vec3(0.0f, 1.1f, 0.7f)), glm::vec3(1.2f, 0.45f, 0.05f));
        drawCube(shader, m, WINDOW_BLUE);

        // Rear window
        m = glm::scale(glm::translate(base, glm::vec3(0.0f, 1.1f, -0.9f)), glm::vec3(1.2f, 0.45f, 0.05f));
        drawCube(shader, m, WINDOW_BLUE);

        // Side windows
        m = glm::scale(glm::translate(base, glm::vec3(0.71f, 1.1f, -0.1f)), glm::vec3(0.05f, 0.4f, 1.2f));
        drawCube(shader, m, WINDOW_BLUE);
        m = glm::scale(glm::translate(base, glm::vec3(-0.71f, 1.1f, -0.1f)), glm::vec3(0.05f, 0.4f, 1.2f));
        drawCube(shader, m, WINDOW_BLUE);

        // Headlights
        m = glm::scale(glm::translate(base, glm::vec3(-0.5f, 0.5f, 1.42f)), glm::vec3(0.25f, 0.15f, 0.05f));
        drawCube(shader, m, YELLOW);
        m = glm::scale(glm::translate(base, glm::vec3(0.5f, 0.5f, 1.42f)), glm::vec3(0.25f, 0.15f, 0.05f));
        drawCube(shader, m, YELLOW);

        // Taillights
        m = glm::scale(glm::translate(base, glm::vec3(-0.5f, 0.5f, -1.42f)), glm::vec3(0.2f, 0.12f, 0.05f));
        drawCube(shader, m, RED);
        m = glm::scale(glm::translate(base, glm::vec3(0.5f, 0.5f, -1.42f)), glm::vec3(0.2f, 0.12f, 0.05f));
        drawCube(shader, m, RED);

        // Wheels (4)
        drawWheel(shader, base, glm::vec3(-0.75f, 0.25f, 0.8f));
        drawWheel(shader, base, glm::vec3(0.75f, 0.25f, 0.8f));
        drawWheel(shader, base, glm::vec3(-0.75f, 0.25f, -0.8f));
        drawWheel(shader, base, glm::vec3(0.75f, 0.25f, -0.8f));
    }

    void drawBus(Shader& shader, glm::mat4 base) {
        using namespace Colors;
        glm::mat4 m;

        // Body
        m = glm::scale(glm::translate(base, glm::vec3(0.0f, 1.2f, 0.0f)), glm::vec3(2.2f, 2.0f, 5.5f));
        drawCube(shader, m, BLUE_BUS);

        // White stripe
        m = glm::scale(glm::translate(base, glm::vec3(0.0f, 1.0f, 0.0f)), glm::vec3(2.25f, 0.3f, 5.55f));
        drawCube(shader, m, WHITE);

        // Windshield
        m = glm::scale(glm::translate(base, glm::vec3(0.0f, 1.5f, 2.78f)), glm::vec3(1.8f, 1.0f, 0.05f));
        drawCube(shader, m, WINDOW_BLUE);

        // Side windows (left)
        for (float z = -2.0f; z <= 2.0f; z += 1.0f) {
            m = glm::scale(glm::translate(base, glm::vec3(1.12f, 1.6f, z)), glm::vec3(0.05f, 0.6f, 0.7f));
            drawCube(shader, m, WINDOW_BLUE);
        }
        // Side windows (right)
        for (float z = -2.0f; z <= 2.0f; z += 1.0f) {
            m = glm::scale(glm::translate(base, glm::vec3(-1.12f, 1.6f, z)), glm::vec3(0.05f, 0.6f, 0.7f));
            drawCube(shader, m, WINDOW_BLUE);
        }

        // Headlights
        m = glm::scale(glm::translate(base, glm::vec3(-0.8f, 0.6f, 2.78f)), glm::vec3(0.35f, 0.2f, 0.05f));
        drawCube(shader, m, YELLOW);
        m = glm::scale(glm::translate(base, glm::vec3(0.8f, 0.6f, 2.78f)), glm::vec3(0.35f, 0.2f, 0.05f));
        drawCube(shader, m, YELLOW);

        // Wheels (6: 2 front, 4 rear)
        drawWheel(shader, base, glm::vec3(-1.05f, 0.3f, 1.8f));
        drawWheel(shader, base, glm::vec3(1.05f, 0.3f, 1.8f));
        drawWheel(shader, base, glm::vec3(-1.05f, 0.3f, -1.2f));
        drawWheel(shader, base, glm::vec3(1.05f, 0.3f, -1.2f));
        drawWheel(shader, base, glm::vec3(-1.05f, 0.3f, -2.0f));
        drawWheel(shader, base, glm::vec3(1.05f, 0.3f, -2.0f));
    }

    void drawWheel(Shader& shader, glm::mat4 base, glm::vec3 offset) {
        glm::mat4 m = glm::translate(base, offset);
        m = glm::rotate(m, glm::radians(90.0f), glm::vec3(0, 0, 1)); // orient cylinder sideways
        m = glm::rotate(m, glm::radians(wheelRotation), glm::vec3(0, 1, 0)); // spin!
        m = glm::scale(m, glm::vec3(0.5f, 0.2f, 0.5f));
        drawCylinder(shader, m, Colors::DARK_GRAY, 8.0f);
    }
};

// -----------------------------------------------------------
// PEDESTRIAN — Walking humanoid with limb animation
// -----------------------------------------------------------
class Pedestrian {
public:
    Path path;
    float speed;
    float distance;
    float walkCycle;    // accumulated phase for walk animation
    glm::vec3 shirtColor;
    glm::vec3 pantsColor;
    bool isStatic;      // standing still (in a group)
    float staticYaw;    // facing direction if static

    Pedestrian()
        : speed(1.5f), distance(0.0f), walkCycle(0.0f),
        shirtColor(0.3f, 0.5f, 0.8f), pantsColor(0.2f, 0.2f, 0.3f),
        isStatic(false), staticYaw(0.0f) {
    }

    void update(float deltaTime) {
        if (!isStatic) {
            distance += speed * deltaTime;
            walkCycle += speed * deltaTime * 4.0f;
        }
    }

    void draw(Shader& shader) {
        using namespace Colors;
        glm::vec3 pos;
        float yaw;

        if (isStatic) {
            pos = path.points.empty() ? glm::vec3(0) : path.points[0];
            yaw = glm::radians(staticYaw);
        }
        else {
            pos = path.getPosition(distance);
            glm::vec3 dir = path.getDirection(distance);
            yaw = atan2(dir.x, dir.z);
        }

        glm::mat4 base = glm::mat4(1.0f);
        base = glm::translate(base, pos);
        base = glm::rotate(base, yaw, glm::vec3(0, 1, 0));

        glm::mat4 m;

        float limbSwing = isStatic ? 0.0f : sin(walkCycle) * 25.0f;

        // Head (sphere)
        m = glm::scale(glm::translate(base, glm::vec3(0.0f, 1.7f, 0.0f)), glm::vec3(0.3f));
        drawSphere(shader, m, SKIN);

        // Torso
        m = glm::scale(glm::translate(base, glm::vec3(0.0f, 1.2f, 0.0f)), glm::vec3(0.4f, 0.6f, 0.25f));
        drawCube(shader, m, shirtColor);

        // Left arm (swings with walk)
        m = glm::translate(base, glm::vec3(-0.3f, 1.2f, 0.0f));
        m = glm::rotate(m, glm::radians(limbSwing), glm::vec3(1, 0, 0));
        m = glm::translate(m, glm::vec3(0.0f, -0.25f, 0.0f));
        m = glm::scale(m, glm::vec3(0.12f, 0.5f, 0.12f));
        drawCube(shader, m, SKIN);

        // Right arm (opposite swing)
        m = glm::translate(base, glm::vec3(0.3f, 1.2f, 0.0f));
        m = glm::rotate(m, glm::radians(-limbSwing), glm::vec3(1, 0, 0));
        m = glm::translate(m, glm::vec3(0.0f, -0.25f, 0.0f));
        m = glm::scale(m, glm::vec3(0.12f, 0.5f, 0.12f));
        drawCube(shader, m, SKIN);

        // Left leg (opposite to left arm)
        m = glm::translate(base, glm::vec3(-0.1f, 0.65f, 0.0f));
        m = glm::rotate(m, glm::radians(-limbSwing), glm::vec3(1, 0, 0));
        m = glm::translate(m, glm::vec3(0.0f, -0.3f, 0.0f));
        m = glm::scale(m, glm::vec3(0.14f, 0.6f, 0.14f));
        drawCube(shader, m, pantsColor);

        // Right leg
        m = glm::translate(base, glm::vec3(0.1f, 0.65f, 0.0f));
        m = glm::rotate(m, glm::radians(limbSwing), glm::vec3(1, 0, 0));
        m = glm::translate(m, glm::vec3(0.0f, -0.3f, 0.0f));
        m = glm::scale(m, glm::vec3(0.14f, 0.6f, 0.14f));
        drawCube(shader, m, pantsColor);
    }
};

// ============================================================
// Factory functions to create all campus vehicles and pedestrians
// ============================================================

inline std::vector<Vehicle> createVehicles() {
    std::vector<Vehicle> vehicles;

    // Car looping around main perimeter roads
    Vehicle car1;
    car1.path.loop = true;
    car1.path.points = {
        glm::vec3(-55.0f, 0.0f, -60.0f),
        glm::vec3(55.0f, 0.0f, -60.0f),
        glm::vec3(55.0f, 0.0f, 60.0f),
        glm::vec3(-55.0f, 0.0f, 60.0f)
    };
    car1.speed = 7.0f;
    car1.bodyColor = Colors::RED;
    vehicles.push_back(car1);

    // Parked cars
    Vehicle parked1; parked1.path.points = { glm::vec3(-35.0f, 0.0f, -4.0f) }; parked1.path.loop = false; parked1.speed = 0.0f; parked1.bodyColor = glm::vec3(0.9f); vehicles.push_back(parked1);
    Vehicle parked2; parked2.path.points = { glm::vec3(32.0f, 0.0f, -20.0f) }; parked2.path.loop = false; parked2.speed = 0.0f; parked2.bodyColor = glm::vec3(0.3f); vehicles.push_back(parked2);

    return vehicles;
}

inline std::vector<Pedestrian> createPedestrians() {
    std::vector<Pedestrian> peds;

    // Walk along south gate plaza
    Pedestrian p1; p1.path.points = { glm::vec3(-8.0f, 0.0f, 76.0f), glm::vec3(8.0f, 0.0f, 76.0f) }; p1.speed = 1.2f; peds.push_back(p1);

    // Walk along CSE spur sidewalk
    Pedestrian p2; p2.path.points = { glm::vec3(-35.0f, 0.0f, -28.0f), glm::vec3(-35.0f, 0.0f, -14.0f) }; p2.speed = 1.4f; p2.shirtColor = glm::vec3(0.8f,0.3f,0.2f); peds.push_back(p2);

    // Walk along SWC spur sidewalk
    Pedestrian p3; p3.path.points = { glm::vec3(35.0f, 0.0f, -28.0f), glm::vec3(35.0f, 0.0f, -14.0f) }; p3.speed = 1.4f; p3.shirtColor = glm::vec3(0.2f,0.7f,0.4f); peds.push_back(p3);

    // Walk around pond walkway (reuse old loop)
    Pedestrian p4; p4.path.points = { glm::vec3(13.0f, 0.0f, -33.0f), glm::vec3(13.0f, 0.0f, -47.0f), glm::vec3(-13.0f,0.0f,-47.0f), glm::vec3(-13.0f,0.0f,-33.0f) }; p4.speed = 1.0f; peds.push_back(p4);

    // Static group near gate
    Pedestrian sg1; sg1.path.points = { glm::vec3(-4.0f, 0.0f, 82.0f) }; sg1.isStatic = true; sg1.staticYaw = 0.0f; peds.push_back(sg1);
    Pedestrian sg2; sg2.path.points = { glm::vec3(4.0f, 0.0f, 82.0f) }; sg2.isStatic = true; sg2.staticYaw = 180.0f; peds.push_back(sg2);

    return peds;
}

#endif
