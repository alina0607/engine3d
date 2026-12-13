//------------------------------------------------------------------------------
// Window.h
// Owns the GLFW window + OpenGL 4.1 core context, and exposes per-frame input.
// Replaces CS529's PlatformSystem + the window/input half of DGL.
//------------------------------------------------------------------------------
#pragma once

#include <string>

struct GLFWwindow;

namespace Engine
{
    class Window
    {
      public:
        Window() = default;
        ~Window();

        Window(const Window&) = delete;
        Window& operator=(const Window&) = delete;

        // Creates the window and makes its context current. Returns false on failure.
        bool Create(int width, int height, const std::string& title, bool visible = true);

        bool ShouldClose() const;
        void RequestClose();

        // Polls events and updates the input snapshot. Call once at the start of a frame.
        void BeginFrame();
        // Presents the back buffer.
        void EndFrame();

        // Framebuffer size in pixels. On a Retina display this is 2x the window size,
        // and it is what glViewport needs.
        int FramebufferWidth() const { return fbWidth; }
        int FramebufferHeight() const { return fbHeight; }
        float AspectRatio() const;

        // Keys use GLFW_KEY_* codes; mouse buttons use GLFW_MOUSE_BUTTON_*.
        bool KeyDown(int key) const;
        bool MouseDown(int button) const;
        // Cursor movement since the previous BeginFrame, in window coordinates.
        float MouseDeltaX() const { return mouseDx; }
        float MouseDeltaY() const { return mouseDy; }

        // Seconds since the previous BeginFrame (clamped so a stall doesn't teleport things).
        float DeltaTime() const { return deltaTime; }
        static double Time();

      private:
        GLFWwindow* handle = nullptr;
        int fbWidth = 0;
        int fbHeight = 0;

        double lastTime = 0.0;
        float deltaTime = 0.0f;

        double lastMouseX = 0.0;
        double lastMouseY = 0.0;
        bool haveMouse = false;
        float mouseDx = 0.0f;
        float mouseDy = 0.0f;
    };
} // namespace Engine
