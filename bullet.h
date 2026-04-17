
#ifndef BULLET_H
#define BULLET_H

// ============================================================
// Bullet / Shooting System
// - Left-click spawns a bullet from player (or car) position
// - Bullet travels forward at high speed
// - Dies after lifetime expires or on NPC hit (handled in main)
// - Drawn as a small glowing cube
// ============================================================

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <vector>
#include "shader.h"
#include "draw_utils.h"

struct Bullet {
    glm::vec3 position;
    glm::vec3 direction;   // unit vector
    float     speed;
    float     lifetime;    // seconds remaining
    bool      alive;

    // Visual
    glm::vec3 color { 1.0f, 0.85f, 0.10f }; // yellow-orange

    Bullet(glm::vec3 pos, glm::vec3 dir)
        : position(pos)
        , direction(glm::normalize(dir))
        , speed(60.0f)
        , lifetime(1.5f)           // ~90 world units range
        , alive(true)
    {}

    void update(float dt) {
        if (!alive) return;
        position  += direction * speed * dt;
        lifetime  -= dt;
        if (lifetime <= 0.0f) alive = false;
    }

    void draw(Shader& shader) const {
        if (!alive) return;
        glm::mat4 m = buildModelMatrix(position, glm::vec3(0.18f, 0.18f, 0.18f));
        drawCube(shader, m, color);
    }
};

// ---- Global bullet list ----
// Declared here, defined in main.cpp:
//   std::vector<Bullet> g_bullets;

// ---- Spawn a bullet ----
// Call this from mouse-button callback
inline void spawnBullet(std::vector<Bullet>& bullets,
                        glm::vec3 origin,
                        glm::vec3 direction)
{
    // Limit to 30 live bullets to avoid runaway allocation
    if (bullets.size() >= 30) return;
    bullets.emplace_back(origin, direction);
}

// ---- Remove dead bullets (call once per frame after update) ----
inline void pruneBullets(std::vector<Bullet>& bullets) {
    bullets.erase(
        std::remove_if(bullets.begin(), bullets.end(),
                       [](const Bullet& b) { return !b.alive; }),
        bullets.end()
    );
}

#endif // BULLET_H
