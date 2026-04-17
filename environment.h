#ifndef ENVIRONMENT_H
#define ENVIRONMENT_H

#include "draw_utils.h"
#include "shader.h"
#include "buildings.h" // for Colors namespace (+ scene textures / textured cube)
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <vector>
#include <cmath>

// ============================================================
// Environment elements: trees, roads, street lights, pond, grass
// ============================================================

namespace TreeFractal {
    inline float noise(float v) {
        return std::sin(v * 12.9898f) * 43758.5453f;
    }

    inline float frac(float v) {
        return v - std::floor(v);
    }

    inline void drawBranch(
        Shader& shader,
        const glm::mat4& branchBase,
        float length,
        float radius,
        int depth,
        float seed
    ) {
        using namespace Colors;

        glm::mat4 trunkModel = branchBase;
        trunkModel = glm::translate(trunkModel, glm::vec3(0.0f, length * 0.5f, 0.0f));
        trunkModel = glm::scale(trunkModel, glm::vec3(radius * 2.0f, length, radius * 2.0f));
        drawCylinder(shader, trunkModel, BROWN_WOOD);

        glm::mat4 tip = glm::translate(branchBase, glm::vec3(0.0f, length, 0.0f));

        if (depth <= 0) {
            glm::mat4 leaf = tip;
            float leafSize = radius * 6.0f;
            leaf = glm::scale(leaf, glm::vec3(leafSize));
            drawSphere(shader, leaf, DARK_GREEN);

            glm::mat4 leaf2 = glm::translate(tip, glm::vec3(radius * 1.2f, radius * 1.6f, -radius));
            leaf2 = glm::scale(leaf2, glm::vec3(leafSize * 0.7f));
            drawSphere(shader, leaf2, GRASS_GREEN);
            return;
        }

        float bendA = 20.0f + 15.0f * frac(noise(seed + depth * 1.31f));
        float bendB = 18.0f + 14.0f * frac(noise(seed + depth * 2.17f));
        float twist = -40.0f + 80.0f * frac(noise(seed + depth * 3.73f));

        glm::mat4 childA = tip;
        childA = glm::rotate(childA, glm::radians( twist), glm::vec3(0.0f, 1.0f, 0.0f));
        childA = glm::rotate(childA, glm::radians( bendA), glm::vec3(0.0f, 0.0f, 1.0f));

        glm::mat4 childB = tip;
        childB = glm::rotate(childB, glm::radians(-twist), glm::vec3(0.0f, 1.0f, 0.0f));
        childB = glm::rotate(childB, glm::radians(-bendB), glm::vec3(1.0f, 0.0f, 0.0f));

        drawBranch(shader, childA, length * 0.74f, radius * 0.72f, depth - 1, seed + 1.7f);
        drawBranch(shader, childB, length * 0.72f, radius * 0.70f, depth - 1, seed + 2.3f);

        if (depth >= 2) {
            glm::mat4 childC = tip;
            childC = glm::rotate(childC, glm::radians(12.0f + 16.0f * frac(noise(seed + depth * 4.91f))), glm::vec3(0.0f, 0.0f, 1.0f));
            childC = glm::rotate(childC, glm::radians(25.0f + 18.0f * frac(noise(seed + depth * 5.41f))), glm::vec3(1.0f, 0.0f, 0.0f));
            drawBranch(shader, childC, length * 0.64f, radius * 0.64f, depth - 2, seed + 3.1f);
        }
    }
}

// -----------------------------------------------------------
// TREE  Brown trunk (cylinder) + green canopy (sphere/cone)
// -----------------------------------------------------------
inline void drawTree(Shader& shader, glm::vec3 pos, float scale = 1.0f) {
    glm::mat4 base = glm::mat4(1.0f);
    base = glm::translate(base, pos);

    float seed = TreeFractal::frac(TreeFractal::noise(pos.x * 0.31f + pos.z * 0.17f + scale));
    base = glm::rotate(base, glm::radians(-7.0f + 14.0f * seed), glm::vec3(0.0f, 1.0f, 0.0f));

    TreeFractal::drawBranch(shader, base, 2.4f * scale, 0.22f * scale, 4, seed * 31.0f + scale * 2.0f);
}

// -----------------------------------------------------------
// PINE TREE  Variation with cone canopy
// -----------------------------------------------------------
inline void drawPineTree(Shader& shader, glm::vec3 pos, float scale = 1.0f) {
    // Keep this API, but render as a denser fractal variant.
    glm::mat4 base = glm::mat4(1.0f);
    base = glm::translate(base, pos);

    float seed = TreeFractal::frac(TreeFractal::noise(pos.x * 0.23f - pos.z * 0.29f + scale * 1.7f));
    base = glm::rotate(base, glm::radians(-10.0f + 20.0f * seed), glm::vec3(0.0f, 1.0f, 0.0f));

    TreeFractal::drawBranch(shader, base, 2.0f * scale, 0.18f * scale, 5, seed * 43.0f + 5.0f);
}

// -----------------------------------------------------------
// BUSH — Small round shrub cluster
// -----------------------------------------------------------
inline void drawBush(Shader& shader, glm::vec3 pos, float scale = 1.0f) {
    float seed = TreeFractal::frac(TreeFractal::noise(pos.x * 0.57f + pos.z * 0.41f + scale * 3.1f));
    float localScale = scale * (0.9f + 0.2f * seed);

    glm::vec3 darkLeaf(0.10f, 0.38f, 0.14f);
    glm::vec3 midLeaf(0.14f, 0.48f, 0.18f);

    glm::mat4 m = buildModelMatrix(pos + glm::vec3(0.0f, 0.28f * localScale, 0.0f), glm::vec3(0.65f * localScale, 0.45f * localScale, 0.65f * localScale));
    drawSphere(shader, m, midLeaf);

    m = buildModelMatrix(pos + glm::vec3(-0.26f * localScale, 0.24f * localScale, 0.10f * localScale), glm::vec3(0.48f * localScale, 0.34f * localScale, 0.48f * localScale));
    drawSphere(shader, m, darkLeaf);

    m = buildModelMatrix(pos + glm::vec3(0.22f * localScale, 0.25f * localScale, -0.14f * localScale), glm::vec3(0.44f * localScale, 0.32f * localScale, 0.44f * localScale));
    drawSphere(shader, m, midLeaf);
}

// -----------------------------------------------------------
// PALM TREE — Tall trunk + rotated leaf planes
// -----------------------------------------------------------
inline void drawPalmTree(Shader& shader, glm::vec3 pos, float scale = 1.0f) {
    float seed = TreeFractal::frac(TreeFractal::noise(pos.x * 0.43f - pos.z * 0.27f + scale * 5.3f));
    float localScale = scale * (0.92f + 0.16f * seed);

    glm::mat4 base = glm::translate(glm::mat4(1.0f), pos);
    base = glm::rotate(base, glm::radians(-8.0f + 16.0f * seed), glm::vec3(0.0f, 1.0f, 0.0f));

    float trunkH = 4.4f * localScale;
    glm::mat4 trunk = glm::translate(base, glm::vec3(0.0f, trunkH * 0.5f, 0.0f));
    trunk = glm::scale(trunk, glm::vec3(0.32f * localScale, trunkH, 0.32f * localScale));
    drawCylinder(shader, trunk, glm::vec3(0.42f, 0.27f, 0.12f));

    glm::mat4 crown = glm::translate(base, glm::vec3(0.0f, trunkH, 0.0f));
    for (int i = 0; i < 6; ++i) {
        float ang = 60.0f * i + seed * 18.0f;
        glm::mat4 leaf = crown;
        leaf = glm::rotate(leaf, glm::radians(ang), glm::vec3(0.0f, 1.0f, 0.0f));
        leaf = glm::rotate(leaf, glm::radians(-25.0f), glm::vec3(1.0f, 0.0f, 0.0f));
        leaf = glm::translate(leaf, glm::vec3(0.0f, 0.0f, 1.05f * localScale));
        leaf = glm::scale(leaf, glm::vec3(0.20f * localScale, 0.04f * localScale, 2.05f * localScale));
        drawCube(shader, leaf, glm::vec3(0.12f, 0.52f, 0.24f));
    }

    glm::mat4 core = buildModelMatrix(pos + glm::vec3(0.0f, trunkH, 0.0f), glm::vec3(0.32f * localScale, 0.18f * localScale, 0.32f * localScale));
    drawSphere(shader, core, glm::vec3(0.14f, 0.46f, 0.20f));
}

// -----------------------------------------------------------
// FLOWER — Stem + colorful head
// -----------------------------------------------------------
inline void drawFlower(Shader& shader, glm::vec3 pos, float scale = 1.0f) {
    float seed = TreeFractal::frac(TreeFractal::noise(pos.x * 0.73f + pos.z * 0.37f + scale * 7.0f));
    float localScale = scale * (0.9f + 0.22f * seed);

    float stemH = (0.55f + 0.10f * seed) * localScale;
    glm::mat4 stem = buildModelMatrix(pos + glm::vec3(0.0f, stemH * 0.5f, 0.0f), glm::vec3(0.05f * localScale, stemH, 0.05f * localScale));
    drawCylinder(shader, stem, glm::vec3(0.10f, 0.58f, 0.16f));

    glm::vec3 headColor;
    if (seed < 0.33f) {
        headColor = glm::vec3(0.92f, 0.28f, 0.48f);
    } else if (seed < 0.66f) {
        headColor = glm::vec3(0.98f, 0.82f, 0.20f);
    } else {
        headColor = glm::vec3(0.72f, 0.42f, 0.96f);
    }

    glm::mat4 head = buildModelMatrix(pos + glm::vec3(0.0f, stemH + 0.08f * localScale, 0.0f), glm::vec3(0.24f * localScale, 0.16f * localScale, 0.24f * localScale));
    drawSphere(shader, head, headColor);

    glm::mat4 core = buildModelMatrix(pos + glm::vec3(0.0f, stemH + 0.08f * localScale, 0.0f), glm::vec3(0.08f * localScale, 0.06f * localScale, 0.08f * localScale));
    drawSphere(shader, core, glm::vec3(0.95f, 0.68f, 0.12f));
}

// -----------------------------------------------------------
// FLOWER GARDEN — Grid based flower patch
// -----------------------------------------------------------
inline void drawFlowerGarden(Shader& shader, glm::vec3 center) {
    const int rows = 8;
    const int cols = 8;
    const float spacing = 1.1f;

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            float x = (c - (cols - 1) * 0.5f) * spacing;
            float z = (r - (rows - 1) * 0.5f) * spacing;

            float jx = (TreeFractal::frac(TreeFractal::noise((float)(r * 17 + c * 13) + center.x * 0.1f)) - 0.5f) * 0.18f;
            float jz = (TreeFractal::frac(TreeFractal::noise((float)(r * 11 + c * 19) + center.z * 0.1f)) - 0.5f) * 0.18f;
            float scale = 0.85f + 0.25f * TreeFractal::frac(TreeFractal::noise((float)(r * 29 + c * 7) + center.x + center.z));

            drawFlower(shader, center + glm::vec3(x + jx, 0.0f, z + jz), scale * 2.0f);
        }
    }
}

// -----------------------------------------------------------
// BENCH  Simple park bench
// -----------------------------------------------------------
inline void drawBench(Shader& shader, glm::vec3 pos, float rotY = 0.0f) {
    using namespace Colors;
    glm::mat4 base = glm::mat4(1.0f);
    base = glm::translate(base, pos);
    base = glm::rotate(base, glm::radians(rotY), glm::vec3(0, 1, 0));

    glm::mat4 m;

    // Seat
    m = glm::scale(glm::translate(base, glm::vec3(0.0f, 0.45f, 0.0f)), glm::vec3(1.5f, 0.08f, 0.5f));
    drawCube(shader, m, BROWN_WOOD);

    // Back
    m = glm::scale(glm::translate(base, glm::vec3(0.0f, 0.7f, -0.22f)), glm::vec3(1.5f, 0.5f, 0.06f));
    drawCube(shader, m, BROWN_WOOD);

    // 4 Legs
    float legH = 0.45f;
    glm::vec3 legPositions[] = {
        {-0.6f, legH / 2, 0.18f}, {0.6f, legH / 2, 0.18f},
        {-0.6f, legH / 2, -0.18f}, {0.6f, legH / 2, -0.18f}
    };
    for (auto& lp : legPositions) {
        m = glm::scale(glm::translate(base, lp), glm::vec3(0.06f, legH, 0.06f));
        drawCube(shader, m, STEEL_GRAY);
    }
}

// -----------------------------------------------------------
// Bangladesh National Flag (no texture)
// -----------------------------------------------------------
inline void drawBDFlag(Shader& shader, glm::vec3 pos, float timeSec) {
    glm::mat4 m;

    // Base platform
    m = buildModelMatrix(pos + glm::vec3(0.0f, 0.2f, 0.0f), glm::vec3(1.5f, 0.4f, 1.5f));
    drawCube(shader, m, glm::vec3(0.6f, 0.6f, 0.6f));

    // Pole
    m = buildModelMatrix(pos + glm::vec3(0.0f, 3.0f, 0.0f), glm::vec3(0.1f, 6.0f, 0.1f));
    drawCylinder(shader, m, glm::vec3(0.8f, 0.8f, 0.8f));

    // Waving green cloth (strip segments with procedural motion)
    const float flagLength = 2.5f;
    const float flagHeight = 1.5f;
    const float flagY = 5.0f;
    const float flagAnchorX = 0.12f;
    const int segments = 18;
    const float segW = flagLength / (float)segments;

    auto waveZ = [&](float xAlong) {
        float t = xAlong / flagLength;
        float primary = (0.05f + 0.16f * t) * std::sin(timeSec * 2.6f - t * 7.2f);
        float flutter = (0.01f + 0.03f * t) * std::sin(timeSec * 5.1f + t * 12.0f);
        return primary + flutter;
    };

    for (int i = 0; i < segments; ++i) {
        float xLocal = (i + 0.5f) * segW;
        float t = xLocal / flagLength;
        float zOff = waveZ(xLocal);
        float yOff = 0.025f * t * std::sin(timeSec * 4.0f + t * 10.0f);

        m = buildModelMatrix(
            pos + glm::vec3(flagAnchorX + xLocal, flagY + yOff, zOff),
            glm::vec3(segW + 0.01f, flagHeight, 0.06f)
        );
        drawCube(shader, m, glm::vec3(0.0f, 0.5f, 0.0f));
    }

    // Red circle (follows local cloth wave)
    const float circleX = 1.15f;
    float zC = waveZ(circleX);
    float zL = waveZ(circleX - 0.08f);
    float zR = waveZ(circleX + 0.08f);
    float yaw = std::atan2(zR - zL, 0.16f);
    float yC = 0.025f * (circleX / flagLength) * std::sin(timeSec * 4.0f + (circleX / flagLength) * 10.0f);

    m = glm::mat4(1.0f);
    m = glm::translate(m, pos + glm::vec3(flagAnchorX + circleX, flagY + yC, zC + 0.045f));
    m = glm::rotate(m, yaw, glm::vec3(0.0f, 1.0f, 0.0f));
    m = glm::rotate(m, glm::radians(90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
    m = glm::scale(m, glm::vec3(0.6f, 0.05f, 0.6f));
    drawCylinder(shader, m, glm::vec3(0.8f, 0.0f, 0.0f));
}

// -----------------------------------------------------------ww
// PADMA PUKUR (Pond)  Water body with boundary and walkway
// -----------------------------------------------------------
inline void drawPond(Shader& shader, glm::vec3 base = glm::vec3(-40.0f, 0.0f, -45.0f)) {
    using namespace Colors;
    glm::mat4 m;

    float pondW = 20.0f;
    float pondD = 12.0f;

    // --- Sunken pond basin (dark edges to simulate depth) ---
    // Basin walls (slightly larger than water, darker)
    m = buildModelMatrix(base + glm::vec3(0.0f, -0.25f, 0.0f), glm::vec3(pondW + 0.4f, 0.5f, pondD + 0.4f));
    drawCube(shader, m, glm::vec3(0.12f, 0.10f, 0.08f)); // dark earth

    // --- Water surface (slightly below ground level, recessed look) ---
    m = buildModelMatrix(base + glm::vec3(0.0f, -0.02f, 0.0f), glm::vec3(pondW, 0.04f, pondD));
    drawTexturedCube(shader, m, glm::vec3(1.0f), 1, g_sceneTex.water, glm::vec2(4.0f, 3.0f));

    // --- Lily pads ---
    float lilyPositions[][2] = {
        {-3.0f, -1.5f}, {2.0f, 1.0f}, {-5.0f, 2.0f}, {4.0f, -2.0f},
        {-1.0f, 3.0f}, {6.0f, 0.5f}, {-7.0f, -1.0f}, {1.0f, -3.5f}
    };
    for (auto& lp : lilyPositions) {
        m = buildModelMatrix(base + glm::vec3(lp[0], 0.01f, lp[1]), glm::vec3(0.7f, 0.02f, 0.7f));
        drawCylinder(shader, m, DARK_GREEN);
    }

    // --- Boundary railing ---
    // Long sides
    for (int side = -1; side <= 1; side += 2) {
        for (float x = -pondW / 2; x <= pondW / 2; x += 1.5f) {
            // Railing posts
            m = buildModelMatrix(
                base + glm::vec3(x, 0.4f, side * pondD / 2.0f),
                glm::vec3(0.08f, 0.8f, 0.08f)
            );
            drawCube(shader, m, RAILING_GRAY);
        }
        // Top rail
        m = buildModelMatrix(
            base + glm::vec3(0.0f, 0.75f, side * pondD / 2.0f),
            glm::vec3(pondW + 0.5f, 0.06f, 0.1f)
        );
        drawCube(shader, m, RAILING_GRAY);
    }

    // Short sides
    for (int side = -1; side <= 1; side += 2) {
        for (float z = -pondD / 2; z <= pondD / 2; z += 1.5f) {
            m = buildModelMatrix(
                base + glm::vec3(side * pondW / 2.0f, 0.4f, z),
                glm::vec3(0.08f, 0.8f, 0.08f)
            );
            drawCube(shader, m, RAILING_GRAY);
        }
        // Top rail
        m = buildModelMatrix(
            base + glm::vec3(side * pondW / 2.0f, 0.75f, 0.0f),
            glm::vec3(0.1f, 0.06f, pondD + 0.5f)
        );
        drawCube(shader, m, RAILING_GRAY);
    }

    // --- Walking path beside pond ---
    m = buildModelMatrix(base + glm::vec3(pondW / 2.0f + 2.0f, 0.04f, 0.0f), glm::vec3(2.5f, 0.08f, pondD + 4.0f));
    drawCube(shader, m, Colors::SIDEWALK);

    m = buildModelMatrix(base + glm::vec3(-(pondW / 2.0f + 2.0f), 0.04f, 0.0f), glm::vec3(2.5f, 0.08f, pondD + 4.0f));
    drawCube(shader, m, Colors::SIDEWALK);

    // --- Benches beside pond ---
    drawBench(shader, base + glm::vec3(pondW / 2.0f + 2.0f, 0.0f, -3.0f), 90.0f);
    drawBench(shader, base + glm::vec3(pondW / 2.0f + 2.0f, 0.0f, 3.0f), 90.0f);
    drawBench(shader, base + glm::vec3(-(pondW / 2.0f + 2.0f), 0.0f, 0.0f), -90.0f);
}

// -----------------------------------------------------------
// ROADS — Straight spine layout with gate approach (no roundabout)
// -----------------------------------------------------------
inline void drawRoads(Shader& shader) {
    using namespace Colors;
    glm::mat4 m;

    float roadW = 6.0f;  // road width

    // Main North-South spine (inside campus)
    m = buildModelMatrix(glm::vec3(0.0f, 0.06f, 0.0f), glm::vec3(roadW, 0.08f, 150.0f));
    drawTexturedCube(shader, m, glm::vec3(1.0f), 1, g_sceneTex.road, glm::vec2(8.0f, 30.0f));

    // Approach road from outside gate (south extension)
    m = buildModelMatrix(glm::vec3(0.0f, 0.06f, 90.0f), glm::vec3(roadW, 0.08f, 40.0f));
    drawTexturedCube(shader, m, glm::vec3(1.0f), 1, g_sceneTex.road, glm::vec2(4.0f, 8.0f));

    // East-West cross spine near academic block (Z = -10)
    m = buildModelMatrix(glm::vec3(0.0f, 0.06f, -10.0f), glm::vec3(120.0f, 0.08f, roadW));
    drawTexturedCube(shader, m, glm::vec3(1.0f), 1, g_sceneTex.road, glm::vec2(24.0f, 2.0f));

    // North service road (Z = 30)
    m = buildModelMatrix(glm::vec3(0.0f, 0.06f, 30.0f), glm::vec3(120.0f, 0.08f, roadW));
    drawTexturedCube(shader, m, glm::vec3(1.0f), 1, g_sceneTex.road, glm::vec2(24.0f, 2.0f));

    // Spurs to buildings
    m = buildModelMatrix(glm::vec3(-35.0f, 0.06f, -22.0f), glm::vec3(roadW, 0.08f, 24.0f));
    drawTexturedCube(shader, m, glm::vec3(1.0f), 1, g_sceneTex.road, glm::vec2(2.5f, 5.0f));
    m = buildModelMatrix(glm::vec3(35.0f, 0.06f, -22.0f), glm::vec3(roadW, 0.08f, 24.0f));
    drawTexturedCube(shader, m, glm::vec3(1.0f), 1, g_sceneTex.road, glm::vec2(2.5f, 5.0f));
    m = buildModelMatrix(glm::vec3(-35.0f, 0.06f, 32.0f), glm::vec3(roadW, 0.08f, 26.0f));
    drawTexturedCube(shader, m, glm::vec3(1.0f), 1, g_sceneTex.road, glm::vec2(2.8f, 5.5f));
    m = buildModelMatrix(glm::vec3(35.0f, 0.06f, 32.0f), glm::vec3(roadW, 0.08f, 26.0f));
    drawTexturedCube(shader, m, glm::vec3(1.0f), 1, g_sceneTex.road, glm::vec2(2.8f, 5.5f));

    // Main gate forecourt (plaza)
    m = buildModelMatrix(glm::vec3(0.0f, 0.04f, 78.0f), glm::vec3(20.0f, 0.06f, 12.0f));
    drawCube(shader, m, SIDEWALK);

    // Center dashed line on main spine
    for (float z = -70.0f; z <= 70.0f; z += 6.0f) {
        m = buildModelMatrix(glm::vec3(0.0f, 0.12f, z), glm::vec3(0.8f, 0.02f, 1.8f));
        drawCube(shader, m, YELLOW);
    }

    // Dashed lines on east-west cross road (Z=-10)
    for (float x = -60.0f; x <= 60.0f; x += 6.0f) {
        m = buildModelMatrix(glm::vec3(x, 0.12f, -10.0f), glm::vec3(1.8f, 0.02f, 0.8f));
        drawCube(shader, m, YELLOW);
    }

    // Dashed lines on north road (Z=30)
    for (float x = -60.0f; x <= 60.0f; x += 6.0f) {
        m = buildModelMatrix(glm::vec3(x, 0.12f, 30.0f), glm::vec3(1.8f, 0.02f, 0.8f));
        drawCube(shader, m, YELLOW);
    }

    // Main KUET-style entry gate (textured), aligned with boundary opening (Z=70)
    const float gateZ = 70.0f;
    const glm::vec3 gateTint(0.92f, 0.88f, 0.82f);
    const glm::vec3 beamTint(0.74f, 0.68f, 0.58f);

    // Side pylons (anchored to ground)
    m = buildModelMatrix(glm::vec3(-8.5f, 2.35f, gateZ), glm::vec3(1.6f, 4.7f, 1.3f));
    drawTexturedCube(shader, m, gateTint, 1, g_sceneTex.boundaryWall, glm::vec2(1.0f, 1.2f));
    m = buildModelMatrix(glm::vec3(8.5f, 2.35f, gateZ), glm::vec3(1.6f, 4.7f, 1.3f));
    drawTexturedCube(shader, m, gateTint, 1, g_sceneTex.boundaryWall, glm::vec2(1.0f, 1.2f));

    // Pylon caps
    m = buildModelMatrix(glm::vec3(-8.5f, 4.85f, gateZ), glm::vec3(1.85f, 0.30f, 1.45f));
    drawCube(shader, m, glm::vec3(0.30f, 0.30f, 0.30f));
    m = buildModelMatrix(glm::vec3(8.5f, 4.85f, gateZ), glm::vec3(1.85f, 0.30f, 1.45f));
    drawCube(shader, m, glm::vec3(0.30f, 0.30f, 0.30f));

    // Crossed gate beams (extended so both ends meet pylon cap height)
    m = buildModelMatrix(glm::vec3(0.0f, 7.70f, gateZ), glm::vec3(18.0f, 0.52f, 0.90f), 18.0f, glm::vec3(0.0f, 0.0f, 1.0f));
    drawCube(shader, m, beamTint);
    m = buildModelMatrix(glm::vec3(0.0f, 7.70f, gateZ), glm::vec3(18.0f, 0.52f, 0.90f), -18.0f, glm::vec3(0.0f, 0.0f, 1.0f));
    drawCube(shader, m, beamTint);

    // Top tie beam
    m = buildModelMatrix(glm::vec3(0.0f, 7.75f, gateZ), glm::vec3(4.4f, 0.34f, 0.90f));
    drawTexturedCube(shader, m, gateTint, 1, g_sceneTex.boundaryWall, glm::vec2(1.0f, 1.0f));
}

// -----------------------------------------------------------
// GROUND PLANE  Large green campus ground
// -----------------------------------------------------------
inline void drawGround(Shader& shader) {
    using namespace Colors;
    glm::mat4 m;

    // Main ground
    m = buildModelMatrix(glm::vec3(0.0f, -0.05f, 0.0f), glm::vec3(160.0f, 0.1f, 140.0f));
    drawTexturedCube(shader, m, glm::vec3(0.92f, 0.96f, 0.88f), 2, g_sceneTex.grass, glm::vec2(40.0f, 35.0f));

    // Open green fields
    // Near Durbar Bangla (corners between roads)
    m = buildModelMatrix(glm::vec3(20.0f, 0.02f, 10.0f), glm::vec3(10.0f, 0.04f, 10.0f));
    drawCube(shader, m, GRASS_GREEN);

    m = buildModelMatrix(glm::vec3(-20.0f, 0.02f, 10.0f), glm::vec3(10.0f, 0.04f, 10.0f));
    drawCube(shader, m, GRASS_GREEN);

    m = buildModelMatrix(glm::vec3(20.0f, 0.02f, -10.0f), glm::vec3(10.0f, 0.04f, 10.0f));
    drawCube(shader, m, GRASS_GREEN);

    m = buildModelMatrix(glm::vec3(-20.0f, 0.02f, -10.0f), glm::vec3(10.0f, 0.04f, 10.0f));
    drawCube(shader, m, GRASS_GREEN);

    // Extra tint variation keeps the field from reading as one flat green slab.
    m = buildModelMatrix(glm::vec3(42.0f, 0.015f, -18.0f), glm::vec3(18.0f, 0.03f, 14.0f));
    drawCube(shader, m, glm::vec3(0.30f, 0.52f, 0.18f));

    m = buildModelMatrix(glm::vec3(-46.0f, 0.015f, 24.0f), glm::vec3(16.0f, 0.03f, 12.0f));
    drawCube(shader, m, glm::vec3(0.36f, 0.58f, 0.22f));

    // Decorative grass tint (kept west of admin building so it does not sit under the interior footprint).
    m = buildModelMatrix(glm::vec3(-26.0f, 0.012f, -58.0f), glm::vec3(14.0f, 0.024f, 10.0f));
    drawCube(shader, m, glm::vec3(0.28f, 0.48f, 0.16f));
}

// -----------------------------------------------------------
// Draw all trees across the campus
// -----------------------------------------------------------
inline void drawAllTrees(Shader& shader) {
    auto jitterScale = [](const glm::vec3& p, float base) {
        float n = TreeFractal::frac(TreeFractal::noise(p.x * 0.19f + p.z * 0.31f + base));
        return base * (0.9f + 0.2f * n);
    };

    // Existing major trees
    drawTree(shader, glm::vec3(22.0f, 0.0f, 14.0f), jitterScale(glm::vec3(22.0f, 0.0f, 14.0f), 1.2f));
    drawTree(shader, glm::vec3(48.0f, 0.0f, 14.0f), jitterScale(glm::vec3(48.0f, 0.0f, 14.0f), 1.1f));
    drawTree(shader, glm::vec3(48.0f, 0.0f, 36.0f), jitterScale(glm::vec3(48.0f, 0.0f, 36.0f), 0.9f));
    drawTree(shader, glm::vec3(-14.0f, 0.0f, -36.0f), jitterScale(glm::vec3(-14.0f, 0.0f, -36.0f), 1.0f));

    drawPineTree(shader, glm::vec3(7.0f, 0.0f, 7.0f), jitterScale(glm::vec3(7.0f, 0.0f, 7.0f), 1.0f));
    drawPineTree(shader, glm::vec3(-7.0f, 0.0f, 7.0f), jitterScale(glm::vec3(-7.0f, 0.0f, 7.0f), 1.1f));
    drawPineTree(shader, glm::vec3(7.0f, 0.0f, -7.0f), jitterScale(glm::vec3(7.0f, 0.0f, -7.0f), 0.95f));
    drawPineTree(shader, glm::vec3(-7.0f, 0.0f, -7.0f), jitterScale(glm::vec3(-7.0f, 0.0f, -7.0f), 1.05f));

    drawTree(shader, glm::vec3(-50.0f, 0.0f, 0.0f), jitterScale(glm::vec3(-50.0f, 0.0f, 0.0f), 1.2f));
    drawPineTree(shader, glm::vec3(-55.0f, 0.0f, 15.0f), jitterScale(glm::vec3(-55.0f, 0.0f, 15.0f), 1.1f));
    drawTree(shader, glm::vec3(25.0f, 0.0f, -50.0f), jitterScale(glm::vec3(25.0f, 0.0f, -50.0f), 1.0f));

    // New palms near pond-side open area
    drawPalmTree(shader, glm::vec3(-24.0f, 0.0f, -32.0f), jitterScale(glm::vec3(-24.0f, 0.0f, -32.0f), 1.0f));
    drawPalmTree(shader, glm::vec3(-30.0f, 0.0f, -40.0f), jitterScale(glm::vec3(-30.0f, 0.0f, -40.0f), 0.95f));
    drawPalmTree(shader, glm::vec3(-18.0f, 0.0f, -46.0f), jitterScale(glm::vec3(-18.0f, 0.0f, -46.0f), 1.05f));

    // Bush clusters near roads and lawn edges
    glm::vec3 bushes[] = {
        glm::vec3(14.0f, 0.0f, 22.0f), glm::vec3(17.0f, 0.0f, 24.0f), glm::vec3(20.0f, 0.0f, 22.5f),
        glm::vec3(-18.0f, 0.0f, 24.0f), glm::vec3(-21.0f, 0.0f, 22.0f), glm::vec3(-24.0f, 0.0f, 24.5f)
    };
    for (const glm::vec3& b : bushes) {
        drawBush(shader, b, jitterScale(b, 0.95f));
    }

    // Flower garden patch (moved to clearer open lawn)
    drawFlowerGarden(shader, glm::vec3(10.0f, 0.0f, 10.0f));
}

// Large interior-view cube at camera; cull front faces so the sky texture is visible from inside.
inline void drawSkybox(Shader& shader, unsigned int skyTex, glm::vec3 eyePos, int texMode) {
    if (skyTex == 0)
        return;
    glDepthMask(GL_FALSE);
    glCullFace(GL_FRONT);
    shader.setBool("isSkybox", true);
    shader.setVec3("skyTopColor", glm::vec3(0.30f, 0.63f, 0.96f));
    shader.setVec3("skyBottomColor", glm::vec3(0.90f, 0.95f, 1.00f));
    shader.setFloat("skyGradientMix", 0.38f);
    glm::mat4 model = glm::translate(glm::mat4(1.0f), eyePos);
    model = glm::scale(model, glm::vec3(260.0f));
    drawTexturedCube(shader, model, glm::vec3(1.0f), texMode, skyTex);
    shader.setBool("isSkybox", false);
    glCullFace(GL_BACK);
    glDepthMask(GL_TRUE);
}

#endif
