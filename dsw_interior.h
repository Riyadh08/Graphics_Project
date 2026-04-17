#pragma once
#ifndef DSW_INTERIOR_H
#define DSW_INTERIOR_H

#include "interior_helpers.h"
#include "shader.h"

inline void drawDSWCube(Shader& shader, const glm::vec3& pos, const glm::vec3& half, const glm::vec3& color, float shininess = 24.0f) {
    intDrawColoredBox(shader, pos, half, color, shininess);
}

inline void drawDSWChair(Shader& shader, const glm::vec3& pos) {
    drawOfficeChair(shader, pos, glm::vec3(0.56f, 0.56f, 0.60f));
}

inline void drawDSWReception(Shader& shader, const glm::vec3& pos) {
    intDrawTexturedBox(shader, pos + glm::vec3(0.0f, 0.55f, 0.0f), glm::vec3(1.8f, 0.55f, 0.45f),
                       g_sceneTex.wood, glm::vec2(1.0f, 0.5f), 1);
    drawDSWCube(shader, pos + glm::vec3(0.0f, 1.35f, -0.35f), glm::vec3(1.8f, 0.75f, 0.08f), glm::vec3(0.50f, 0.32f, 0.18f), 30.0f);
}

inline void drawStage(Shader& shader, const glm::vec3& pos) {
    drawDSWCube(shader, pos + glm::vec3(0.0f, 1.0f, 0.0f), glm::vec3(9.0f * kInteriorScale, 1.0f, 2.4f * kInteriorScale),
                glm::vec3(0.45f, 0.20f, 0.20f), 20.0f);
    intDrawWallTextured(shader, pos + glm::vec3(0.0f, 4.2f, -2.6f * kInteriorScale), 9.0f * kInteriorScale, 3.2f, 0.15f, 1,
                        g_sceneTex.wall, glm::vec2(2.0f, 1.2f), 1);
    drawDSWCube(shader, pos + glm::vec3(0.0f, 2.1f, 0.8f), glm::vec3(0.5f, 1.0f, 0.5f), glm::vec3(0.28f, 0.28f, 0.30f), 26.0f);
}

inline void drawChairRows(Shader& shader, const glm::vec3& base) {
    const int rows = 4;
    const int cols = 6;
    const float spacingX = 2.1f * kInteriorScale;
    const float spacingZ = 2.0f * kInteriorScale;
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            float x = (c - (cols - 1) * 0.5f) * spacingX;
            float z = r * spacingZ;
            drawDSWChair(shader, base + glm::vec3(x, 0.0f, z));
        }
    }
}

inline void drawDSWWashroom(Shader& shader, const glm::vec3& corner) {
    const int tm = 1;
    const float k = kInteriorScale;
    intDrawTexturedFloor(shader, corner + glm::vec3(0.0f, 0.05f, 0.0f), 2.2f * k, 1.8f * k,
                         g_sceneTex.washroomTile, glm::vec2(1.8f, 1.5f), tm);
    intDrawWallTextured(shader, corner + glm::vec3(0.0f, 1.2f, -1.8f * k), 2.2f * k, 1.2f, 0.07f, 1,
                        g_sceneTex.washroomTile, glm::vec2(1.5f, 1.0f), tm);
    intDrawWallTextured(shader, corner + glm::vec3(-2.2f * k, 1.2f, 0.0f), 1.8f * k, 1.2f, 0.07f, 0,
                        g_sceneTex.washroomTile, glm::vec2(1.2f, 1.0f), tm);
    drawDSWCube(shader, corner + glm::vec3(-0.8f, 0.35f, -0.6f), glm::vec3(0.2f, 0.3f, 0.25f), glm::vec3(0.90f, 0.90f, 0.88f));
}

inline void drawDSWInterior(Shader& shader, glm::vec3 base) {
    const float k = kInteriorScale;
    const float hw = 12.0f * k;
    const float hd = 6.5f * k;
    const float rh = 4.0f * k;
    const int tm = 1;

    intDrawTexturedFloor(shader, base + glm::vec3(0.0f, 0.08f, 0.0f), hw, hd, g_sceneTex.wall, glm::vec2(3.0f, 2.0f), tm);
    drawDSWCube(shader, base + glm::vec3(0.0f, rh, 0.0f), glm::vec3(hw, 0.1f, hd), glm::vec3(0.88f, 0.88f, 0.86f), 10.0f);

    intDrawWallTextured(shader, base + glm::vec3(0.0f, rh * 0.5f, -hd + 0.12f * k), hw, rh * 0.5f, 0.12f * k, 1,
                        g_sceneTex.wall, glm::vec2(2.5f, 1.5f), tm);
    intDrawWallTextured(shader, base + glm::vec3(-hw + 0.12f * k, rh * 0.5f, 0.0f), hd, rh * 0.5f, 0.12f * k, 0,
                        g_sceneTex.wall, glm::vec2(2.0f, 1.5f), tm);
    intDrawWallTextured(shader, base + glm::vec3(hw - 0.12f * k, rh * 0.5f, 0.0f), hd, rh * 0.5f, 0.12f * k, 0,
                        g_sceneTex.wall, glm::vec2(2.0f, 1.5f), tm);
    {
        const float gap = 2.4f * k;
        const float doorCenterX = 2.10f;
        const float gapLeft = doorCenterX - gap * 0.5f;
        const float gapRight = doorCenterX + gap * 0.5f;

        const float leftHalfX = (gapLeft + hw) * 0.5f;
        const float rightHalfX = (hw - gapRight) * 0.5f;

        if (leftHalfX > 0.0f) {
            drawDSWCube(shader, base + glm::vec3((-hw + gapLeft) * 0.5f, rh * 0.5f, hd - 0.12f * k),
                        glm::vec3(leftHalfX, rh * 0.5f, 0.12f * k), glm::vec3(0.78f, 0.76f, 0.72f), 12.0f);
        }
        if (rightHalfX > 0.0f) {
            drawDSWCube(shader, base + glm::vec3((gapRight + hw) * 0.5f, rh * 0.5f, hd - 0.12f * k),
                        glm::vec3(rightHalfX, rh * 0.5f, 0.12f * k), glm::vec3(0.78f, 0.76f, 0.72f), 12.0f);
        }
    }

    const float rightShift = 1.0f * k;
    drawStage(shader, base + glm::vec3(rightShift, 0.0f, -2.2f * k));
    drawChairRows(shader, base + glm::vec3(rightShift, 0.0f, 0.2f * k));
    drawDSWReception(shader, base + glm::vec3(-7.0f * k, 0.0f, 4.0f * k));
    drawDSWWashroom(shader, base + glm::vec3(8.5f * k, 0.0f, 3.5f * k));
}

#endif
