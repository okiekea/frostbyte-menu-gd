#pragma once

// The menu's look and layout, in plain ImGui with nothing from GD or Geode.
// The mod (src/Menu.cpp) and the standalone preview app (preview/) both draw
// the menu through this, so the preview always matches the game.

namespace ui {
    // What the menu reads and changes, and how it talks back to its host.
    struct Host {
        // On/off values by key ("noclip", "hitboxes", ...), or null if the
        // host doesn't have that one (its row is then left out).
        bool* (*flag)(char const* key) = nullptr;
        // Number values by key ("pitch", "respawn-time", ...), or null.
        float* (*value)(char const* key) = nullptr;
        // How many hacks are on (shown in the header).
        int (*activeCount)() = nullptr;
        float* speed = nullptr;   // speedhack multiplier
        float* fpsCap = nullptr;  // frames per second when FPS is unlocked

        // Menu look, changed in the Menu tab.
        float* accent = nullptr;       // RGB, 0..1
        float* glassOpacity = nullptr; // 0..1
        char const* version = nullptr; // shown in the About section
        char const* title = "Frostbyte Menu"; // header text

        void (*onChange)() = nullptr;        // a hack value changed (save it)
        void (*onTabChange)(int) = nullptr;  // the user picked another tab
        void (*onClose)() = nullptr;         // the close button was clicked
        unsigned (*blurTexture)() = nullptr; // GL texture of the blurred screen
                                             // (bottom-up UVs), or 0 for none
    };

    // Call once ImGui exists (and again whenever its fonts are rebuilt).
    void loadFonts();
    void applyStyle();

    int tabCount();
    void setTab(int index);

    // Draws the menu window for this frame.
    void draw(Host const& host);
}
