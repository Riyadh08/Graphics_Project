#ifndef INTERIOR_HELPERS_H
#define INTERIOR_HELPERS_H

// Shared scale + reusable interior primitives (walls, fans, furniture).
// Step 1 (scaling): multiply legacy room sizes by kInteriorScale for consistency.

#include "draw_utils.h"
#include "shader.h"
#include "textured_objects.h"
#include "scene_textures.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>

// Header-safe constant without C++17 inline variables (project may use /std:c++14 or default).
static constexpr float kInteriorScale = 1.32f;

inline void intDrawColoredBox(Shader& shader, const glm::vec3& center, const glm::vec3& halfExtents,
                              const glm::vec3& color, float shininess = 24.0f) {
    drawCube(shader, buildModelMatrix(center, halfExtents * 2.0f), color, shininess);
}

inline void intDrawTexturedBox(Shader& shader, const glm::vec3& center, const glm::vec3& halfExtents,
                               unsigned int texId, const glm::vec2& uvRepeat, int texMode) {
    glm::mat4 m = buildModelMatrix(center, halfExtents * 2.0f);
    drawTexturedCube(shader, m, glm::vec3(0.88f), texMode, texId, uvRepeat);
}

// Floor slab (horizontal): halfExtents.x = half-width, .y = thickness/2, .z = half-depth
inline void intDrawTexturedFloor(Shader& shader, const glm::vec3& center, float halfW, float halfD,
                                 unsigned int texId, const glm::vec2& uvRepeat, int texMode) {
    intDrawTexturedBox(shader, center, glm::vec3(halfW, 0.06f, halfD), texId, uvRepeat, texMode);
}

// Axis-aligned wall: 'axis' 0 = wall normal X, 1 = Z
inline void intDrawWallStrip(Shader& shader, const glm::vec3& center, float halfW, float halfH, float halfT,
                             int axis, const glm::vec3& color) {
    if (axis == 0)
        intDrawColoredBox(shader, center, glm::vec3(halfT, halfH, halfW), color, 14.0f);
    else
        intDrawColoredBox(shader, center, glm::vec3(halfW, halfH, halfT), color, 14.0f);
}

inline void intDrawWallTextured(Shader& shader, const glm::vec3& center, float halfW, float halfH, float halfT,
                                int axis, unsigned int wallTex, const glm::vec2& uv, int texMode) {
    if (axis == 0)
        intDrawTexturedBox(shader, center, glm::vec3(halfT, halfH, halfW), wallTex, uv, texMode);
    else
        intDrawTexturedBox(shader, center, glm::vec3(halfW, halfH, halfT), wallTex, uv, texMode);
}

inline void drawInteriorCeilingFan(Shader& shader, const glm::vec3& hubPos, float angleDeg) {
    glm::mat4 root = glm::translate(glm::mat4(1.0f), hubPos);
    root = glm::rotate(root, glm::radians(180.0f), glm::vec3(1.0f, 0.0f, 0.0f));

    glm::vec3 rodCenter = glm::vec3(root * glm::vec4(0.0f, -0.28f, 0.0f, 1.0f));
    drawCylinder(shader, buildModelMatrix(rodCenter, glm::vec3(0.07f, 0.56f, 0.07f)),
                 glm::vec3(0.22f, 0.22f, 0.24f), 20.0f);
    drawCylinder(shader, buildModelMatrix(hubPos, glm::vec3(0.17f, 0.12f, 0.17f)),
                 glm::vec3(0.16f, 0.16f, 0.18f), 22.0f);
    // Negative rotation = clockwise when viewed from above (matches typical fan direction); shorter blades avoid walls.
    for (int i = 0; i < 4; ++i) {
        float a = glm::radians(-(angleDeg + i * 90.0f));
        glm::mat4 blade = root;
        blade = glm::rotate(blade, a, glm::vec3(0.0f, 1.0f, 0.0f));
        blade = glm::translate(blade, glm::vec3(0.52f, 0.0f, 0.0f));
        blade = glm::scale(blade, glm::vec3(1.05f, 0.05f, 0.15f));
        drawCube(shader, blade, glm::vec3(0.28f, 0.28f, 0.30f), 20.0f);
    }
}

inline void drawHospitalBed(Shader& shader, const glm::vec3& base) {
    intDrawColoredBox(shader, base + glm::vec3(0.0f, 0.38f, 0.0f), glm::vec3(1.15f, 0.14f, 0.48f),
                      glm::vec3(0.78f, 0.80f, 0.84f), 28.0f);
    intDrawColoredBox(shader, base + glm::vec3(0.0f, 0.82f, -0.52f), glm::vec3(1.05f, 0.38f, 0.08f),
                      glm::vec3(0.52f, 0.58f, 0.68f), 24.0f);
    intDrawColoredBox(shader, base + glm::vec3(-1.0f, 0.58f, 0.0f), glm::vec3(0.06f, 0.42f, 0.42f),
                      glm::vec3(0.70f, 0.72f, 0.76f), 26.0f);
    intDrawColoredBox(shader, base + glm::vec3(1.0f, 0.58f, 0.0f), glm::vec3(0.06f, 0.42f, 0.42f),
                      glm::vec3(0.70f, 0.72f, 0.76f), 26.0f);
}

inline void drawOfficeChair(Shader& shader, const glm::vec3& base, const glm::vec3& fabric) {
    intDrawColoredBox(shader, base + glm::vec3(0.0f, 0.26f, 0.0f), glm::vec3(0.38f, 0.12f, 0.38f), fabric, 22.0f);
    intDrawColoredBox(shader, base + glm::vec3(0.0f, 0.72f, -0.22f), glm::vec3(0.38f, 0.52f, 0.08f), fabric, 22.0f);
    intDrawColoredBox(shader, base + glm::vec3(0.0f, 0.45f, 0.0f), glm::vec3(0.08f, 0.35f, 0.08f),
                      glm::vec3(0.25f, 0.25f, 0.28f), 30.0f);
}

inline void drawExecutiveDesk(Shader& shader, const glm::vec3& center, float halfW, float halfD) {
    intDrawColoredBox(shader, center + glm::vec3(0.0f, 0.4f, 0.0f), glm::vec3(halfW, 0.08f, halfD),
                      glm::vec3(0.42f, 0.28f, 0.16f), 40.0f);
    intDrawTexturedBox(shader, center + glm::vec3(0.0f, 0.78f, 0.0f), glm::vec3(halfW + 0.08f, 0.06f, halfD + 0.06f),
                       g_sceneTex.wood, glm::vec2(halfW * 0.35f, halfD * 0.35f), 1);
}

inline void drawSimpleACUnit(Shader& shader, const glm::vec3& center) {
    intDrawColoredBox(shader, center, glm::vec3(0.85f, 0.22f, 0.28f), glm::vec3(0.92f, 0.92f, 0.90f), 18.0f);
    intDrawColoredBox(shader, center + glm::vec3(0.0f, -0.12f, 0.35f), glm::vec3(0.75f, 0.06f, 0.06f),
                      glm::vec3(0.55f, 0.55f, 0.58f), 12.0f);
}

inline void drawTubeLight(Shader& shader, const glm::vec3& center, float halfLen) {
    shader.setBool("emissiveOn", true);
    shader.setVec3("emissiveColor", glm::vec3(0.95f, 0.94f, 0.82f));
    shader.setFloat("emissiveStrength", 0.85f);
    intDrawColoredBox(shader, center, glm::vec3(halfLen, 0.04f, 0.06f), glm::vec3(0.96f, 0.96f, 0.88f), 8.0f);
    shader.setBool("emissiveOn", false);
    shader.setFloat("emissiveStrength", 0.0f);
}

inline void drawComputerMonitor(Shader& shader, const glm::vec3& deskTop, float yawDeg = 0.0f) {
    glm::mat4 m = glm::translate(glm::mat4(1.0f), deskTop + glm::vec3(0.0f, 0.22f, -0.15f));
    m = glm::rotate(m, glm::radians(yawDeg), glm::vec3(0.0f, 1.0f, 0.0f));
    m = glm::scale(m, glm::vec3(0.38f, 0.28f, 0.04f));
    drawCube(shader, m, glm::vec3(0.12f, 0.12f, 0.14f), 40.0f);
    glm::mat4 s = glm::translate(glm::mat4(1.0f), deskTop + glm::vec3(0.0f, 0.22f, -0.13f));
    s = glm::rotate(s, glm::radians(yawDeg), glm::vec3(0.0f, 1.0f, 0.0f));
    s = glm::scale(s, glm::vec3(0.34f, 0.22f, 0.02f));
    drawCube(shader, s, glm::vec3(0.45f, 0.55f, 0.62f), 50.0f);
}

inline void drawWhiteboard(Shader& shader, const glm::vec3& center) {
    intDrawColoredBox(shader, center, glm::vec3(2.4f, 0.9f, 0.04f), glm::vec3(0.92f, 0.93f, 0.88f), 16.0f);
    intDrawColoredBox(shader, center + glm::vec3(0.0f, -1.05f, 0.0f), glm::vec3(2.5f, 0.08f, 0.06f),
                      glm::vec3(0.38f, 0.26f, 0.14f), 24.0f);
}

inline void drawBookshelf(Shader& shader, const glm::vec3& base) {
    intDrawTexturedBox(shader, base + glm::vec3(0.0f, 1.1f, 0.0f), glm::vec3(0.55f, 1.1f, 0.35f),
                       g_sceneTex.wood, glm::vec2(1.2f, 2.0f), 1);
    for (int i = 0; i < 4; ++i) {
        float y = 0.35f + i * 0.55f;
        intDrawColoredBox(shader, base + glm::vec3(0.0f, y, 0.0f), glm::vec3(0.52f, 0.03f, 0.32f),
                          glm::vec3(0.34f, 0.22f, 0.12f), 20.0f);
    }
}

inline void drawQuranShelf(Shader& shader, const glm::vec3& base) {
    intDrawTexturedBox(shader, base + glm::vec3(0.0f, 0.9f, 0.0f), glm::vec3(1.8f, 0.9f, 0.22f),
                       g_sceneTex.wood, glm::vec2(2.5f, 1.2f), 1);
    for (int i = 0; i < 5; ++i) {
        float x = -1.4f + i * 0.7f;
        intDrawColoredBox(shader, base + glm::vec3(x, 1.15f, 0.08f), glm::vec3(0.08f, 0.22f, 0.14f),
                          glm::vec3(0.25f, 0.18f, 0.42f), 12.0f);
    }
}

#endif
