#ifndef TEXTURED_OBJECTS_H
#define TEXTURED_OBJECTS_H

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "shader.h"
#include <vector>
#include <iostream>

#include <stb/stb_image.h>

inline unsigned int loadTexture(const char* path) {
    unsigned int textureID;
    glGenTextures(1, &textureID);

    int width, height, nrComponents;
    stbi_set_flip_vertically_on_load(true);
    std::cout << "Loading: " << path << std::endl;
    unsigned char *data = stbi_load(path, &width, &height, &nrComponents, 0);

    glBindTexture(GL_TEXTURE_2D, textureID);
    if (data) {
        GLenum format = GL_RGB;
        if (nrComponents == 1) format = GL_RED;
        else if (nrComponents == 3) format = GL_RGB;
        else if (nrComponents == 4) format = GL_RGBA;

        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        stbi_image_free(data);
    } else {
        std::cout << "Texture failed to load at path: " << path << ". Using default pink texture." << std::endl;
        // Provide a dummy 1x1 magenta texture to prevent an incomplete texture lookup crash
        unsigned char dummy[] = {255, 0, 255, 255};
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, dummy);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    }
    return textureID;
}

namespace TexturedSphereData {
    static unsigned int tSphVAO = 0, tSphVBO = 0, tSphEBO = 0;
    static int tSphIndexCount = 0;

    static void init() {
        if (tSphVAO != 0) return;
        std::vector<float> vertices;
        std::vector<unsigned int> indices;

        float radius = 0.5f;
        float PI = 3.14159265f;
        int sectors = 36;
        int stacks = 18;

        for (int i = 0; i <= stacks; i++) {
            float v = (float)i / stacks;
            float stackAngle = PI / 2.0f - i * (PI / stacks);
            float xy = radius * cos(stackAngle);
            float y = radius * sin(stackAngle);

            for (int j = 0; j <= sectors; j++) {
                float u = (float)j / sectors;
                float sectorAngle = j * (2.0f * PI / sectors);
                float x = xy * cos(sectorAngle);
                float z = xy * sin(sectorAngle);

                float nx = x / radius;
                float ny = y / radius;
                float nz = z / radius;

                vertices.insert(vertices.end(), {x, y, z, nx, ny, nz, u, v});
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

        tSphIndexCount = (int)indices.size();

        glGenVertexArrays(1, &tSphVAO);
        glGenBuffers(1, &tSphVBO);
        glGenBuffers(1, &tSphEBO);

        glBindVertexArray(tSphVAO);

        glBindBuffer(GL_ARRAY_BUFFER, tSphVBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, tSphEBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

        // position
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        // normal
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);
        // texcoords
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
        glEnableVertexAttribArray(2);

        glBindVertexArray(0);
    }
}

inline void drawTexturedSphere(Shader& shader, glm::mat4 model, glm::vec3 color, int texMode, unsigned int textureID, glm::vec2 texScale = glm::vec2(1.0f, 1.0f)) {
    TexturedSphereData::init();
    shader.setMat4("model", model);
    // Ensure lighting uniforms are set for unlit + lit render modes.
    shader.setVec3("material.ambient", color);
    shader.setVec3("material.diffuse", color);
    shader.setVec3("material.specular", glm::vec3(0.5f));
    shader.setFloat("material.shininess", 32.0f);
    shader.setVec2("texScale", texScale);

    // Set uniforms for texturing
    shader.setInt("textureBlendMode", texMode);
    shader.setInt("textureMode", texMode);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textureID);
    shader.setInt("diffuseMap", 0);

    glBindVertexArray(TexturedSphereData::tSphVAO);
    glDrawElements(GL_TRIANGLES, TexturedSphereData::tSphIndexCount, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);

    // restore state so untextured things don't mess up
    shader.setInt("textureMode", 0);
}

namespace TexturedConeData {
    static unsigned int tConeVAO = 0, tConeVBO = 0, tConeEBO = 0;
    static int tConeIndexCount = 0;

    static void init() {
        if (tConeVAO != 0) return;
        std::vector<float> vertices;
        std::vector<unsigned int> indices;

        int sectors = 36;
        float radius = 0.5f;
        float halfH = 0.5f;
        float PI = 3.14159265f;
        float slopeLen = sqrt(radius*radius + (2*halfH)*(2*halfH));
        float ny_comp = radius / slopeLen;
        float nxz_comp = (2*halfH) / slopeLen;

        // tip vertices (duplicate for texture u coords)
        for (int i=0; i<=sectors; i++) {
            float u = (float)i / sectors;
            vertices.insert(vertices.end(), {0.0f, halfH, 0.0f, 0.0f, ny_comp, 0.0f, u, 1.0f});
        }

        // base ring
        for (int i=0; i<=sectors; i++) {
            float u = (float)i / sectors;
            float angle = i * 2.0f * PI / sectors;
            float x = cos(angle)*radius;
            float z = sin(angle)*radius;
            float nx = cos(angle)*nxz_comp;
            float nz = sin(angle)*nxz_comp;

            vertices.insert(vertices.end(), {x, -halfH, z, nx, ny_comp, nz, u, 0.0f});
        }

        for (int i=0; i<sectors; i++) {
            indices.insert(indices.end(), { (unsigned)i, (unsigned)(i + sectors + 1), (unsigned)(i + sectors + 2) });
        }

        tConeIndexCount = (int)indices.size();

        glGenVertexArrays(1, &tConeVAO);
        glGenBuffers(1, &tConeVBO);
        glGenBuffers(1, &tConeEBO);

        glBindVertexArray(tConeVAO);
        glBindBuffer(GL_ARRAY_BUFFER, tConeVBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, tConeEBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
        glEnableVertexAttribArray(2);

        glBindVertexArray(0);
    }
}

inline void drawTexturedCone(Shader& shader, glm::mat4 model, glm::vec3 color, int texMode, unsigned int textureID, glm::vec2 texScale = glm::vec2(1.0f, 1.0f)) {
    TexturedConeData::init();
    shader.setMat4("model", model);
    // Ensure lighting uniforms are set for unlit + lit render modes.
    shader.setVec3("material.ambient", color);
    shader.setVec3("material.diffuse", color);
    shader.setVec3("material.specular", glm::vec3(0.5f));
    shader.setFloat("material.shininess", 32.0f);
    shader.setVec2("texScale", texScale);

    // Set uniforms for texturing
    shader.setInt("textureBlendMode", texMode);
    shader.setInt("textureMode", texMode);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textureID);
    shader.setInt("diffuseMap", 0);

    glBindVertexArray(TexturedConeData::tConeVAO);
    glDrawElements(GL_TRIANGLES, TexturedConeData::tConeIndexCount, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);

    // restore state
    shader.setInt("textureMode", 0);
}

namespace TexturedCubeData {
    static unsigned int tCubeVAO = 0, tCubeVBO = 0;
    static int tCubeVertexCount = 36; // 36 vertices for 12 triangles

    static void init() {
        if (tCubeVAO != 0) return;

        float vertices[] = {
            // positions          // normals           // texture coords
            // Back face
            -0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.0f, 0.0f,
             0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  1.0f, 0.0f,
             0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  1.0f, 1.0f,
             0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  1.0f, 1.0f,
            -0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.0f, 1.0f,
            -0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.0f, 0.0f,

            // Front face
            -0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  0.0f, 0.0f,
             0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  1.0f, 0.0f,
             0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  1.0f, 1.0f,
             0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  1.0f, 1.0f,
            -0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  0.0f, 1.0f,
            -0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  0.0f, 0.0f,

            // Left face
            -0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  1.0f, 0.0f,
            -0.5f,  0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  1.0f, 1.0f,
            -0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  0.0f, 1.0f,
            -0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  0.0f, 1.0f,
            -0.5f, -0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  0.0f, 0.0f,
            -0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  1.0f, 0.0f,

            // Right face
             0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  1.0f, 0.0f,
             0.5f, -0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  0.0f, 0.0f,
             0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,  0.0f, 1.0f,
             0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,  0.0f, 1.0f,
             0.5f,  0.5f, -0.5f,  1.0f,  0.0f,  0.0f,  1.0f, 1.0f,
             0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  1.0f, 0.0f,

            // Bottom face
            -0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,  0.0f, 1.0f,
             0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,  1.0f, 1.0f,
             0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  1.0f, 0.0f,
             0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  1.0f, 0.0f,
            -0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  0.0f, 0.0f,
            -0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,  0.0f, 1.0f,

            // Top face
            -0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,  0.0f, 1.0f,
            -0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  0.0f, 0.0f,
             0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  1.0f, 0.0f,
             0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  1.0f, 0.0f,
             0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,  1.0f, 1.0f,
            -0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,  0.0f, 1.0f
        };

        glGenVertexArrays(1, &tCubeVAO);
        glGenBuffers(1, &tCubeVBO);

        glBindVertexArray(tCubeVAO);

        glBindBuffer(GL_ARRAY_BUFFER, tCubeVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
        glEnableVertexAttribArray(2);

        glBindVertexArray(0);
    }
}

inline void drawTexturedCube(Shader& shader, glm::mat4 model, glm::vec3 color, int texMode, unsigned int textureID, glm::vec2 texScale = glm::vec2(1.0f, 1.0f)) {
    TexturedCubeData::init();
    shader.setMat4("model", model);
    // Ensure lighting uniforms are set for unlit + lit render modes.
    shader.setVec3("material.ambient", color);
    shader.setVec3("material.diffuse", color);
    shader.setVec3("material.specular", glm::vec3(0.5f));
    shader.setFloat("material.shininess", 32.0f);
    shader.setVec2("texScale", texScale);
    
    // Set uniforms for texturing
    shader.setInt("textureBlendMode", texMode);
    shader.setInt("textureMode", texMode);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textureID);
    shader.setInt("diffuseMap", 0);

    glBindVertexArray(TexturedCubeData::tCubeVAO);
    glDrawArrays(GL_TRIANGLES, 0, TexturedCubeData::tCubeVertexCount);
    glBindVertexArray(0);
    
    // restore state
    shader.setInt("textureMode", 0);
}

#endif
