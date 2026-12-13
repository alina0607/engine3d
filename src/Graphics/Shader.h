//------------------------------------------------------------------------------
// Shader.h
// A linked vertex + fragment shader program.
//------------------------------------------------------------------------------
#pragma once

#include "Graphics/GL.h"
#include "Math/Mat4.h"

#include <string>

namespace Engine
{
    class Shader
    {
      public:
        Shader() = default;
        ~Shader();

        Shader(const Shader&) = delete;
        Shader& operator=(const Shader&) = delete;

        // Reads, compiles and links the two files. Prints the GLSL error log and
        // returns false on failure.
        bool LoadFromFiles(const std::string& vertexPath, const std::string& fragmentPath);
        bool LoadFromSource(const std::string& vertexSource, const std::string& fragmentSource);

        void Use() const;

        // Silently ignores uniforms the compiler optimized away (location -1).
        void SetMat4(const char* name, const Mat4& value) const;
        void SetVec3(const char* name, const Vec3& value) const;
        void SetFloat(const char* name, float value) const;

      private:
        GLuint program = 0;
    };
} // namespace Engine
