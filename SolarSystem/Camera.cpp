#include "Camera.h"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>

Camera::Camera(glm::vec3 position, glm::vec3 up, float yaw, float pitch)
    : Front(glm::vec3(0.f, 0.f, -1.f)),
      MovementSpeed(20.f),
      MouseSensitivity(0.08f),
      Zoom(45.f)
{
    Position = position;
    WorldUp  = up;
    Yaw      = yaw;
    Pitch    = pitch;
    updateCameraVectors();
}

glm::mat4 Camera::GetViewMatrix() const
{
    return glm::lookAt(Position, Position + Front, Up);
}

void Camera::ProcessKeyboard(CameraMovement direction, float deltaTime)
{
    float velocity = MovementSpeed * deltaTime;
    switch (direction) {
        case CameraMovement::FORWARD:  Position += Front  * velocity; break;
        case CameraMovement::BACKWARD: Position -= Front  * velocity; break;
        case CameraMovement::LEFT:     Position -= Right  * velocity; break;
        case CameraMovement::RIGHT:    Position += Right  * velocity; break;
        case CameraMovement::UP:       Position += WorldUp* velocity; break;
        case CameraMovement::DOWN:     Position -= WorldUp* velocity; break;
    }
}

void Camera::ProcessMouseMovement(float xoffset, float yoffset, bool constrainPitch)
{
    xoffset *= MouseSensitivity;
    yoffset *= MouseSensitivity;

    Yaw   += xoffset;
    Pitch += yoffset;

    if (constrainPitch) {
        if (Pitch > 89.f)  Pitch = 89.f;
        if (Pitch < -89.f) Pitch = -89.f;
    }
    updateCameraVectors();
}

void Camera::ProcessMouseScroll(float yoffset)
{
    Zoom = Zoom - yoffset;
    if (Zoom < 1.f)  Zoom = 1.f;
    if (Zoom > 90.f) Zoom = 90.f;
}

void Camera::updateCameraVectors()
{
    glm::vec3 front;
    front.x = cos(glm::radians(Yaw)) * cos(glm::radians(Pitch));
    front.y = sin(glm::radians(Pitch));
    front.z = sin(glm::radians(Yaw)) * cos(glm::radians(Pitch));
    Front = glm::normalize(front);
    Right = glm::normalize(glm::cross(Front, WorldUp));
    Up    = glm::normalize(glm::cross(Right, Front));
}
