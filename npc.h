
#ifndef NPC_H
#define NPC_H

// ============================================================
// Interactive NPC System
// - Same cube-based hierarchical human model as Player
// - Simple back-and-forth patrol
// - Has health (3 hits to kill)
// - Death: NPC falls sideways (90Â° rotation animation)
// - Bullet hit detection handled in main.cpp update loop
// - animation.h passive pedestrians are NOT touched
// ============================================================

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>
#include <string>
#include <iostream>
#include "shader.h"
#include "draw_utils.h"

class NPC {
public:
    // ---- World state ----
    glm::vec3 position;       // feet on ground
    float     yaw;            // facing direction (degrees)
    float     speed;

    // ---- patrol ----
    glm::vec3 startPos;
    float     patrolDist;     // half-distance from start
    float     moveDir;        // +1 or -1 along patrol axis

    // ---- health / state ----
    int       health;         // starts at 100
    bool      alive;
    float     animTime;       // walk-cycle accumulator

    // ---- death animation ----
    float     deathAngle;     // 0 â†’ 90 as NPC falls
    float     deathTimer;     // counts up after death

    // ---- colors (unique per NPC, set in constructor) ----
    glm::vec3 colSkin;
    glm::vec3 colShirt;
    glm::vec3 colPants;
    glm::vec3 colShoes;
    glm::vec3 colHair;

    // ---- label for console messages ----
    std::string name;

    NPC(glm::vec3 pos, float initYaw, float patrolHalfDist,
        glm::vec3 shirt, glm::vec3 pants, std::string npcName = "NPC")
        : position(pos)
        , yaw(initYaw)
        , speed(2.5f)
        , startPos(pos)
        , patrolDist(patrolHalfDist)
        , moveDir(1.0f)
        , health(100)
        , alive(true)
        , animTime(0.0f)
        , deathAngle(0.0f)
        , deathTimer(0.0f)
        , colSkin(0.92f, 0.75f, 0.58f)
        , colShirt(shirt)
        , colPants(pants)
        , colShoes(0.12f, 0.08f, 0.05f)
        , colHair(0.15f, 0.10f, 0.06f)
        , name(npcName)
    {}

    // ---- Take a bullet hit ----
    void takeDamage(int dmg = 34) {
        if (!alive) return;
        health -= dmg;
        std::cout << "[NPC] " << name << " hit! HP: " << health << "\n";
        if (health <= 0) {
            alive = false;
            health = 0;
            std::cout << "[NPC] " << name << " is down!\n";
        }
    }

    // ---- Update every frame ----
    void update(float dt) {
        if (!alive) {
            // Death fall animation: rotate to 90Â° over 0.4s
            if (deathAngle < 90.0f) {
                deathAngle += 225.0f * dt; // reaches 90 in ~0.4s
                if (deathAngle > 90.0f) deathAngle = 90.0f;
            }
            return;
        }

        // Patrol: move along Z relative to startPos
        float traveled = (position.z - startPos.z) * moveDir;
        if (traveled >= patrolDist) {
            moveDir = -moveDir;
            yaw += 180.0f; // turn around
        }

        float rad = glm::radians(yaw);
        glm::vec3 dir(cos(rad), 0.0f, sin(rad));
        position += dir * speed * dt;

        animTime += dt * 5.5f;
    }

    // ---- Distance-based collision (primary, most forgiving) ----
    // Returns true if bullet point is within hitRadius of NPC centre (at 1.0m height)
    bool hitTestDistance(glm::vec3 point, float hitRadius = 0.9f) const {
        glm::vec3 centre = position + glm::vec3(0.0f, 1.0f, 0.0f);
        float dist = glm::length(point - centre);
        return dist < hitRadius;
    }

    // ---- AABB fallback collision ----
    // NPC bounding box: ~0.8 wide, 2.2 tall, 0.8 deep
    bool hitTest(glm::vec3 point) const {
        float dx = fabsf(point.x - position.x);
        float dy = point.y - position.y;
        float dz = fabsf(point.z - position.z);
        return dx < 0.8f && dy > -0.2f && dy < 2.4f && dz < 0.8f;
    }

    // ---- Reset for mission respawn ----
    void reset(glm::vec3 newPos, float newYaw) {
        position   = newPos;
        startPos   = newPos;
        yaw        = newYaw;
        health     = 100;
        alive      = true;
        animTime   = 0.0f;
        deathAngle = 0.0f;
        deathTimer = 0.0f;
        moveDir    = 1.0f;
    }

    // ---- Draw: hierarchical cube human ----
    void draw(Shader& shader) const {
        // Walking animation angles
        float legSwing = (alive && speed > 0.0f) ? 28.0f * sinf(animTime)          : 0.0f;
        float armSwing = (alive && speed > 0.0f) ? 22.0f * sinf(animTime + 3.14f)  : 0.0f;
        float bodyBob  = (alive && speed > 0.0f) ? 0.03f * sinf(animTime * 2.0f)   : 0.0f;

        // Root transform
        glm::mat4 root = glm::mat4(1.0f);
        root = glm::translate(root, position + glm::vec3(0.0f, bodyBob, 0.0f));

        if (!alive) {
            // Falling sideways: rotate around local Z axis toward ground
            root = glm::rotate(root, glm::radians(deathAngle), glm::vec3(0.0f, 0.0f, 1.0f));
            // Also shift down so the fallen body stays near ground
            root = glm::translate(root, glm::vec3(0.0f, -1.0f * (deathAngle / 90.0f), 0.0f));
        }

        root = glm::rotate(root, glm::radians(yaw - 90.0f), glm::vec3(0, 1, 0));

        // Dimensions (same as Player) 
        const float legW  = 0.22f, legD = 0.22f;
        const float thighH = 0.50f, shinH = 0.50f;
        const float torsoW = 0.55f, torsoH = 0.60f, torsoD = 0.28f;
        const float headSz = 0.38f;
        const float armW  = 0.18f, armH = 0.55f, armD = 0.18f;
        const float shoeH = 0.12f;
        float       legSep = 0.14f;

        auto part = [&](glm::mat4 local, glm::vec3 scale, glm::vec3 color) {
            glm::mat4 m = glm::scale(local, scale);
            drawCube(shader, m, color);
        };

        // HEAD
        {
            glm::mat4 m = glm::translate(root, glm::vec3(0.0f, 1.90f, 0.0f));
            part(m, glm::vec3(headSz), colSkin);
        }
        // Hair
        {
            glm::mat4 m = glm::translate(root, glm::vec3(0.0f, 2.10f, 0.0f));
            part(m, glm::vec3(headSz + 0.02f, 0.10f, headSz + 0.02f), colHair);
        }

        //TORSO 
        {
            glm::mat4 m = glm::translate(root, glm::vec3(0.0f, 1.50f, 0.0f));
            part(m, glm::vec3(torsoW, torsoH, torsoD), colShirt);
        }

        //  LEFT ARM 
        {
            float sX = torsoW / 2.0f + armW / 2.0f + 0.01f;
            glm::mat4 shoulder = glm::translate(root, glm::vec3(sX, 1.75f, 0.0f));
            shoulder = glm::rotate(shoulder, glm::radians(armSwing), glm::vec3(1, 0, 0));

            glm::mat4 mArm = glm::translate(shoulder, glm::vec3(0.0f, -armH/2.0f, 0.0f));
            part(mArm, glm::vec3(armW, armH, armD), colShirt);

            glm::mat4 elbow = glm::translate(shoulder, glm::vec3(0.0f, -armH, 0.0f));
            elbow = glm::rotate(elbow, glm::radians(-fabsf(armSwing)*0.5f), glm::vec3(1,0,0));
            glm::mat4 mFore = glm::translate(elbow, glm::vec3(0.0f, -armH/2.0f*0.8f, 0.0f));
            part(mFore, glm::vec3(armW*0.9f, armH*0.8f, armD*0.9f), colSkin);
        }

        // RIGHT ARM 
        {
            float sX = -(torsoW / 2.0f + armW / 2.0f + 0.01f);
            glm::mat4 shoulder = glm::translate(root, glm::vec3(sX, 1.75f, 0.0f));
            shoulder = glm::rotate(shoulder, glm::radians(-armSwing), glm::vec3(1, 0, 0));

            glm::mat4 mArm = glm::translate(shoulder, glm::vec3(0.0f, -armH/2.0f, 0.0f));
            part(mArm, glm::vec3(armW, armH, armD), colShirt);

            glm::mat4 elbow = glm::translate(shoulder, glm::vec3(0.0f, -armH, 0.0f));
            elbow = glm::rotate(elbow, glm::radians(-fabsf(armSwing)*0.5f), glm::vec3(1,0,0));
            glm::mat4 mFore = glm::translate(elbow, glm::vec3(0.0f, -armH/2.0f*0.8f, 0.0f));
            part(mFore, glm::vec3(armW*0.9f, armH*0.8f, armD*0.9f), colSkin);
        }

        // LEFT LEG 
        {
            glm::mat4 hip = glm::translate(root, glm::vec3(legSep, 1.20f, 0.0f));
            hip = glm::rotate(hip, glm::radians(legSwing), glm::vec3(1, 0, 0));

            glm::mat4 mThigh = glm::translate(hip, glm::vec3(0.0f, -thighH/2.0f, 0.0f));
            part(mThigh, glm::vec3(legW, thighH, legD), colPants);

            glm::mat4 knee = glm::translate(hip, glm::vec3(0.0f, -thighH, 0.0f));
            knee = glm::rotate(knee, glm::radians(-fabsf(legSwing)*0.6f), glm::vec3(1,0,0));

            glm::mat4 mShin = glm::translate(knee, glm::vec3(0.0f, -shinH/2.0f, 0.0f));
            part(mShin, glm::vec3(legW, shinH, legD), colPants);

            glm::mat4 mShoe = glm::translate(knee, glm::vec3(0.0f, -shinH-shoeH/2.0f, 0.03f));
            part(mShoe, glm::vec3(legW+0.04f, shoeH, legD+0.08f), colShoes);
        }

        //  RIGHT LEG 
        {
            glm::mat4 hip = glm::translate(root, glm::vec3(-legSep, 1.20f, 0.0f));
            hip = glm::rotate(hip, glm::radians(-legSwing), glm::vec3(1, 0, 0));

            glm::mat4 mThigh = glm::translate(hip, glm::vec3(0.0f, -thighH/2.0f, 0.0f));
            part(mThigh, glm::vec3(legW, thighH, legD), colPants);

            glm::mat4 knee = glm::translate(hip, glm::vec3(0.0f, -thighH, 0.0f));
            knee = glm::rotate(knee, glm::radians(-fabsf(legSwing)*0.6f), glm::vec3(1,0,0));

            glm::mat4 mShin = glm::translate(knee, glm::vec3(0.0f, -shinH/2.0f, 0.0f));
            part(mShin, glm::vec3(legW, shinH, legD), colPants);

            glm::mat4 mShoe = glm::translate(knee, glm::vec3(0.0f, -shinH-shoeH/2.0f, 0.03f));
            part(mShoe, glm::vec3(legW+0.04f, shoeH, legD+0.08f), colShoes);
        }
    }
};

// ---- Factory: create a set of interactive NPCs ----
inline std::vector<NPC> initNPCs() {
    std::vector<NPC> npcs;

    // NPC 1 green shirt, patrols near gate
    npcs.emplace_back(
        glm::vec3(5.0f,  0.0f, 55.0f), 0.0f, 8.0f,
        glm::vec3(0.15f, 0.55f, 0.20f), glm::vec3(0.20f, 0.18f, 0.35f),
        "Guard-A"
    );

    // NPC 2 orange shirt, patrols near CSE building
    npcs.emplace_back(
        glm::vec3(-30.0f, 0.0f, -15.0f), 90.0f, 10.0f,
        glm::vec3(0.85f, 0.40f, 0.05f), glm::vec3(0.10f, 0.10f, 0.25f),
        "Passer-B"
    );

    // NPC 3 purple shirt, near pond
    npcs.emplace_back(
        glm::vec3(20.0f, 0.0f, -30.0f), 180.0f, 7.0f,
        glm::vec3(0.55f, 0.10f, 0.65f), glm::vec3(0.22f, 0.22f, 0.22f),
        "Student-C"
    );

    // NPC 4 yellow shirt, near road
    npcs.emplace_back(
        glm::vec3(-10.0f, 0.0f, 30.0f), 270.0f, 12.0f,
        glm::vec3(0.90f, 0.80f, 0.10f), glm::vec3(0.12f, 0.12f, 0.30f),
        "Vendor-D"
    );

    // NPC 5  white shirt
    npcs.emplace_back(
        glm::vec3(45.0f,  0.0f, 20.0f), 45.0f, 9.0f,
        glm::vec3(0.90f, 0.90f, 0.90f), glm::vec3(0.08f, 0.15f, 0.45f),
        "Prof-E"
    );

    return npcs;
}

#endif // NPC_H
