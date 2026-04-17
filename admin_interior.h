#ifndef ADMIN_INTERIOR_H
#define ADMIN_INTERIOR_H

#include "interior_helpers.h"
#include "shader.h"
#include <glm/glm.hpp>

// ---------------------------------------------------------------------------
// Thin wrapper so call-sites can say adminBox(...) without the full prefix.
// ---------------------------------------------------------------------------
inline void adminBox(Shader& shader, const glm::vec3& pos, const glm::vec3& half,
                     const glm::vec3& color, float sh = 32.0f) {
    intDrawColoredBox(shader, pos, half, color, sh);
}

// ---------------------------------------------------------------------------
// Helper: offset a wall centre by half-thickness so the face is flush with
// the logical boundary rather than straddling it.
//   axis      0 = X-normal wall (thick along X)
//             1 = Z-normal wall (thick along Z)
//   direction +1 = move in positive axis direction, -1 = negative
// ---------------------------------------------------------------------------
inline glm::vec3 safeWallOffset(glm::vec3 pos, float thickness, int axis, int direction) {
    const float s = (direction >= 0 ? 1.0f : -1.0f) * (thickness * 0.5f);
    if (axis == 0) pos.x += s;
    else            pos.z += s;
    return pos;
}

// Forward declarations
void drawTable     (Shader& shader, glm::vec3 pos);
void drawChair     (Shader& shader, glm::vec3 pos);
void drawReception (Shader& shader, glm::vec3 pos);
void drawSeatRow   (Shader& shader, glm::vec3 base);
void drawWashroom  (Shader& shader, glm::vec3 base);

// ===========================================================================
// drawAdminInterior
//
// Exterior shell (drawAdminBuilding, base = adminPos = (0,0,-40)):
//   bodyW = 16,  bodyD = 14,  bodyH = 8,  wallT_ext = 0.45
//   Shell local X span: [-8, +8]   (half = 8.0)
//   Shell local Z span: [-7, +7]   (half = 7.0)
//   Shell height      : 8.0
//
// Wall-join convention:
//   SIDE walls (left/right) run the FULL room depth.
//   BACK wall fits BETWEEN the two side walls (shorter).
//   FRONT wall segments also fit between the side walls.
//   This avoids any box-to-box overlap at corners.
//
// Interior wall thickness: wallT = 0.26
// ===========================================================================
void drawAdminInterior(Shader& shader, glm::vec3 base) {
    const int tm = 1;

    // ---- Exterior shell dimensions (must match buildings.h exactly) --------
    const float extHalfX  = 8.0f;        // bodyW/2
    const float extHalfZ  = 7.0f;        // bodyD/2
    const float extH      = 8.0f;        // bodyH
    const float extWallT  = 0.45f;       // exterior wall thickness

    // ---- Interior skin parameters ------------------------------------------
    const float gap   = 0.15f;           // clearance from exterior inner face
    const float wallT = 0.26f;           // interior wall thickness
    const float halfT = wallT * 0.5f;    // = 0.13

    // Interior outer face positions
    const float iHX = extHalfX - extWallT - gap;   // ≈ 7.40
    const float iHZ = extHalfZ - extWallT - gap;   // ≈ 6.40

    // Wall height
    const float wallH    = extH - 0.25f;           // ≈ 7.75
    const float halfWH   = wallH * 0.5f;

    const glm::vec3 o = base;

    const glm::vec3 floorTint(0.62f, 0.60f, 0.56f);
    const glm::vec3 ceilCol  (0.90f, 0.88f, 0.82f);
    const glm::vec3 wallCol  (0.85f, 0.83f, 0.78f);

    // ------------------------------------------------------------------
    // FLOOR
    // ------------------------------------------------------------------
    intDrawTexturedFloor(shader,
                         o + glm::vec3(0.0f, 0.07f, 0.0f),
                         iHX, iHZ,
                         g_sceneTex.wall, glm::vec2(iHX * 0.18f, iHZ * 0.18f), tm);

    // ------------------------------------------------------------------
    // CEILING
    // ------------------------------------------------------------------
    intDrawColoredBox(shader,
                      o + glm::vec3(0.0f, extH - 0.15f, 0.0f),
                      glm::vec3(iHX, 0.12f, iHZ),
                      ceilCol, 10.0f);

    // ------------------------------------------------------------------
    // LEFT WALL  (–X face, normal = +X)
    // Runs FULL depth — halfW_along = iHZ (covers back-to-front).
    // Outer face at X = -iHX, centre at X = -iHX + halfT.
    // ------------------------------------------------------------------
    intDrawWallTextured(shader,
                        safeWallOffset(o + glm::vec3(-iHX, halfWH, 0.0f), wallT, 0, +1),
                        iHZ, halfWH, halfT, 0,
                        g_sceneTex.wall, glm::vec2(2.0f, 1.5f), tm);

    // ------------------------------------------------------------------
    // RIGHT WALL  (+X face, normal = –X)
    // Runs FULL depth — halfW_along = iHZ.
    // Outer face at X = +iHX, centre at X = +iHX - halfT.
    // ------------------------------------------------------------------
    intDrawWallTextured(shader,
                        safeWallOffset(o + glm::vec3(iHX, halfWH, 0.0f), wallT, 0, -1),
                        iHZ, halfWH, halfT, 0,
                        g_sceneTex.wall, glm::vec2(2.0f, 1.5f), tm);

    // ------------------------------------------------------------------
    // BACK WALL  (–Z face, normal = +Z)
    // Fits BETWEEN side walls — halfW_along = iHX - wallT.
    // Left side wall inner face at X = -iHX + wallT = -7.14.
    // Back wall X span: [-(iHX-wallT), +(iHX-wallT)] = [-7.14, +7.14].
    // No overlap at corners.
    // ------------------------------------------------------------------
    intDrawWallTextured(shader,
                        safeWallOffset(o + glm::vec3(0.0f, halfWH, -iHZ), wallT, 1, +1),
                        iHX - wallT, halfWH, halfT, 1,
                        g_sceneTex.wall, glm::vec2(2.5f, 1.5f), tm);

    // ------------------------------------------------------------------
    // FRONT WALL  (+Z face) – split left/right around the entrance gap.
    // Also fits between side walls (inner face at ±(iHX - wallT)).
    // ------------------------------------------------------------------
    const float entryHalfX = 1.75f;
    const float frontInner = iHX - wallT;    // = 7.14 usable half-span
    const float segHalfW   = (frontInner - entryHalfX) * 0.5f;
    const float segCentX   = entryHalfX + segHalfW;

    // Left door-side segment
    adminBox(shader,
             safeWallOffset(o + glm::vec3(-segCentX, halfWH, iHZ), wallT, 1, -1),
             glm::vec3(segHalfW - 0.02f, halfWH, halfT),
             wallCol, 12.0f);

    // Right door-side segment
    adminBox(shader,
             safeWallOffset(o + glm::vec3(segCentX, halfWH, iHZ), wallT, 1, -1),
             glm::vec3(segHalfW - 0.02f, halfWH, halfT),
             wallCol, 12.0f);

    // ------------------------------------------------------------------
    // LOW DIVIDER – partial-height room separator
    // ------------------------------------------------------------------
    adminBox(shader,
             o + glm::vec3(-2.8f, 1.10f, -1.0f),
             glm::vec3(1.8f, 1.10f, 0.12f),
             glm::vec3(0.78f, 0.74f, 0.68f), 12.0f);

    // ------------------------------------------------------------------
    // FURNITURE
    // ------------------------------------------------------------------
    drawReception(shader, o + glm::vec3( 4.8f, 0.0f,  3.5f));
    drawSeatRow  (shader, o + glm::vec3(-5.8f, 0.0f,  0.0f));
    drawSeatRow  (shader, o + glm::vec3(-5.8f, 0.0f, -2.8f));

    drawExecutiveDesk (shader, o + glm::vec3(-4.8f, 0.0f, -4.2f), 1.3f, 0.65f);
    drawOfficeChair   (shader, o + glm::vec3(-4.8f, 0.0f, -3.0f), glm::vec3(0.22f, 0.28f, 0.42f));
    drawExecutiveDesk (shader, o + glm::vec3(-4.8f, 0.0f,  1.2f), 1.2f, 0.60f);
    drawOfficeChair   (shader, o + glm::vec3(-4.8f, 0.0f,  2.3f), glm::vec3(0.28f, 0.22f, 0.36f));

    // Clock on back wall
    glm::mat4 clk = buildModelMatrix(o + glm::vec3(5.5f, 5.0f, -iHZ + 0.4f),
                                     glm::vec3(0.88f, 0.88f, 0.06f));
    drawTexturedCube(shader, clk, glm::vec3(1.0f), tm, g_sceneTex.clock, glm::vec2(1.0f, 1.0f));

    // AC units
    drawSimpleACUnit(shader, o + glm::vec3(-5.8f, 6.2f,  2.0f));
    drawSimpleACUnit(shader, o + glm::vec3( 5.8f, 6.2f, -2.0f));

    // Washroom in back-right corner
    drawWashroom(shader, o + glm::vec3(5.0f, 0.0f, -4.2f));
}

// ===========================================================================
// Furniture helpers
// ===========================================================================
void drawTable(Shader& shader, glm::vec3 pos) {
    intDrawTexturedBox(shader,
                       pos + glm::vec3(0.0f, 0.35f, 0.0f),
                       glm::vec3(1.0f, 0.1f, 0.5f),
                       g_sceneTex.wood, glm::vec2(1.0f, 0.6f), 1);
}

void drawChair(Shader& shader, glm::vec3 pos) {
    drawOfficeChair(shader, pos, glm::vec3(0.24f, 0.26f, 0.32f));
}

void drawReception(Shader& shader, glm::vec3 pos) {
    intDrawTexturedBox(shader,
                       pos + glm::vec3(0.0f, 0.5f, 0.0f),
                       glm::vec3(2.0f, 0.5f, 0.65f),
                       g_sceneTex.wood, glm::vec2(1.2f, 0.5f), 1);
    adminBox(shader,
             pos + glm::vec3(0.0f, 1.35f, -0.55f),
             glm::vec3(2.0f, 0.9f, 0.10f),
             glm::vec3(0.48f, 0.30f, 0.16f), 34.0f);
}

void drawSeatRow(Shader& shader, glm::vec3 base) {
    for (int i = 0; i < 4; i++) {
        glm::vec3 p = base + glm::vec3(i * 1.55f, 0.0f, 0.0f);
        adminBox(shader, p + glm::vec3(0.0f, 0.25f,  0.0f),  glm::vec3(0.50f, 0.25f, 0.48f), glm::vec3(0.24f, 0.28f, 0.34f), 30.0f);
        adminBox(shader, p + glm::vec3(0.0f, 0.85f, -0.32f), glm::vec3(0.50f, 0.60f, 0.10f), glm::vec3(0.24f, 0.28f, 0.34f), 30.0f);
    }
}

// ===========================================================================
// drawWashroom
//
// Wall-join convention (same as admin room):
//   Side walls (left/right) run FULL depth.
//   Back wall fits BETWEEN them. Front segments also fit between them.
// ===========================================================================
void drawWashroom(Shader& shader, glm::vec3 base) {
    const int   tm    = 1;
    const float wallT = 0.20f;
    const float halfT = wallT * 0.5f;    // = 0.10
    const float inset = 0.06f;           // walls sit slightly inside room boundary

    const float halfW = 1.5f;    // room half-width  (X)
    const float halfD = 1.2f;    // room half-depth  (Z)
    const float halfH = 1.6f;    // half-height → walls 3.2 tall

    // -- Floor --
    intDrawTexturedFloor(shader,
                         base + glm::vec3(0.0f, 0.07f, 0.0f),
                         halfW, halfD,
                         g_sceneTex.washroomTile, glm::vec2(2.0f, 2.0f), tm);

    // -- Left wall  (–X) — runs FULL depth --
    intDrawWallTextured(shader,
                        safeWallOffset(base + glm::vec3(-halfW + inset, halfH, 0.0f), wallT, 0, +1),
                        halfD - inset, halfH, halfT, 0,
                        g_sceneTex.washroomTile, glm::vec2(1.4f, 1.2f), tm);

    // -- Right wall  (+X) — runs FULL depth --
    intDrawWallTextured(shader,
                        safeWallOffset(base + glm::vec3(halfW - inset, halfH, 0.0f), wallT, 0, -1),
                        halfD - inset, halfH, halfT, 0,
                        g_sceneTex.washroomTile, glm::vec2(1.4f, 1.2f), tm);

    // -- Back wall  (–Z) — fits BETWEEN side walls --
    // Side wall inner faces at X = ±(halfW - inset - wallT) from base
    const float backHalfW = halfW - inset - wallT;
    intDrawWallTextured(shader,
                        safeWallOffset(base + glm::vec3(0.0f, halfH, -halfD + inset), wallT, 1, +1),
                        backHalfW, halfH, halfT, 1,
                        g_sceneTex.washroomTile, glm::vec2(1.8f, 1.2f), tm);

    // -- Front wall  (+Z) split around doorway — fits BETWEEN side walls --
    const float openingHalf   = 0.45f;
    const float frontUsableW  = backHalfW;   // same span as back wall
    const float frontSegHalfW = (frontUsableW - openingHalf) * 0.5f;
    const float frontSegCentX = openingHalf + frontSegHalfW;

    adminBox(shader,
             safeWallOffset(base + glm::vec3(-frontSegCentX, halfH, halfD - inset), wallT, 1, -1),
             glm::vec3(frontSegHalfW - 0.02f, halfH, halfT),
             glm::vec3(0.82f, 0.80f, 0.76f));

    adminBox(shader,
             safeWallOffset(base + glm::vec3(frontSegCentX, halfH, halfD - inset), wallT, 1, -1),
             glm::vec3(frontSegHalfW - 0.02f, halfH, halfT),
             glm::vec3(0.82f, 0.80f, 0.76f));

    // -- Fixtures --
    adminBox(shader,
             base + glm::vec3(-0.80f, 0.45f, -0.75f),
             glm::vec3(0.28f, 0.22f, 0.18f),
             glm::vec3(0.88f, 0.88f, 0.86f));

    adminBox(shader,
             base + glm::vec3(0.80f, 0.25f, -0.75f),
             glm::vec3(0.28f, 0.25f, 0.38f),
             glm::vec3(0.90f, 0.90f, 0.88f));
}

#endif
