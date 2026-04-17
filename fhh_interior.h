#pragma once
#ifndef FHH_INTERIOR_H
#define FHH_INTERIOR_H

#include "interior_helpers.h"
#include "shader.h"
#include <glm/glm.hpp>
#include <GLFW/glfw3.h>

inline void drawFHHInterior(Shader& shader, const glm::vec3& base) {
    const float k = kInteriorScale;
    const float halfW = 3.8f * k;
    const float halfD = 2.6f * k;
    const float roomH = 3.0f * k;
    const float wallT = 0.12f * k;

    // Compact single-room interior (minimal): floor + 3 walls visible through entrance.
    intDrawTexturedFloor(shader, base + glm::vec3(0.0f, 0.06f, 0.0f), halfW, halfD,
                         g_sceneTex.wall, glm::vec2(1.6f, 1.2f), 1);
    intDrawColoredBox(shader, base + glm::vec3(0.0f, roomH, 0.0f), glm::vec3(halfW, 0.08f, halfD),
                      glm::vec3(0.90f, 0.90f, 0.88f), 10.0f);

    intDrawColoredBox(shader, base + glm::vec3(0.0f, roomH * 0.5f, -halfD + wallT * 0.5f), glm::vec3(halfW, roomH * 0.5f, wallT),
                      glm::vec3(0.86f, 0.84f, 0.80f), 12.0f);
    intDrawColoredBox(shader, base + glm::vec3(-halfW + wallT * 0.5f, roomH * 0.5f, 0.0f), glm::vec3(wallT, roomH * 0.5f, halfD),
                      glm::vec3(0.86f, 0.84f, 0.80f), 12.0f);
    intDrawColoredBox(shader, base + glm::vec3(halfW - wallT * 0.5f, roomH * 0.5f, 0.0f), glm::vec3(wallT, roomH * 0.5f, halfD),
                      glm::vec3(0.86f, 0.84f, 0.80f), 12.0f);

    // Bed
    drawHospitalBed(shader, base + glm::vec3(-1.8f * k, 0.0f, -0.9f * k));

    // Table
    intDrawTexturedBox(shader, base + glm::vec3(1.8f * k, 0.45f, -0.8f * k), glm::vec3(0.90f, 0.10f, 0.55f),
                       g_sceneTex.wood, glm::vec2(0.9f, 0.6f), 1);
    intDrawColoredBox(shader, base + glm::vec3(1.25f * k, 0.22f, -0.8f * k), glm::vec3(0.06f, 0.22f, 0.06f), glm::vec3(0.22f, 0.20f, 0.18f), 18.0f);
    intDrawColoredBox(shader, base + glm::vec3(2.35f * k, 0.22f, -0.8f * k), glm::vec3(0.06f, 0.22f, 0.06f), glm::vec3(0.22f, 0.20f, 0.18f), 18.0f);

    // Lamp (small emissive light on table)
    shader.setBool("emissiveOn", true);
    shader.setVec3("emissiveColor", glm::vec3(1.0f, 0.90f, 0.65f));
    shader.setFloat("emissiveStrength", 0.75f);
    intDrawColoredBox(shader, base + glm::vec3(1.8f * k, 0.95f, -0.8f * k), glm::vec3(0.08f, 0.12f, 0.08f),
                      glm::vec3(0.95f, 0.92f, 0.78f), 8.0f);
    shader.setBool("emissiveOn", false);
    shader.setFloat("emissiveStrength", 0.0f);
}

#endif
