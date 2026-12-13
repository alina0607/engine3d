//------------------------------------------------------------------------------
// Mesh.h
// Vertex + index data uploaded to the GPU (a VAO with one VBO and one EBO).
// Phase 1 vertices carry position, normal and color; phase 2 will add UVs for
// textures loaded from glTF.
//------------------------------------------------------------------------------
#pragma once

#include "Graphics/GL.h"
#include "Math/Vec3.h"

#include <cstdint>
#include <vector>

namespace Engine
{
    struct Vertex
    {
        Vec3 position;
        Vec3 normal;
        Vec3 color;
    };

    class Mesh
    {
      public:
        Mesh() = default;
        ~Mesh();

        Mesh(const Mesh&) = delete;
        Mesh& operator=(const Mesh&) = delete;
        Mesh(Mesh&& other) noexcept;
        Mesh& operator=(Mesh&& other) noexcept;

        void Upload(const std::vector<Vertex>& vertices, const std::vector<uint32_t>& indices);
        void Draw() const;

        uint32_t IndexCount() const { return indexCount; }

        // Unit cube centered at the origin (edges from -0.5 to 0.5).
        // Each face has its own 4 vertices so it can have its own normal and color:
        // 6 faces x 4 = 24 vertices, 6 faces x 2 triangles x 3 = 36 indices.
        static Mesh CreateCube();

        // Flat square on the XZ plane, facing +Y, centered at the origin.
        static Mesh CreatePlane(float size, const Vec3& color);

      private:
        void Release();

        GLuint vao = 0;
        GLuint vbo = 0;
        GLuint ebo = 0;
        uint32_t indexCount = 0;
    };
} // namespace Engine
