#pragma once

#include "interior_helpers.h"
#include "shader.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <GLFW/glfw3.h>

inline void drawCSECube(Shader& shader, const glm::vec3& pos, const glm::vec3& half, const glm::vec3& color, float shininess = 32.0f) {
    intDrawColoredBox(shader, pos, half, color, shininess);
}

inline void drawCSETable(Shader& shader, const glm::vec3& pos) {
    intDrawTexturedBox(shader, pos + glm::vec3(0.0f, 0.42f, 0.0f), glm::vec3(1.1f, 0.07f, 0.5f),
                       g_sceneTex.wood, glm::vec2(1.0f, 0.5f), 1);
    for (float sx : { -0.95f, 0.95f }) {
        for (float sz : { -0.35f, 0.35f }) {
            drawCSECube(shader, pos + glm::vec3(sx, 0.21f, sz), glm::vec3(0.05f, 0.21f, 0.05f), glm::vec3(0.35f, 0.25f, 0.14f));
        }
    }
}

inline void drawCSEChair(Shader& shader, const glm::vec3& pos) {
    drawOfficeChair(shader, pos, glm::vec3(0.30f, 0.30f, 0.34f));
}

inline void drawCSEInterior(Shader& shader, glm::vec3 base) {
    const float k = kInteriorScale;
    const float fw = 8.5f * k;
    // Half-depth in Z must stay inside shell (bD=12, front ~ base.z+6); was protruding past the door plane.
    const float fd = 4.05f * k;
    const float rh = 2.5f * k;
    const float wallT = 0.12f * k;
    const int tm = 1;

    const glm::vec3 floorColor(0.56f, 0.56f, 0.54f);
    const glm::vec3 ceilingColor(0.84f, 0.84f, 0.82f);
    const glm::vec3 wallTrim(0.64f, 0.62f, 0.58f);

    intDrawTexturedFloor(shader, base + glm::vec3(0.0f, 0.06f, 0.0f), fw, fd, g_sceneTex.wall, glm::vec2(fw * 0.15f, fd * 0.15f), tm);
    drawCSECube(shader, base + glm::vec3(0.0f, 0.09f, 0.0f), glm::vec3(fw - 0.15f, 0.03f, fd - 0.15f), floorColor, 20.0f);

    drawCSECube(shader, base + glm::vec3(0.0f, rh, 0.0f), glm::vec3(fw, 0.08f, fd), ceilingColor, 12.0f);

    intDrawWallTextured(shader, base + glm::vec3(0.0f, rh * 0.5f, -fd + wallT * 0.5f), fw, rh * 0.5f, wallT, 1,
                        g_sceneTex.wall, glm::vec2(2.2f, 1.4f), tm);
    intDrawWallTextured(shader, base + glm::vec3(-fw + wallT * 0.5f, rh * 0.5f, 0.0f), fd, rh * 0.5f, wallT, 0,
                        g_sceneTex.wall, glm::vec2(1.4f, 1.4f), tm);
    intDrawWallTextured(shader, base + glm::vec3(fw - wallT * 0.5f, rh * 0.5f, 0.0f), fd, rh * 0.5f, wallT, 0,
                        g_sceneTex.wall, glm::vec2(1.4f, 1.4f), tm);
    const float doorHalfW = 1.85f;
    const float sideHalfW = (fw - doorHalfW) * 0.5f - wallT * 0.5f;
    drawCSECube(shader, base + glm::vec3(-(fw + doorHalfW) * 0.5f, rh * 0.5f, fd - wallT * 0.5f),
                glm::vec3(sideHalfW, rh * 0.5f, wallT), glm::vec3(0.82f, 0.80f, 0.74f), 14.0f);
    drawCSECube(shader, base + glm::vec3((fw + doorHalfW) * 0.5f, rh * 0.5f, fd - wallT * 0.5f),
                glm::vec3(sideHalfW, rh * 0.5f, wallT), glm::vec3(0.82f, 0.80f, 0.74f), 14.0f);

    drawCSECube(shader, base + glm::vec3(0.0f, rh * 0.5f, -0.2f * k), glm::vec3(wallT, rh * 0.5f, fd * 0.75f),
                glm::vec3(0.76f, 0.74f, 0.70f), 14.0f);
    drawCSECube(shader, base + glm::vec3(0.0f, rh * 0.5f - 0.6f * k, -0.2f * k), glm::vec3(1.1f * k, rh * 0.5f - 0.6f * k, wallT),
                glm::vec3(0.76f, 0.74f, 0.70f), 14.0f);

    drawCSECube(shader, base + glm::vec3(0.0f, 0.45f, -fd + wallT + 0.05f), glm::vec3(fw * 0.9f, 0.12f, 0.04f), wallTrim, 18.0f);

    drawWhiteboard(shader, base + glm::vec3(-fw + 0.35f, 1.8f * k, -2.0f * k));
    drawCSETable(shader, base + glm::vec3(0.0f, 0.0f, -2.8f * k));
    for (int i = -5; i <= 5; i += 5) {
        float x = (float)i * k;
        drawCSETable(shader, base + glm::vec3(x, 0.0f, -0.2f * k));
        drawCSEChair(shader, base + glm::vec3(x, 0.0f, 1.0f * k));
        drawCSEChair(shader, base + glm::vec3(x, 0.0f, -1.4f * k));
    }

    for (int r = 0; r < 2; ++r) {
        for (int c = 0; c < 3; ++c) {
            glm::vec3 desk = base + glm::vec3((-2.2f + c * 2.2f) * k, 0.0f, (2.0f + r * 1.8f) * k);
            drawCSETable(shader, desk);
            drawComputerMonitor(shader, desk + glm::vec3(0.0f, 0.5f, 0.0f), 0.0f);
            const float chairZ = (r == 0) ? (1.1f * k) : (-1.1f * k);
            drawCSEChair(shader, desk + glm::vec3(0.0f, 0.0f, chairZ));
        }
    }

    drawTubeLight(shader, base + glm::vec3(-3.0f * k, rh - 0.25f * k, 0.0f), 1.8f * k);
    drawTubeLight(shader, base + glm::vec3(3.0f * k, rh - 0.25f * k, 0.0f), 1.8f * k);
    drawTubeLight(shader, base + glm::vec3(0.0f, rh - 0.25f * k, 2.0f * k), 2.2f * k);

    float spin = (float)glfwGetTime() * 75.0f;
    // Negate phase so rotation matches expected direction in this room (global fan helper uses -angle).
    drawInteriorCeilingFan(shader, base + glm::vec3(-2.2f * k, rh - 0.35f * k, -0.6f * k), -spin);
    drawInteriorCeilingFan(shader, base + glm::vec3(2.2f * k, rh - 0.35f * k, 0.8f * k), -spin - 22.0f);
}
