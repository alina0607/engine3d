//------------------------------------------------------------------------------
// Vec3.h
// Three-component float vector (the 3D counterpart of CS529's Vector2D).
//------------------------------------------------------------------------------
#pragma once

#include <cmath>

namespace Engine
{
    struct Vec3
    {
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;

        constexpr Vec3() = default;
        constexpr Vec3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}

        constexpr Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
        constexpr Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
        constexpr Vec3 operator*(float s) const { return {x * s, y * s, z * s}; }
        constexpr Vec3 operator-() const { return {-x, -y, -z}; }
        Vec3& operator+=(const Vec3& o)
        {
            x += o.x;
            y += o.y;
            z += o.z;
            return *this;
        }
        Vec3& operator-=(const Vec3& o)
        {
            x -= o.x;
            y -= o.y;
            z -= o.z;
            return *this;
        }

        const float* Data() const { return &x; }
    };

    constexpr float Dot(const Vec3& a, const Vec3& b)
    {
        return a.x * b.x + a.y * b.y + a.z * b.z;
    }

    // Right-handed: Cross(X, Y) == Z.
    constexpr Vec3 Cross(const Vec3& a, const Vec3& b)
    {
        return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
    }

    inline float Length(const Vec3& v)
    {
        return std::sqrt(Dot(v, v));
    }

    // Returns the zero vector unchanged instead of dividing by zero.
    inline Vec3 Normalize(const Vec3& v)
    {
        const float len = Length(v);
        return (len > 0.0f) ? v * (1.0f / len) : v;
    }
} // namespace Engine
