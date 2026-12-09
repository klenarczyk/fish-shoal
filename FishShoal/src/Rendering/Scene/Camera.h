#pragma once

#include <glm/glm.hpp>

struct MouseRay;

class Camera
{
public:
    Camera(
        const glm::vec3& target = glm::vec3(0.0f),
        float distance = 550.0f,
        float yawDeg = 35.0f,
        float pitchDeg = 20.0f,
        float fovDeg = 45.0f
    );

    void Rotate(float deltaYawDeg, float deltaPitchDeg);
    void Zoom(float deltaDistance);
    void SetAspectRatio(float aspectRatio);

    glm::mat4 GetViewMatrix() const;
    glm::mat4 GetProjectionMatrix(float nearPlane = 0.1f, float farPlane = 3000.0f) const;

    glm::vec3 GetPosition() const;
    glm::vec3 GetTarget() const { return m_target; }

    MouseRay ScreenToWorldRay(float mouseX, float mouseY, int viewportWidth, int viewportHeight) const;

private:
    glm::vec3 m_target{ 0.0f };
    float m_distance = 550.0f;

    float m_yawDeg = 35.0f;
    float m_pitchDeg = 20.0f;
    float m_fovDeg = 45.0f;

    float m_aspectRatio = 16.0f / 9.0f;
};