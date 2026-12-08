#pragma once

#include "Frm.hpp"

#include <string>
#include <vector>

// Macro recording and playback. The hooks that feed and replay inputs are in
// src/hooks/Macro.cpp; macros are saved as .frm files (see Frm.hpp) in the
// mod's save folder, under "macros".

namespace macro {
    enum class State { Off = 0, Recording = 1, Playing = 2 };

    State state();
    void setState(State state);

    // The macro being recorded or played.
    frm::Macro& current();
    void clear();

    // Playback position: index of the next input to press.
    std::size_t playIndex();

    // ---- used by the hooks ----
    void record(std::uint32_t tick, int button, bool player2, bool down, int levelID, std::string const& levelName);
    // Called after a level resets or loads a checkpoint, with the tick it's at now.
    void onReset(std::uint32_t tick);
    // Inputs due at `tick`, in order; advances the playback position.
    std::vector<frm::Input> due(std::uint32_t tick);
    // True while playback presses buttons, so the hooks let those through.
    inline bool injecting = false;

    // ---- files ----
    std::vector<std::string> const& files(); // names without ".frm", sorted
    void refreshFiles();
    bool save(std::string const& name);
    bool load(std::string const& name);
    bool remove(std::string const& name);
    void openFolder();

    // Result of the last file action, shown under the macro list.
    std::string const& message();
}
