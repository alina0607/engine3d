//------------------------------------------------------------------------------
// Capture.h
// Saves the current framebuffer to a binary PPM (P6) image.
// Used by the --capture command-line option for automated visual checks.
//------------------------------------------------------------------------------
#pragma once

#include <string>

namespace Engine
{
    // Reads the back buffer (call after drawing, before swapping) and writes it
    // top row first. Returns false if the file cannot be written.
    bool SaveFramebufferPPM(const std::string& path, int width, int height);
} // namespace Engine
