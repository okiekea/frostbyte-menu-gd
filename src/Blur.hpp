#pragma once

#include <Geode/Geode.hpp>

// Real background blur for the menu. Each frame, after GD has drawn and
// before ImGui draws, the screen is copied and blurred on the GPU (dual
// Kawase blur). The menu then draws that texture behind its panels.
namespace blur {
    // Call from ImGui's pre-draw hook while the menu is open.
    void capture();

    // GL texture with the blurred screen, or 0 if not ready.
    // Its UVs are bottom-up (OpenGL), same size ratio as the screen.
    unsigned int texture();

    // Drops all GL objects (they're rebuilt on the next capture).
    void reset();
}
