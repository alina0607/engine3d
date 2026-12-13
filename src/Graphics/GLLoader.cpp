//------------------------------------------------------------------------------
// GLLoader.cpp
// Looks up every function in ENGINE_GL_FUNCTIONS through GLFW.
// On macOS (without ENGINE_USE_GL_LOADER) this does nothing and returns true.
//------------------------------------------------------------------------------
#include "Graphics/GL.h"

#include <GLFW/glfw3.h>
#include <cstdio>

#if ENGINE_GL_LOADER_ACTIVE

#define ENGINE_GL_DEFINE(ret, name, params) PFN_engine_gl##name engine_gl##name = nullptr;
ENGINE_GL_FUNCTIONS(ENGINE_GL_DEFINE)
#undef ENGINE_GL_DEFINE

bool Engine::GL::LoadFunctions()
{
    bool ok = true;

#define ENGINE_GL_LOAD(ret, name, params)                                                                    \
    engine_gl##name = reinterpret_cast<PFN_engine_gl##name>(glfwGetProcAddress("gl" #name));                 \
    if (engine_gl##name == nullptr)                                                                          \
    {                                                                                                        \
        std::fprintf(stderr, "OpenGL function not found: gl%s\n", #name);                                    \
        ok = false;                                                                                          \
    }
    ENGINE_GL_FUNCTIONS(ENGINE_GL_LOAD)
#undef ENGINE_GL_LOAD

    return ok;
}

#else

bool Engine::GL::LoadFunctions()
{
    return true;
}

#endif
