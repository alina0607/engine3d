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

    // --- Window and scene layout ---------------------------------------------
    constexpr int kWindowWidth = 1280;
    constexpr int kWindowHeight = 720;
    constexpr float kCaptureFps = 60.0f; // capture mode runs a fixed 60 Hz clock

    constexpr Vec3 kClearColor{0.10f, 0.12f, 0.16f};
    constexpr Vec3 kLightDirection{0.4f, 1.0f, 0.6f};

    constexpr float kGroundSize = 20.0f;
    constexpr Vec3 kGroundColor{0.55f, 0.55f, 0.58f};

    constexpr Vec3 kCameraStart{3.5f, 3.0f, 6.0f};
    constexpr Vec3 kCameraTarget{0.0f, 0.8f, 0.0f};

    constexpr Vec3 kCenter{0.0f, 1.0f, 0.0f}; // spinning cube and pillar share this point
    constexpr float kSpinCubeSize = 1.5f;
    constexpr float kSpinSpeedY = 0.8f; // radians per second
    constexpr float kSpinSpeedX = 0.5f;
    constexpr Vec3 kPillarScale{0.35f, 3.0f, 0.35f};

    constexpr int kRowCubeCount = 5;
    constexpr Vec3 kRowStart{-3.0f, 0.5f, -2.0f};
    constexpr float kRowSpacing = 2.5f; // along -Z, away from the camera

    // --- Small helpers ----------------------------------------------------------

    // Turns the depth test on or off.
    void SetDepthTest(bool on)
    {
        if (on)
            glEnable(GL_DEPTH_TEST);
        else
            glDisable(GL_DEPTH_TEST);
    }

    // Prints the OpenGL version, GLSL version and GPU name of the current context.
    void PrintContextInfo()
    {
        std::printf("OpenGL %s | GLSL %s | %s\n", reinterpret_cast<const char*>(glGetString(GL_VERSION)),
                    reinterpret_cast<const char*>(glGetString(GL_SHADING_LANGUAGE_VERSION)),
                    reinterpret_cast<const char*>(glGetString(GL_RENDERER)));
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

    // Debug keys: 1 toggles the depth test, 2 toggles wireframe.
    class DebugToggles
    {
      public:
        explicit DebugToggles(bool depthTestOn) : depthTest(depthTestOn) { SetDepthTest(depthTest); }

        // Reads the keys for this frame and applies any toggle.
        void Update(const Window& window)
        {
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
        }

      private:
        bool depthTest;
        bool wireframe = false;
        KeyEdge depthKey;
        KeyEdge wireKey;
    };

    // Frame step and animation clock for one frame.
    struct FrameTiming
    {
        float dt;
        float time;
    };

    // Capture mode uses a fixed clock so the saved image is the same on every run;
    // otherwise the real clock drives everything.
    FrameTiming NextTiming(const Window& window, bool fixedClock, int frame)
    {
        if (fixedClock)
        {
            return {1.0f / kCaptureFps, static_cast<float>(frame) / kCaptureFps};
        }
        return {window.DeltaTime(), static_cast<float>(Window::Time())};
    }

    // Saves the current back buffer and reports the result.
    void SaveCapture(const std::string& path, const Window& window, int frame)
    {
        const int width = window.FramebufferWidth();
        const int height = window.FramebufferHeight();
        const bool ok = SaveFramebufferPPM(path, width, height);
        std::printf("%s %s (%dx%d, frame %d)\n", ok ? "Saved" : "FAILED to save", path.c_str(), width, height,
                    frame);
    }

    // --- The phase 1 demo scene ---------------------------------------------------

    // GPU resources the demo scene draws with.
    struct DemoScene
    {
        Shader shader;
        Mesh cube;
        Mesh ground;
    };

    // Loads the shader and builds the meshes. Returns false if the shader fails.
    bool LoadDemoScene(DemoScene& scene)
    {
        if (!scene.shader.LoadFromFiles(ENGINE_ASSET_DIR "/shaders/basic.vert",
                                        ENGINE_ASSET_DIR "/shaders/basic.frag"))
        {
            return false;
        }
        scene.cube = Mesh::CreateCube();
        scene.ground = Mesh::CreatePlane(kGroundSize, kGroundColor);
        return true;
    }

    // Draws one frame of the demo scene; time drives the spinning cube.
    void DrawDemoScene(const DemoScene& scene, const Camera& camera, const Window& window, float time)
    {
        glViewport(0, 0, window.FramebufferWidth(), window.FramebufferHeight());
        glClearColor(kClearColor.x, kClearColor.y, kClearColor.z, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        const Shader& shader = scene.shader;
        shader.Use();
        shader.SetMat4("uView", camera.ViewMatrix());
        shader.SetMat4("uProjection", camera.ProjectionMatrix(window.AspectRatio()));
        shader.SetVec3("uLightDir", Normalize(kLightDirection));

        // Ground first: with the depth test off, everything drawn later covers it.
        shader.SetMat4("uModel", Mat4::Identity());
        scene.ground.Draw();

        // Spinning cube. Same T * R * S order as CS529's Transform.
        shader.SetMat4("uModel", Mat4::Translation(kCenter) * Mat4::RotationY(time * kSpinSpeedY) *
                                     Mat4::RotationX(time * kSpinSpeedX) *
                                     Mat4::Scale({kSpinCubeSize, kSpinCubeSize, kSpinCubeSize}));
        scene.cube.Draw();

        // A thin pillar that passes through the spinning cube: the place where the
        // two meet is only drawn correctly when the depth test is on.
        shader.SetMat4("uModel", Mat4::Translation(kCenter) * Mat4::Scale(kPillarScale));
        scene.cube.Draw();

        // Cubes at increasing distance show the perspective shrink.
        for (int i = 0; i < kRowCubeCount; ++i)
        {
            const Vec3 offset{0.0f, 0.0f, -kRowSpacing * static_cast<float>(i)};
            shader.SetMat4("uModel", Mat4::Translation(kRowStart + offset));
            scene.cube.Draw();
        }
    }

    // --- Main loop ----------------------------------------------------------------

    // Opens the window, then updates and draws until the window closes
    // (or, with --capture, until the requested frame has been saved).
    int Run(const Options& options)
    {
        const bool capturing = !options.capturePath.empty();

        Window window;
        if (!window.Create(kWindowWidth, kWindowHeight, "engine3d - phase 1", !options.hidden))
        {
            std::fprintf(stderr, "Failed to create the window / OpenGL 4.1 context.\n");
            return EXIT_FAILURE;
        }
        PrintContextInfo();

        DemoScene scene;
        if (!LoadDemoScene(scene))
        {
            return EXIT_FAILURE;
        }

        Camera camera;
        camera.position = kCameraStart;
        camera.LookAt(kCameraTarget);

        DebugToggles toggles(options.depthTest);
        glEnable(GL_CULL_FACE); // also checks the winding: a wrongly wound face would vanish
        glCullFace(GL_BACK);

        for (int frame = 0; !window.ShouldClose(); ++frame)
        {
            window.BeginFrame();
            const FrameTiming timing = NextTiming(window, capturing, frame);

            if (window.KeyDown(GLFW_KEY_ESCAPE)) window.RequestClose();
            toggles.Update(window);
            if (!capturing) camera.UpdateFromInput(window, timing.dt);

            DrawDemoScene(scene, camera, window, timing.time);

            if (capturing && frame == options.captureFrame)
            {
                SaveCapture(options.capturePath, window, frame);
                window.RequestClose();
            }
            window.EndFrame();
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
