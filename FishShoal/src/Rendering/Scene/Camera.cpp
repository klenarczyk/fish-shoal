#include "Camera.h"

#include "Core/MouseRay.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>

Camera::Camera(const glm::vec3& target, float distance, float yawDeg, float pitchDeg, float fovDeg)
    : m_target{ target },
    m_distance{ distance },
    m_yawDeg{ yawDeg },
    m_pitchDeg{ pitchDeg },
    m_fovDeg{ fovDeg }
{ 
}

void Camera::Rotate(float deltaYawDeg, float deltaPitchDeg)
{
    m_yawDeg += deltaYawDeg;
    m_pitchDeg = std::clamp(m_pitchDeg + deltaPitchDeg, -85.0f, 85.0f);
}

void Camera::Zoom(float deltaDistance)
{
    m_distance = std::clamp(m_distance + deltaDistance, 25.0f, 2500.0f);
}

void Camera::SetAspectRatio(float aspectRatio)
{
    if (aspectRatio <= 0.0f) return;
    m_aspectRatio = aspectRatio;
}

glm::vec3 Camera::GetPosition() const
{
    const float yawRad = glm::radians(m_yawDeg);
    const float pitchRad = glm::radians(m_pitchDeg);
    
    glm::vec3 offset;
    offset.x = m_distance * std::cos(pitchRad) * std::cos(yawRad);
    offset.y = m_distance * std::sin(pitchRad);
    offset.z = m_distance * std::cos(pitchRad) * std::sin(yawRad);

    return m_target + offset;
}

glm::mat4 Camera::GetViewMatrix() const
{
    return glm::lookAt(GetPosition(), m_target, glm::vec3(0.0f, 1.0f, 0.0f));
}

glm::mat4 Camera::GetProjectionMatrix(float nearPlane, float farPlane) const
{
    return glm::perspective(glm::radians(m_fovDeg), m_aspectRatio, nearPlane, farPlane);
}

MouseRay Camera::ScreenToWorldRay(
    float mouseX, float mouseY,
    int viewportWidth, int viewportHeight) const
{
    if (viewportWidth <= 0 || viewportHeight <= 0)
    {
        glm::vec3 origin = GetPosition();
        glm::vec3 direction = glm::normalize(m_target - origin);

        return MouseRay
        { 
            origin[0], origin[1], origin[2],
            direction[0], direction[1], direction[2]
        };
    }

    const float ndcX = (2.0f * mouseX) / static_cast<float>(viewportWidth) - 1.0f;
    const float ndcY = 1.0f - (2.0f * mouseY) / static_cast<float>(viewportHeight);

    const glm::mat4 invVP = glm::inverse(GetProjectionMatrix() * GetViewMatrix());

    // Unproject the Normalized Device Coordinates at the near and far planes.
    glm::vec4 nearWorld = invVP * glm::vec4(ndcX, ndcY, -1.0f, 1.0f);
    glm::vec4 farWorld = invVP * glm::vec4(ndcX, ndcY, 1.0f, 1.0f);
    
    nearWorld /= nearWorld.w;
    farWorld /= farWorld.w;

    glm::vec3 origin(nearWorld);
    glm::vec3 direction = glm::normalize(glm::vec3(farWorld) - origin);

    return MouseRay
    { 
        origin[0], origin[1], origin[2],
        direction[0], direction[1], direction[2]
    };
}