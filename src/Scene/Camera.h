//------------------------------------------------------------------------------
// Camera.h
// A perspective "fly" camera described by a position plus yaw/pitch angles.
//
// yaw = 0, pitch = 0 looks down -Z (OpenGL's default viewing direction).
// Positive yaw turns right, positive pitch looks up.
//------------------------------------------------------------------------------
#pragma once

#include "Math/Mat4.h"

namespace Engine
{
    class Window;

    class Camera
    {
      public:
        Vec3 position{0.0f, 0.0f, 5.0f};
        float yaw = 0.0f;        // radians
        float pitch = 0.0f;      // radians, clamped to just under +/-90 degrees
        float fovY = 1.0471976f; // 60 degrees
        float zNear = 0.1f;
        float zFar = 200.0f;

        float moveSpeed = 4.0f;   // units per second
        float lookSpeed = 0.005f; // radians per pixel of mouse movement

        Vec3 Forward() const;
        Vec3 Right() const;

        // Points the camera at a target (sets yaw and pitch).
        void LookAt(const Vec3& target);

        Mat4 ViewMatrix() const;
        Mat4 ProjectionMatrix(float aspect) const;

        // WASD to move, Q/E down/up, Shift to go faster, hold the right mouse
        // button and drag to look around.
        void UpdateFromInput(const Window& window, float dt);
    };
} // namespace Engine
