//------------------------------------------------------------------------------
// Camera.cpp
//------------------------------------------------------------------------------
#include "Scene/Camera.h"

#include "Platform/Window.h"

#include <GLFW/glfw3.h>
#include <algorithm>
#include <cmath>

namespace Engine
{
    namespace
    {
        constexpr Vec3 kWorldUp{0.0f, 1.0f, 0.0f};
        constexpr float kMaxPitch = 1.55f; // about 89 degrees; at 90 Cross(forward, up) would be zero
    } // namespace

    Vec3 Camera::Forward() const
    {
        const float cp = std::cos(pitch);
        return {std::sin(yaw) * cp, std::sin(pitch), -std::cos(yaw) * cp};
    }

    Vec3 Camera::Right() const
    {
        return Normalize(Cross(Forward(), kWorldUp));
    }

    void Camera::LookAt(const Vec3& target)
    {
        const Vec3 d = Normalize(target - position);
        yaw = std::atan2(d.x, -d.z);
        pitch = std::clamp(std::asin(std::clamp(d.y, -1.0f, 1.0f)), -kMaxPitch, kMaxPitch);
    }

    Mat4 Camera::ViewMatrix() const
    {
        return Mat4::LookAt(position, position + Forward(), kWorldUp);
    }

    Mat4 Camera::ProjectionMatrix(float aspect) const
    {
        return Mat4::Perspective(fovY, aspect, zNear, zFar);
    }

    void Camera::UpdateFromInput(const Window& window, float dt)
    {
        if (window.MouseDown(GLFW_MOUSE_BUTTON_RIGHT))
        {
            yaw += window.MouseDeltaX() * lookSpeed;
            pitch -= window.MouseDeltaY() * lookSpeed; // screen Y grows downward
            pitch = std::clamp(pitch, -kMaxPitch, kMaxPitch);
        }

        Vec3 move{};
        if (window.KeyDown(GLFW_KEY_W)) move += Forward();
        if (window.KeyDown(GLFW_KEY_S)) move -= Forward();
        if (window.KeyDown(GLFW_KEY_D)) move += Right();
        if (window.KeyDown(GLFW_KEY_A)) move -= Right();
        if (window.KeyDown(GLFW_KEY_E)) move += kWorldUp;
        if (window.KeyDown(GLFW_KEY_Q)) move -= kWorldUp;

        float speed = moveSpeed;
        if (window.KeyDown(GLFW_KEY_LEFT_SHIFT)) speed *= 3.0f;

        // Normalize so moving diagonally isn't faster than moving straight.
        position += Normalize(move) * (speed * dt);
    }
} // namespace Engine
