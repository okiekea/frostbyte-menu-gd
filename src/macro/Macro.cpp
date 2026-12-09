#include "Macro.hpp"
#include "../Hacks.hpp"

#include <asp/fs/std.hpp>

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iterator>

using namespace geode::prelude;

namespace {
    macro::State s_state = macro::State::Off;
    frm::Macro s_macro;
    std::size_t s_playIndex = 0;
    std::vector<std::string> s_files;
    std::string s_message;

    std::filesystem::path folder() {
        return std::filesystem::path((Mod::get()->getSaveDir() / "macros").native());
    }

    // Keeps a name usable as a file name on every platform.
    std::string cleanName(std::string const& name) {
        std::string out;
        for (char c : name) {
            if (std::isalnum(static_cast<unsigned char>(c)) || c == ' ' || c == '-' || c == '_' || c == '.') out += c;
        }
        while (!out.empty() && (out.back() == ' ' || out.back() == '.')) out.pop_back();
        while (!out.empty() && out.front() == ' ') out.erase(out.begin());
        return out.substr(0, 60);
    }

    std::filesystem::path fileFor(std::string const& name) {
        return folder() / (cleanName(name) + ".frm");
    }
}

macro::State macro::state() { return s_state; }

void macro::setState(State state) {
    s_state = state;
    hacks::macroPlaying = state == State::Playing;
    auto* pl = PlayLayer::get();
    if (!pl || state == State::Off) return;
    if (state == State::Recording && !s_macro.inputs.empty() && pl->m_level &&
        pl->m_level->m_levelID.value() != s_macro.levelID) {
        // A macro from another level: start fresh rather than mixing them.
        clear();
    }
    // Pick up from wherever the level is right now: recording keeps what came
    // before this tick, playback skips to it.
    onReset(pl->m_gameState.m_currentProgress);
}

frm::Macro& macro::current() { return s_macro; }

void macro::clear() {
    s_macro = {};
    s_playIndex = 0;
}

std::size_t macro::playIndex() { return s_playIndex; }

void macro::record(std::uint32_t tick, int button, bool player2, bool down, int levelID, std::string const& levelName) {
    if (s_macro.inputs.empty()) {
        s_macro.levelID = levelID;
        s_macro.levelName = levelName;
    }
    s_macro.inputs.push_back({tick, static_cast<std::uint8_t>(button), player2, down});
}

void macro::onReset(std::uint32_t tick) {
    auto& inputs = s_macro.inputs;
    auto from = std::lower_bound(inputs.begin(), inputs.end(), tick,
        [](frm::Input const& in, std::uint32_t t) { return in.tick < t; });
    if (s_state == State::Recording) {
        // Back at a checkpoint (or the start): what came after it didn't happen.
        inputs.erase(from, inputs.end());
    }
    else {
        s_playIndex = static_cast<std::size_t>(from - inputs.begin());
    }
}

std::vector<frm::Input> macro::due(std::uint32_t tick) {
    std::vector<frm::Input> out;
    auto const& inputs = s_macro.inputs;
    while (s_playIndex < inputs.size() && inputs[s_playIndex].tick <= tick) {
        out.push_back(inputs[s_playIndex++]);
    }
    return out;
}

std::vector<std::string> const& macro::files() { return s_files; }

void macro::refreshFiles() {
    s_files.clear();
    std::error_code ec;
    for (auto const& entry : std::filesystem::directory_iterator(folder(), ec)) {
        if (entry.is_regular_file(ec) && entry.path().extension() == ".frm") {
            auto stem = entry.path().stem().u8string();
            s_files.emplace_back(stem.begin(), stem.end());
        }
    }
    std::sort(s_files.begin(), s_files.end());
}

bool macro::save(std::string const& name) {
    if (cleanName(name).empty()) {
        s_message = "Type a name first.";
        return false;
    }
    if (s_macro.inputs.empty()) {
        s_message = "Nothing recorded yet.";
        return false;
    }
    std::error_code ec;
    std::filesystem::create_directories(folder(), ec);
    auto bytes = frm::encode(s_macro);
    std::ofstream file(fileFor(name), std::ios::binary | std::ios::trunc);
    file.write(reinterpret_cast<char const*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    if (!file) {
        s_message = "Couldn't write " + cleanName(name) + ".frm.";
        return false;
    }
    s_message = "Saved " + cleanName(name) + ".frm.";
    refreshFiles();
    return true;
}

bool macro::load(std::string const& name) {
    std::ifstream file(fileFor(name), std::ios::binary);
    if (!file) {
        s_message = "Couldn't open " + cleanName(name) + ".frm.";
        return false;
    }
    std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    frm::Macro loaded;
    std::string error;
    if (!frm::decode(bytes.data(), bytes.size(), loaded, error)) {
        s_message = cleanName(name) + ".frm: " + error;
        return false;
    }
    // Loading over a recording would lose it without a word; stop recording.
    if (s_state == State::Recording) setState(State::Off);
    s_macro = std::move(loaded);
    s_playIndex = 0;
    if (s_state == State::Playing) setState(State::Playing);
    s_message = "Loaded " + cleanName(name) + ".frm.";
    return true;
}

bool macro::remove(std::string const& name) {
    std::error_code ec;
    bool ok = std::filesystem::remove(fileFor(name), ec);
    s_message = ok ? "Deleted " + cleanName(name) + ".frm." : "Couldn't delete " + cleanName(name) + ".frm.";
    refreshFiles();
    return ok;
}

void macro::openFolder() {
    std::error_code ec;
    std::filesystem::create_directories(folder(), ec);
    geode::utils::file::openFolder(asp::fs::Path::fromStdPath(folder()));
}

std::string const& macro::message() { return s_message; }
