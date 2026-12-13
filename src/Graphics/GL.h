//------------------------------------------------------------------------------
// GL.h
// The single place that includes OpenGL. Every other file includes this one.
//
// macOS:          <OpenGL/gl3.h> declares all of OpenGL 4.1 and the system
//                 library exports every function, so nothing else is needed.
// Windows/Linux:  the system only exports OpenGL 1.1. Everything newer
//                 (buffers, shaders, vertex arrays) must be looked up at runtime
//                 after a context exists. GLLoader.cpp does that; the list of
//                 functions lives in ENGINE_GL_FUNCTIONS below.
//------------------------------------------------------------------------------
#pragma once

#if defined(__APPLE__)
#include <OpenGL/gl3.h>
#elif defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <GL/gl.h>
#include <windows.h>
#else
#define GL_GLEXT_LEGACY // keep <GL/gl.h> from pulling in glext.h prototypes
#include <GL/gl.h>
#endif

#include <cstddef>

#ifndef APIENTRY
#define APIENTRY
#endif

#if defined(ENGINE_USE_GL_LOADER) || !defined(__APPLE__)
#define ENGINE_GL_LOADER_ACTIVE 1
#endif

#if ENGINE_GL_LOADER_ACTIVE

// Types that <GL/gl.h> (OpenGL 1.1) does not define.
#if !defined(__APPLE__)
typedef char GLchar;
typedef std::ptrdiff_t GLsizeiptr;
typedef std::ptrdiff_t GLintptr;
#endif

// Constants newer than OpenGL 1.1 that this engine uses.
#ifndef GL_ARRAY_BUFFER
#define GL_ARRAY_BUFFER 0x8892
#define GL_ELEMENT_ARRAY_BUFFER 0x8893
#define GL_STATIC_DRAW 0x88E4
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_VERTEX_SHADER 0x8B31
#define GL_COMPILE_STATUS 0x8B81
#define GL_LINK_STATUS 0x8B82
#define GL_INFO_LOG_LENGTH 0x8B84
#define GL_SHADING_LANGUAGE_VERSION 0x8B8C
#endif

// X-macro: return type, name (without the gl prefix), parameter list.
// To use another OpenGL 2.0+ function, add one line here.
// clang-format off
#define ENGINE_GL_FUNCTIONS(X)                                                                                                             \
    X(void,   GenVertexArrays,         (GLsizei n, GLuint* arrays))                                                                        \
    X(void,   BindVertexArray,         (GLuint array))                                                                                     \
    X(void,   DeleteVertexArrays,      (GLsizei n, const GLuint* arrays))                                                                  \
    X(void,   GenBuffers,              (GLsizei n, GLuint* buffers))                                                                       \
    X(void,   BindBuffer,              (GLenum target, GLuint buffer))                                                                     \
    X(void,   BufferData,              (GLenum target, GLsizeiptr size, const void* data, GLenum usage))                                   \
    X(void,   DeleteBuffers,           (GLsizei n, const GLuint* buffers))                                                                 \
    X(void,   VertexAttribPointer,     (GLuint index, GLint size, GLenum type, GLboolean normalized, GLsizei stride, const void* pointer)) \
    X(void,   EnableVertexAttribArray, (GLuint index))                                                                                     \
    X(GLuint, CreateShader,            (GLenum type))                                                                                      \
    X(void,   ShaderSource,            (GLuint shader, GLsizei count, const GLchar* const* string, const GLint* length))                   \
    X(void,   CompileShader,           (GLuint shader))                                                                                    \
    X(void,   GetShaderiv,             (GLuint shader, GLenum pname, GLint* params))                                                       \
    X(void,   GetShaderInfoLog,        (GLuint shader, GLsizei bufSize, GLsizei* length, GLchar* infoLog))                                 \
    X(void,   DeleteShader,            (GLuint shader))                                                                                    \
    X(GLuint, CreateProgram,           (void))                                                                                             \
    X(void,   AttachShader,            (GLuint program, GLuint shader))                                                                    \
    X(void,   LinkProgram,             (GLuint program))                                                                                   \
    X(void,   GetProgramiv,            (GLuint program, GLenum pname, GLint* params))                                                      \
    X(void,   GetProgramInfoLog,       (GLuint program, GLsizei bufSize, GLsizei* length, GLchar* infoLog))                                \
    X(void,   DeleteProgram,           (GLuint program))                                                                                   \
    X(void,   UseProgram,              (GLuint program))                                                                                   \
    X(GLint,  GetUniformLocation,      (GLuint program, const GLchar* name))                                                               \
    X(void,   UniformMatrix4fv,        (GLint location, GLsizei count, GLboolean transpose, const GLfloat* value))                         \
    X(void,   Uniform3fv,              (GLint location, GLsizei count, const GLfloat* value))                                              \
    X(void,   Uniform1f,               (GLint location, GLfloat v0))
// clang-format on

// Declare one pointer per function (engine_glGenBuffers, ...) and redirect the
// usual name to it, so the rest of the code just writes glGenBuffers(...).
#define ENGINE_GL_DECLARE(ret, name, params)                                                                 \
    typedef ret(APIENTRY* PFN_engine_gl##name) params;                                                       \
    extern PFN_engine_gl##name engine_gl##name;
ENGINE_GL_FUNCTIONS(ENGINE_GL_DECLARE)
#undef ENGINE_GL_DECLARE

#define glGenVertexArrays engine_glGenVertexArrays
#define glBindVertexArray engine_glBindVertexArray
#define glDeleteVertexArrays engine_glDeleteVertexArrays
#define glGenBuffers engine_glGenBuffers
#define glBindBuffer engine_glBindBuffer
#define glBufferData engine_glBufferData
#define glDeleteBuffers engine_glDeleteBuffers
#define glVertexAttribPointer engine_glVertexAttribPointer
#define glEnableVertexAttribArray engine_glEnableVertexAttribArray
#define glCreateShader engine_glCreateShader
#define glShaderSource engine_glShaderSource
#define glCompileShader engine_glCompileShader
#define glGetShaderiv engine_glGetShaderiv
#define glGetShaderInfoLog engine_glGetShaderInfoLog
#define glDeleteShader engine_glDeleteShader
#define glCreateProgram engine_glCreateProgram
#define glAttachShader engine_glAttachShader
#define glLinkProgram engine_glLinkProgram
#define glGetProgramiv engine_glGetProgramiv
#define glGetProgramInfoLog engine_glGetProgramInfoLog
#define glDeleteProgram engine_glDeleteProgram
#define glUseProgram engine_glUseProgram
#define glGetUniformLocation engine_glGetUniformLocation
#define glUniformMatrix4fv engine_glUniformMatrix4fv
#define glUniform3fv engine_glUniform3fv
#define glUniform1f engine_glUniform1f

#endif // ENGINE_GL_LOADER_ACTIVE

namespace Engine::GL
{
    // Must be called once, after the OpenGL context is current.
    // Returns false (and prints the missing name) if a function is unavailable.
    bool LoadFunctions();
} // namespace Engine::GL
