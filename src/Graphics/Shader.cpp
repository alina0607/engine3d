//------------------------------------------------------------------------------
// Shader.cpp
//------------------------------------------------------------------------------
#include "Graphics/Shader.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <vector>

namespace
{
    bool ReadFile(const std::string& path, std::string& out)
    {
        std::ifstream file(path, std::ios::binary);
        if (!file)
        {
            std::fprintf(stderr, "Cannot open shader file: %s\n", path.c_str());
            return false;
        }
        std::ostringstream ss;
        ss << file.rdbuf();
        out = ss.str();
        return true;
    }

    GLuint Compile(GLenum type, const std::string& source)
    {
        GLuint shader = glCreateShader(type);
        const GLchar* text = source.c_str();
        glShaderSource(shader, 1, &text, nullptr);
        glCompileShader(shader);

        GLint ok = GL_FALSE;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
        if (ok != GL_TRUE)
        {
            GLint length = 0;
            glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
            std::vector<GLchar> log(static_cast<size_t>(std::max(length, 1)));
            glGetShaderInfoLog(shader, length, nullptr, log.data());
            std::fprintf(stderr, "%s shader compile error:\n%s\n",
                         type == GL_VERTEX_SHADER ? "Vertex" : "Fragment", log.data());
            glDeleteShader(shader);
            return 0;
        }
        return shader;
    }
} // namespace

namespace Engine
{
    Shader::~Shader()
    {
        if (program != 0)
        {
            glDeleteProgram(program);
        }
    }

    bool Shader::LoadFromFiles(const std::string& vertexPath, const std::string& fragmentPath)
    {
        std::string vs;
        std::string fs;
        if (!ReadFile(vertexPath, vs) || !ReadFile(fragmentPath, fs))
        {
            return false;
        }
        return LoadFromSource(vs, fs);
    }

    bool Shader::LoadFromSource(const std::string& vertexSource, const std::string& fragmentSource)
    {
        GLuint vs = Compile(GL_VERTEX_SHADER, vertexSource);
        GLuint fs = Compile(GL_FRAGMENT_SHADER, fragmentSource);
        if (vs == 0 || fs == 0)
        {
            if (vs != 0) glDeleteShader(vs);
            if (fs != 0) glDeleteShader(fs);
            return false;
        }

        GLuint linked = glCreateProgram();
        glAttachShader(linked, vs);
        glAttachShader(linked, fs);
        glLinkProgram(linked);
        // The program keeps its own copy; the shader objects are no longer needed.
        glDeleteShader(vs);
        glDeleteShader(fs);

        GLint ok = GL_FALSE;
        glGetProgramiv(linked, GL_LINK_STATUS, &ok);
        if (ok != GL_TRUE)
        {
            GLint length = 0;
            glGetProgramiv(linked, GL_INFO_LOG_LENGTH, &length);
            std::vector<GLchar> log(static_cast<size_t>(std::max(length, 1)));
            glGetProgramInfoLog(linked, length, nullptr, log.data());
            std::fprintf(stderr, "Shader link error:\n%s\n", log.data());
            glDeleteProgram(linked);
            return false;
        }

        if (program != 0)
        {
            glDeleteProgram(program);
        }
        program = linked;
        return true;
    }

    void Shader::Use() const
    {
        glUseProgram(program);
    }

    void Shader::SetMat4(const char* name, const Mat4& value) const
    {
        const GLint loc = glGetUniformLocation(program, name);
        if (loc >= 0) glUniformMatrix4fv(loc, 1, GL_FALSE, value.Data());
    }

    void Shader::SetVec3(const char* name, const Vec3& value) const
    {
        const GLint loc = glGetUniformLocation(program, name);
        if (loc >= 0) glUniform3fv(loc, 1, value.Data());
    }

    void Shader::SetFloat(const char* name, float value) const
    {
        const GLint loc = glGetUniformLocation(program, name);
        if (loc >= 0) glUniform1f(loc, value);
    }
} // namespace Engine
