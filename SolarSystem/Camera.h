#pragma once
#include <glm/glm.hpp>
#include <GL/glew.h>

enum class CameraMovement { FORWARD, BACKWARD, LEFT, RIGHT, UP, DOWN };

class Camera
{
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

    Camera(glm::vec3 position = glm::vec3(0.f, 5.f, 60.f),
           glm::vec3 up       = glm::vec3(0.f, 1.f,  0.f),
           float yaw   = -90.f,
           float pitch =   0.f);

    glm::mat4 GetViewMatrix() const;
    void ProcessKeyboard   (CameraMovement direction, float deltaTime);
    void ProcessMouseMovement(float xoffset, float yoffset, bool constrainPitch = true);
    void ProcessMouseScroll(float yoffset);

private:
    void updateCameraVectors();
};
