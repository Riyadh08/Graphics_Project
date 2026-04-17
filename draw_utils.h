#ifndef DRAW_UTILS_H
#define DRAW_UTILS_H

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "shader.h"
#include <cmath>
#include <vector>

// ============================================================
// Primitive Drawing Utilities
// Each primitive is created once (lazy init) and reused.
// Vertex format: [posX, posY, posZ, normX, normY, normZ]
// ============================================================

// -----------------------------------------------------------
// CUBE: unit cube centered at origin, from -0.5 to +0.5
// -----------------------------------------------------------
namespace CubeData {
    static unsigned int cubeVAO = 0, cubeVBO = 0, cubeEBO = 0;

    static void initCube() {
        if (cubeVAO != 0) return; // already initialized

        float vertices[] = {
            // positions          // normals
            // Front face (z = +0.5)
            -0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,
             0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,
             0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,
            -0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,
            // Back face (z = -0.5)
            -0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
             0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
             0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
            -0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
            // Left face (x = -0.5)
            -0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,
            -0.5f, -0.5f,  0.5f, -1.0f,  0.0f,  0.0f,
            -0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,
            -0.5f,  0.5f, -0.5f, -1.0f,  0.0f,  0.0f,
            // Right face (x = +0.5)
             0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,
             0.5f, -0.5f,  0.5f,  1.0f,  0.0f,  0.0f,
             0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,
             0.5f,  0.5f, -0.5f,  1.0f,  0.0f,  0.0f,
             // Top face (y = +0.5)
             -0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,
             -0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,
              0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,
              0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,
              // Bottom face (y = -0.5)
              -0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,
              -0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,
               0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,
               0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,
        };

        unsigned int indices[] = {
            // Front
            0, 1, 2,  2, 3, 0,
            // Back
            4, 6, 5,  6, 4, 7,
            // Left
            8, 9, 10, 10, 11, 8,
            // Right
            12, 14, 13, 14, 12, 15,
            // Top
            16, 17, 18, 18, 19, 16,
            // Bottom
            20, 22, 21, 22, 20, 23,
        };

        glGenVertexArrays(1, &cubeVAO);
        glGenBuffers(1, &cubeVBO);
        glGenBuffers(1, &cubeEBO);

        glBindVertexArray(cubeVAO);

        glBindBuffer(GL_ARRAY_BUFFER, cubeVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, cubeEBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

        // Position attribute
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        // Normal attribute
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);

        glBindVertexArray(0);
    }
}

// Draw a cube with given model matrix and color
// The shader must already be active (use()) and have view/projection set
inline void drawCube(Shader& shader, glm::mat4 model, glm::vec3 color, float shininess = 32.0f) {
    CubeData::initCube();
    shader.setInt("textureMode", 0); // ensure no texture bleed
    shader.setMat4("model", model);
    shader.setVec3("material.ambient", color);
    shader.setVec3("material.diffuse", color);
    shader.setVec3("material.specular", glm::vec3(0.5f));
    shader.setFloat("material.shininess", shininess);
    glBindVertexArray(CubeData::cubeVAO);
    glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

// -----------------------------------------------------------
// CYLINDER: unit cylinder along Y axis, radius 0.5, height 1.0
// centered at origin
// -----------------------------------------------------------
namespace CylinderData {
    static unsigned int cylVAO = 0, cylVBO = 0, cylEBO = 0;
    static int cylIndexCount = 0;

    static void initCylinder(int sectors = 24) {
        if (cylVAO != 0) return;

        std::vector<float> vertices;
        std::vector<unsigned int> indices;

        float radius = 0.5f;
        float halfH = 0.5f;
        float sectorStep = 2.0f * 3.14159265f / sectors;

        // --- Side vertices ---
        for (int i = 0; i <= sectors; i++) {
            float angle = i * sectorStep;
            float x = cos(angle) * radius;
            float z = sin(angle) * radius;
            float nx = cos(angle);
            float nz = sin(angle);
            // Bottom vertex
            vertices.insert(vertices.end(), { x, -halfH, z, nx, 0.0f, nz });
            // Top vertex
            vertices.insert(vertices.end(), { x,  halfH, z, nx, 0.0f, nz });
        }

        // Side indices
        for (int i = 0; i < sectors; i++) {
            int k1 = i * 2;
            int k2 = k1 + 2;
            indices.insert(indices.end(), { (unsigned)k1, (unsigned)k2, (unsigned)(k2 + 1) });
            indices.insert(indices.end(), { (unsigned)(k2 + 1), (unsigned)(k1 + 1), (unsigned)k1 });
        }

        // --- Top cap ---
        int topCenter = (int)vertices.size() / 6;
        vertices.insert(vertices.end(), { 0.0f, halfH, 0.0f, 0.0f, 1.0f, 0.0f });
        for (int i = 0; i <= sectors; i++) {
            float angle = i * sectorStep;
            float x = cos(angle) * radius;
            float z = sin(angle) * radius;
            vertices.insert(vertices.end(), { x, halfH, z, 0.0f, 1.0f, 0.0f });
        }
        for (int i = 0; i < sectors; i++) {
            indices.insert(indices.end(), { (unsigned)topCenter, (unsigned)(topCenter + 1 + i), (unsigned)(topCenter + 2 + i) });
        }

        // --- Bottom cap ---
        int botCenter = (int)vertices.size() / 6;
        vertices.insert(vertices.end(), { 0.0f, -halfH, 0.0f, 0.0f, -1.0f, 0.0f });
        for (int i = 0; i <= sectors; i++) {
            float angle = i * sectorStep;
            float x = cos(angle) * radius;
            float z = sin(angle) * radius;
            vertices.insert(vertices.end(), { x, -halfH, z, 0.0f, -1.0f, 0.0f });
        }
        for (int i = 0; i < sectors; i++) {
            indices.insert(indices.end(), { (unsigned)botCenter, (unsigned)(botCenter + 2 + i), (unsigned)(botCenter + 1 + i) });
        }

        cylIndexCount = (int)indices.size();

        glGenVertexArrays(1, &cylVAO);
        glGenBuffers(1, &cylVBO);
        glGenBuffers(1, &cylEBO);

        glBindVertexArray(cylVAO);

        glBindBuffer(GL_ARRAY_BUFFER, cylVBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, cylEBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);

        glBindVertexArray(0);
    }
}

inline void drawCylinder(Shader& shader, glm::mat4 model, glm::vec3 color, float shininess = 32.0f) {
    CylinderData::initCylinder();
    shader.setInt("textureMode", 0); // ensure no texture bleed
    shader.setMat4("model", model);
    shader.setVec3("material.ambient", color);
    shader.setVec3("material.diffuse", color);
    shader.setVec3("material.specular", glm::vec3(0.5f));
    shader.setFloat("material.shininess", shininess);
    glBindVertexArray(CylinderData::cylVAO);
    glDrawElements(GL_TRIANGLES, CylinderData::cylIndexCount, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

inline void drawShadowBlob(Shader& shader,
                           glm::vec3 position,
                           float radiusX,
                           float radiusZ,
                           float y = 0.03f,
                           glm::vec3 color = glm::vec3(0.12f, 0.12f, 0.12f))
{
    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(position.x, y, position.z));
    model = glm::scale(model, glm::vec3(radiusX, 0.03f, radiusZ));
    drawCylinder(shader, model, color, 2.0f);
}

// -----------------------------------------------------------
// SPHERE: unit sphere, radius 0.5, centered at origin
// -----------------------------------------------------------
namespace SphereData {
    static unsigned int sphVAO = 0, sphVBO = 0, sphEBO = 0;
    static int sphIndexCount = 0;

    static void initSphere(int sectors = 24, int stacks = 16) {
        if (sphVAO != 0) return;

        std::vector<float> vertices;
        std::vector<unsigned int> indices;

        float radius = 0.5f;
        float PI = 3.14159265f;

        for (int i = 0; i <= stacks; i++) {
            float stackAngle = PI / 2.0f - i * (PI / stacks);
            float xy = radius * cos(stackAngle);
            float y = radius * sin(stackAngle);

            for (int j = 0; j <= sectors; j++) {
                float sectorAngle = j * (2.0f * PI / sectors);
                float x = xy * cos(sectorAngle);
                float z = xy * sin(sectorAngle);

                float nx = x / radius;
                float ny = y / radius;
                float nz = z / radius;

                vertices.insert(vertices.end(), { x, y, z, nx, ny, nz });
            }
        }

        for (int i = 0; i < stacks; i++) {
            int k1 = i * (sectors + 1);
            int k2 = k1 + sectors + 1;
            for (int j = 0; j < sectors; j++, k1++, k2++) {
                if (i != 0) {
                    indices.insert(indices.end(), { (unsigned)k1, (unsigned)k2, (unsigned)(k1 + 1) });
                }
                if (i != (stacks - 1)) {
                    indices.insert(indices.end(), { (unsigned)(k1 + 1), (unsigned)k2, (unsigned)(k2 + 1) });
                }
            }
        }

        sphIndexCount = (int)indices.size();

        glGenVertexArrays(1, &sphVAO);
        glGenBuffers(1, &sphVBO);
        glGenBuffers(1, &sphEBO);

        glBindVertexArray(sphVAO);

        glBindBuffer(GL_ARRAY_BUFFER, sphVBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sphEBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);

        glBindVertexArray(0);
    }
}

inline void drawSphere(Shader& shader, glm::mat4 model, glm::vec3 color, float shininess = 32.0f) {
    SphereData::initSphere();
    shader.setInt("textureMode", 0); // ensure no texture bleed
    shader.setMat4("model", model);
    shader.setVec3("material.ambient", color);
    shader.setVec3("material.diffuse", color);
    shader.setVec3("material.specular", glm::vec3(0.5f));
    shader.setFloat("material.shininess", shininess);
    glBindVertexArray(SphereData::sphVAO);
    glDrawElements(GL_TRIANGLES, SphereData::sphIndexCount, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

// -----------------------------------------------------------
// CONE: unit cone, radius 0.5, height 1.0, tip at y=+0.5
// centered at origin
// -----------------------------------------------------------
namespace ConeData {
    static unsigned int coneVAO = 0, coneVBO = 0, coneEBO = 0;
    static int coneIndexCount = 0;

    static void initCone(int sectors = 24) {
        if (coneVAO != 0) return;

        std::vector<float> vertices;
        std::vector<unsigned int> indices;

        float radius = 0.5f;
        float halfH = 0.5f;
        float sectorStep = 2.0f * 3.14159265f / sectors;
        float slopeLen = sqrt(radius * radius + (2 * halfH) * (2 * halfH));
        float ny_comp = radius / slopeLen;
        float nxz_comp = (2 * halfH) / slopeLen;

        // Tip vertex index 0
        vertices.insert(vertices.end(), { 0.0f, halfH, 0.0f, 0.0f, ny_comp, 0.0f });

        // Side vertices (base ring, each with appropriate normal)
        for (int i = 0; i <= sectors; i++) {
            float angle = i * sectorStep;
            float x = cos(angle) * radius;
            float z = sin(angle) * radius;
            float nx = cos(angle) * nxz_comp;
            float nz = sin(angle) * nxz_comp;
            vertices.insert(vertices.end(), { x, -halfH, z, nx, ny_comp, nz });
        }

        // Side triangles
        for (int i = 0; i < sectors; i++) {
            indices.insert(indices.end(), { 0u, (unsigned)(1 + i), (unsigned)(2 + i) });
        }

        // Bottom cap
        int botCenter = (int)vertices.size() / 6;
        vertices.insert(vertices.end(), { 0.0f, -halfH, 0.0f, 0.0f, -1.0f, 0.0f });
        for (int i = 0; i <= sectors; i++) {
            float angle = i * sectorStep;
            float x = cos(angle) * radius;
            float z = sin(angle) * radius;
            vertices.insert(vertices.end(), { x, -halfH, z, 0.0f, -1.0f, 0.0f });
        }
        for (int i = 0; i < sectors; i++) {
            indices.insert(indices.end(), { (unsigned)botCenter, (unsigned)(botCenter + 2 + i), (unsigned)(botCenter + 1 + i) });
        }

        coneIndexCount = (int)indices.size();

        glGenVertexArrays(1, &coneVAO);
        glGenBuffers(1, &coneVBO);
        glGenBuffers(1, &coneEBO);

        glBindVertexArray(coneVAO);

        glBindBuffer(GL_ARRAY_BUFFER, coneVBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, coneEBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);

        glBindVertexArray(0);
    }
}

inline void drawCone(Shader& shader, glm::mat4 model, glm::vec3 color, float shininess = 32.0f) {
    ConeData::initCone();
    shader.setInt("textureMode", 0); // ensure no texture bleed
    shader.setMat4("model", model);
    shader.setVec3("material.ambient", color);
    shader.setVec3("material.diffuse", color);
    shader.setVec3("material.specular", glm::vec3(0.5f));
    shader.setFloat("material.shininess", shininess);
    glBindVertexArray(ConeData::coneVAO);
    glDrawElements(GL_TRIANGLES, ConeData::coneIndexCount, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

// -----------------------------------------------------------
// Helper: build a model matrix from position, scale, and rotation
// -----------------------------------------------------------
inline glm::mat4 buildModelMatrix(glm::vec3 pos, glm::vec3 scale, float rotAngleDeg = 0.0f, glm::vec3 rotAxis = glm::vec3(0, 1, 0)) {
    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, pos);
    if (rotAngleDeg != 0.0f)
        model = glm::rotate(model, glm::radians(rotAngleDeg), rotAxis);
    model = glm::scale(model, scale);
    return model;
}

#endif
