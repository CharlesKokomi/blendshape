#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/constants.hpp>

/// Simple orbit camera for 3D model inspection
class Camera {
public:
    Camera()
        : m_eye(0.0f, 0.5f, 5.5f)
        , m_center(0.0f, 0.0f, 0.0f)
        , m_up(0.0f, 1.0f, 0.0f)
        , m_fov(glm::radians(50.0f))
        , m_near(0.1f)
        , m_far(100.0f) {}

    /// Set perspective projection
    void setPerspective(float width, float height) {
        m_aspect = width / height;
        m_viewMatrix = glm::lookAt(m_eye, m_center, m_up);
        m_projMatrix = glm::perspective(m_fov, m_aspect, m_near, m_far);
    }

    /// Orbit around the center point
    /// @param deltaX Horizontal mouse delta
    /// @param deltaY Vertical mouse delta
    void orbit(float deltaX, float deltaY) {
        // Compute spherical coordinates around center
        glm::vec3 dir = m_eye - m_center;
        float radius = glm::length(dir);

        float theta = std::atan2(dir.x, dir.z);   // azimuth
        float phi = std::asin(dir.y / radius);     // elevation

        theta += deltaX * 0.005f;
        phi -= deltaY * 0.005f;

        // Clamp elevation to avoid flipping
        const float maxPhi = glm::half_pi<float>() - 0.05f;
        phi = glm::clamp(phi, -maxPhi, maxPhi);

        // Convert back to Cartesian
        m_eye.x = m_center.x + radius * std::cos(phi) * std::sin(theta);
        m_eye.y = m_center.y + radius * std::sin(phi);
        m_eye.z = m_center.z + radius * std::cos(phi) * std::cos(theta);
    }

    /// Zoom in/out
    void zoom(float delta) {
        glm::vec3 dir = m_eye - m_center;
        float radius = glm::length(dir);
        radius -= delta * 0.1f;
        radius = glm::clamp(radius, 0.5f, 20.0f);

        dir = glm::normalize(dir) * radius;
        m_eye = m_center + dir;
    }

    /// Get view-projection matrix
    glm::mat4 viewProjMatrix() const {
        return m_projMatrix * m_viewMatrix;
    }

    glm::mat4 viewMatrix() const { return m_viewMatrix; }
    glm::mat4 projMatrix() const { return m_projMatrix; }

    glm::vec3 eye() const { return m_eye; }
    glm::vec3 center() const { return m_center; }

    /// Reset to default view
    void reset() {
        m_eye = glm::vec3(0.0f, 0.5f, 5.5f);
        m_center = glm::vec3(0.0f, 0.0f, 0.0f);
        m_up = glm::vec3(0.0f, 1.0f, 0.0f);
    }

private:
    glm::vec3 m_eye;
    glm::vec3 m_center;
    glm::vec3 m_up;
    float m_fov;
    float m_aspect = 1.0f;
    float m_near;
    float m_far;

    glm::mat4 m_viewMatrix{1.0f};
    glm::mat4 m_projMatrix{1.0f};
};
