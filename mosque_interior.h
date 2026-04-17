#ifndef MOSQUE_INTERIOR_H
#define MOSQUE_INTERIOR_H

#include "interior_helpers.h"
#include "shader.h"
#include <GLFW/glfw3.h>

extern float fanAngle;

// Visible when the mosque front gate is open (exterior camera / walk-up).
inline void drawMosqueInterior(Shader& shader, const glm::vec3& base, int texMode) {
    const float sx = kInteriorScale;
    const float fw = 4.6f * sx;
    const float fd = 4.6f * sx;
    const float ch = 3.85f;

    const unsigned int carpetTex = (g_sceneTex.mosqueCarpet != 0) ? g_sceneTex.mosqueCarpet : g_sceneTex.carpet;
    intDrawTexturedFloor(shader, base + glm::vec3(0.0f, 0.08f, 0.0f), fw, fd,
                         carpetTex, glm::vec2(fw * 0.7f, fd * 0.7f), texMode);

    intDrawColoredBox(shader, base + glm::vec3(0.0f, ch * 0.5f, -fd + 0.12f),
                      glm::vec3(fw, ch * 0.5f, 0.12f), glm::vec3(0.93f, 0.90f, 0.84f), 12.0f);
    intDrawWallTextured(shader, base + glm::vec3(-fw + 0.12f, ch * 0.5f, 0.0f), fd, ch * 0.5f, 0.12f, 0,
                        g_sceneTex.wall, glm::vec2(1.2f, 1.4f), texMode);
    intDrawWallTextured(shader, base + glm::vec3(fw - 0.12f, ch * 0.5f, 0.0f), fd, ch * 0.5f, 0.12f, 0,
                        g_sceneTex.wall, glm::vec2(1.2f, 1.4f), texMode);

    drawQuranShelf(shader, base + glm::vec3(0.0f, 0.0f, -fd + 0.35f));

    glm::mat4 clk = buildModelMatrix(base + glm::vec3(fw - 0.35f, 2.1f, -fd + 0.28f), glm::vec3(0.9f, 0.9f, 0.06f));
    drawTexturedCube(shader, clk, glm::vec3(1.0f), texMode, g_sceneTex.clock, glm::vec2(1.0f, 1.0f));

    float fanSpin = -fanAngle;
    drawInteriorCeilingFan(shader, base + glm::vec3(-1.8f, ch - 0.35f, 0.5f), fanSpin);
    drawInteriorCeilingFan(shader, base + glm::vec3(1.8f, ch - 0.35f, -0.8f), fanSpin + 30.0f);

    for (int i = 0; i < 5; ++i) {
        float z = -fd + 0.9f + i * 0.72f;
        intDrawColoredBox(shader, base + glm::vec3(0.0f, 0.07f, z), glm::vec3(fw * 0.88f, 0.02f, 0.06f),
                          glm::vec3(0.72f, 0.62f, 0.22f), 6.0f);
    }

    intDrawColoredBox(shader, base + glm::vec3(0.0f, ch - 0.1f, 0.0f), glm::vec3(fw, 0.1f, fd),
                      glm::vec3(0.90f, 0.87f, 0.82f), 10.0f);
}

#endif
