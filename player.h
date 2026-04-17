#ifndef PLAYER_H
#define PLAYER_H

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>
#include "shader.h"
#include "draw_utils.h"

class Player {
public:
    glm::vec3 position;
    float yaw;
    float speed;
    bool isMoving;
    float animTime;
    float recoilTime;

    glm::vec3 colSkin  { 0.95f, 0.78f, 0.62f };
    glm::vec3 colShirt { 0.18f, 0.33f, 0.72f };
    glm::vec3 colPants { 0.15f, 0.15f, 0.22f };
    glm::vec3 colShoes { 0.12f, 0.08f, 0.05f };
    glm::vec3 colHair  { 0.20f, 0.12f, 0.05f };

    Player()
        : position(0.0f, 0.0f, 5.0f)
        , yaw(-90.0f)
        , speed(7.0f)
        , isMoving(false)
        , animTime(0.0f)
        , recoilTime(0.0f)
    {}

    void update(float fwd, float right, float dt, float cameraYaw) {
        recoilTime = glm::max(0.0f, recoilTime - dt * 8.0f);
        isMoving = (fwd != 0.0f || right != 0.0f);

        if (isMoving) {
            float rad = glm::radians(cameraYaw);
            glm::vec3 camFront(cos(rad), 0.0f, sin(rad));
            glm::vec3 camRight = glm::normalize(glm::cross(camFront, glm::vec3(0, 1, 0)));

            glm::vec3 dir(0.0f);
            dir += camFront * fwd;
            dir += camRight * right;
            if (glm::length(dir) > 0.001f)
                dir = glm::normalize(dir);

            position += dir * speed * dt;

            if (glm::length(dir) > 0.001f)
                yaw = glm::degrees(atan2(dir.z, dir.x));

            animTime += dt * 6.0f;
        }
    }

    void triggerRecoil() {
        recoilTime = 1.0f;
    }

    glm::vec3 getGunBarrelWorldPosition() const {
        glm::mat4 root(1.0f);
        root = glm::translate(root, position);
        root = glm::rotate(root, glm::radians(yaw - 90.0f), glm::vec3(0, 1, 0));
        glm::vec4 localBarrel(-0.16f, 1.42f, 0.82f, 1.0f);
        return glm::vec3(root * localBarrel);
    }

    void draw(Shader& shader) {
        float legSwing = isMoving ? 24.0f * sin(animTime) : 0.0f;
        float bodyBob  = isMoving ? 0.05f * sin(animTime * 2.0f) : 0.0f;
        float recoil   = recoilTime * recoilTime;
        float aimLift = 42.0f + 12.0f * recoil;
        float supportLift = 26.0f + 8.0f * recoil;

        glm::mat4 root(1.0f);
        root = glm::translate(root, position + glm::vec3(0.0f, bodyBob, 0.0f));
        root = glm::rotate(root, glm::radians(yaw - 90.0f), glm::vec3(0, 1, 0));

        auto cubePart = [&](glm::mat4 local, glm::vec3 scale, glm::vec3 color, float shiny = 32.0f) {
            drawCube(shader, glm::scale(local, scale), color, shiny);
        };
        auto cylPart = [&](glm::mat4 local, glm::vec3 scale, glm::vec3 color, float shiny = 32.0f) {
            drawCylinder(shader, glm::scale(local, scale), color, shiny);
        };
        auto sphPart = [&](glm::mat4 local, glm::vec3 scale, glm::vec3 color, float shiny = 32.0f) {
            drawSphere(shader, glm::scale(local, scale), color, shiny);
        };

        const float pelvisW = 0.40f, pelvisH = 0.18f, pelvisD = 0.24f;
        const float chestW = 0.52f, chestH = 0.54f, chestD = 0.30f;
        const float shoulderW = 0.72f, shoulderH = 0.18f, shoulderD = 0.26f;
        const float headR = 0.22f;
        const float upperArmL = 0.42f, lowerArmL = 0.38f, armR = 0.09f;
        const float upperLegL = 0.48f, lowerLegL = 0.46f, legR = 0.10f;
        const float shoeH = 0.11f;
        const float legSep = 0.15f;

        {
            glm::mat4 m = glm::translate(root, glm::vec3(0.0f, 1.08f, 0.0f));
            cubePart(m, glm::vec3(pelvisW, pelvisH, pelvisD), colPants);
        }
        {
            glm::mat4 m = glm::translate(root, glm::vec3(0.0f, 1.46f, 0.01f));
            cubePart(m, glm::vec3(chestW, chestH, chestD), colShirt);
        }
        {
            glm::mat4 m = glm::translate(root, glm::vec3(0.0f, 1.74f, 0.0f));
            cubePart(m, glm::vec3(shoulderW, shoulderH, shoulderD), colShirt * 0.96f);
        }
        {
            glm::mat4 m = glm::translate(root, glm::vec3(0.0f, 1.86f, 0.0f));
            cylPart(m, glm::vec3(0.12f, 0.16f, 0.12f), colSkin, 18.0f);
        }
        {
            glm::mat4 m = glm::translate(root, glm::vec3(0.0f, 2.12f, 0.02f));
            sphPart(m, glm::vec3(headR * 2.0f), colSkin, 24.0f);
        }
        {
            glm::mat4 m = glm::translate(root, glm::vec3(0.0f, 2.26f, -0.02f));
            cubePart(m, glm::vec3(0.42f, 0.10f, 0.34f), colHair);
        }

        {
            glm::mat4 shoulder = glm::translate(root, glm::vec3(0.38f, 1.72f, -0.02f));
            shoulder = glm::rotate(shoulder, glm::radians(-12.0f - 10.0f * sin(animTime)), glm::vec3(1, 0, 0));
            glm::mat4 upper = glm::translate(shoulder, glm::vec3(0.0f, -upperArmL * 0.5f, 0.0f));
            cylPart(upper, glm::vec3(armR * 2.0f, upperArmL, armR * 2.0f), colShirt, 20.0f);

            glm::mat4 elbow = glm::translate(shoulder, glm::vec3(0.0f, -upperArmL, 0.0f));
            elbow = glm::rotate(elbow, glm::radians(supportLift), glm::vec3(1, 0, 0));
            elbow = glm::rotate(elbow, glm::radians(10.0f), glm::vec3(0, 0, 1));
            glm::mat4 fore = glm::translate(elbow, glm::vec3(0.0f, -lowerArmL * 0.5f, 0.18f));
            cylPart(fore, glm::vec3(armR * 1.8f, lowerArmL, armR * 1.8f), colSkin, 18.0f);

            glm::mat4 hand = glm::translate(elbow, glm::vec3(0.02f, -lowerArmL + 0.01f, 0.37f));
            sphPart(hand, glm::vec3(0.12f), colSkin, 10.0f);
            for (float fx : { -0.028f, 0.0f, 0.028f }) {
                glm::mat4 finger = glm::translate(hand, glm::vec3(fx, -0.03f, 0.08f));
                finger = glm::rotate(finger, glm::radians(20.0f), glm::vec3(1, 0, 0));
                cubePart(finger, glm::vec3(0.022f, 0.08f, 0.022f), colSkin, 6.0f);
            }
            glm::mat4 thumb = glm::translate(hand, glm::vec3(0.055f, -0.015f, 0.015f));
            thumb = glm::rotate(thumb, glm::radians(-30.0f), glm::vec3(0, 0, 1));
            cubePart(thumb, glm::vec3(0.022f, 0.06f, 0.022f), colSkin, 6.0f);
        }

        {
            glm::mat4 shoulder = glm::translate(root, glm::vec3(-0.38f, 1.72f, -0.02f));
            shoulder = glm::rotate(shoulder, glm::radians(aimLift), glm::vec3(1, 0, 0));
            shoulder = glm::rotate(shoulder, glm::radians(-8.0f), glm::vec3(0, 0, 1));
            glm::mat4 upper = glm::translate(shoulder, glm::vec3(0.0f, -upperArmL * 0.5f, 0.0f));
            cylPart(upper, glm::vec3(armR * 2.0f, upperArmL, armR * 2.0f), colShirt, 20.0f);

            glm::mat4 elbow = glm::translate(shoulder, glm::vec3(0.0f, -upperArmL, 0.0f));
            elbow = glm::rotate(elbow, glm::radians(32.0f + 16.0f * recoil), glm::vec3(1, 0, 0));
            glm::mat4 fore = glm::translate(elbow, glm::vec3(0.0f, -lowerArmL * 0.5f, 0.19f));
            cylPart(fore, glm::vec3(armR * 1.8f, lowerArmL, armR * 1.8f), colSkin, 18.0f);

            glm::mat4 wrist = glm::translate(elbow, glm::vec3(0.0f, -lowerArmL + 0.01f, 0.40f));
            sphPart(wrist, glm::vec3(0.12f), colSkin, 10.0f);

            glm::vec3 gunMetal(0.16f, 0.17f, 0.18f);
            glm::mat4 receiver = glm::translate(wrist, glm::vec3(0.0f, 0.03f, 0.16f - recoil * 0.04f));
            cubePart(receiver, glm::vec3(0.12f, 0.12f, 0.38f), gunMetal, 48.0f);

            glm::mat4 slide = glm::translate(wrist, glm::vec3(0.0f, 0.10f, 0.19f - recoil * 0.10f));
            cubePart(slide, glm::vec3(0.10f, 0.05f, 0.32f), glm::vec3(0.30f, 0.31f, 0.34f), 64.0f);

            glm::mat4 barrel = glm::translate(wrist, glm::vec3(0.0f, 0.05f, 0.43f - recoil * 0.10f));
            cylPart(barrel, glm::vec3(0.055f, 0.055f, 0.30f), glm::vec3(0.08f, 0.08f, 0.09f), 48.0f);

            glm::mat4 grip = glm::translate(wrist, glm::vec3(0.02f, -0.12f, 0.08f));
            grip = glm::rotate(grip, glm::radians(18.0f), glm::vec3(1, 0, 0));
            cubePart(grip, glm::vec3(0.10f, 0.26f, 0.12f), glm::vec3(0.08f, 0.08f, 0.08f), 20.0f);

            for (float fy : { -0.02f, -0.06f, -0.10f }) {
                glm::mat4 finger = glm::translate(wrist, glm::vec3(-0.015f, fy, 0.105f));
                finger = glm::rotate(finger, glm::radians(22.0f), glm::vec3(1, 0, 0));
                cubePart(finger, glm::vec3(0.020f, 0.07f, 0.020f), colSkin, 6.0f);
            }
            glm::mat4 triggerFinger = glm::translate(wrist, glm::vec3(-0.002f, -0.015f, 0.20f));
            triggerFinger = glm::rotate(triggerFinger, glm::radians(42.0f), glm::vec3(1, 0, 0));
            cubePart(triggerFinger, glm::vec3(0.018f, 0.09f, 0.018f), colSkin, 6.0f);
            glm::mat4 thumb = glm::translate(wrist, glm::vec3(0.060f, -0.04f, 0.055f));
            thumb = glm::rotate(thumb, glm::radians(-38.0f), glm::vec3(0, 0, 1));
            cubePart(thumb, glm::vec3(0.022f, 0.07f, 0.022f), colSkin, 6.0f);

            glm::mat4 triggerGuard = glm::translate(wrist, glm::vec3(0.0f, -0.02f, 0.17f));
            cylPart(triggerGuard, glm::vec3(0.05f, 0.02f, 0.08f), glm::vec3(0.22f, 0.22f, 0.24f), 16.0f);

            glm::mat4 sight = glm::translate(wrist, glm::vec3(0.0f, 0.14f, 0.30f - recoil * 0.09f));
            cubePart(sight, glm::vec3(0.03f, 0.04f, 0.08f), glm::vec3(0.45f, 0.45f, 0.48f), 64.0f);

            if (recoilTime > 0.78f) {
                glm::mat4 flash = glm::translate(wrist, glm::vec3(0.0f, 0.05f, 0.69f));
                flash = glm::rotate(flash, glm::radians(-90.0f), glm::vec3(1, 0, 0));
                drawCone(shader, glm::scale(flash, glm::vec3(0.12f, 0.18f, 0.12f)), glm::vec3(1.00f, 0.78f, 0.22f), 4.0f);
            }
        }

        {
            glm::mat4 hip = glm::translate(root, glm::vec3(legSep, 1.02f, 0.0f));
            hip = glm::rotate(hip, glm::radians(legSwing), glm::vec3(1, 0, 0));
            glm::mat4 thigh = glm::translate(hip, glm::vec3(0.0f, -upperLegL * 0.5f, 0.0f));
            cylPart(thigh, glm::vec3(legR * 2.1f, upperLegL, legR * 2.1f), colPants, 18.0f);

            glm::mat4 knee = glm::translate(hip, glm::vec3(0.0f, -upperLegL, 0.0f));
            knee = glm::rotate(knee, glm::radians(-fabsf(legSwing) * 0.5f), glm::vec3(1, 0, 0));
            sphPart(knee, glm::vec3(0.12f), colPants, 8.0f);

            glm::mat4 shin = glm::translate(knee, glm::vec3(0.0f, -lowerLegL * 0.5f, 0.0f));
            cylPart(shin, glm::vec3(legR * 1.9f, lowerLegL, legR * 1.9f), colPants * 0.95f, 14.0f);

            glm::mat4 shoe = glm::translate(knee, glm::vec3(0.0f, -lowerLegL - shoeH * 0.5f, 0.08f));
            cubePart(shoe, glm::vec3(0.22f, shoeH, 0.34f), colShoes, 10.0f);
        }

        {
            glm::mat4 hip = glm::translate(root, glm::vec3(-legSep, 1.02f, 0.0f));
            hip = glm::rotate(hip, glm::radians(-legSwing), glm::vec3(1, 0, 0));
            glm::mat4 thigh = glm::translate(hip, glm::vec3(0.0f, -upperLegL * 0.5f, 0.0f));
            cylPart(thigh, glm::vec3(legR * 2.1f, upperLegL, legR * 2.1f), colPants, 18.0f);

            glm::mat4 knee = glm::translate(hip, glm::vec3(0.0f, -upperLegL, 0.0f));
            knee = glm::rotate(knee, glm::radians(-fabsf(legSwing) * 0.5f), glm::vec3(1, 0, 0));
            sphPart(knee, glm::vec3(0.12f), colPants, 8.0f);

            glm::mat4 shin = glm::translate(knee, glm::vec3(0.0f, -lowerLegL * 0.5f, 0.0f));
            cylPart(shin, glm::vec3(legR * 1.9f, lowerLegL, legR * 1.9f), colPants * 0.95f, 14.0f);

            glm::mat4 shoe = glm::translate(knee, glm::vec3(0.0f, -lowerLegL - shoeH * 0.5f, 0.08f));
            cubePart(shoe, glm::vec3(0.22f, shoeH, 0.34f), colShoes, 10.0f);
        }
    }
};

#endif // PLAYER_H
