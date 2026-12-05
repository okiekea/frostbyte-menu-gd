#include "../Hacks.hpp"

#include <Geode/modify/CCLayerColor.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/modify/GameToolbox.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/fmod/fmod.hpp>

#ifdef GEODE_IS_WINDOWS
#include <Windows.h>
#endif

using namespace geode::prelude;

// Universal hacks: audio, cursor, and small UI tweaks.

namespace {
    // ---- Audio speed: match the music to the speedhack. ----
    // GD plays music on channels 126-129.
    void setMusicSpeed(float speed) {
        auto* engine = FMODAudioEngine::get();
        if (!engine || !engine->m_system) return;
        for (int i = 0; i < 4; ++i) {
            FMOD::Channel* channel = nullptr;
            engine->m_system->getChannel(126 + i, &channel);
            if (!channel) continue;
            FMOD::Sound* sound = nullptr;
            channel->getCurrentSound(&sound);
            if (!sound) continue;
            float frequency = 0.f;
            sound->getDefaults(&frequency, nullptr);
            if (frequency > 0.f) channel->setFrequency(frequency * speed);
        }
    }

    // ---- Pitch shift: a pitch DSP on the music group. ----
    FMOD::DSP* s_pitchDsp = nullptr;
    float s_appliedPitch = 1.f;

    void setMusicPitch(float pitch) {
        auto* engine = FMODAudioEngine::get();
        if (!engine || !engine->m_system || !engine->m_backgroundMusicChannel) return;
        if (s_pitchDsp) {
            engine->m_backgroundMusicChannel->removeDSP(s_pitchDsp);
            s_pitchDsp->release();
            s_pitchDsp = nullptr;
        }
        s_appliedPitch = pitch;
        if (pitch == 1.f) return;
        if (engine->m_system->createDSPByType(FMOD_DSP_TYPE_PITCHSHIFT, &s_pitchDsp) != FMOD_OK) {
            s_pitchDsp = nullptr;
            return;
        }
        s_pitchDsp->setParameterFloat(FMOD_DSP_PITCHSHIFT_FFTSIZE, 2048.f);
        s_pitchDsp->setParameterFloat(FMOD_DSP_PITCHSHIFT_PITCH, pitch);
        engine->m_backgroundMusicChannel->addDSP(0, s_pitchDsp);
    }
}

#ifndef FROSTBYTE_LITE
// Applies audio changes once per frame, only when something changed.
class $modify(FBAudioScheduler, CCScheduler) {
    void update(float dt) {
        CCScheduler::update(dt);

        static bool wasSyncing = false;
        bool syncing = hacks::audioSync && hacks::speedhack;
        if (syncing) {
            setMusicSpeed(hacks::speed);
        }
        else if (wasSyncing) {
            setMusicSpeed(1.f);
        }
        wasSyncing = syncing;

        float pitch = hacks::pitchShift ? std::clamp(hacks::pitch, 0.5f, 2.f) : 1.f;
        if (pitch != s_appliedPitch) setMusicPitch(pitch);
    }
};
#endif

// ---- Lock cursor: keep the mouse in the middle of the window while playing. ----
class $modify(FBLockCursorPL, PlayLayer) {
    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
#ifdef GEODE_IS_WINDOWS
        if (!hacks::lockCursor || hacks::menuOpen || m_isPaused || m_hasCompletedLevel) return;
        HWND window = WindowFromDC(wglGetCurrentDC());
        if (!window || GetForegroundWindow() != window) return;
        RECT rect;
        GetWindowRect(window, &rect);
        SetCursorPos((rect.left + rect.right) / 2, (rect.top + rect.bottom) / 2);
#endif
    }
};

// ---- No short numbers: 12345 instead of 12.3K. ----
class $modify(FBGameToolbox, GameToolbox) {
    static std::string intToShortString(int value, bool p1) {
        if (hacks::noShortNumbers) return std::to_string(value);
        return GameToolbox::intToShortString(value, p1);
    }
};

// ---- Transparent lists: hide the brown cell backgrounds. ----
namespace {
    bool isListCellColor(ccColor4B const& c) {
        return c.a == 255 && ((c.r == 161 && c.g == 88 && c.b == 44) || (c.r == 194 && c.g == 114 && c.b == 62));
    }
}

class $modify(FBLayerColor, CCLayerColor) {
    bool initWithColor(ccColor4B const& color, float width, float height) {
        if (!CCLayerColor::initWithColor(color, width, height)) return false;
        if (hacks::transparentLists && isListCellColor(color)) this->setVisible(false);
        return true;
    }
    bool initWithColor(ccColor4B const& color) {
        if (!CCLayerColor::initWithColor(color)) return false;
        if (hacks::transparentLists && isListCellColor(color)) this->setVisible(false);
        return true;
    }
};
