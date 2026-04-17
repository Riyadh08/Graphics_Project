#ifndef CAMERA_H
#define CAMERA_H

// ============================================================
// Camera modes
// ============================================================
enum CameraMode {
    CAM_FREE,         // original free-fly
    CAM_THIRD_PERSON  // orbits around a target (player)
};

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

// ============================================================
// FPS Camera with Euler angles (Yaw/Pitch)
// Supports: WASD movement, mouse look, scroll zoom, preset views
// ============================================================

enum Camera_Movement {
    FORWARD,
    BACKWARD,
    LEFT,
    RIGHT,
    UP,
    DOWN
};

const float YAW_DEFAULT = -90.0f;
const float PITCH_DEFAULT = 0.0f;
const float SPEED_DEFAULT = 10.0f;
const float SENSITIVITY_DEFAULT = 0.1f;
const float ZOOM_DEFAULT = 45.0f;

class Camera {
public:
    glm::vec3 Position;
    glm::vec3 Front;
    glm::vec3 Up;
    glm::vec3 Right;
    glm::vec3 WorldUp;

    float Yaw;
    float Pitch;
    float MovementSpeed;
    float MouseSensitivity;
    float Zoom;

    // ---- Third-person state ----
    CameraMode Mode;
    glm::vec3  TPTarget;      // position to orbit around (player feet)
    float      TPDistance;    // arm length
    float      TPYaw;         // horizontal orbit angle (degrees)
    float      TPPitch;       // vertical orbit angle (degrees)
    float      TPSmoothness;

    Camera(glm::vec3 position = glm::vec3(0.0f, 5.0f, 20.0f),
        glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f),
        float yaw = YAW_DEFAULT, float pitch = PITCH_DEFAULT)
        : Front(glm::vec3(0.0f, 0.0f, -1.0f)),
        MovementSpeed(SPEED_DEFAULT),
        MouseSensitivity(SENSITIVITY_DEFAULT),
        Zoom(ZOOM_DEFAULT),
        Mode(CAM_FREE),
        TPTarget(0.0f),
        TPDistance(8.0f),
        TPYaw(-90.0f),
        TPPitch(-20.0f),
        TPSmoothness(0.14f)
    {
        Position = position;
        WorldUp = up;
        Yaw = yaw;
        Pitch = pitch;
        updateCameraVectors();
    }

    glm::mat4 GetViewMatrix() {
        if (Mode == CAM_THIRD_PERSON) {
            // Position is already updated by UpdateThirdPerson()
            glm::vec3 lookAt = TPTarget + glm::vec3(0.0f, 1.2f, 0.0f); // look at chest
            return glm::lookAt(Position, lookAt, WorldUp);
        }
        return glm::lookAt(Position, Position + Front, Up);
    }

    // ---- Call once per frame after player position is updated ----
    void UpdateThirdPerson(glm::vec3 targetPos) {
        TPTarget = glm::mix(TPTarget, targetPos, 0.18f);
        float yRad = glm::radians(TPYaw);
        float pRad = glm::radians(TPPitch);
        // Spherical-coord offset from target
        float x = TPDistance * cos(pRad) * cos(yRad);
        float y = TPDistance * sin(pRad);
        float z = TPDistance * cos(pRad) * sin(yRad);
        glm::vec3 desiredPos = TPTarget + glm::vec3(x, y, z) + glm::vec3(0.0f, 1.2f, 0.0f);
        Position = glm::mix(Position, desiredPos, TPSmoothness);
        // Also keep free-cam Yaw in sync so F-key presets still work
        Yaw = TPYaw + 180.0f; // face toward player
        Pitch = -TPPitch;
        updateCameraVectors();
    }

    void ProcessKeyboard(Camera_Movement direction, float deltaTime) {
        float velocity = MovementSpeed * deltaTime;
        if (direction == FORWARD)  Position += Front * velocity;
        if (direction == BACKWARD) Position -= Front * velocity;
        if (direction == LEFT)     Position -= Right * velocity;
        if (direction == RIGHT)    Position += Right * velocity;
        if (direction == UP)       Position += WorldUp * velocity;
        if (direction == DOWN)     Position -= WorldUp * velocity;
    }

    void ProcessMouseMovement(float xoffset, float yoffset, bool constrainPitch = true) {
        xoffset *= MouseSensitivity;
        yoffset *= MouseSensitivity;
        if (Mode == CAM_THIRD_PERSON) {
            TPYaw   += xoffset;
            TPPitch += yoffset;
            if (constrainPitch) {
                if (TPPitch >  80.0f) TPPitch =  80.0f;
                if (TPPitch < -10.0f) TPPitch = -10.0f; // don't go underground
            }
        } else {
            Yaw += xoffset;
            Pitch += yoffset;
            if (constrainPitch) {
                if (Pitch > 89.0f)  Pitch = 89.0f;
                if (Pitch < -89.0f) Pitch = -89.0f;
            }
            updateCameraVectors();
        }
    }

    void ProcessMouseScroll(float yoffset) {
        if (Mode == CAM_THIRD_PERSON) {
            TPDistance -= yoffset * 0.5f;
            if (TPDistance < 2.0f)  TPDistance = 2.0f;
            if (TPDistance > 25.0f) TPDistance = 25.0f;
        } else {
            Zoom -= yoffset;
            if (Zoom < 1.0f)  Zoom = 1.0f;
            if (Zoom > 45.0f) Zoom = 45.0f;
        }
    }

    void ProcessKeyboardTurn(float yawOffset, float pitchOffset = 0.0f, bool constrainPitch = true) {
        if (Mode == CAM_THIRD_PERSON) {
            TPYaw += yawOffset;
            TPPitch += pitchOffset;
            if (constrainPitch) {
                if (TPPitch >  80.0f) TPPitch =  80.0f;
                if (TPPitch < -10.0f) TPPitch = -10.0f;
            }
        } else {
            Yaw += yawOffset;
            Pitch += pitchOffset;
            if (constrainPitch) {
                if (Pitch > 89.0f)  Pitch = 89.0f;
                if (Pitch < -89.0f) Pitch = -89.0f;
            }
            updateCameraVectors();
        }
    }

    // --- Preset camera views ---
    void setThirdPerson() {
        Position = glm::vec3(0.0f, 8.0f, 25.0f);
        Yaw = -90.0f; Pitch = -15.0f;
        updateCameraVectors();
    }
    void setAerial() {
        Position = glm::vec3(0.0f, 80.0f, 1.0f);
        Yaw = -90.0f; Pitch = -89.0f;
        updateCameraVectors();
    }
    void setStreetLevel() {
        Position = glm::vec3(-25.0f, 2.0f, 0.0f);
        Yaw = 0.0f; Pitch = 0.0f;
        updateCameraVectors();
    }
    void setIsometric() {
        Position = glm::vec3(50.0f, 50.0f, 50.0f);
        Yaw = -135.0f; Pitch = -35.0f;
        updateCameraVectors();
    }
    void setTopView() {
        Position = glm::vec3(0.0f, 100.0f, 0.1f);
        Yaw = -90.0f; Pitch = -89.0f;
        updateCameraVectors();
    }
    void setFrontView() {
        Position = glm::vec3(0.0f, 10.0f, 60.0f);
        Yaw = -90.0f; Pitch = -5.0f;
        updateCameraVectors();
    }
    void setInsideView() {
        Position = glm::vec3(0.0f, 2.0f, 0.0f);
        Yaw = -90.0f; Pitch = 0.0f;
        updateCameraVectors();
    }

private:
    void updateCameraVectors() {
        glm::vec3 front;
        front.x = cos(glm::radians(Yaw)) * cos(glm::radians(Pitch));
        front.y = sin(glm::radians(Pitch));
        front.z = sin(glm::radians(Yaw)) * cos(glm::radians(Pitch));
        Front = glm::normalize(front);
        Right = glm::normalize(glm::cross(Front, WorldUp));
        Up = glm::normalize(glm::cross(Right, Front));
    }
};

#endif
