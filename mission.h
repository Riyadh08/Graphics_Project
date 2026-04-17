
#ifndef MISSION_H
#define MISSION_H

// ============================================================
// Mission System
//
// Mission flow:
//   PHASE 0 – IDLE        : Normal play, no mission active
//   PHASE 1 – GO_TO_CAR   : Walk to the highlighted car
//   PHASE 2 – DRIVE_TO_LOC: Enter car, drive to marker zone
//   PHASE 3 – ELIMINATE   : Shoot all spawned enemy NPCs
//   PHASE 4 – COMPLETE    : All enemies down → mission won
//
// The system spawns its own enemy NPCs (separate from the
// ambient interactive NPCs already in the world).
// ============================================================

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <vector>
#include <string>
#include <iostream>
#include "npc.h"

// ---- Mission phases ----
enum MissionPhase {
    MISSION_IDLE     = 0,
    MISSION_GET_CAR  = 1,   // walk toward mission car
    MISSION_DRIVE    = 2,   // drive to location
    MISSION_FIGHT    = 3,   // eliminate enemies
    MISSION_COMPLETE = 4
};

// ---- A single-mission definition ----
struct MissionDef {
    std::string  title;
    glm::vec3    carSpawnPos;       // where the mission car sits
    glm::vec3    driveTarget;       // zone player must reach in car
    float        driveRadius;       // how close = "arrived"
    std::vector<glm::vec3> enemyPositions;
};

class MissionSystem {
public:
    MissionPhase phase      = MISSION_IDLE;
    float        phaseTimer = 0.0f;     // time spent in current phase
    float        completeTimer = 0.0f;  // how long to show banner

    // Enemies spawned by the mission (separate pool)
    std::vector<NPC> enemies;
    int totalEnemies = 0;

    // Which mission (index into missions[])
    int  missionIdx = 0;

    // Preset missions
    std::vector<MissionDef> missions;

    // ---- HUD strings (updated each frame) ----
    std::string objectiveLine;
    std::string statusLine;

    MissionSystem() {
        _buildMissions();
        objectiveLine = "PRESS N TO START MISSION";
        statusLine    = "EXPLORE THE CAMPUS";
    }

    // ---- Called by key_callback on GLFW_KEY_N ----
    void startMission(int idx = 0) {
        if (phase != MISSION_IDLE && phase != MISSION_COMPLETE) return;

        missionIdx  = idx % (int)missions.size();
        enemies.clear();
        phase       = MISSION_GET_CAR;
        phaseTimer  = 0.0f;
        completeTimer = 0.0f;
        _printPhase();
    }

    void skipToFight() {
        if (phase == MISSION_DRIVE) {
            _spawnEnemies();
            phase = MISSION_FIGHT;
            _printPhase();
        }
    }

    void abortMission() {
        enemies.clear();
        totalEnemies = 0;
        phase = MISSION_IDLE;
        phaseTimer = 0.0f;
        completeTimer = 0.0f;
        objectiveLine = "PRESS N TO START MISSION";
        statusLine = "EXPLORE THE CAMPUS";
    }

    // ---- Main update (call once per frame) ----
    // playerPos   : player or car position
    // inCar       : whether player is currently driving
    // carPos      : current driven car position (if inCar)
    void update(float dt,
                glm::vec3 playerPos,
                bool inCar,
                glm::vec3 carPos)
    {
        phaseTimer += dt;

        const MissionDef& m = missions[missionIdx];

        switch (phase) {

        // ── Phase 1: tell player to get in the mission car ──────
        case MISSION_GET_CAR: {
            objectiveLine = "GET IN THE CAR";
            float dist = glm::length(playerPos - m.carSpawnPos);
            char buf[64];
            std::snprintf(buf, sizeof(buf), "WALK TO MARKER  %.0fm", dist);
            statusLine = buf;

            if (inCar) {
                // Player entered any car, advance to drive phase
                phase = MISSION_DRIVE;
                _printPhase();
            }
            break;
        }

        // ── Phase 2: drive to location ──────────────────────────
        case MISSION_DRIVE: {
            objectiveLine = "DRIVE TO LOCATION";
            glm::vec3 ref = inCar ? carPos : playerPos;
            float dist = glm::length(glm::vec2(ref.x, ref.z) -
                                     glm::vec2(m.driveTarget.x, m.driveTarget.z));
            char buf[64];
            std::snprintf(buf, sizeof(buf), "REACH MARKER  %.0fm", dist);
            statusLine = buf;

            if (dist < m.driveRadius) {
                _spawnEnemies();
                phase = MISSION_FIGHT;
                _printPhase();
            }
            break;
        }

        // ── Phase 3: eliminate all enemies ──────────────────────
        case MISSION_FIGHT: {
            objectiveLine = "ELIMINATE ALL ENEMIES";
            int alive = aliveEnemyCount();
            char buf[64];
            std::snprintf(buf, sizeof(buf), "ENEMIES LEFT: %d / %d",
                          alive, totalEnemies);
            statusLine = buf;

            // Update enemy AI
            for (auto& e : enemies) e.update(dt);

            if (alive == 0 && totalEnemies > 0) {
                phase = MISSION_COMPLETE;
                completeTimer = 0.0f;
                _printPhase();
            }
            break;
        }

        // ── Phase 4: complete ─────────────────────────────────
        case MISSION_COMPLETE: {
            objectiveLine = "MISSION COMPLETE!";
            statusLine    = "PRESS N FOR NEXT MISSION";
            completeTimer += dt;
            // Auto-idle after 8 seconds
            if (completeTimer > 8.0f) {
                phase = MISSION_IDLE;
                missionIdx = (missionIdx + 1) % (int)missions.size();
                objectiveLine = "PRESS N TO START MISSION";
                statusLine    = "EXPLORE THE CAMPUS";
            }
            break;
        }

        default: break;
        }
    }

    // ---- Bullet hits enemy NPCs (call from collision loop) ----
    // Returns true if a hit was registered
    bool checkBulletHit(glm::vec3 bulletPos, bool* killedNow = nullptr) {
        if (killedNow) *killedNow = false;
        for (auto& e : enemies) {
            if (!e.alive) continue;
            if (e.hitTestDistance(bulletPos) || e.hitTest(bulletPos)) {
                bool wasAlive = e.alive;
                e.takeDamage(34);
                if (killedNow && wasAlive && !e.alive) *killedNow = true;
                return true;
            }
        }
        return false;
    }

    int aliveEnemyCount() const {
        int n = 0;
        for (auto& e : enemies) if (e.alive) n++;
        return n;
    }

    // ---- Getters for HUD ----
    bool isStarted()  const { return phase != MISSION_IDLE; }
    bool isComplete() const { return phase == MISSION_COMPLETE; }
    bool isFight()    const { return phase == MISSION_FIGHT; }

    // World-space marker position for the current phase
    glm::vec3 markerPos() const {
        const MissionDef& m = missions[missionIdx];
        switch (phase) {
            case MISSION_GET_CAR: return m.carSpawnPos;
            case MISSION_DRIVE:   return m.driveTarget;
            default:              return glm::vec3(9999);
        }
    }

    bool showMarker() const {
        return phase == MISSION_GET_CAR || phase == MISSION_DRIVE;
    }

    // ---- Draw enemies ----
    void drawEnemies(Shader& shader) const {
        for (auto& e : enemies) e.draw(shader);
    }

private:
    void _buildMissions() {
        // ── Mission 0: Campus Gate Brawl ────────────────────────
        {
            MissionDef md;
            md.title       = "Campus Gate Brawl";
            md.carSpawnPos = glm::vec3(10.0f, 0.0f, 15.0f); // near red car
            md.driveTarget = glm::vec3(-5.0f, 0.0f, 58.0f); // near south gate
            md.driveRadius = 12.0f;
            md.enemyPositions = {
                glm::vec3(-8.0f,  0.0f, 62.0f),
                glm::vec3( 0.0f,  0.0f, 60.0f),
                glm::vec3( 8.0f,  0.0f, 63.0f),
                glm::vec3(-4.0f,  0.0f, 55.0f),
            };
            missions.push_back(md);
        }

        // ── Mission 1: Pond Ambush ───────────────────────────────
        {
            MissionDef md;
            md.title       = "Pond Ambush";
            md.carSpawnPos = glm::vec3(-20.0f, 0.0f, 5.0f);  // blue car
            md.driveTarget = glm::vec3(25.0f,  0.0f, -35.0f); // pond area
            md.driveRadius = 14.0f;
            md.enemyPositions = {
                glm::vec3(22.0f,  0.0f, -28.0f),
                glm::vec3(28.0f,  0.0f, -32.0f),
                glm::vec3(18.0f,  0.0f, -38.0f),
            };
            missions.push_back(md);
        }

        // ── Mission 2: CSE Showdown ─────────────────────────────
        {
            MissionDef md;
            md.title       = "CSE Showdown";
            md.carSpawnPos = glm::vec3(30.0f, 0.0f, -10.0f); // green car
            md.driveTarget = glm::vec3(-40.0f, 0.0f, -20.0f);
            md.driveRadius = 15.0f;
            md.enemyPositions = {
                glm::vec3(-38.0f, 0.0f, -18.0f),
                glm::vec3(-42.0f, 0.0f, -22.0f),
                glm::vec3(-35.0f, 0.0f, -25.0f),
                glm::vec3(-44.0f, 0.0f, -15.0f),
                glm::vec3(-40.0f, 0.0f, -10.0f),
            };
            missions.push_back(md);
        }
    }

    void _spawnEnemies() {
        enemies.clear();
        const MissionDef& m = missions[missionIdx];

        // Enemy colours: red shirt + dark pants
        glm::vec3 shirt(0.75f, 0.08f, 0.08f);
        glm::vec3 pants(0.12f, 0.12f, 0.12f);

        int idx = 0;
        for (auto& ep : m.enemyPositions) {
            std::string nm = "Enemy-" + std::to_string(idx++);
            float yaw = (float)(rand() % 360);
            NPC e(ep, yaw, 5.0f, shirt, pants, nm);
            e.speed = 1.5f; // slow patrol so they're easier to shoot
            enemies.push_back(e);
        }
        totalEnemies = (int)enemies.size();
        std::cout << "[Mission] Spawned " << totalEnemies << " enemies!\n";
    }

    void _printPhase() const {
        const char* names[] = {
            "IDLE","GET_CAR","DRIVE","FIGHT","COMPLETE"
        };
        std::cout << "[Mission] Phase -> " << names[(int)phase] << "\n";
    }
};

#endif // MISSION_H
