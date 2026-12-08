#include "../Hacks.hpp"
#include "../macro/Macro.hpp"

#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;

// Macro recording and playback (state and .frm files in src/macro/).
// Inputs are stored by physics tick (m_gameState.m_currentProgress), so a
// macro plays back the same at any frame rate.

namespace {
    bool inPlayLayer(GJBaseGameLayer* layer) {
        auto* pl = PlayLayer::get();
        return pl && static_cast<GJBaseGameLayer*>(pl) == layer;
    }
}

class $modify(FBMacroBGL, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        if (inPlayLayer(this)) {
            auto state = macro::state();
            // While playing, only the macro presses buttons.
            if (state == macro::State::Playing && !macro::injecting) return;
            if (state == macro::State::Recording) {
                int levelID = m_level ? m_level->m_levelID.value() : 0;
                std::string name = m_level ? std::string(m_level->m_levelName) : "";
                macro::record(m_gameState.m_currentProgress, button, !isPlayer1, down, levelID, name);
            }
        }
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }

    void processCommands(float dt, bool isHalfTick, bool isLastTick) {
        if (macro::state() == macro::State::Playing && inPlayLayer(this)) {
            macro::injecting = true;
            for (auto const& in : macro::due(m_gameState.m_currentProgress)) {
                this->handleButton(in.down, in.button, !in.player2);
            }
            macro::injecting = false;
        }
        GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);
    }
};

class $modify(FBMacroPL, PlayLayer) {
    // A new level starts at tick 0, whatever happened in the last one.
    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) return false;
        if (macro::state() != macro::State::Off) macro::onReset(0);
        return true;
    }

    // Restart or checkpoint: recording drops what came after, playback jumps there.
    void resetLevel() {
        PlayLayer::resetLevel();
        if (macro::state() != macro::State::Off) {
            macro::onReset(m_gameState.m_currentProgress);
        }
    }
};
