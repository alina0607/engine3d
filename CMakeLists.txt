cmake_minimum_required(VERSION 3.20)
project(Engine3D LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(ENGINE_WARNINGS_AS_ERRORS "Treat compiler warnings in engine code as errors" OFF)

# ---------------------------------------------------------------------------
# GLFW: fetched from the official repository at configure time so the same
# CMakeLists works on macOS, Windows and Linux without a system install.
# Pinned to the commit the 3.4 tag points at: a tag can be moved, a commit
# hash cannot, so every build compiles exactly the same GLFW source.
# ---------------------------------------------------------------------------
include(FetchContent)
set(GLFW_BUILD_DOCS     OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS    OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL        OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_WAYLAND  OFF CACHE BOOL "" FORCE)  # Linux: X11 only, fewer build dependencies
FetchContent_Declare(glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG        7b6aead9fb88b3623e3b3725ebb42670cbe4c579)  # 3.4
FetchContent_MakeAvailable(glfw)

find_package(OpenGL REQUIRED)

# macOS ships OpenGL 4.1 headers and exports every function, so no loader is
# needed there. Windows/Linux only export OpenGL 1.1 and need GLLoader.cpp.
# Turning this ON on macOS exercises the loader path for testing.
if(APPLE)
    option(ENGINE_USE_GL_LOADER "Load OpenGL 2.0+ functions at runtime" OFF)
else()
    option(ENGINE_USE_GL_LOADER "Load OpenGL 2.0+ functions at runtime" ON)
endif()

add_executable(engine3d
    src/Main.cpp
    src/Platform/Window.cpp
    src/Graphics/GLLoader.cpp
    src/Graphics/Shader.cpp
    src/Graphics/Mesh.cpp
    src/Graphics/Capture.cpp
    src/Scene/Camera.cpp
)

target_include_directories(engine3d PRIVATE src)
target_link_libraries(engine3d PRIVATE glfw OpenGL::GL)
target_compile_definitions(engine3d PRIVATE
    ENGINE_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets"
    GLFW_INCLUDE_NONE)

if(ENGINE_USE_GL_LOADER)
    target_compile_definitions(engine3d PRIVATE ENGINE_USE_GL_LOADER=1)
endif()

if(APPLE)
    target_compile_definitions(engine3d PRIVATE GL_SILENCE_DEPRECATION)
endif()

if(MSVC)
    target_compile_options(engine3d PRIVATE /W4 /permissive-)
    # fopen etc. are standard C++; MSVC's "use fopen_s instead" warning isn't portable advice.
    target_compile_definitions(engine3d PRIVATE _CRT_SECURE_NO_WARNINGS)
    if(ENGINE_WARNINGS_AS_ERRORS)
        target_compile_options(engine3d PRIVATE /WX)
    endif()
else()
    target_compile_options(engine3d PRIVATE -Wall -Wextra -Wpedantic)
    if(ENGINE_WARNINGS_AS_ERRORS)
        target_compile_options(engine3d PRIVATE -Werror)
    endif()
endif()
