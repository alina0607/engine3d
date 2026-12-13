//------------------------------------------------------------------------------
// Mat4.h
// 4x4 float matrix for 3D transforms.
//
// Storage is COLUMN-MAJOR, which is what OpenGL expects, so the array can be
// passed to glUniformMatrix4fv with transpose = GL_FALSE.
// (CS529's DGL_Mat4 was row-major: translation lived in m[0][3], m[1][3].
//  Here translation lives in m[12], m[13], m[14].)
//
// Always read and write elements through At(row, col) so the storage order
// never leaks into math code.
//
// Conventions: right-handed, camera looks down -Z, clip-space depth -1..1.
//------------------------------------------------------------------------------
#pragma once

#include "Math/Vec3.h"

#include <cmath>

namespace Engine
{
    struct Mat4
    {
        // clang-format off
        float m[16] = { 1, 0, 0, 0,
                        0, 1, 0, 0,
                        0, 0, 1, 0,
                        0, 0, 0, 1 };
        // clang-format on

        float& At(int row, int col) { return m[col * 4 + row]; }
        const float& At(int row, int col) const { return m[col * 4 + row]; }
        const float* Data() const { return m; }

        static Mat4 Identity() { return Mat4{}; }

        static Mat4 Zero()
        {
            Mat4 r;
            for (float& v : r.m)
                v = 0.0f;
            return r;
        }

        // C = A * B: B is applied to a vector first, then A.
        Mat4 operator*(const Mat4& b) const
        {
            Mat4 r = Zero();
            for (int row = 0; row < 4; ++row)
                for (int col = 0; col < 4; ++col)
                    for (int k = 0; k < 4; ++k)
                        r.At(row, col) += At(row, k) * b.At(k, col);
            return r;
        }

        // Transforms a point (w = 1), so translation applies.
        Vec3 TransformPoint(const Vec3& p) const
        {
            return {At(0, 0) * p.x + At(0, 1) * p.y + At(0, 2) * p.z + At(0, 3),
                    At(1, 0) * p.x + At(1, 1) * p.y + At(1, 2) * p.z + At(1, 3),
                    At(2, 0) * p.x + At(2, 1) * p.y + At(2, 2) * p.z + At(2, 3)};
        }

        static Mat4 Translation(const Vec3& t)
        {
            Mat4 r;
            r.At(0, 3) = t.x;
            r.At(1, 3) = t.y;
            r.At(2, 3) = t.z;
            return r;
        }

        static Mat4 Scale(const Vec3& s)
        {
            Mat4 r;
            r.At(0, 0) = s.x;
            r.At(1, 1) = s.y;
            r.At(2, 2) = s.z;
            return r;
        }

        // Rotation about the X axis; positive angle turns +Y toward +Z.
        static Mat4 RotationX(float radians)
        {
            const float c = std::cos(radians);
            const float s = std::sin(radians);
            Mat4 r;
            r.At(1, 1) = c;
            r.At(1, 2) = -s;
            r.At(2, 1) = s;
            r.At(2, 2) = c;
            return r;
        }

        // Rotation about the Y axis; positive angle turns +Z toward +X.
        static Mat4 RotationY(float radians)
        {
            const float c = std::cos(radians);
            const float s = std::sin(radians);
            Mat4 r;
            r.At(0, 0) = c;
            r.At(0, 2) = s;
            r.At(2, 0) = -s;
            r.At(2, 2) = c;
            return r;
        }

        // Rotation about the Z axis; positive angle turns +X toward +Y.
        static Mat4 RotationZ(float radians)
        {
            const float c = std::cos(radians);
            const float s = std::sin(radians);
            Mat4 r;
            r.At(0, 0) = c;
            r.At(0, 1) = -s;
            r.At(1, 0) = s;
            r.At(1, 1) = c;
            return r;
        }

        // Perspective projection (same result as gluPerspective / glm::perspective).
        // fovY is the full vertical field of view in radians.
        static Mat4 Perspective(float fovY, float aspect, float zNear, float zFar)
        {
            const float f = 1.0f / std::tan(fovY * 0.5f);
            Mat4 r = Zero();
            r.At(0, 0) = f / aspect;
            r.At(1, 1) = f;
            r.At(2, 2) = (zFar + zNear) / (zNear - zFar);
            r.At(2, 3) = (2.0f * zFar * zNear) / (zNear - zFar);
            r.At(3, 2) = -1.0f;
            return r;
        }

        // View matrix: moves the world so the camera sits at the origin looking down -Z.
        static Mat4 LookAt(const Vec3& eye, const Vec3& target, const Vec3& up)
        {
            const Vec3 f = Normalize(target - eye); // forward
            const Vec3 s = Normalize(Cross(f, up)); // right
            const Vec3 u = Cross(s, f);             // true up

            Mat4 r;
            r.At(0, 0) = s.x;
            r.At(0, 1) = s.y;
            r.At(0, 2) = s.z;
            r.At(0, 3) = -Dot(s, eye);
            r.At(1, 0) = u.x;
            r.At(1, 1) = u.y;
            r.At(1, 2) = u.z;
            r.At(1, 3) = -Dot(u, eye);
            r.At(2, 0) = -f.x;
            r.At(2, 1) = -f.y;
            r.At(2, 2) = -f.z;
            r.At(2, 3) = Dot(f, eye);
            return r;
        }
    };
} // namespace Engine
