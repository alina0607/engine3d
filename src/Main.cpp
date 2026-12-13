//------------------------------------------------------------------------------
// Main.cpp
// Phase 1: window, fly camera, depth-tested rotating cube on a ground plane.
//
// Controls:  WASD move, Q/E down/up, Shift faster, right mouse drag to look,
//            1 toggles the depth test, 2 toggles wireframe, Esc quits.
//
// Options:   --capture <file.ppm>  render, save frame N to the file, then exit
//            --frames <N>          frame to capture (default 60)
//            --no-depth            start with the depth test off
//            --hidden              don't show the window (for automated checks)
//------------------------------------------------------------------------------
#include "Graphics/Capture.h"
#include "Graphics/GL.h"
#include "Graphics/Mesh.h"
#include "Graphics/Shader.h"
#include "Platform/Window.h"
#include "Scene/Camera.h"

#include <GLFW/glfw3.h>
#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <string>

using namespace Engine;

namespace
{
    struct Options
    {
        std::string capturePath;
        int captureFrame = 60;
        bool depthTest = true;
        bool hidden = false;
    };

    // Parses a whole string as a non-negative int. Returns false on junk like "6o" or "-1".
    bool ParseCount(const char* text, int& out)
    {
        const char* end = text + std::strlen(text);
        int value = 0;
        const auto [ptr, ec] = std::from_chars(text, end, value);
        if (ec != std::errc() || ptr != end || value < 0)
        {
            return false;
        }
        out = value;
        return true;
    }

    Options ParseOptions(int argc, char** argv)
    {
        Options o;
        for (int i = 1; i < argc; ++i)
        {
            const std::string arg = argv[i];
            if (arg == "--capture" && i + 1 < argc)
            {
                o.capturePath = argv[++i];
            }
            else if (arg == "--frames" && i + 1 < argc)
            {
                const char* value = argv[++i];
                if (!ParseCount(value, o.captureFrame))
                    std::fprintf(stderr, "Ignoring --frames %s: expected a whole number >= 0\n", value);
            }
            else if (arg == "--no-depth")
            {
                o.depthTest = false;
            }
            else if (arg == "--hidden")
            {
                o.hidden = true;
            }
            else
            {
                std::fprintf(stderr, "Unknown option: %s\n", arg.c_str());
            }
        }
        return o;
    }

    void SetDepthTest(bool on)
    {
        if (on)
            glEnable(GL_DEPTH_TEST);
        else
            glDisable(GL_DEPTH_TEST);
    }

    // Turns a held key into a single "pressed this frame" event.
    struct KeyEdge
    {
        bool wasDown = false;
        bool Pressed(bool isDown)
        {
            const bool pressed = isDown && !wasDown;
            wasDown = isDown;
            return pressed;
        }
    };

    int Run(const Options& options)
    {
        const bool capturing = !options.capturePath.empty();

        Window window;
        if (!window.Create(1280, 720, "engine3d - phase 1", !options.hidden))
        {
            std::fprintf(stderr, "Failed to create the window / OpenGL 4.1 context.\n");
            return EXIT_FAILURE;
        }
        std::printf("OpenGL %s | GLSL %s | %s\n", reinterpret_cast<const char*>(glGetString(GL_VERSION)),
                    reinterpret_cast<const char*>(glGetString(GL_SHADING_LANGUAGE_VERSION)),
                    reinterpret_cast<const char*>(glGetString(GL_RENDERER)));

        Shader shader;
        if (!shader.LoadFromFiles(ENGINE_ASSET_DIR "/shaders/basic.vert",
                                  ENGINE_ASSET_DIR "/shaders/basic.frag"))
        {
            return EXIT_FAILURE;
        }

        Mesh cube = Mesh::CreateCube();
        Mesh ground = Mesh::CreatePlane(20.0f, {0.55f, 0.55f, 0.58f});

        Camera camera;
        camera.position = {3.5f, 3.0f, 6.0f};
        camera.LookAt({0.0f, 0.8f, 0.0f});

        bool depthTest = options.depthTest;
        bool wireframe = false;
        SetDepthTest(depthTest);
        glEnable(GL_CULL_FACE); // also checks the winding: a wrongly wound face would vanish
        glCullFace(GL_BACK);

        KeyEdge depthKey;
        KeyEdge wireKey;
        int frame = 0;

        while (!window.ShouldClose())
        {
            window.BeginFrame();
            // Capture mode uses a fixed 60 Hz clock so the saved image is reproducible.
            const float dt = capturing ? (1.0f / 60.0f) : window.DeltaTime();
            const float time =
                capturing ? static_cast<float>(frame) / 60.0f : static_cast<float>(Window::Time());

            if (window.KeyDown(GLFW_KEY_ESCAPE)) window.RequestClose();
            if (depthKey.Pressed(window.KeyDown(GLFW_KEY_1)))
            {
                depthTest = !depthTest;
                SetDepthTest(depthTest);
                std::printf("Depth test %s\n", depthTest ? "ON" : "OFF");
            }
            if (wireKey.Pressed(window.KeyDown(GLFW_KEY_2)))
            {
                wireframe = !wireframe;
                glPolygonMode(GL_FRONT_AND_BACK, wireframe ? GL_LINE : GL_FILL);
            }
            if (!capturing)
            {
                camera.UpdateFromInput(window, dt);
            }

            glViewport(0, 0, window.FramebufferWidth(), window.FramebufferHeight());
            glClearColor(0.10f, 0.12f, 0.16f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

            shader.Use();
            shader.SetMat4("uView", camera.ViewMatrix());
            shader.SetMat4("uProjection", camera.ProjectionMatrix(window.AspectRatio()));
            shader.SetVec3("uLightDir", Normalize(Vec3{0.4f, 1.0f, 0.6f}));

            // Ground first: with the depth test off, everything drawn later covers it.
            shader.SetMat4("uModel", Mat4::Identity());
            ground.Draw();

            // Spinning cube. Same T * R * S order as CS529's Transform.
            const Mat4 spin = Mat4::Translation({0.0f, 1.0f, 0.0f}) * Mat4::RotationY(time * 0.8f) *
                              Mat4::RotationX(time * 0.5f) * Mat4::Scale({1.5f, 1.5f, 1.5f});
            shader.SetMat4("uModel", spin);
            cube.Draw();

            // A thin pillar that passes through the spinning cube: the place where the
            // two meet is only drawn correctly when the depth test is on.
            shader.SetMat4("uModel",
                           Mat4::Translation({0.0f, 1.0f, 0.0f}) * Mat4::Scale({0.35f, 3.0f, 0.35f}));
            cube.Draw();

            // Cubes at increasing distance show the perspective shrink.
            for (int i = 0; i < 5; ++i)
            {
                const float z = -2.0f - 2.5f * static_cast<float>(i);
                shader.SetMat4("uModel", Mat4::Translation({-3.0f, 0.5f, z}));
                cube.Draw();
            }

            if (capturing && frame == options.captureFrame)
            {
                const bool ok = SaveFramebufferPPM(options.capturePath, window.FramebufferWidth(),
                                                   window.FramebufferHeight());
                std::printf("%s %s (%dx%d, frame %d)\n", ok ? "Saved" : "FAILED to save",
                            options.capturePath.c_str(), window.FramebufferWidth(),
                            window.FramebufferHeight(), frame);
                window.RequestClose();
            }

            window.EndFrame();
            ++frame;
        }

        return EXIT_SUCCESS;
    }
} // namespace

int main(int argc, char** argv)
{
    // Anything thrown (for example std::bad_alloc) is reported instead of
    // terminating the program without a message.
    try
    {
        return Run(ParseOptions(argc, argv));
    }
    catch (const std::exception& e)
    {
        std::fprintf(stderr, "Fatal error: %s\n", e.what());
    }
    catch (...)
    {
        std::fprintf(stderr, "Fatal error: unknown exception\n");
    }
    return EXIT_FAILURE;
}
