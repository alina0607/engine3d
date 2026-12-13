//------------------------------------------------------------------------------
// Capture.cpp
//------------------------------------------------------------------------------
#include "Graphics/Capture.h"

#include "Graphics/GL.h"

#include <cstdio>
#include <vector>

namespace Engine
{
    bool SaveFramebufferPPM(const std::string& path, int width, int height)
    {
        if (width <= 0 || height <= 0)
        {
            return false;
        }

        std::vector<unsigned char> pixels(static_cast<size_t>(width) * height * 3);
        glPixelStorei(GL_PACK_ALIGNMENT, 1); // rows are tightly packed, no 4-byte padding
        glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());

        std::FILE* file = std::fopen(path.c_str(), "wb");
        if (file == nullptr)
        {
            return false;
        }

        std::fprintf(file, "P6\n%d %d\n255\n", width, height);
        // OpenGL's row 0 is the bottom of the image; PPM's row 0 is the top.
        const size_t rowBytes = static_cast<size_t>(width) * 3;
        for (int row = height - 1; row >= 0; --row)
        {
            std::fwrite(pixels.data() + static_cast<size_t>(row) * rowBytes, 1, rowBytes, file);
        }
        std::fclose(file);
        return true;
    }
} // namespace Engine
