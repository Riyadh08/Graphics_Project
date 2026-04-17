#ifndef BUILDINGS_H
#define BUILDINGS_H

#include "draw_utils.h"
#include "shader.h"
#include "scene_textures.h"
#include "textured_objects.h"
#include "fhh_interior.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

// ============================================================
// KUET Campus Buildings
// Each function draws a complete building at a given base position.
// All geometry uses primitives from draw_utils.h.
// ============================================================

// Color palette
namespace Colors {
    const glm::vec3 RED_BRICK = glm::vec3(0.60f, 0.22f, 0.16f);
    const glm::vec3 DARK_BRICK = glm::vec3(0.45f, 0.18f, 0.12f);
    const glm::vec3 WHITE = glm::vec3(0.92f, 0.92f, 0.90f);
    const glm::vec3 CREAM = glm::vec3(0.90f, 0.85f, 0.75f);
    const glm::vec3 CONCRETE = glm::vec3(0.75f, 0.75f, 0.73f);
    const glm::vec3 DARK_GRAY = glm::vec3(0.30f, 0.30f, 0.30f);
    const glm::vec3 LIGHT_GRAY = glm::vec3(0.80f, 0.80f, 0.78f);
    const glm::vec3 WINDOW_BLUE = glm::vec3(0.15f, 0.25f, 0.45f);
    const glm::vec3 WINDOW_DARK = glm::vec3(0.10f, 0.15f, 0.25f);
    const glm::vec3 DOOR_BROWN = glm::vec3(0.40f, 0.25f, 0.12f);
    const glm::vec3 GRASS_GREEN = glm::vec3(0.20f, 0.55f, 0.15f);
    const glm::vec3 DARK_GREEN = glm::vec3(0.10f, 0.40f, 0.10f);
    const glm::vec3 ROAD_GRAY = glm::vec3(0.25f, 0.25f, 0.27f);
    const glm::vec3 SIDEWALK = glm::vec3(0.70f, 0.68f, 0.65f);
    const glm::vec3 WATER_BLUE = glm::vec3(0.12f, 0.35f, 0.60f);
    const glm::vec3 YELLOW = glm::vec3(0.95f, 0.85f, 0.20f);
    const glm::vec3 RED = glm::vec3(0.85f, 0.12f, 0.10f);
    const glm::vec3 BLUE_BUS = glm::vec3(0.15f, 0.30f, 0.65f);
    const glm::vec3 SKIN = glm::vec3(0.85f, 0.70f, 0.55f);
    const glm::vec3 BROWN_WOOD = glm::vec3(0.45f, 0.30f, 0.15f);
    const glm::vec3 PILLAR_WHITE = glm::vec3(0.88f, 0.88f, 0.86f);
    const glm::vec3 MONUMENT_RED = glm::vec3(0.70f, 0.15f, 0.10f);
    const glm::vec3 STEEL_GRAY = glm::vec3(0.50f, 0.50f, 0.52f);
    const glm::vec3 RAILING_GRAY = glm::vec3(0.40f, 0.40f, 0.42f);
    const glm::vec3 PLATFORM_GRAY = glm::vec3(0.65f, 0.65f, 0.63f);
}

namespace Nameplate3D {
    inline void drawBlock(Shader& shader,
                          const glm::vec3& center,
                          const glm::vec3& size,
                          const glm::vec3& color,
                          float shininess = 96.0f) {
        drawCube(shader, buildModelMatrix(center, size), color, shininess);
    }

    inline void drawCells(Shader& shader,
                          const glm::mat4& base,
                          const std::vector<glm::ivec2>& cells,
                          float stepX,
                          float stepY,
                          float depth,
                          const glm::vec3& color) {
        const glm::vec3 blockSize(stepX * 0.92f, stepY * 0.92f, depth);
        for (const auto& c : cells) {
            glm::vec3 local((c.x + 0.5f) * stepX, (c.y + 0.5f) * stepY, 0.0f);
            glm::vec3 world = glm::vec3(base * glm::vec4(local, 1.0f));
            drawBlock(shader, world, blockSize, color);
        }
    }

    inline void drawC(Shader& shader, const glm::mat4& base, float stepX, float stepY, float depth, const glm::vec3& color) {
        drawCells(shader, base,
            {
                {0,0},{0,1},{0,2},{0,3},{0,4},{0,5},
                {1,5},{2,5},{3,5},
                {1,0},{2,0},{3,0}
            },
            stepX, stepY, depth, color);
    }

    inline void drawS(Shader& shader, const glm::mat4& base, float stepX, float stepY, float depth, const glm::vec3& color) {
        drawCells(shader, base,
            {
                {0,5},{1,5},{2,5},{3,5},
                {0,4},{0,3},
                {0,3},{1,3},{2,3},{3,3},
                {3,2},{3,1},
                {0,0},{1,0},{2,0},{3,0}
            },
            stepX, stepY, depth, color);
    }

    inline void drawE(Shader& shader, const glm::mat4& base, float stepX, float stepY, float depth, const glm::vec3& color) {
        drawCells(shader, base,
            {
                {0,0},{0,1},{0,2},{0,3},{0,4},{0,5},
                {1,5},{2,5},{3,5},
                {1,3},{2,3},{3,3},
                {1,0},{2,0},{3,0}
            },
            stepX, stepY, depth, color);
    }

    inline void drawF(Shader& shader, const glm::mat4& base, float stepX, float stepY, float depth, const glm::vec3& color) {
        drawCells(shader, base,
            {
                {0,0},{0,1},{0,2},{0,3},{0,4},{0,5},
                {1,5},{2,5},{3,5},
                {1,3},{2,3},{3,3}
            },
            stepX, stepY, depth, color);
    }

    inline void drawH(Shader& shader, const glm::mat4& base, float stepX, float stepY, float depth, const glm::vec3& color) {
        drawCells(shader, base,
            {
                {0,0},{0,1},{0,2},{0,3},{0,4},{0,5},
                {3,0},{3,1},{3,2},{3,3},{3,4},{3,5},
                {1,3},{2,3}
            },
            stepX, stepY, depth, color);
    }

    inline void drawA(Shader& shader, const glm::mat4& base, float stepX, float stepY, float depth, const glm::vec3& color) {
        drawCells(shader, base,
            {
                {0,0},{0,1},{0,2},{0,3},{0,4},{0,5},
                {3,0},{3,1},{3,2},{3,3},{3,4},{3,5},
                {1,5},{2,5},
                {1,3},{2,3}
            },
            stepX, stepY, depth, color);
    }

    inline void drawD(Shader& shader, const glm::mat4& base, float stepX, float stepY, float depth, const glm::vec3& color) {
        drawCells(shader, base,
            {
                {0,0},{0,1},{0,2},{0,3},{0,4},{0,5},
                {1,5},{2,5},
                {3,4},{3,3},{3,2},{3,1},
                {1,0},{2,0}
            },
            stepX, stepY, depth, color);
    }

    inline void drawM(Shader& shader, const glm::mat4& base, float stepX, float stepY, float depth, const glm::vec3& color) {
        drawCells(shader, base,
            {
                {0,0},{0,1},{0,2},{0,3},{0,4},{0,5},
                {3,0},{3,1},{3,2},{3,3},{3,4},{3,5},
                {1,4},{2,4},{1,3},{2,3}
            },
            stepX, stepY, depth, color);
    }

    inline void drawI(Shader& shader, const glm::mat4& base, float stepX, float stepY, float depth, const glm::vec3& color) {
        drawCells(shader, base,
            {
                {0,5},{1,5},{2,5},{3,5},
                {1,4},{1,3},{1,2},{1,1},
                {2,4},{2,3},{2,2},{2,1},
                {0,0},{1,0},{2,0},{3,0}
            },
            stepX, stepY, depth, color);
    }

    inline void drawN(Shader& shader, const glm::mat4& base, float stepX, float stepY, float depth, const glm::vec3& color) {
        drawCells(shader, base,
            {
                {0,0},{0,1},{0,2},{0,3},{0,4},{0,5},
                {3,0},{3,1},{3,2},{3,3},{3,4},{3,5},
                {1,4},{1,3},{2,2},{2,1}
            },
            stepX, stepY, depth, color);
    }

    // --- DSW block letters (thin-cube style) ---
    inline void drawLetterD(Shader& shader, const glm::vec3& pos, float scale, const glm::vec3& color) {
        const float t = 0.11f * scale;
        const float d = 0.10f * scale;
        const float h = 1.10f * scale;
        const float w = 0.82f * scale;

        drawBlock(shader, pos + glm::vec3(0.00f, h * 0.5f, 0.0f), glm::vec3(t, h, d), color);               // left
        drawBlock(shader, pos + glm::vec3(w * 0.5f, h - t * 0.5f, 0.0f), glm::vec3(w, t, d), color);         // top
        drawBlock(shader, pos + glm::vec3(w * 0.5f, t * 0.5f, 0.0f), glm::vec3(w, t, d), color);             // bottom
        drawBlock(shader, pos + glm::vec3(w - t * 0.5f, h * 0.5f, 0.0f), glm::vec3(t, h - t * 2.0f, d), color); // right
    }

    inline void drawLetterS(Shader& shader, const glm::vec3& pos, float scale, const glm::vec3& color) {
        const float t = 0.11f * scale;
        const float d = 0.10f * scale;
        const float h = 1.10f * scale;
        const float w = 0.82f * scale;

        drawBlock(shader, pos + glm::vec3(w * 0.5f, h - t * 0.5f, 0.0f), glm::vec3(w, t, d), color);         // top
        drawBlock(shader, pos + glm::vec3(t * 0.5f, h * 0.70f, 0.0f), glm::vec3(t, h * 0.45f, d), color);    // upper-left
        drawBlock(shader, pos + glm::vec3(w * 0.5f, h * 0.50f, 0.0f), glm::vec3(w, t, d), color);            // mid
        drawBlock(shader, pos + glm::vec3(w - t * 0.5f, h * 0.25f, 0.0f), glm::vec3(t, h * 0.45f, d), color);// lower-right
        drawBlock(shader, pos + glm::vec3(w * 0.5f, t * 0.5f, 0.0f), glm::vec3(w, t, d), color);             // bottom
    }

    inline void drawLetterW(Shader& shader, const glm::vec3& pos, float scale, const glm::vec3& color) {
        const float t = 0.11f * scale;
        const float d = 0.10f * scale;
        const float h = 1.10f * scale;
        const float w = 1.02f * scale;

        drawBlock(shader, pos + glm::vec3(t * 0.5f, h * 0.5f, 0.0f), glm::vec3(t, h, d), color);            // left stem
        drawBlock(shader, pos + glm::vec3(w - t * 0.5f, h * 0.5f, 0.0f), glm::vec3(t, h, d), color);        // right stem
        drawBlock(shader, pos + glm::vec3(w * 0.36f, h * 0.28f, 0.0f), glm::vec3(t, h * 0.56f, d), color);  // inner-left
        drawBlock(shader, pos + glm::vec3(w * 0.64f, h * 0.28f, 0.0f), glm::vec3(t, h * 0.56f, d), color);  // inner-right
    }

    inline void drawDSWNameplate(Shader& shader, const glm::vec3& center) {
        const glm::vec3 plateColor(0.16f, 0.16f, 0.18f);
        const glm::vec3 textColor(0.98f, 0.98f, 0.98f);
        const float s = 1.10f;
        const float dW = 0.82f * s;
        const float sW = 0.82f * s;
        const float wW = 1.02f * s;
        const float gap = 0.42f;
        const float totalW = dW + gap + sW + gap + wW;

        // Back signboard panel
        drawBlock(shader,
                  center + glm::vec3(0.0f, 0.0f, -0.05f),
                  glm::vec3(totalW + 0.95f, 1.65f * s, 0.12f),
                  plateColor,
                  48.0f);

        const float leftX = center.x - totalW * 0.5f;
        const float bottomY = center.y - 0.55f * s;
        const float z = center.z + 0.03f;

        drawLetterD(shader, glm::vec3(leftX, bottomY, z), s, textColor);
        drawLetterS(shader, glm::vec3(leftX + dW + gap, bottomY, z), s, textColor);
        drawLetterW(shader, glm::vec3(leftX + dW + gap + sW + gap, bottomY, z), s, textColor);
    }

    inline void drawCSENameplate(Shader& shader, const glm::vec3& center) {
        const glm::vec3 plateColor(0.16f, 0.16f, 0.18f);
        const glm::vec3 textColor(0.98f, 0.98f, 0.98f);
        const float stepX = 0.34f;
        const float stepY = 0.38f;
        const float depth = 0.12f;
        const float letterW = 4.0f * stepX;
        const float letterH = 6.0f * stepY;
        const float gap = 0.45f;
        const float totalW = letterW * 3.0f + gap * 2.0f;

        drawBlock(shader,
                  center + glm::vec3(0.0f, letterH * 0.5f, -0.04f),
                  glm::vec3(totalW + 0.9f, letterH + 0.55f, 0.10f),
                  plateColor,
                  48.0f);

        glm::mat4 base = glm::translate(glm::mat4(1.0f), center + glm::vec3(-totalW * 0.5f, 0.0f, 0.04f));
        drawC(shader, base, stepX, stepY, depth, textColor);

        glm::mat4 sBase = glm::translate(base, glm::vec3(letterW + gap, 0.0f, 0.0f));
        drawS(shader, sBase, stepX, stepY, depth, textColor);

        glm::mat4 eBase = glm::translate(base, glm::vec3((letterW + gap) * 2.0f, 0.0f, 0.0f));
        drawE(shader, eBase, stepX, stepY, depth, textColor);
    }

    inline void drawADMINNameplate(Shader& shader, const glm::vec3& center) {
        const glm::vec3 plateColor(0.16f, 0.16f, 0.18f);
        const glm::vec3 textColor(0.98f, 0.98f, 0.98f);
        const float stepX = 0.24f;
        const float stepY = 0.31f;
        const float depth = 0.10f;
        const float letterW = 4.0f * stepX;
        const float letterH = 6.0f * stepY;
        const float gap = 0.24f;
        const float totalW = letterW * 5.0f + gap * 4.0f;

        drawBlock(shader,
                  center + glm::vec3(0.0f, letterH * 0.5f, -0.04f),
                  glm::vec3(totalW + 1.0f, letterH + 0.45f, 0.10f),
                  plateColor,
                  48.0f);

        glm::mat4 base = glm::translate(glm::mat4(1.0f), center + glm::vec3(-totalW * 0.5f, 0.0f, 0.04f));
        drawA(shader, base, stepX, stepY, depth, textColor);

        glm::mat4 dBase = glm::translate(base, glm::vec3(letterW + gap, 0.0f, 0.0f));
        drawD(shader, dBase, stepX, stepY, depth, textColor);

        glm::mat4 mBase = glm::translate(base, glm::vec3((letterW + gap) * 2.0f, 0.0f, 0.0f));
        drawM(shader, mBase, stepX, stepY, depth, textColor);

        glm::mat4 iBase = glm::translate(base, glm::vec3((letterW + gap) * 3.0f, 0.0f, 0.0f));
        drawI(shader, iBase, stepX, stepY, depth, textColor);

        glm::mat4 nBase = glm::translate(base, glm::vec3((letterW + gap) * 4.0f, 0.0f, 0.0f));
        drawN(shader, nBase, stepX, stepY, depth, textColor);
    }

    inline void drawFHHNameplate(Shader& shader, const glm::vec3& center) {
        const glm::vec3 plateColor(0.16f, 0.16f, 0.18f);
        const glm::vec3 textColor(0.98f, 0.98f, 0.98f);
        const float stepX = 0.34f;
        const float stepY = 0.38f;
        const float depth = 0.12f;
        const float letterW = 4.0f * stepX;
        const float letterH = 6.0f * stepY;
        const float gap = 0.45f;
        const float totalW = letterW * 3.0f + gap * 2.0f;

        drawBlock(shader,
                  center + glm::vec3(0.0f, letterH * 0.5f, -0.04f),
                  glm::vec3(totalW + 0.9f, letterH + 0.55f, 0.10f),
                  plateColor,
                  48.0f);

        glm::mat4 base = glm::translate(glm::mat4(1.0f), center + glm::vec3(-totalW * 0.5f, 0.0f, 0.04f));
        drawF(shader, base, stepX, stepY, depth, textColor);

        glm::mat4 h1Base = glm::translate(base, glm::vec3(letterW + gap, 0.0f, 0.0f));
        drawH(shader, h1Base, stepX, stepY, depth, textColor);

        glm::mat4 h2Base = glm::translate(base, glm::vec3((letterW + gap) * 2.0f, 0.0f, 0.0f));
        drawH(shader, h2Base, stepX, stepY, depth, textColor);
    }
}

// ============================================================
// CSE BUILDING � Large red-brick academic building
// Position: west side of campus
// ============================================================
inline void drawCSEBuilding(Shader& shader, glm::vec3 base = glm::vec3(-35.0f, 0.0f, -20.0f)) {
    using namespace Colors;
    glm::mat4 m;

    float bW = 22.0f;  // width (X)
    float bH = 14.0f;  // height (Y)
    float bD = 12.0f;  // depth (Z)
    int floors = 4;
    float floorH = bH / floors;
    const float wallT = 0.45f;
    const float entryW = 3.6f;
    const float entryTopY = 3.8f;

    // --- Main shell (real front entrance opening) ---
    // Back wall
    m = buildModelMatrix(base + glm::vec3(0.0f, bH * 0.5f, -bD * 0.5f + wallT * 0.5f), glm::vec3(bW, bH, wallT));
    drawTexturedCube(shader, m, glm::vec3(0.8f, 0.6f, 0.6f), 1, g_sceneTex.wall, glm::vec2(bW / 10.0f, bH / 10.0f));

    // Side walls
    m = buildModelMatrix(base + glm::vec3(-bW * 0.5f + wallT * 0.5f, bH * 0.5f, 0.0f), glm::vec3(wallT, bH, bD));
    drawTexturedCube(shader, m, glm::vec3(0.8f, 0.6f, 0.6f), 1, g_sceneTex.wall, glm::vec2(bD / 8.0f, bH / 10.0f));
    m = buildModelMatrix(base + glm::vec3( bW * 0.5f - wallT * 0.5f, bH * 0.5f, 0.0f), glm::vec3(wallT, bH, bD));
    drawTexturedCube(shader, m, glm::vec3(0.8f, 0.6f, 0.6f), 1, g_sceneTex.wall, glm::vec2(bD / 8.0f, bH / 10.0f));

    // Front wall split with center entrance opening
    const float sideFrontW = (bW - entryW) * 0.5f;
    m = buildModelMatrix(base + glm::vec3(-(entryW * 0.5f + sideFrontW * 0.5f), bH * 0.5f, bD * 0.5f - wallT * 0.5f),
        glm::vec3(sideFrontW, bH, wallT));
    drawTexturedCube(shader, m, glm::vec3(0.8f, 0.6f, 0.6f), 1, g_sceneTex.wall, glm::vec2(sideFrontW / 6.0f, bH / 10.0f));
    m = buildModelMatrix(base + glm::vec3((entryW * 0.5f + sideFrontW * 0.5f), bH * 0.5f, bD * 0.5f - wallT * 0.5f),
        glm::vec3(sideFrontW, bH, wallT));
    drawTexturedCube(shader, m, glm::vec3(0.8f, 0.6f, 0.6f), 1, g_sceneTex.wall, glm::vec2(sideFrontW / 6.0f, bH / 10.0f));

    // Front lintel above door opening
    m = buildModelMatrix(base + glm::vec3(0.0f, (entryTopY + bH) * 0.5f, bD * 0.5f - wallT * 0.5f),
        glm::vec3(entryW, bH - entryTopY, wallT));
    drawTexturedCube(shader, m, glm::vec3(0.8f, 0.6f, 0.6f), 1, g_sceneTex.wall, glm::vec2(entryW / 4.0f, (bH - entryTopY) / 4.0f));

    // Interior floor/ceiling visible through open door
    m = buildModelMatrix(base + glm::vec3(0.0f, 0.08f, 0.0f), glm::vec3(bW - wallT * 2.0f, 0.16f, bD - wallT * 2.0f));
    drawCube(shader, m, glm::vec3(0.66f, 0.66f, 0.64f));
    m = buildModelMatrix(base + glm::vec3(0.0f, bH - 0.08f, 0.0f), glm::vec3(bW - wallT * 2.0f, 0.16f, bD - wallT * 2.0f));
    drawCube(shader, m, CONCRETE);

    // --- Floor divider strips (horizontal gray lines) ---
    for (int f = 1; f < floors; f++) {
        float y = f * floorH;
        m = buildModelMatrix(base + glm::vec3(0.0f, y, bD / 2.0f + 0.03f), glm::vec3(bW + 0.1f, 0.15f, 0.08f));
        drawCube(shader, m, CONCRETE);
        // Back face too
        m = buildModelMatrix(base + glm::vec3(0.0f, y, -(bD / 2.0f + 0.03f)), glm::vec3(bW + 0.1f, 0.15f, 0.08f));
        drawCube(shader, m, CONCRETE);
    }

    // --- Windows (front face, z = +bD/2) ---
    int winCols = 8;
    int winRows = floors;
    float winW = 1.2f, winH = 1.5f;
    float startX = -bW / 2.0f + 1.8f;
    float spacingX = (bW - 3.6f) / (winCols - 1);

    for (int r = 0; r < winRows; r++) {
        float y = r * floorH + floorH * 0.55f;
        for (int c = 0; c < winCols; c++) {
            // Skip center windows on ground floor for entrance
            if (r == 0 && (c == 3 || c == 4)) continue;
            float x = startX + c * spacingX;
            m = buildModelMatrix(
                base + glm::vec3(x, y, bD / 2.0f + 0.04f),
                glm::vec3(winW, winH, 0.08f)
            );
            drawTexturedCube(shader, m, glm::vec3(0.6f, 0.7f, 0.9f), 1, g_sceneTex.window, glm::vec2(1.0f, 1.0f));
        }
    }

    // --- Windows (back face, z = -bD/2) ---
    for (int r = 0; r < winRows; r++) {
        float y = r * floorH + floorH * 0.55f;
        for (int c = 0; c < winCols; c++) {
            float x = startX + c * spacingX;
            m = buildModelMatrix(
                base + glm::vec3(x, y, -(bD / 2.0f + 0.04f)),
                glm::vec3(winW, winH, 0.08f)
            );
            drawTexturedCube(shader, m, glm::vec3(0.6f, 0.7f, 0.9f), 1, g_sceneTex.window, glm::vec2(1.0f, 1.0f));
        }
    }

    // --- Main entrance frame (door leaf is animated separately) ---
    const float doorW = 3.5f;
    const float doorH = 3.6f;
    const float jambW = 0.18f;
    const float frameZ = bD / 2.0f + 0.07f;

    m = buildModelMatrix(base + glm::vec3(-doorW * 0.5f + jambW * 0.5f, doorH * 0.5f, bD / 2.0f + 0.04f), glm::vec3(jambW, doorH, 0.12f));
    drawCube(shader, m, glm::vec3(0.20f, 0.20f, 0.20f));
    m = buildModelMatrix(base + glm::vec3( doorW * 0.5f - jambW * 0.5f, doorH * 0.5f, bD / 2.0f + 0.04f), glm::vec3(jambW, doorH, 0.12f));
    drawCube(shader, m, glm::vec3(0.20f, 0.20f, 0.20f));
    m = buildModelMatrix(base + glm::vec3(0.0f, doorH - jambW * 0.5f, bD / 2.0f + 0.04f), glm::vec3(doorW, jambW, 0.12f));
    drawCube(shader, m, glm::vec3(0.20f, 0.20f, 0.20f));

    m = buildModelMatrix(base + glm::vec3(-2.0f + 0.09f, 1.8f, frameZ), glm::vec3(0.18f, 3.8f, 0.05f));
    drawCube(shader, m, CONCRETE);
    m = buildModelMatrix(base + glm::vec3(2.0f - 0.09f, 1.8f, frameZ), glm::vec3(0.18f, 3.8f, 0.05f));
    drawCube(shader, m, CONCRETE);
    m = buildModelMatrix(base + glm::vec3(0.0f, 3.6f - 0.09f, frameZ), glm::vec3(4.0f, 0.18f, 0.05f));
    drawCube(shader, m, CONCRETE);

    // --- Entrance stairs ---
    for (int s = 0; s < 4; s++) {
        m = buildModelMatrix(
            base + glm::vec3(0.0f, s * 0.15f, bD / 2.0f + 1.5f + s * 0.4f),
            glm::vec3(5.0f, 0.15f, 0.5f)
        );
        drawCube(shader, m, LIGHT_GRAY);
    }

    // --- Textured ground patch in front of entrance ---
    if (g_sceneTex.grass != 0) {
        intDrawTexturedFloor(shader,
                             base + glm::vec3(0.0f, 0.02f, bD / 2.0f + 3.0f),
                             4.0f,
                             4.0f,
                             g_sceneTex.grass,
                             glm::vec2(2.0f, 2.0f),
                             1);
    }

    // --- Roof ledge ---
    m = buildModelMatrix(base + glm::vec3(0.0f, bH + 0.15f, 0.0f), glm::vec3(bW + 0.6f, 0.3f, bD + 0.6f));
    drawCube(shader, m, CONCRETE);

    // --- 3D block-letter nameplate ---
    Nameplate3D::drawCSENameplate(shader, base + glm::vec3(0.0f, bH - 2.2f, bD / 2.0f + 0.08f));

    // --- Sidewalk in front ---
    m = buildModelMatrix(base + glm::vec3(0.0f, 0.05f, bD / 2.0f + 4.0f), glm::vec3(bW + 4.0f, 0.1f, 3.0f));
    drawCube(shader, m, SIDEWALK);
}

inline void drawCSEDoor(Shader& shader, glm::vec3 base = glm::vec3(-35.0f, 0.0f, -20.0f), float angleDeg = 0.0f) {
    const float bD = 12.0f;
    const glm::vec3 doorColor(0.40f, 0.25f, 0.12f);

    glm::mat4 model = glm::mat4(1.0f);
    // Left hinge on CSE entrance plane
    model = glm::translate(model, base + glm::vec3(-1.75f, 1.8f, bD / 2.0f + 0.06f));
    model = glm::rotate(model, glm::radians(angleDeg), glm::vec3(0.0f, 1.0f, 0.0f));
    model = glm::translate(model, glm::vec3(1.75f, 0.0f, 0.0f));
    model = glm::scale(model, glm::vec3(3.5f, 3.6f, 0.12f));
    drawCube(shader, model, doorColor);
}


void drawNewBuilding(Shader& shader)
{
    glm::mat4 model;

    // main building
    model = buildModelMatrix(glm::vec3(30.0f, 3.0f, -20.0f),
        glm::vec3(10.0f, 6.0f, 10.0f));

    drawTexturedCube(shader, model, glm::vec3(1.0f), 1,
        g_sceneTex.wall, glm::vec2(2.0f, 2.0f));

    // roof
    model = buildModelMatrix(glm::vec3(30.0f, 6.5f, -20.0f),
        glm::vec3(10.5f, 0.5f, 10.5f));

    drawCube(shader, model, glm::vec3(0.6f, 0.6f, 0.6f));
}

// ============================================================
// STUDENT WELFARE CENTER (SWC)
// Large rectangular structure with front pillars
// Position: east side of campus
// ============================================================
inline void drawSWC(Shader& shader, glm::vec3 base = glm::vec3(35.0f, 0.0f, -20.0f)) {
    using namespace Colors;
    glm::mat4 m;

    float bW = 25.0f;
    float bH = 11.0f;
    float bD = 14.0f;
    const float wallT = 0.45f;
    const float entryW = 6.4f;
    const float entryTopY = 4.2f;
    const float doorW = 3.8f;
    const float doorOffsetX = 2.10f;

    // --- Main shell (real front opening for the entrance) ---
    // Back wall
    m = buildModelMatrix(base + glm::vec3(0.0f, bH * 0.5f, -bD * 0.5f + wallT * 0.5f), glm::vec3(bW, bH, wallT));
    drawTexturedCube(shader, m, glm::vec3(0.7f, 0.7f, 0.6f), 1, g_sceneTex.wall, glm::vec2(bW / 10.0f, bH / 10.0f));

    // Side walls
    m = buildModelMatrix(base + glm::vec3(-bW * 0.5f + wallT * 0.5f, bH * 0.5f, 0.0f), glm::vec3(wallT, bH, bD));
    drawTexturedCube(shader, m, glm::vec3(0.7f, 0.7f, 0.6f), 1, g_sceneTex.wall, glm::vec2(bD / 10.0f, bH / 10.0f));
    m = buildModelMatrix(base + glm::vec3( bW * 0.5f - wallT * 0.5f, bH * 0.5f, 0.0f), glm::vec3(wallT, bH, bD));
    drawTexturedCube(shader, m, glm::vec3(0.7f, 0.7f, 0.6f), 1, g_sceneTex.wall, glm::vec2(bD / 10.0f, bH / 10.0f));

    // Front wall split around the actual door center (doorOffsetX)
    const float frontLeft = -bW * 0.5f;
    const float frontRight = bW * 0.5f;
    const float entryLeft = doorOffsetX - entryW * 0.5f;
    const float entryRight = doorOffsetX + entryW * 0.5f;

    const float leftFrontW = entryLeft - frontLeft;
    if (leftFrontW > 0.05f) {
        m = buildModelMatrix(base + glm::vec3((frontLeft + entryLeft) * 0.5f, bH * 0.5f, bD * 0.5f - wallT * 0.5f),
                             glm::vec3(leftFrontW, bH, wallT));
        drawTexturedCube(shader, m, glm::vec3(0.7f, 0.7f, 0.6f), 1, g_sceneTex.wall, glm::vec2(leftFrontW / 8.0f, bH / 10.0f));
    }

    const float rightFrontW = frontRight - entryRight;
    if (rightFrontW > 0.05f) {
        m = buildModelMatrix(base + glm::vec3((entryRight + frontRight) * 0.5f, bH * 0.5f, bD * 0.5f - wallT * 0.5f),
                             glm::vec3(rightFrontW, bH, wallT));
        drawTexturedCube(shader, m, glm::vec3(0.7f, 0.7f, 0.6f), 1, g_sceneTex.wall, glm::vec2(rightFrontW / 8.0f, bH / 10.0f));
    }

    // Lintel above entrance opening
    m = buildModelMatrix(base + glm::vec3(0.0f, (entryTopY + bH) * 0.5f, bD * 0.5f - wallT * 0.5f),
                         glm::vec3(entryW, bH - entryTopY, wallT));
    drawTexturedCube(shader, m, glm::vec3(0.7f, 0.7f, 0.6f), 1, g_sceneTex.wall, glm::vec2(entryW / 6.0f, (bH - entryTopY) / 4.0f));

    // Interior floor/ceiling so opening reveals inside instead of a blocked face
    m = buildModelMatrix(base + glm::vec3(0.0f, 0.08f, 0.0f), glm::vec3(bW - wallT * 2.0f, 0.16f, bD - wallT * 2.0f));
    drawCube(shader, m, glm::vec3(0.64f, 0.64f, 0.62f));
    m = buildModelMatrix(base + glm::vec3(0.0f, bH - 0.08f, 0.0f), glm::vec3(bW - wallT * 2.0f, 0.16f, bD - wallT * 2.0f));
    drawCube(shader, m, CONCRETE);

    // --- Front pillars (6 pillars) ---
    int numPillars = 6;
    float pillarSpacing = (bW - 2.0f) / (numPillars - 1);
    float pillarStartX = -bW / 2.0f + 1.0f;

    for (int i = 0; i < numPillars; i++) {
        if (i == 2 || i == 3) continue; // keep both center pillars removed for a clear entrance
        float x = pillarStartX + i * pillarSpacing;
        m = buildModelMatrix(
            base + glm::vec3(x, bH / 2.0f, bD / 2.0f + 1.0f),
            glm::vec3(0.6f, bH - 1.0f, 0.6f)
        );
        drawCylinder(shader, m, PILLAR_WHITE);
    }

    // --- Overhang roof (supported by pillars) ---
    m = buildModelMatrix(
        base + glm::vec3(0.0f, bH - 0.3f, bD / 2.0f + 1.0f),
        glm::vec3(bW + 1.0f, 0.4f, 3.0f)
    );
    drawCube(shader, m, CONCRETE);

    // --- Elevated platform ---
    m = buildModelMatrix(base + glm::vec3(0.8f, 0.3f, bD / 2.0f + 1.0f), glm::vec3(bW + 2.0f, 0.6f, 4.0f));
    drawCube(shader, m, PLATFORM_GRAY);

    // --- Steps leading up ---
    for (int s = 0; s < 3; s++) {
        m = buildModelMatrix(
            base + glm::vec3(0.8f, s * 0.15f, bD / 2.0f + 3.5f + s * 0.5f),
            glm::vec3(8.0f, 0.15f, 0.6f)
        );
        drawCube(shader, m, LIGHT_GRAY);
    }

    // --- Windows ---
    int floors = 3;
    float floorH = bH / floors;
    int winCols = 10;
    float startX = -bW / 2.0f + 1.5f;
    float spacingX = (bW - 3.0f) / (winCols - 1);

    for (int f = 0; f < floors; f++) {
        float y = f * floorH + floorH * 0.5f;
        for (int c = 0; c < winCols; c++) {
            float x = startX + c * spacingX;
            if (f == 0 && x > (doorOffsetX - doorW * 0.5f - 0.6f) && x < (doorOffsetX + doorW * 0.5f + 0.6f)) continue;
            m = buildModelMatrix(
                base + glm::vec3(x, y, bD / 2.0f + 0.04f),
                glm::vec3(1.0f, 1.8f, 0.08f)
            );
            drawTexturedCube(shader, m, glm::vec3(0.6f, 0.7f, 0.9f), 1, g_sceneTex.window, glm::vec2(1.0f, 1.0f));
        }
    }

    // --- Main entrance frame only (keep center open for interior visibility) ---
    const float doorH = 4.0f;
    const float jambW = 0.20f;
    const float frameZ = bD / 2.0f + 0.06f;

    // Inner dark jamb/lintel
    m = buildModelMatrix(base + glm::vec3(doorOffsetX - doorW * 0.5f + jambW * 0.5f, doorH * 0.5f, bD / 2.0f + 0.03f), glm::vec3(jambW, doorH, 0.14f));
    drawCube(shader, m, glm::vec3(0.20f, 0.20f, 0.20f));
    m = buildModelMatrix(base + glm::vec3(doorOffsetX + doorW * 0.5f - jambW * 0.5f, doorH * 0.5f, bD / 2.0f + 0.03f), glm::vec3(jambW, doorH, 0.14f));
    drawCube(shader, m, glm::vec3(0.20f, 0.20f, 0.20f));
    m = buildModelMatrix(base + glm::vec3(doorOffsetX, doorH - jambW * 0.5f, bD / 2.0f + 0.03f), glm::vec3(doorW, jambW, 0.14f));
    drawCube(shader, m, glm::vec3(0.20f, 0.20f, 0.20f));

    // Outer concrete frame
    m = buildModelMatrix(base + glm::vec3(doorOffsetX - (doorW * 0.5f + 0.1f), 2.0f, frameZ), glm::vec3(0.18f, 4.2f, 0.06f));
    drawCube(shader, m, CONCRETE);
    m = buildModelMatrix(base + glm::vec3(doorOffsetX + (doorW * 0.5f + 0.1f), 2.0f, frameZ), glm::vec3(0.18f, 4.2f, 0.06f));
    drawCube(shader, m, CONCRETE);
    m = buildModelMatrix(base + glm::vec3(doorOffsetX, 4.1f, frameZ), glm::vec3(doorW + 0.4f, 0.18f, 0.06f));
    drawCube(shader, m, CONCRETE);

    // --- Open plaza in front ---
    m = buildModelMatrix(base + glm::vec3(0.8f, 0.03f, bD / 2.0f + 8.0f), glm::vec3(bW + 6.0f, 0.06f, 10.0f));
    drawCube(shader, m, SIDEWALK);

    // --- DSW 3D nameplate (front/top, same style family as CSE/ADMIN) ---
    Nameplate3D::drawDSWNameplate(shader, base + glm::vec3(0.0f, bH - 1.6f, bD / 2.0f + 0.16f));
}

inline void drawSWCDoor(Shader& shader, glm::vec3 base = glm::vec3(35.0f, 0.0f, -20.0f), float angleDeg = 0.0f) {
    // SWC door dimensions match drawSWC entrance (4x4)
    const float bD = 14.0f;
    const float doorW = 3.8f;
    const float doorOffsetX = 2.10f;
    const glm::vec3 doorColor(0.40f, 0.25f, 0.12f);

    glm::mat4 model = glm::mat4(1.0f);
    // Left hinge on entrance plane
    model = glm::translate(model, base + glm::vec3(doorOffsetX - doorW * 0.5f, 2.0f, bD / 2.0f + 0.06f));
    model = glm::rotate(model, glm::radians(angleDeg), glm::vec3(0.0f, 1.0f, 0.0f));
    model = glm::translate(model, glm::vec3(doorW * 0.5f, 0.0f, 0.0f));
    model = glm::scale(model, glm::vec3(doorW, 4.0f, 0.12f));
    drawCube(shader, model, doorColor);
}

// ============================================================
// FAZLUL HAQUE HALL � L-shaped residential building
// Position: northwest
// ============================================================
inline void drawFazlulHaqueHall(Shader& shader, glm::vec3 base = glm::vec3(-35.0f, 0.0f, 25.0f)) {
    using namespace Colors;
    glm::mat4 m;

    int floors = 5;
    float floorH = 3.0f;
    float totalH = floors * floorH;

    // --- L-shape: Longer wing (along X), now with real front entrance opening ---
    float wing1W = 24.0f, wing1D = 8.0f;
    const float wallT = 0.35f;
    const float entryW = 3.2f;
    const float entryTopY = 3.4f;

    // Back wall
    m = buildModelMatrix(base + glm::vec3(0.0f, totalH * 0.5f, -wing1D * 0.5f + wallT * 0.5f), glm::vec3(wing1W, totalH, wallT));
    drawTexturedCube(shader, m, glm::vec3(0.75f, 0.6f, 0.6f), 1, g_sceneTex.wall, glm::vec2(wing1W / 10.0f, totalH / 12.0f));

    // Side walls
    m = buildModelMatrix(base + glm::vec3(-wing1W * 0.5f + wallT * 0.5f, totalH * 0.5f, 0.0f), glm::vec3(wallT, totalH, wing1D));
    drawTexturedCube(shader, m, glm::vec3(0.75f, 0.6f, 0.6f), 1, g_sceneTex.wall, glm::vec2(wing1D / 4.0f, totalH / 12.0f));
    m = buildModelMatrix(base + glm::vec3( wing1W * 0.5f - wallT * 0.5f, totalH * 0.5f, 0.0f), glm::vec3(wallT, totalH, wing1D));
    drawTexturedCube(shader, m, glm::vec3(0.75f, 0.6f, 0.6f), 1, g_sceneTex.wall, glm::vec2(wing1D / 4.0f, totalH / 12.0f));

    // Front wall split around entrance
    const float sideFrontW = (wing1W - entryW) * 0.5f;
    m = buildModelMatrix(base + glm::vec3(-(entryW * 0.5f + sideFrontW * 0.5f), totalH * 0.5f, wing1D * 0.5f - wallT * 0.5f),
                         glm::vec3(sideFrontW, totalH, wallT));
    drawTexturedCube(shader, m, glm::vec3(0.75f, 0.6f, 0.6f), 1, g_sceneTex.wall, glm::vec2(sideFrontW / 7.0f, totalH / 12.0f));
    m = buildModelMatrix(base + glm::vec3((entryW * 0.5f + sideFrontW * 0.5f), totalH * 0.5f, wing1D * 0.5f - wallT * 0.5f),
                         glm::vec3(sideFrontW, totalH, wallT));
    drawTexturedCube(shader, m, glm::vec3(0.75f, 0.6f, 0.6f), 1, g_sceneTex.wall, glm::vec2(sideFrontW / 7.0f, totalH / 12.0f));

    // Lintel above entrance
    m = buildModelMatrix(base + glm::vec3(0.0f, (entryTopY + totalH) * 0.5f, wing1D * 0.5f - wallT * 0.5f),
                         glm::vec3(entryW, totalH - entryTopY, wallT));
    drawTexturedCube(shader, m, glm::vec3(0.75f, 0.6f, 0.6f), 1, g_sceneTex.wall, glm::vec2(entryW / 3.2f, (totalH - entryTopY) / 4.0f));

    // --- L-shape: Shorter wing (along Z) ---
    float wing2W = 8.0f, wing2D = 16.0f;
    m = buildModelMatrix(
        base +         glm::vec3(-wing1W / 2.0f + wing2W / 2.0f, totalH / 2.0f, wing2D / 2.0f),
        glm::vec3(wing2W, totalH, wing2D)
    );
    drawTexturedCube(shader, m, glm::vec3(0.75f, 0.6f, 0.6f), 1, g_sceneTex.wall, glm::vec2(wing2W / 6.0f, totalH / 12.0f));

    // --- Windows on wing 1 (front face z = wing1D/2) ---
    int winCols = 9;
    float startX = -wing1W / 2.0f + 1.5f;
    float spacingX = (wing1W - 3.0f) / (winCols - 1);

    for (int f = 0; f < floors; f++) {
        float y = f * floorH + floorH * 0.5f;
        for (int c = 0; c < winCols; c++) {
            if (f == 0 && (c == 3 || c == 4 || c == 5)) continue;
            float x = startX + c * spacingX;
            m = buildModelMatrix(
                base + glm::vec3(x, y, wing1D / 2.0f + 0.04f),
                glm::vec3(1.0f, 1.4f, 0.08f)
            );
            drawTexturedCube(shader, m, glm::vec3(0.6f, 0.7f, 0.9f), 1, g_sceneTex.window, glm::vec2(1.0f, 1.0f));
        }
    }

    // --- Balconies on wing 1 (front) ---
    for (int f = 1; f < floors; f++) {
        float y = f * floorH;
        m = buildModelMatrix(
            base + glm::vec3(0.0f, y, wing1D / 2.0f + 0.4f),
            glm::vec3(wing1W, 0.15f, 0.8f)
        );
        drawCube(shader, m, CONCRETE);

        // Railing
        for (int r = 0; r < 12; r++) {
            float rx = -wing1W / 2.0f + 1.0f + r * 2.0f;
            m = buildModelMatrix(
                base + glm::vec3(rx, y + 0.4f, wing1D / 2.0f + 0.6f),
                glm::vec3(0.06f, 0.8f, 0.06f)
            );
            drawCube(shader, m, RAILING_GRAY);
        }
    }

    // --- Windows on wing 2 (side face x = -wing1W/2 + wing2W) ---
    for (int f = 0; f < floors; f++) {
        float y = f * floorH + floorH * 0.5f;
        for (int c = 0; c < 6; c++) {
            float z = c * 2.2f + 1.5f;
            m = buildModelMatrix(
                base + glm::vec3(-wing1W / 2.0f + wing2W + 0.04f, y, z),
                glm::vec3(0.08f, 1.4f, 1.0f)
            );
            drawTexturedCube(shader, m, glm::vec3(0.6f, 0.7f, 0.9f), 1, g_sceneTex.window, glm::vec2(1.0f, 1.0f));
        }
    }

    // --- Main entrance frame and open door leaf ---
    const float doorW = 3.0f;
    const float doorH = 3.2f;
    const float jambW = 0.18f;
    const float frameZ = wing1D / 2.0f + 0.06f;

    m = buildModelMatrix(base + glm::vec3(-doorW * 0.5f + jambW * 0.5f, doorH * 0.5f, wing1D / 2.0f + 0.03f), glm::vec3(jambW, doorH, 0.12f));
    drawCube(shader, m, glm::vec3(0.20f, 0.20f, 0.20f));
    m = buildModelMatrix(base + glm::vec3( doorW * 0.5f - jambW * 0.5f, doorH * 0.5f, wing1D / 2.0f + 0.03f), glm::vec3(jambW, doorH, 0.12f));
    drawCube(shader, m, glm::vec3(0.20f, 0.20f, 0.20f));
    m = buildModelMatrix(base + glm::vec3(0.0f, doorH - jambW * 0.5f, wing1D / 2.0f + 0.03f), glm::vec3(doorW, jambW, 0.12f));
    drawCube(shader, m, glm::vec3(0.20f, 0.20f, 0.20f));

    glm::mat4 door = glm::mat4(1.0f);
    door = glm::translate(door, base + glm::vec3(-doorW * 0.5f, doorH * 0.5f, frameZ));
    door = glm::rotate(door, glm::radians(58.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    door = glm::translate(door, glm::vec3(doorW * 0.5f, 0.0f, 0.0f));
    door = glm::scale(door, glm::vec3(doorW, doorH, 0.10f));
    drawCube(shader, door, DOOR_BROWN);

    // Minimal FHH interior visible through entrance (compact to stay inside shell)
    drawFHHInterior(shader, base + glm::vec3(0.0f, 0.0f, 0.4f));

    // Steps for entrance
    for (int s = 0; s < 3; ++s) {
        m = buildModelMatrix(base + glm::vec3(0.0f, 0.10f * (s + 1), wing1D / 2.0f + 0.55f + s * 0.30f),
                             glm::vec3(3.8f - s * 0.25f, 0.10f, 0.38f));
        drawCube(shader, m, LIGHT_GRAY);
    }

    // --- Roof ledge ---
    m = buildModelMatrix(base + glm::vec3(0.0f, totalH + 0.15f, 0.0f), glm::vec3(wing1W + 0.4f, 0.3f, wing1D + 0.4f));
    drawCube(shader, m, DARK_GRAY);

    // --- FHH nameplate (replaces old black signboard object) ---
    Nameplate3D::drawFHHNameplate(shader, base + glm::vec3(0.0f, totalH - 2.2f, wing1D / 2.0f + 0.08f));

    // --- Small pathways around ---
    m = buildModelMatrix(base + glm::vec3(0.0f, 0.03f, wing1D / 2.0f + 2.0f), glm::vec3(wing1W + 3.0f, 0.06f, 2.0f));
    drawCube(shader, m, SIDEWALK);

    // --- Green surroundings ---
    m = buildModelMatrix(base + glm::vec3(0.0f, 0.02f, wing1D / 2.0f + 5.0f), glm::vec3(wing1W + 6.0f, 0.04f, 4.0f));
    drawCube(shader, m, GRASS_GREEN);
}

// ============================================================
// SHAHID MINAR � National monument replica
// Central tall column with shorter side columns + steps
// Position: northeast
// ============================================================
inline void drawShahidMinar(Shader& shader, glm::vec3 base = glm::vec3(35.0f, 0.0f, 25.0f)) {
    using namespace Colors;
    glm::mat4 m;

    // --- Plaza and stepped marble base ---
    m = buildModelMatrix(base + glm::vec3(0.0f, 0.03f, 0.0f), glm::vec3(22.0f, 0.06f, 18.0f));
    drawCube(shader, m, SIDEWALK);

    m = buildModelMatrix(base + glm::vec3(0.0f, 0.16f, 0.0f), glm::vec3(14.0f, 0.32f, 10.0f));
    drawCube(shader, m, glm::vec3(0.85f, 0.85f, 0.84f));

    m = buildModelMatrix(base + glm::vec3(0.0f, 0.46f, 0.0f), glm::vec3(11.0f, 0.28f, 7.5f));
    drawCube(shader, m, glm::vec3(0.91f, 0.90f, 0.88f));

    m = buildModelMatrix(base + glm::vec3(0.0f, 0.72f, 0.0f), glm::vec3(8.5f, 0.24f, 5.8f));
    drawCube(shader, m, glm::vec3(0.95f, 0.95f, 0.94f));

    // --- Real 3D red circular backdrop (no billboard image panel) ---
    glm::mat4 disc = glm::mat4(1.0f);
    disc = glm::translate(disc, base + glm::vec3(0.0f, 4.7f, -1.0f));
    disc = glm::rotate(disc, glm::radians(90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
    disc = glm::scale(disc, glm::vec3(4.5f, 0.30f, 4.5f));
    drawCylinder(shader, disc, glm::vec3(0.80f, 0.10f, 0.10f), 64.0f);

    // --- Curved white pillars with varied heights ---
    float heights[5] = { 10.5f, 8.6f, 7.2f, 5.8f, 4.8f };
    float xOffsets[5] = { 0.0f, 1.8f, 3.2f, 4.5f, 5.6f };
    float leanDeg[5]  = { 0.0f, 4.0f, 6.0f, 8.0f, 9.5f };
    float radius[5]   = { 0.42f, 0.34f, 0.30f, 0.28f, 0.26f };

    for (int i = 0; i < 5; ++i) {
        for (int side = (i == 0 ? 0 : -1); side <= (i == 0 ? 0 : 1); side += 2) {
            float x = xOffsets[i] * (float)side;
            float lean = leanDeg[i] * (float)side;

            glm::mat4 col = glm::mat4(1.0f);
            col = glm::translate(col, base + glm::vec3(x, 0.84f, 0.50f));
            col = glm::rotate(col, glm::radians(lean), glm::vec3(0.0f, 0.0f, 1.0f));
            col = glm::translate(col, glm::vec3(0.0f, heights[i] * 0.5f, 0.0f));
            col = glm::scale(col, glm::vec3(radius[i] * 2.0f, heights[i], radius[i] * 2.0f));
            drawCylinder(shader, col, glm::vec3(0.95f, 0.95f, 0.95f), 42.0f);
        }
    }

    // --- Front stairs ---
    for (int s = 0; s < 4; ++s) {
        m = buildModelMatrix(base + glm::vec3(0.0f, 0.14f + s * 0.13f, 3.9f + s * 0.55f),
                             glm::vec3(6.5f - s * 0.45f, 0.13f, 0.62f));
        drawCube(shader, m, glm::vec3(0.86f, 0.85f, 0.83f));
    }

    // --- Wreath/offer slab ---
    m = buildModelMatrix(base + glm::vec3(0.0f, 0.88f, 2.0f), glm::vec3(2.8f, 0.08f, 1.6f));
    drawCube(shader, m, glm::vec3(0.97f, 0.97f, 0.97f));

}

// ============================================================
// Connected building blocks (road-adjacent objects)
// ============================================================
inline void drawConnectedBlock(
    Shader& shader,
    glm::vec3 base,
    float bW, float bH, float bD,
    int floors,
    bool entrancePositiveZ
) {
    using namespace Colors;
    glm::mat4 m;

    float floorH = bH / (float)floors;

    // Main textured body
    m = buildModelMatrix(base + glm::vec3(0.0f, bH / 2.0f, 0.0f), glm::vec3(bW, bH, bD));
    drawTexturedCube(shader, m, glm::vec3(0.7f, 0.6f, 0.5f), 1, g_sceneTex.wall, glm::vec2(bW / 10.0f, bH / 10.0f));

    // Entrance facade direction
    const float frontZ = entrancePositiveZ ? (bD / 2.0f + 0.04f) : (-bD / 2.0f - 0.04f);
    const float doorCenterZ = entrancePositiveZ ? (bD / 2.0f + 0.05f) : (-bD / 2.0f - 0.05f);

    // Roof cap
    m = buildModelMatrix(base + glm::vec3(0.0f, bH + 0.18f, 0.0f), glm::vec3(bW + 0.3f, 0.2f, bD + 0.3f));
    drawCube(shader, m, DARK_GRAY);

    // Windows on entrance face
    int winCols = 6;
    float winW = 1.1f;
    float winH = 1.6f;
    float spacingX = (bW - (winCols * winW)) / (winCols - 1);
    float startX = -bW / 2.0f + (winW / 2.0f);

    for (int r = 0; r < floors; r++) {
        float y = r * floorH + floorH * 0.55f;

        for (int c = 0; c < winCols; c++) {
            float x = startX + c * (winW + spacingX);

            // Leave a central gap on ground floor for the door.
            if (r == 0 && (c == winCols / 2 || c == (winCols / 2) - 1)) continue;

            m = buildModelMatrix(
                base + glm::vec3(x, y, frontZ),
                glm::vec3(winW, winH, 0.08f)
            );
            drawTexturedCube(shader, m, glm::vec3(0.6f, 0.7f, 0.9f), 1, g_sceneTex.window, glm::vec2(1.0f, 1.0f));
        }
    }

    // Door + frame
    float doorW = 2.2f;
    float doorH = 3.2f;
    float doorD = 0.12f;

    m = buildModelMatrix(
        base + glm::vec3(0.0f, doorH / 2.0f, doorCenterZ),
        glm::vec3(doorW, doorH, doorD)
    );
    drawCube(shader, m, DOOR_BROWN);

    m = buildModelMatrix(
        base + glm::vec3(0.0f, doorH / 2.0f, entrancePositiveZ ? (bD / 2.0f + 0.08f) : (-bD / 2.0f - 0.08f)),
        glm::vec3(doorW + 0.4f, doorH + 0.4f, 0.06f)
    );
    drawCube(shader, m, CONCRETE);

    // Sidewalk/driveway strip connecting to the road
    glm::vec3 sidewalkCenter = base + glm::vec3(0.0f, 0.03f, entrancePositiveZ ? (bD / 2.0f + 1.25f) : (-bD / 2.0f - 1.25f));
    glm::vec3 sidewalkSize = glm::vec3(bW * 0.6f, 0.06f, 2.5f);
    m = buildModelMatrix(sidewalkCenter, sidewalkSize);
    drawCube(shader, m, SIDEWALK);

    // Small steps in front of the door
    for (int s = 0; s < 3; s++) {
        float stepZ = entrancePositiveZ ? (bD / 2.0f + 0.65f + s * 0.28f) : (-bD / 2.0f - 0.65f - s * 0.28f);
        float stepH = 0.1f * (float)(s + 1);
        m = buildModelMatrix(
            base + glm::vec3(0.0f, stepH / 2.0f, stepZ),
            glm::vec3(bW * 0.22f, stepH, 0.45f)
        );
        drawCube(shader, m, LIGHT_GRAY);
    }
}

inline void drawLibraryBlock(Shader& shader, glm::vec3 base = glm::vec3(12.0f, 0.0f, -16.0f)) {
    drawConnectedBlock(shader, base, 10.5f, 6.2f, 8.0f, 3, true);
}

inline void drawCafeteriaBlock(Shader& shader, glm::vec3 base = glm::vec3(-12.0f, 0.0f, -16.0f)) {
    drawConnectedBlock(shader, base, 11.0f, 6.0f, 8.2f, 2, true);
}

inline void drawAdminBlock(Shader& shader, glm::vec3 base = glm::vec3(-12.0f, 0.0f, 36.0f)) {
    drawConnectedBlock(shader, base, 10.8f, 6.6f, 8.0f, 3, false);
}

inline void drawHostelBlock(Shader& shader, glm::vec3 base = glm::vec3(12.0f, 0.0f, 36.0f)) {
    drawConnectedBlock(shader, base, 10.8f, 6.6f, 8.0f, 3, false);
}


// ============================================================
// NEW: Administration Building
// A detailed government-style building with colonnaded front,
// two wings, and a raised entrance. Placed near the north road.
// Call: drawAdminBuilding(shader) in renderScene() in main.cpp
// ============================================================
inline void drawAdminBuilding(Shader& shader, glm::vec3 base = glm::vec3(0.0f, 0.0f, -46.0f)) {
    const glm::vec3 WALL(0.90f, 0.88f, 0.82f);
    const glm::vec3 ACCENT(0.75f, 0.73f, 0.68f);
    const glm::vec3 ROOF_DARK(0.28f, 0.30f, 0.32f);
    const glm::vec3 COLUMN(0.94f, 0.93f, 0.90f);
    const glm::vec3 WIN_GLASS(0.55f, 0.72f, 0.92f);
    const glm::vec3 DOOR_WOOD(0.36f, 0.22f, 0.10f);
    const glm::vec3 STEP(0.82f, 0.80f, 0.76f);
    const glm::vec3 GRASS_STRIP(0.35f, 0.62f, 0.28f);

    glm::mat4 m;

    // Plinth
    m = buildModelMatrix(base + glm::vec3(0.0f, 0.3f, 0.0f), glm::vec3(24.0f, 0.6f, 16.0f));
    drawCube(shader, m, STEP);

    // Main central body shell with real front entrance gap
    const float bodyW = 16.0f;
    const float bodyH = 8.0f;
    const float bodyD = 14.0f;
    const float wallT = 0.45f;
    const float entryGapW = 3.2f;
    const float entryGapTopY = 3.4f;

    // Back wall
    m = buildModelMatrix(base + glm::vec3(0.0f, bodyH * 0.5f, -bodyD * 0.5f + wallT * 0.5f),
        glm::vec3(bodyW, bodyH, wallT));
    drawCube(shader, m, WALL);

    // Left wall
    m = buildModelMatrix(base + glm::vec3(-bodyW * 0.5f + wallT * 0.5f, bodyH * 0.5f, 0.0f),
        glm::vec3(wallT, bodyH, bodyD));
    drawCube(shader, m, WALL);

    // Right wall
    m = buildModelMatrix(base + glm::vec3(bodyW * 0.5f - wallT * 0.5f, bodyH * 0.5f, 0.0f),
        glm::vec3(wallT, bodyH, bodyD));
    drawCube(shader, m, WALL);

    // Front wall split into left and right sections (door gap in the middle)
    const float sideFrontW = (bodyW - entryGapW) * 0.5f;
    m = buildModelMatrix(base + glm::vec3(-(entryGapW * 0.5f + sideFrontW * 0.5f), bodyH * 0.5f, bodyD * 0.5f - wallT * 0.5f),
        glm::vec3(sideFrontW, bodyH, wallT));
    drawCube(shader, m, WALL);
    m = buildModelMatrix(base + glm::vec3((entryGapW * 0.5f + sideFrontW * 0.5f), bodyH * 0.5f, bodyD * 0.5f - wallT * 0.5f),
        glm::vec3(sideFrontW, bodyH, wallT));
    drawCube(shader, m, WALL);

    // Front upper lintel above the door gap
    m = buildModelMatrix(base + glm::vec3(0.0f, (entryGapTopY + bodyH) * 0.5f, bodyD * 0.5f - wallT * 0.5f),
        glm::vec3(entryGapW, bodyH - entryGapTopY, wallT));
    drawCube(shader, m, WALL);

    // Left wing – inner face at -bodyW/2 = -8.0, outer face at -13.0
    m = buildModelMatrix(base + glm::vec3(-10.5f, 3.2f, 0.0f), glm::vec3(5.0f, 6.0f, 11.0f));
    drawCube(shader, m, WALL);

    // Right wing – inner face at +bodyW/2 = +8.0, outer face at +13.0
    m = buildModelMatrix(base + glm::vec3(10.5f, 3.2f, 0.0f), glm::vec3(5.0f, 6.0f, 11.0f));
    drawCube(shader, m, WALL);

    // Central roof slab
    m = buildModelMatrix(base + glm::vec3(0.0f, 8.35f, 0.0f), glm::vec3(16.8f, 0.7f, 14.8f));
    drawCube(shader, m, ROOF_DARK);

    // Wing roofs
    m = buildModelMatrix(base + glm::vec3(-10.5f, 6.25f, 0.0f), glm::vec3(5.8f, 0.5f, 11.8f));
    drawCube(shader, m, ROOF_DARK);
    m = buildModelMatrix(base + glm::vec3(10.5f, 6.25f, 0.0f), glm::vec3(5.8f, 0.5f, 11.8f));
    drawCube(shader, m, ROOF_DARK);

    // Cornice band
    m = buildModelMatrix(base + glm::vec3(0.0f, 8.05f, 0.0f), glm::vec3(17.4f, 0.22f, 15.4f));
    drawCube(shader, m, ACCENT);

    // Front colonnade: 5 columns
    float frontZ = base.z + 7.0f;
    for (int i = -2; i <= 2; ++i) {
        if (i == 0) continue; // keep center gap clear for the entrance door
        float cx = base.x + i * 2.6f;
        m = buildModelMatrix(glm::vec3(cx, base.y + 3.5f, frontZ + 0.4f), glm::vec3(0.50f, 5.5f, 0.50f));
        drawCylinder(shader, m, COLUMN, 28.0f);
        m = buildModelMatrix(glm::vec3(cx, base.y + 0.65f, frontZ + 0.4f), glm::vec3(0.72f, 0.30f, 0.72f));
        drawCube(shader, m, ACCENT);
        m = buildModelMatrix(glm::vec3(cx, base.y + 6.45f, frontZ + 0.4f), glm::vec3(0.76f, 0.28f, 0.76f));
        drawCube(shader, m, ACCENT);
    }

    // Front windows (central body, two rows)
    const float winW = 1.4f, winH = 1.7f;
    for (int col = -2; col <= 2; col += 2) {
        if (col == 0) continue; // keep entrance center clear
        for (float row : {2.0f, 5.5f}) {
            m = buildModelMatrix(base + glm::vec3((float)col * 2.5f, row, 7.08f), glm::vec3(winW, winH, 0.09f));
            drawCube(shader, m, WIN_GLASS);
            m = buildModelMatrix(base + glm::vec3((float)col * 2.5f, row - winH * 0.5f - 0.05f, 7.08f), glm::vec3(winW + 0.2f, 0.12f, 0.18f));
            drawCube(shader, m, ACCENT);
        }
    }

    // Side windows on wings
    for (float row : {2.0f, 4.5f}) {
        for (float wz : {-2.5f, 0.0f, 2.5f}) {
            m = buildModelMatrix(base + glm::vec3(-13.05f, row, wz), glm::vec3(0.09f, winH, winW));
            drawCube(shader, m, WIN_GLASS);
            m = buildModelMatrix(base + glm::vec3(13.05f, row, wz), glm::vec3(0.09f, winH, winW));
            drawCube(shader, m, WIN_GLASS);
        }
    }

    // Entrance steps (4 steps)
    for (int s = 0; s < 4; ++s) {
        float stepW = 5.0f + s * 0.8f;
        float stepH = 0.18f * (4 - s);
        float stepZpos = frontZ + 0.9f + s * 0.45f;
        m = buildModelMatrix(glm::vec3(base.x, base.y + stepH * 0.5f, stepZpos), glm::vec3(stepW, stepH, 0.44f));
        drawCube(shader, m, STEP);
    }

    // Main entrance opening + frame
    float doorZ = frontZ + 0.08f;
    m = buildModelMatrix(base + glm::vec3(0.0f, 1.6f, doorZ - 0.02f), glm::vec3(2.4f, 2.9f, 0.16f));
    drawCube(shader, m, glm::vec3(0.20f, 0.20f, 0.20f));
    m = buildModelMatrix(base + glm::vec3(0.0f, 1.6f, doorZ - 0.02f), glm::vec3(2.6f, 3.1f, 0.06f));
    drawCube(shader, m, ACCENT);
    m = buildModelMatrix(base + glm::vec3(0.0f, 3.3f, doorZ), glm::vec3(2.2f, 0.6f, 0.09f));
    drawCube(shader, m, WIN_GLASS);

    // Garden strips at front
    m = buildModelMatrix(base + glm::vec3(-6.0f, 0.62f, frontZ + 2.4f), glm::vec3(4.0f, 0.06f, 1.8f));
    drawCube(shader, m, GRASS_STRIP);
    m = buildModelMatrix(base + glm::vec3(6.0f, 0.62f, frontZ + 2.4f), glm::vec3(4.0f, 0.06f, 1.8f));
    drawCube(shader, m, GRASS_STRIP);

    // ADMIN 3D block-letter nameplate above main entrance (front face)
    Nameplate3D::drawADMINNameplate(shader, base + glm::vec3(0.0f, 5.2f, 7.70f));

}

inline void drawMosqueGate(Shader& shader, glm::vec3 base, float doorAngleDeg, bool drawDoor = true) {
    const glm::vec3 frameColor(0.78f, 0.76f, 0.72f);
    const glm::vec3 pillarColor(0.68f, 0.68f, 0.66f);
    const glm::vec3 doorColor(0.32f, 0.20f, 0.10f);

    // Gate frame (in front of mosque body, +Z side)
    glm::vec3 gateCenter = base + glm::vec3(0.0f, 0.0f, 7.2f);

    // Left pillar
    glm::mat4 m = buildModelMatrix(gateCenter + glm::vec3(-2.2f, 2.0f, 0.0f), glm::vec3(0.7f, 4.0f, 0.7f));
    drawCube(shader, m, pillarColor);

    // Right pillar
    m = buildModelMatrix(gateCenter + glm::vec3(2.2f, 2.0f, 0.0f), glm::vec3(0.7f, 4.0f, 0.7f));
    drawCube(shader, m, pillarColor);

    // Top beam
    m = buildModelMatrix(gateCenter + glm::vec3(0.0f, 4.1f, 0.0f), glm::vec3(5.1f, 0.6f, 0.8f));
    drawCube(shader, m, frameColor);

    if (drawDoor) {
        // Door (single panel), hinge on left side, Y-axis rotation
        glm::mat4 doorRoot = glm::translate(glm::mat4(1.0f), gateCenter + glm::vec3(-1.0f, 0.0f, 0.0f));
        doorRoot = glm::rotate(doorRoot, glm::radians(-doorAngleDeg), glm::vec3(0.0f, 1.0f, 0.0f));
        glm::mat4 door = glm::translate(doorRoot, glm::vec3(1.0f, 1.5f, 0.0f));
        door = glm::scale(door, glm::vec3(2.0f, 3.0f, 0.14f));
        drawCube(shader, door, doorColor);
    }
}

inline void drawAdminDoor(Shader& shader, glm::vec3 base, float angleDeg) {
    glm::mat4 model = glm::mat4(1.0f);
    const float doorH = 3.3f;

    // Hinge on left side of the admin front entrance
    model = glm::translate(model, base + glm::vec3(-1.5f, doorH * 0.5f, 7.6f));
    model = glm::rotate(model, glm::radians(angleDeg), glm::vec3(0.0f, 1.0f, 0.0f));
    model = glm::translate(model, glm::vec3(1.5f, 0.0f, 0.0f));
    model = glm::scale(model, glm::vec3(3.0f, doorH, 0.2f));

    drawCube(shader, model, glm::vec3(0.30f, 0.20f, 0.10f));
}

// ============================================================
// Street Lamp: pole + arm + glowing head
// ============================================================
inline void drawStreetLamp(Shader& shader, glm::vec3 pos) {
    glm::mat4 m;
    const glm::vec3 POLE(0.30f, 0.30f, 0.33f);
    const glm::vec3 HEAD(0.22f, 0.22f, 0.24f);
    const glm::vec3 GLOW(1.00f, 0.96f, 0.80f);

    // Vertical pole
    m = buildModelMatrix(pos + glm::vec3(0.0f, 2.1f, 0.0f), glm::vec3(0.14f, 4.2f, 0.14f));
    drawCylinder(shader, m, POLE, 8.0f);

    // Horizontal arm
    m = buildModelMatrix(pos + glm::vec3(0.52f, 4.1f, 0.0f), glm::vec3(1.04f, 0.12f, 0.12f));
    drawCube(shader, m, POLE);

    // Lamp housing
    m = buildModelMatrix(pos + glm::vec3(1.0f, 4.32f, 0.0f), glm::vec3(0.42f, 0.18f, 0.42f));
    drawCube(shader, m, HEAD);

    // Glowing bulb (matches point-light position offset + vec3(1.0, 4.2, 0.0))
    m = buildModelMatrix(pos + glm::vec3(1.0f, 4.2f, 0.0f), glm::vec3(0.22f, 0.22f, 0.22f));
    drawSphere(shader, m, GLOW);
}

// Draw street lamps along both sides of the main roads
inline void drawAllStreetLamps(Shader& shader) {
    // These lamp bases are chosen so bulb positions align with the first four point lights:
    // bulb = lampBase + vec3(1.0, 4.2, 0.0)
    drawStreetLamp(shader, glm::vec3(-43.0f, 0.0f, -14.0f));
    drawStreetLamp(shader, glm::vec3( 41.0f, 0.0f, -14.0f));
    drawStreetLamp(shader, glm::vec3( -5.0f, 0.0f,  0.0f));
    drawStreetLamp(shader, glm::vec3(-21.0f, 0.0f, 10.0f));
}

inline void drawAdminBuildingLegacy(Shader& shader, glm::vec3 pos)
{
    // Main building
    drawCube(shader, buildModelMatrix(pos + glm::vec3(0, 5, 0), glm::vec3(20, 10, 15)),
        glm::vec3(0.7f));

    // Door
    drawCube(shader, buildModelMatrix(pos + glm::vec3(0, 1, 7.5), glm::vec3(3, 2, 0.3)),
        glm::vec3(0.3f));

    // Pillars
    for (int i = -8; i <= 8; i += 4)
    {
        drawCylinder(shader,
            buildModelMatrix(pos + glm::vec3(i, 3, 7), glm::vec3(0.5f, 6.0f, 0.5f)),
            glm::vec3(1.0f));
    }
}

#endif
