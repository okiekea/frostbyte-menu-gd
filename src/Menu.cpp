#include "Hacks.hpp"
#include "Blur.hpp"
#include "macro/Macro.hpp"
#include "ui/MenuUI.hpp"

#include <imgui-cocos.hpp>

using namespace geode::prelude;

// Connects the menu (src/ui/MenuUI.cpp) to GD: opening it with the keybind,
// saving values, the background blur and the mouse cursor.

namespace {
    bool s_menuOpen = false;

    void setMenuOpen(bool open) {
        s_menuOpen = open;
        hacks::menuOpen = open;
        ImGuiCocos::get().setVisible(open);
        if (open) {
            PlatformToolbox::showCursor();
        }
        else if (auto pl = PlayLayer::get(); pl && !pl->m_isPaused) {
            // Back in an unpaused level: hide the cursor again.
            PlatformToolbox::hideCursor();
        }
    }

    ui::MacroHost makeMacroHost() {
        ui::MacroHost m;
        m.state = [] { return static_cast<int>(macro::state()); };
        m.setState = [](int state) { macro::setState(static_cast<macro::State>(state)); };
        m.inputCount = [] { return static_cast<int>(macro::current().inputs.size()); };
        m.playIndex = [] { return static_cast<int>(macro::playIndex()); };
        m.levelName = [] { return macro::current().levelName.c_str(); };
        m.clear = [] { macro::clear(); };
        m.fileCount = [] { return static_cast<int>(macro::files().size()); };
        m.fileName = [](int i) { return macro::files()[static_cast<std::size_t>(i)].c_str(); };
        m.refresh = [] { macro::refreshFiles(); };
        m.save = [](char const* name) { return macro::save(name); };
        m.load = [](char const* name) { return macro::load(name); };
        m.remove = [](char const* name) { return macro::remove(name); };
        m.openFolder = [] { macro::openFolder(); };
        m.message = [] { return macro::message().c_str(); };
        return m;
    }

    ui::Host makeHost() {
        ui::Host host;
        host.flag = [](char const* key) { return hacks::flag(key); };
        host.value = [](char const* key) { return hacks::value(key); };
        host.activeCount = [] { return hacks::activeCount(); };
        host.speed = &hacks::speed;
        host.fpsCap = &hacks::fpsCap;
        host.accent = hacks::accent;
        host.glassOpacity = &hacks::glassOpacity;
        static std::string const version = Mod::get()->getVersion().toVString();
        host.version = version.c_str();
        host.onChange = [] {
            hacks::updateFpsLabel();
            hacks::applyFpsCap();
            hacks::save();
        };
        host.onTabChange = [](int index) {
            Mod::get()->setSavedValue("last-tab", index);
        };
        host.onClose = [] { setMenuOpen(false); };
        static ui::MacroHost const macroHost = makeMacroHost();
        host.macro = &macroHost;
#ifdef FROSTBYTE_LITE
        host.title = "Frostbyte Menu Lite";
#else
        host.blurTexture = [] { return blur::texture(); };
#endif
        return host;
    }
}

$on_mod(Loaded) {
    hacks::load();
    hacks::updateFpsLabel();
    if (hacks::fpsUnlock) hacks::applyFpsCap();
    ui::setTab(Mod::get()->getSavedValue<int>("last-tab", 0));
    macro::refreshFiles();

    ImGuiCocos::get()
        .setup([] {
            // Runs again whenever ImGui reloads (e.g. toggling fullscreen).
            ui::loadFonts();
            ui::applyStyle();
            blur::reset();
            // Clicks outside the menu go through to the game.
            ImGuiCocos::get().setInputMode(ImGuiCocos::InputMode::Default);
            ImGuiCocos::get().setVisible(s_menuOpen);
        })
        .setPreDrawCall([] {
#ifndef FROSTBYTE_LITE
            if (s_menuOpen && ImGuiCocos::get().isInitialized()) {
                blur::capture();
            }
#endif
        })
        .draw([] {
            static ui::Host const host = makeHost();
            ui::draw(host);
        });

    listenForKeybindSettingPresses("toggle-menu", [](Keybind const&, bool down, bool repeat, double) {
        if (down && !repeat && ImGuiCocos::get().isInitialized()) {
            setMenuOpen(!s_menuOpen);
        }
    });
}
