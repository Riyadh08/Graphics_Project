
#ifndef HUD_H
#define HUD_H

// ============================================================
// HUD (Heads-Up Display) System
//
// Renders 2D screen-space elements using a dedicated minimal
// shader (hud.vs / hud.fs) that works in NDC coordinates.
//
// Draws:
//   - Semi-transparent dark panel (top-left)
//   - Coloured pixel-bar rows for each text "line" (objective)
//   - Health bar for the player
//   - Mission marker pillar in world space (via scene shader)
//
// No external font library is needed.
// Text is shown as coloured block-rows – readable at a glance.
// ============================================================

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <string>
#include <vector>
#include "shader.h"
#include "draw_utils.h"

// ============================================================
// Simple pixel-font bitmask renderer
// Each character is 5 wide x 7 tall bits stored in a uint8[7]
// ============================================================
namespace PixelFont {

// 5x7 bitmaps for A-Z, 0-9, space, !, ?, .
// Each row is 5 bits, MSB = leftmost pixel
static const unsigned char GLYPHS[128][7] = {
    // 0x00-0x1F  unused — zero
    {0},{0},{0},{0},{0},{0},{0},{0},{0},{0},{0},{0},{0},{0},{0},{0},
    {0},{0},{0},{0},{0},{0},{0},{0},{0},{0},{0},{0},{0},{0},{0},{0},
    // 0x20  ' '
    {0,0,0,0,0,0,0},
    // 0x21  '!'
    {0b00100,0b00100,0b00100,0b00100,0b00000,0b00100,0b00000},
    // 0x22-0x2E  unused/simple
    {0},{0},{0},{0},{0},{0},{0},{0},{0},{0},{0},{0},{0},
    // 0x2F  '/'
    {0b00001,0b00010,0b00100,0b01000,0b10000,0b00000,0b00000},
    // 0x30-0x39  '0'-'9'
    {0b01110,0b10001,0b10011,0b10101,0b11001,0b10001,0b01110}, // 0
    {0b00100,0b01100,0b00100,0b00100,0b00100,0b00100,0b01110}, // 1
    {0b01110,0b10001,0b00001,0b00110,0b01000,0b10000,0b11111}, // 2
    {0b11111,0b00010,0b00100,0b00010,0b00001,0b10001,0b01110}, // 3
    {0b00010,0b00110,0b01010,0b10010,0b11111,0b00010,0b00010}, // 4
    {0b11111,0b10000,0b11110,0b00001,0b00001,0b10001,0b01110}, // 5
    {0b00110,0b01000,0b10000,0b11110,0b10001,0b10001,0b01110}, // 6
    {0b11111,0b00001,0b00010,0b00100,0b01000,0b01000,0b01000}, // 7
    {0b01110,0b10001,0b10001,0b01110,0b10001,0b10001,0b01110}, // 8
    {0b01110,0b10001,0b10001,0b01111,0b00001,0b00010,0b01100}, // 9
    // 0x3A-0x40  unused
    {0},{0},{0},{0},{0},{0},{0},
    // 0x41-0x5A  'A'-'Z'
    {0b01110,0b10001,0b10001,0b11111,0b10001,0b10001,0b10001}, // A
    {0b11110,0b10001,0b10001,0b11110,0b10001,0b10001,0b11110}, // B
    {0b01110,0b10001,0b10000,0b10000,0b10000,0b10001,0b01110}, // C
    {0b11100,0b10010,0b10001,0b10001,0b10001,0b10010,0b11100}, // D
    {0b11111,0b10000,0b10000,0b11110,0b10000,0b10000,0b11111}, // E
    {0b11111,0b10000,0b10000,0b11110,0b10000,0b10000,0b10000}, // F
    {0b01110,0b10001,0b10000,0b10111,0b10001,0b10001,0b01111}, // G
    {0b10001,0b10001,0b10001,0b11111,0b10001,0b10001,0b10001}, // H
    {0b01110,0b00100,0b00100,0b00100,0b00100,0b00100,0b01110}, // I
    {0b00111,0b00010,0b00010,0b00010,0b00010,0b10010,0b01100}, // J
    {0b10001,0b10010,0b10100,0b11000,0b10100,0b10010,0b10001}, // K
    {0b10000,0b10000,0b10000,0b10000,0b10000,0b10000,0b11111}, // L
    {0b10001,0b11011,0b10101,0b10101,0b10001,0b10001,0b10001}, // M
    {0b10001,0b11001,0b10101,0b10011,0b10001,0b10001,0b10001}, // N
    {0b01110,0b10001,0b10001,0b10001,0b10001,0b10001,0b01110}, // O
    {0b11110,0b10001,0b10001,0b11110,0b10000,0b10000,0b10000}, // P
    {0b01110,0b10001,0b10001,0b10001,0b10101,0b10010,0b01101}, // Q
    {0b11110,0b10001,0b10001,0b11110,0b10100,0b10010,0b10001}, // R
    {0b01111,0b10000,0b10000,0b01110,0b00001,0b00001,0b11110}, // S
    {0b11111,0b00100,0b00100,0b00100,0b00100,0b00100,0b00100}, // T
    {0b10001,0b10001,0b10001,0b10001,0b10001,0b10001,0b01110}, // U
    {0b10001,0b10001,0b10001,0b10001,0b10001,0b01010,0b00100}, // V
    {0b10001,0b10001,0b10001,0b10101,0b10101,0b11011,0b10001}, // W
    {0b10001,0b10001,0b01010,0b00100,0b01010,0b10001,0b10001}, // X
    {0b10001,0b10001,0b01010,0b00100,0b00100,0b00100,0b00100}, // Y
    {0b11111,0b00001,0b00010,0b00100,0b01000,0b10000,0b11111}, // Z
    // 0x5B-0x60  unused
    {0},{0},{0},{0},{0},{0},
    // 0x61-0x7A  'a'-'z'  (map to uppercase equivalents)
    {0b01110,0b10001,0b10001,0b11111,0b10001,0b10001,0b10001}, // a→A
    {0b11110,0b10001,0b10001,0b11110,0b10001,0b10001,0b11110}, // b→B
    {0b01110,0b10001,0b10000,0b10000,0b10000,0b10001,0b01110}, // c→C
    {0b11100,0b10010,0b10001,0b10001,0b10001,0b10010,0b11100}, // d→D
    {0b11111,0b10000,0b10000,0b11110,0b10000,0b10000,0b11111}, // e→E
    {0b11111,0b10000,0b10000,0b11110,0b10000,0b10000,0b10000}, // f→F
    {0b01110,0b10001,0b10000,0b10111,0b10001,0b10001,0b01111}, // g→G
    {0b10001,0b10001,0b10001,0b11111,0b10001,0b10001,0b10001}, // h→H
    {0b01110,0b00100,0b00100,0b00100,0b00100,0b00100,0b01110}, // i→I
    {0b00111,0b00010,0b00010,0b00010,0b00010,0b10010,0b01100}, // j→J
    {0b10001,0b10010,0b10100,0b11000,0b10100,0b10010,0b10001}, // k→K
    {0b10000,0b10000,0b10000,0b10000,0b10000,0b10000,0b11111}, // l→L
    {0b10001,0b11011,0b10101,0b10101,0b10001,0b10001,0b10001}, // m→M
    {0b10001,0b11001,0b10101,0b10011,0b10001,0b10001,0b10001}, // n→N
    {0b01110,0b10001,0b10001,0b10001,0b10001,0b10001,0b01110}, // o→O
    {0b11110,0b10001,0b10001,0b11110,0b10000,0b10000,0b10000}, // p→P
    {0b01110,0b10001,0b10001,0b10001,0b10101,0b10010,0b01101}, // q→Q
    {0b11110,0b10001,0b10001,0b11110,0b10100,0b10010,0b10001}, // r→R
    {0b01111,0b10000,0b10000,0b01110,0b00001,0b00001,0b11110}, // s→S
    {0b11111,0b00100,0b00100,0b00100,0b00100,0b00100,0b00100}, // t→T
    {0b10001,0b10001,0b10001,0b10001,0b10001,0b10001,0b01110}, // u→U
    {0b10001,0b10001,0b10001,0b10001,0b10001,0b01010,0b00100}, // v→V
    {0b10001,0b10001,0b10001,0b10101,0b10101,0b11011,0b10001}, // w→W
    {0b10001,0b10001,0b01010,0b00100,0b01010,0b10001,0b10001}, // x→X
    {0b10001,0b10001,0b01010,0b00100,0b00100,0b00100,0b00100}, // y→Y
    {0b11111,0b00001,0b00010,0b00100,0b01000,0b10000,0b11111}, // z→Z
    // 0x7B-0x7F
    {0},{0},{0},{0},{0}
};

} // namespace PixelFont


// ============================================================
// HUD Renderer
// ============================================================
class HUD {
public:
    // VAO/VBO for a unit quad [0,1]x[0,1]
    unsigned int quadVAO = 0, quadVBO = 0;
    Shader* hudShader = nullptr;

    // Screen size (updated from SCR_WIDTH/SCR_HEIGHT each frame)
    unsigned int scrW = 1280, scrH = 720;

    void init() {
        hudShader = new Shader("hud.vs", "hud.fs");

        float verts[] = {
            0.0f, 0.0f,   // bottom-left
            1.0f, 0.0f,   // bottom-right
            1.0f, 1.0f,   // top-right
            0.0f, 0.0f,
            1.0f, 1.0f,
            0.0f, 1.0f,
        };
        glGenVertexArrays(1, &quadVAO);
        glGenBuffers(1, &quadVBO);
        glBindVertexArray(quadVAO);
        glBindBuffer(GL_ARRAY_BUFFER, quadVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STATIC_DRAW);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2*sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        glBindVertexArray(0);
    }

    ~HUD() {
        delete hudShader;
        glDeleteVertexArrays(1, &quadVAO);
        glDeleteBuffers(1, &quadVBO);
    }

    // ── Pixel helpers ──────────────────────────────────────────
    // Convert pixel coords (top-left origin) to NDC
    glm::vec2 pxToNDC(float px, float py) const {
        return glm::vec2(
             2.0f * px / (float)scrW - 1.0f,
             1.0f - 2.0f * py / (float)scrH
        );
    }

    // Draw a filled rectangle in pixel space
    void drawRect(float px, float py, float pw, float ph,
                  glm::vec4 color, bool blendEnabled = true)
    {
        hudShader->use();

        glm::vec2 ndc  = pxToNDC(px, py + ph);     // bottom-left in NDC
        glm::vec2 size = glm::vec2(
            2.0f * pw / (float)scrW,
            2.0f * ph / (float)scrH
        );

        hudShader->setVec2("uPos",  ndc);
        hudShader->setVec2("uSize", size);
        hudShader->setVec4("uColor", color);

        if (blendEnabled) glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDisable(GL_DEPTH_TEST);

        glBindVertexArray(quadVAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glBindVertexArray(0);

        if (blendEnabled) glDisable(GL_BLEND);
        glEnable(GL_DEPTH_TEST);
    }

    // Draw a single pixel-font character at pixel (px,py), scale=pixel size per dot
    void drawChar(char c, float px, float py, float scale, glm::vec4 color) {
        if ((unsigned char)c >= 128) return;
        const unsigned char* glyph = PixelFont::GLYPHS[(unsigned char)c];
        for (int row = 0; row < 7; row++) {
            unsigned char bits = glyph[row];
            for (int col = 0; col < 5; col++) {
                if (bits & (0b10000 >> col)) {
                    drawRect(px + col * scale, py + row * scale,
                             scale, scale, color);
                }
            }
        }
    }

    // Draw a string starting at pixel (px, py)
    // scale = pixels per glyph-dot; spacing = gap between chars
    void drawText(const std::string& text, float px, float py,
                  float scale, glm::vec4 color)
    {
        float cx = px;
        for (char c : text) {
            if (c == ' ') { cx += 4 * scale; continue; }
            drawChar(c, cx, py, scale, color);
            cx += 6 * scale; // 5 wide + 1 gap
        }
    }

    // ── High-level HUD panels ──────────────────────────────────

    // Draw full-frame HUD (call after renderScene, before swapBuffers)
    void draw(unsigned int w, unsigned int h,
              // mission info
              const std::string& objective,
              const std::string& status,
              bool  missionComplete,
              bool  missionStarted,
              int   npcAlive, int npcTotal,
              // player info
              bool  inCar,
              int   bulletCount)
    {
        scrW = w;
        scrH = h;

        // ─── Panel background (top-left corner) ──────────────────
        float panelX = 18, panelY = 18;
        float panelW = 380, panelH = 120;
        drawRect(panelX, panelY, panelW, panelH, glm::vec4(0,0,0,0.55f));

        // ─── Objective line ───────────────────────────────────────
        glm::vec4 objColor = missionComplete
            ? glm::vec4(0.2f, 1.0f, 0.3f, 1.0f)   // green when done
            : glm::vec4(1.0f, 0.9f, 0.1f, 1.0f);  // yellow ongoing
        drawText(objective, panelX + 10, panelY + 12, 2.0f, objColor);

        // ─── Status detail ────────────────────────────────────────
        glm::vec4 stColor(0.85f, 0.85f, 0.85f, 1.0f);
        drawText(status, panelX + 10, panelY + 44, 2.0f, stColor);

        // ─── NPC counter bar ─────────────────────────────────────
        if (missionStarted && !missionComplete) {
            // label
            drawText("ENEMIES", panelX + 10, panelY + 76, 2.0f,
                     glm::vec4(1,0.3f,0.3f,1));
            // blocks: one per enemy
            float bx = panelX + 100, by = panelY + 76;
            for (int i = 0; i < npcTotal; i++) {
                glm::vec4 bc = (i < npcAlive)
                    ? glm::vec4(1,0.2f,0.2f,1)   // red = alive
                    : glm::vec4(0.3f,0.3f,0.3f,1); // grey = dead
                drawRect(bx + i * 22, by, 18, 14, bc);
            }
        }

        // ─── "MISSION COMPLETE" banner ────────────────────────────
        if (missionComplete) {
            float bw = 620, bh = 70;
            float bx = (w - bw) / 2.0f;
            float by = h / 2.0f - bh / 2.0f - 40;
            drawRect(bx, by, bw, bh, glm::vec4(0,0,0,0.72f));
            drawText("MISSION COMPLETE!", bx + 14, by + 16, 3.0f,
                     glm::vec4(0.2f,1.0f,0.3f,1));
        }

        // ─── State pills (bottom-left) ────────────────────────────
        float pillY = h - 36.0f;

        // In-car indicator
        if (inCar) {
            drawRect(18, pillY, 110, 22, glm::vec4(0.9f,0.6f,0.0f,0.85f));
            drawText("IN CAR", 24, pillY + 5, 1.8f, glm::vec4(0,0,0,1));
        }

        // Bullet count pill
        {
            char buf[32];
            std::snprintf(buf, sizeof(buf), "AMMO %d", bulletCount);
            float pw2 = 6 * 1.8f * (float)strlen(buf) + 10;
            drawRect(18 + (inCar ? 120 : 0), pillY, pw2, 22,
                     glm::vec4(0.15f,0.15f,0.15f,0.85f));
            drawText(buf, 24 + (inCar ? 120 : 0), pillY + 5, 1.8f,
                     glm::vec4(0.9f,0.9f,0.9f,1));
        }

        // ─── Cross-hair (centre of screen) ───────────────────────
        float cx2 = w / 2.0f, cy = h / 2.0f;
        float cs = 8.0f;  // cross-hair arm length
        drawRect(cx2 - cs, cy - 1, cs * 2, 2, glm::vec4(1,1,1,0.8f));
        drawRect(cx2 - 1, cy - cs, 2, cs * 2, glm::vec4(1,1,1,0.8f));
    }
};

// ── World-space mission marker (yellow spinning pillar) ──────
// Call this from renderScene() with the 3D scene shader active.
inline void drawMissionMarker(Shader& shader, glm::vec3 pos, float time,
                               glm::vec4 /*unused*/)
{
    // Spinning ring of 4 cubes + a tall vertical pillar
    float pulse = 0.6f + 0.4f * sinf(time * 3.0f);
    glm::vec3 col(1.0f * pulse, 0.85f * pulse, 0.0f); // yellow-gold

    // Vertical pillar (beacon)
    glm::mat4 m = buildModelMatrix(pos + glm::vec3(0, 4, 0),
                                   glm::vec3(0.4f, 8.0f, 0.4f));
    drawCube(shader, m, col);

    // Spinning outer cubes
    for (int i = 0; i < 4; i++) {
        float angle = time * 90.0f + i * 90.0f; // degrees
        float rad   = glm::radians(angle);
        float cx    = pos.x + 2.0f * cosf(rad);
        float cz    = pos.z + 2.0f * sinf(rad);
        glm::mat4 mc = buildModelMatrix(
            glm::vec3(cx, pos.y + 1.0f, cz),
            glm::vec3(0.5f, 0.5f, 0.5f)
        );
        drawCube(shader, mc, col);
    }

    // Ground ring (4 corners)
    glm::vec3 ringCol(1.0f, 0.5f, 0.0f);
    for (int i = 0; i < 4; i++) {
        float rad2 = glm::radians(i * 90.0f + 45.0f);
        glm::mat4 mr = buildModelMatrix(
            glm::vec3(pos.x + 3.0f * cosf(rad2),
                      pos.y + 0.1f,
                      pos.z + 3.0f * sinf(rad2)),
            glm::vec3(0.3f, 0.3f, 0.3f)
        );
        drawCube(shader, mr, ringCol);
    }
}

#endif // HUD_H
