//------------------------------------------------------------------------------
// Window.cpp
//------------------------------------------------------------------------------
#include "Platform/Window.h"

#include "Graphics/GL.h"

#include <GLFW/glfw3.h>
#include <algorithm>
#include <cstdio>

namespace
{
    void OnGlfwError(int code, const char* description)
    {
        std::fprintf(stderr, "GLFW error %d: %s\n", code, description);
    }
} // namespace

namespace Engine
{
    Window::~Window()
    {
        if (handle != nullptr)
        {
            glfwDestroyWindow(handle);
        }
        glfwTerminate();
    }

    bool Window::Create(int width, int height, const std::string& title, bool visible)
    {
        glfwSetErrorCallback(OnGlfwError);
        if (!glfwInit())
        {
            return false;
        }

        // OpenGL 4.1 core is the newest version macOS supports.
        // FORWARD_COMPAT is required on macOS to get a core (not 2.1 legacy) context.
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
        glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
        glfwWindowHint(GLFW_DEPTH_BITS, 24);
        glfwWindowHint(GLFW_SAMPLES, 4);
        glfwWindowHint(GLFW_VISIBLE, visible ? GLFW_TRUE : GLFW_FALSE);

        handle = glfwCreateWindow(width, height, title.c_str(), nullptr, nullptr);
        if (handle == nullptr)
        {
            return false;
        }

        glfwMakeContextCurrent(handle);
        glfwSwapInterval(1); // vsync

        if (!GL::LoadFunctions())
        {
            return false;
        }

        glfwGetFramebufferSize(handle, &fbWidth, &fbHeight);
        lastTime = glfwGetTime();
        return true;
    }

    bool Window::ShouldClose() const
    {
        return glfwWindowShouldClose(handle) != 0;
    }

    void Window::RequestClose()
    {
        glfwSetWindowShouldClose(handle, GLFW_TRUE);
    }

    void Window::BeginFrame()
    {
        glfwPollEvents();

        const double now = glfwGetTime();
        deltaTime = static_cast<float>(std::min(now - lastTime, 0.1));
        lastTime = now;

        glfwGetFramebufferSize(handle, &fbWidth, &fbHeight);

        double mx = 0.0;
        double my = 0.0;
        glfwGetCursorPos(handle, &mx, &my);
        if (haveMouse)
        {
            mouseDx = static_cast<float>(mx - lastMouseX);
            mouseDy = static_cast<float>(my - lastMouseY);
        }
        lastMouseX = mx;
        lastMouseY = my;
        haveMouse = true;
    }

    void Window::EndFrame()
    {
        glfwSwapBuffers(handle);
    }

    float Window::AspectRatio() const
    {
        return (fbHeight > 0) ? static_cast<float>(fbWidth) / static_cast<float>(fbHeight) : 1.0f;
    }

    bool Window::KeyDown(int key) const
    {
        return glfwGetKey(handle, key) == GLFW_PRESS;
    }

    bool Window::MouseDown(int button) const
    {
        return glfwGetMouseButton(handle, button) == GLFW_PRESS;
    }

    double Window::Time()
    {
        return glfwGetTime();
    }
} // namespace Engine
