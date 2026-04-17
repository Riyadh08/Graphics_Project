#pragma once
#ifndef MEDICAL_INTERIOR_H
#define MEDICAL_INTERIOR_H

#include "interior_helpers.h"
#include "shader.h"
#include <glm/glm.hpp>

extern float fanAngle;
void drawChair(Shader& shader, glm::vec3 pos);

inline void drawMedicalReception(Shader& shader, const glm::vec3& p) {
    intDrawTexturedBox(shader, p + glm::vec3(0.0f, 0.55f, 0.0f), glm::vec3(2.2f, 0.45f, 0.55f),
                       g_sceneTex.wood, glm::vec2(1.2f, 0.4f), 1);
    intDrawColoredBox(shader, p + glm::vec3(0.0f, 1.35f, -0.4f), glm::vec3(2.0f, 0.85f, 0.1f), glm::vec3(0.52f, 0.62f, 0.72f), 20.0f);
}

inline void drawWaitingBench(Shader& shader, const glm::vec3& p) {
    intDrawColoredBox(shader, p + glm::vec3(0.0f, 0.3f, 0.0f), glm::vec3(1.8f, 0.15f, 0.4f), glm::vec3(0.42f, 0.48f, 0.55f), 22.0f);
    intDrawColoredBox(shader, p + glm::vec3(-0.75f, 0.65f, -0.35f), glm::vec3(0.12f, 0.5f, 0.08f), glm::vec3(0.38f, 0.40f, 0.44f), 18.0f);
    intDrawColoredBox(shader, p + glm::vec3(0.75f, 0.65f, -0.35f), glm::vec3(0.12f, 0.5f, 0.08f), glm::vec3(0.38f, 0.40f, 0.44f), 18.0f);
}

inline void drawMedicalInterior(Shader& shader, glm::vec3 base) {
    const float k = kInteriorScale;
    const float hw = 5.0f * k;
    const float hd = 5.0f * k;
    const float rh = 2.5f * k;
    const float wt = 0.12f * k;
    const int tm = 1;

    intDrawTexturedFloor(shader, base + glm::vec3(0.0f, 0.06f, 0.0f), hw, hd, g_sceneTex.wall, glm::vec2(2.5f, 2.5f), tm);

    intDrawWallTextured(shader, base + glm::vec3(0.0f, rh * 0.5f, -hd + wt * 0.5f), hw, rh * 0.5f, wt, 1,
                        g_sceneTex.wall, glm::vec2(2.0f, 1.3f), tm);
    intDrawWallTextured(shader, base + glm::vec3(-hw + wt * 0.5f, rh * 0.5f, 0.0f), hd, rh * 0.5f, wt, 0,
                        g_sceneTex.wall, glm::vec2(1.8f, 1.3f), tm);
    intDrawWallTextured(shader, base + glm::vec3(hw - wt * 0.5f, rh * 0.5f, 0.0f), hd, rh * 0.5f, wt, 0,
                        g_sceneTex.wall, glm::vec2(1.8f, 1.3f), tm);

    // Keep front area open so no extra wall blocks the medical doorway view.

    drawMedicalReception(shader, base + glm::vec3(-3.0f * k, 0.0f, 3.0f * k));
    drawWaitingBench(shader, base + glm::vec3(2.5f * k, 0.0f, 3.0f * k));
    drawWaitingBench(shader, base + glm::vec3(2.5f * k, 0.0f, 1.2f * k));

    drawHospitalBed(shader, base + glm::vec3(-2.8f * k, 0.0f, -2.2f * k));
    drawHospitalBed(shader, base + glm::vec3(0.0f, 0.0f, -2.2f * k));
    drawHospitalBed(shader, base + glm::vec3(2.8f * k, 0.0f, -2.2f * k));

    intDrawTexturedBox(shader, base + glm::vec3(3.2f * k, 0.9f, -0.8f * k), glm::vec3(1.2f, 0.12f, 0.8f),
                       g_sceneTex.wood, glm::vec2(1.0f, 0.7f), 1);
    drawChair(shader, base + glm::vec3(3.2f * k, 0.0f, 0.6f * k));

    drawInteriorCeilingFan(shader, base + glm::vec3(0.0f, rh - 0.32f * k, 0.5f * k), fanAngle);
    drawInteriorCeilingFan(shader, base + glm::vec3(-3.0f * k, rh - 0.32f * k, -2.0f * k), fanAngle + 40.0f);

    intDrawColoredBox(shader, base + glm::vec3(0.0f, rh - 0.08f, 0.0f), glm::vec3(hw, 0.1f, hd), glm::vec3(0.90f, 0.90f, 0.88f), 8.0f);
}

#endif
