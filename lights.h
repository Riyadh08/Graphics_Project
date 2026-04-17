#pragma once
#ifndef LIGHTS_H
#define LIGHTS_H

#include <glad/glad.h>
#include <glm/glm.hpp>
#include "shader.h"
#include <string>

// ============================================================
// Lighting classes: DirectionalLight, PointLight, SpotLight
// Each uploads its uniforms to the shader.
// Toggle support: on/off, ambient/diffuse/specular individually.
// ============================================================

// -----------------------------------------------------------
// DIRECTIONAL LIGHT (sun)
// -----------------------------------------------------------
class DirectionalLight {
public:
    glm::vec3 direction;
    glm::vec3 ambient;
    glm::vec3 diffuse;
    glm::vec3 specular;

    bool enabled;
    bool ambientOn, diffuseOn, specularOn;

    DirectionalLight()
        : direction(-0.3f, -1.0f, -0.5f),
        ambient(0.28f, 0.29f, 0.31f),
        diffuse(1.05f, 1.00f, 0.92f),
        specular(1.25f, 1.22f, 1.18f),
        enabled(true), ambientOn(true), diffuseOn(true), specularOn(true) {
    }

    void setUp(Shader& shader) {
        shader.setVec3("dirLight.direction", direction);
        shader.setVec3("dirLight.ambient", ambientOn ? ambient : glm::vec3(0.0f));
        shader.setVec3("dirLight.diffuse", diffuseOn ? diffuse : glm::vec3(0.0f));
        shader.setVec3("dirLight.specular", specularOn ? specular : glm::vec3(0.0f));
        shader.setBool("dirLightOn", enabled);
    }

    void toggle() { enabled = !enabled; }
    void toggleAmbient() { ambientOn = !ambientOn; }
    void toggleDiffuse() { diffuseOn = !diffuseOn; }
    void toggleSpecular() { specularOn = !specularOn; }
};

// -----------------------------------------------------------
// POINT LIGHT (street lights, lamps)
// -----------------------------------------------------------
class PointLight {
public:
    glm::vec3 position;
    glm::vec3 ambient;
    glm::vec3 diffuse;
    glm::vec3 specular;

    // Attenuation coefficients
    float k_c; // constant
    float k_l; // linear
    float k_q; // quadratic

    bool enabled;
    bool ambientOn, diffuseOn, specularOn;

    PointLight()
        : position(0.0f),
        ambient(0.1f, 0.1f, 0.1f),
        diffuse(0.8f, 0.8f, 0.7f),
        specular(1.0f, 1.0f, 1.0f),
        k_c(1.0f), k_l(0.045f), k_q(0.0075f),
        enabled(true), ambientOn(true), diffuseOn(true), specularOn(true) {
    }

    PointLight(glm::vec3 pos, glm::vec3 amb, glm::vec3 diff, glm::vec3 spec,
        float constant = 1.0f, float linear = 0.045f, float quadratic = 0.0075f)
        : position(pos), ambient(amb), diffuse(diff), specular(spec),
        k_c(constant), k_l(linear), k_q(quadratic),
        enabled(true), ambientOn(true), diffuseOn(true), specularOn(true) {
    }

    // Upload uniforms as pointLights[index].*
    void setUp(Shader& shader, int index) {
        std::string base = "pointLights[" + std::to_string(index) + "].";
        shader.setVec3(base + "position", position);
        glm::vec3 off(0.0f);
        shader.setVec3(base + "ambient", (enabled && ambientOn) ? ambient : off);
        shader.setVec3(base + "diffuse", (enabled && diffuseOn) ? diffuse : off);
        shader.setVec3(base + "specular", (enabled && specularOn) ? specular : off);
        shader.setFloat(base + "k_c", k_c);
        shader.setFloat(base + "k_l", k_l);
        shader.setFloat(base + "k_q", k_q);
    }

    void toggle() { enabled = !enabled; }
    void toggleAmbient() { ambientOn = !ambientOn; }
    void toggleDiffuse() { diffuseOn = !diffuseOn; }
    void toggleSpecular() { specularOn = !specularOn; }
};

// -----------------------------------------------------------
// SPOT LIGHT (flashlight / vehicle headlight)
// -----------------------------------------------------------
class SpotLight {
public:
    glm::vec3 position;
    glm::vec3 direction;
    float cutOff;       // cos of inner cutoff angle
    float outerCutOff;  // cos of outer cutoff angle

    glm::vec3 ambient;
    glm::vec3 diffuse;
    glm::vec3 specular;

    float k_c, k_l, k_q;

    bool enabled;
    bool ambientOn, diffuseOn, specularOn;

    SpotLight()
        : position(0.0f), direction(0.0f, -1.0f, 0.0f),
        cutOff(glm::cos(glm::radians(12.5f))),
        outerCutOff(glm::cos(glm::radians(17.5f))),
        ambient(0.05f, 0.05f, 0.05f),
        diffuse(0.9f, 0.9f, 0.8f),
        specular(1.0f, 1.0f, 1.0f),
        k_c(1.0f), k_l(0.09f), k_q(0.032f),
        enabled(true), ambientOn(true), diffuseOn(true), specularOn(true) {
    }

    void setUp(Shader& shader) {
        shader.setVec3("spotLight.position", position);
        shader.setVec3("spotLight.direction", direction);
        shader.setFloat("spotLight.cutOff", cutOff);
        shader.setFloat("spotLight.outerCutOff", outerCutOff);
        shader.setVec3("spotLight.ambient", ambientOn ? ambient : glm::vec3(0.0f));
        shader.setVec3("spotLight.diffuse", diffuseOn ? diffuse : glm::vec3(0.0f));
        shader.setVec3("spotLight.specular", specularOn ? specular : glm::vec3(0.0f));
        shader.setFloat("spotLight.k_c", k_c);
        shader.setFloat("spotLight.k_l", k_l);
        shader.setFloat("spotLight.k_q", k_q);
        shader.setBool("spotLightOn", enabled);
    }

    void toggle() { enabled = !enabled; }
    void toggleAmbient() { ambientOn = !ambientOn; }
    void toggleDiffuse() { diffuseOn = !diffuseOn; }
    void toggleSpecular() { specularOn = !specularOn; }
};

#endif
