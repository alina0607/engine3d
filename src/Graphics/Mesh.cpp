//------------------------------------------------------------------------------
// Mesh.cpp
//------------------------------------------------------------------------------
#include "Graphics/Mesh.h"

#include <cstddef>
#include <utility>

namespace
{
    // glVertexAttribPointer takes the attribute's byte offset inside the bound
    // buffer disguised as a pointer (a legacy of OpenGL 1.x client arrays).
    // The integer-to-pointer cast is what the API requires.
    const void* BufferOffset(size_t bytes)
    {
        return reinterpret_cast<const void*>(bytes); // NOLINT(performance-no-int-to-ptr)
    }
} // namespace

namespace Engine
{
    Mesh::~Mesh()
    {
        Release();
    }

    Mesh::Mesh(Mesh&& other) noexcept
    {
        *this = std::move(other);
    }

    Mesh& Mesh::operator=(Mesh&& other) noexcept
    {
        if (this != &other)
        {
            Release();
            vao = std::exchange(other.vao, 0);
            vbo = std::exchange(other.vbo, 0);
            ebo = std::exchange(other.ebo, 0);
            indexCount = std::exchange(other.indexCount, 0);
        }
        return *this;
    }

    void Mesh::Release()
    {
        if (ebo != 0) glDeleteBuffers(1, &ebo);
        if (vbo != 0) glDeleteBuffers(1, &vbo);
        if (vao != 0) glDeleteVertexArrays(1, &vao);
        vao = vbo = ebo = 0;
        indexCount = 0;
    }

    void Mesh::Upload(const std::vector<Vertex>& vertices, const std::vector<uint32_t>& indices)
    {
        Release();

        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glGenBuffers(1, &ebo);

        // The VAO records the buffer bindings and attribute layout below,
        // so Draw() only has to bind the VAO.
        glBindVertexArray(vao);

        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)),
                     vertices.data(), GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(indices.size() * sizeof(uint32_t)),
                     indices.data(), GL_STATIC_DRAW);

        // Attribute locations match "layout(location = N)" in the vertex shader.
        const GLsizei stride = sizeof(Vertex);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, BufferOffset(offsetof(Vertex, position)));
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, BufferOffset(offsetof(Vertex, normal)));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, stride, BufferOffset(offsetof(Vertex, color)));
        glEnableVertexAttribArray(2);

        glBindVertexArray(0);
        indexCount = static_cast<uint32_t>(indices.size());
    }

    void Mesh::Draw() const
    {
        glBindVertexArray(vao);
        glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indexCount), GL_UNSIGNED_INT, nullptr);
        glBindVertexArray(0);
    }

    Mesh Mesh::CreateCube()
    {
        struct Face
        {
            Vec3 normal;
            Vec3 u; // in-face axis 1
            Vec3 v; // in-face axis 2, with Cross(u, v) == normal
            Vec3 color;
        };

        // Colors follow the axis: X = red, Y = green, Z = blue (darker on the negative side),
        // so the orientation of the cube is readable in a screenshot.
        const Face faces[6] = {
            {{1, 0, 0}, {0, 0, -1}, {0, 1, 0}, {0.90f, 0.25f, 0.25f}},  // +X
            {{-1, 0, 0}, {0, 0, 1}, {0, 1, 0}, {0.45f, 0.12f, 0.12f}},  // -X
            {{0, 1, 0}, {1, 0, 0}, {0, 0, -1}, {0.30f, 0.85f, 0.35f}},  // +Y
            {{0, -1, 0}, {1, 0, 0}, {0, 0, 1}, {0.15f, 0.42f, 0.18f}},  // -Y
            {{0, 0, 1}, {1, 0, 0}, {0, 1, 0}, {0.30f, 0.45f, 0.95f}},   // +Z
            {{0, 0, -1}, {-1, 0, 0}, {0, 1, 0}, {0.15f, 0.22f, 0.48f}}, // -Z
        };

        std::vector<Vertex> vertices;
        std::vector<uint32_t> indices;
        vertices.reserve(24);
        indices.reserve(36);

        for (const Face& f : faces)
        {
            const auto base = static_cast<uint32_t>(vertices.size());
            const Vec3 center = f.normal * 0.5f;
            // Corners in counter-clockwise order when seen from outside the cube
            // (OpenGL's default front face).
            const float corners[4][2] = {{-0.5f, -0.5f}, {0.5f, -0.5f}, {0.5f, 0.5f}, {-0.5f, 0.5f}};
            for (const auto& c : corners)
            {
                vertices.push_back({center + f.u * c[0] + f.v * c[1], f.normal, f.color});
            }
            indices.insert(indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
        }

        Mesh mesh;
        mesh.Upload(vertices, indices);
        return mesh;
    }

    Mesh Mesh::CreatePlane(float size, const Vec3& color)
    {
        const float h = size * 0.5f;
        const Vec3 up{0, 1, 0};
        const std::vector<Vertex> vertices = {
            {{-h, 0, h}, up, color},
            {{h, 0, h}, up, color},
            {{h, 0, -h}, up, color},
            {{-h, 0, -h}, up, color},
        };
        const std::vector<uint32_t> indices = {0, 1, 2, 0, 2, 3};

        Mesh mesh;
        mesh.Upload(vertices, indices);
        return mesh;
    }
} // namespace Engine
