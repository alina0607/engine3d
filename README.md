# engine3d

A small custom 3D game engine in C++20 on OpenGL 4.1 + GLFW, growing out of a
2D component-based engine written for a game-engine course. The goal is to load
assets exported from Unreal Engine / Fab (glTF) and build small games on it.

Runs on macOS and Windows (OpenGL 4.1 is the newest version macOS supports).

## Build

Requires CMake 3.20+ and a C++20 compiler. GLFW 3.4 is downloaded automatically
by CMake the first time you configure.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j 8
./build/engine3d
```

On Windows, open the folder in Visual Studio (CMake support) or run the same
commands from a Developer Command Prompt; the executable is in `build/Debug/`.

## Controls

| Input | Action |
| --- | --- |
| W A S D | Move |
| Q / E | Down / up |
| Shift | Move faster |
| Right mouse drag | Look around |
| 1 | Toggle depth test |
| 2 | Toggle wireframe |
| Esc | Quit |

## Command-line options

| Option | Meaning |
| --- | --- |
| `--capture out.ppm` | Save one frame as a PPM image, then exit |
| `--frames N` | Which frame to capture (default 60) |
| `--no-depth` | Start with the depth test off |
| `--hidden` | Don't show the window |

## Checks

Formatting and static analysis use pinned tool versions. Run them before committing:

```bash
# formatting (config: .clang-format)
uvx clang-format@23.1.5 --dry-run --Werror $(git ls-files 'src/*.cpp' 'src/*.h')

# static analysis (config: .clang-tidy); on macOS clang-tidy needs the SDK path
SDK=$(xcrun --show-sdk-path)
uvx clang-tidy@23.1.6 -p build --extra-arg=-isysroot$SDK \
    --extra-arg=-isystem$SDK/usr/include/c++/v1 $(git ls-files 'src/*.cpp')
```

## Layout

```
src/Platform/   Window: GLFW window, OpenGL context, input, frame timing
src/Graphics/   GL.h + GLLoader (OpenGL 2.0+ functions on Windows/Linux),
                Shader, Mesh, framebuffer capture
src/Math/       Vec3, Mat4 (column-major, right-handed, camera looks down -Z)
src/Scene/      Camera (fly camera)
assets/shaders/ GLSL 4.10 shaders
```

## Roadmap

1. ~~Window, camera, depth-tested cube~~
2. glTF loading, textures, lighting: draw a model exported from Unreal
3. Port the entity/component system, scenes and JSON archetypes from the 2D engine
4. 3D collision and character control
5. Skeletal animation (optional)
