#pragma once

#include <Geode/Geode.hpp>

// Shared state for every hack. Values are saved in the mod's saved.json so
// they survive restarts. To add a hack: add a line to FB_FLAGS (or FB_VALUES
// for a number), add a row for it in src/ui/MenuUI.cpp, and hook whatever it
// needs in src/hooks/.

// Full vs Lite (see CMakeLists.txt): FB_FULL_LITE(full value, lite value).
#ifdef FROSTBYTE_LITE
#define FB_FULL_LITE(full, lite) lite
#else
#define FB_FULL_LITE(full, lite) full
#endif

// X(variable, saved key, default)
#define FB_FLAGS(X)                                         \
    /* ---- Universal ---- */                               \
    X(speedhack, "speedhack", false)                        \
    X(safeMode, "safe-mode", true)                          \
    X(noTransitions, "no-transitions", false)               \
    X(runInBackground, "run-in-background", false)          \
    X(fpsUnlock, "fps-unlock", false)                       \
    X(audioSync, "audio-sync", false)                       \
    X(pitchShift, "pitch-shift", false)                     \
    X(lockCursor, "lock-cursor", false)                     \
    X(noShortNumbers, "no-short-numbers", false)            \
    X(transparentLists, "transparent-lists", false)         \
    /* ---- Visual ---- */                                  \
    X(shadowMode, "shadow-mode", false)                          \
    X(hitboxes, "hitboxes", false)                          \
    X(hitboxesOnDeath, "hitboxes-on-death", false)          \
    X(hitborders, "hitborders", false)                      \
    X(showFps, "show-fps", false)                           \
    X(noDeathEffect, "no-death-effect", false)              \
    X(noRespawnBlink, "no-respawn-blink", false)            \
    X(noShake, "no-shake", false)                           \
    X(noMirror, "no-mirror", false)                         \
    X(instantMirror, "instant-mirror", false)               \
    X(hideAttempts, "hide-attempts", false)                 \
    X(hideProgress, "hide-progress", false)                 \
    X(accuratePercent, "accurate-percent", false)           \
    X(hidePauseButton, "hide-pause-button", false)          \
    X(hidePauseMenu, "hide-pause-menu", false)              \
    X(hidePlayer, "hide-player", false)                     \
    X(noNewBest, "no-new-best", false)                      \
    X(hideCompleteVfx, "hide-complete-vfx", false)          \
    X(noGlow, "no-glow", false)                             \
    X(noParticles, "no-particles", false)                   \
    X(noPortalLightning, "no-portal-lightning", false)      \
    X(noShaders, "no-shaders", false)                       \
    /* ---- Player ---- */                                  \
    X(noclip, "noclip", false)                              \
    X(jumpHack, "jump-hack", false)                         \
    X(autoclicker, "autoclicker", false)                    \
    X(autoKill, "auto-kill", false)                         \
    X(respawnDelay, "respawn-delay", false)                 \
    X(noTrail, "no-trail", false)                           \
    X(alwaysTrail, "always-trail", false)                   \
    X(rainbowWave, "rainbow-wave", false)                   \
    X(solidWave, "solid-wave", false)                       \
    X(noGhostTrail, "no-ghost-trail", false)                \
    X(noSpiderDash, "no-spider-dash", false)                \
    X(noRobotFire, "no-robot-fire", false)                  \
    X(noVehicleParticles, "no-vehicle-particles", false)    \
    X(noPlatformerSquish, "no-platformer-squish", false)    \
    X(noHideTrigger, "no-hide-trigger", false)              \
    X(muteOnDeath, "mute-on-death", false)                  \
    X(muteRewardSfx, "mute-reward-sfx", false)              \
    /* ---- Level ---- */                                   \
    X(autoPractice, "auto-practice", false)                 \
    X(zeroPercentPractice, "zero-percent-practice", false)  \
    X(practiceCoins, "practice-coins", false)               \
    X(pauseDuringComplete, "pause-during-complete", false)  \
    X(freezeAttempts, "freeze-attempts", false)             \
    X(forcePlatformer, "force-platformer", false)           \
    X(legacyReverse, "legacy-reverse", false)               \
    X(stopTriggersOnDeath, "stop-triggers-on-death", false) \
    X(muteLevelSfx, "mute-level-sfx", false)                \
    X(autoLdm, "auto-ldm", false)                           \
    X(autoSongDownload, "auto-song-download", false)        \
    /* ---- Bypass ---- */                                  \
    X(unlockIcons, "unlock-icons", false)                   \
    X(practiceMusic, "practice-music", false)               \
    X(musicUnlocker, "music-unlocker", false)               \
    X(unlockShops, "unlock-shops", false)                   \
    X(unlockVaults, "unlock-vaults", false)                 \
    X(unlockMainLevels, "unlock-main-levels", false)        \
    X(charFilter, "char-filter", false)                     \
    X(charLimit, "char-limit", false)                       \
    X(commentHistory, "comment-history", false)             \
    X(allowLowVolume, "allow-low-volume", false)            \
    X(pauseBuffering, "pause-buffering", false)             \
    X(checkpointLimit, "checkpoint-limit", false)           \
    /* ---- Creator ---- */                                 \
    X(copyHack, "copy-hack", false)                         \
    X(verifyHack, "verify-hack", false)                     \
    X(noCopyMark, "no-copy-mark", false)                    \
    X(levelEdit, "level-edit", false)                       \
    X(customObjectBypass, "custom-object-bypass", false)    \
    X(defaultSongBypass, "default-song-bypass", false)      \
    X(freeScroll, "free-scroll", false)                     \
    X(hideTriggers, "hide-triggers", false)                 \
    X(hideEditorUi, "hide-editor-ui", false)                \
    X(resetPercentOnSave, "reset-percent-on-save", false)   \
    X(smoothTrail, "smooth-trail", false)                   \
    /* ---- Menu ---- */                                    \
    X(animations, "animations", FB_FULL_LITE(true, false))

// Numbers: X(variable, saved key, default)
#define FB_VALUES(X)                              \
    X(speed, "speed", 1.0f)                       \
    X(fpsCap, "fps-cap", 240.f)                   \
    X(pitch, "pitch", 1.0f)                       \
    X(autoKillPercent, "auto-kill-percent", 50.f) \
    X(respawnTime, "respawn-time", 0.5f)          \
    X(clickInterval, "click-interval", 2.f)       \
    X(glassOpacity, "glass-opacity", FB_FULL_LITE(0.62f, 0.88f))

namespace hacks {
#define FB_DECLARE_FLAG(name, key, fallback) inline bool name = fallback;
#define FB_DECLARE_VALUE(name, key, fallback) inline float name = fallback;
    FB_FLAGS(FB_DECLARE_FLAG)
    FB_VALUES(FB_DECLARE_VALUE)
#undef FB_DECLARE_FLAG
#undef FB_DECLARE_VALUE

    inline float accent[3] = {143 / 255.f, 227 / 255.f, 1.f};

    // Not saved: whether the menu is open, and a one-shot "really die" used
    // by Auto Kill to get past noclip.
    inline bool menuOpen = false;
    inline bool forceDeath = false;
    // Set by src/macro/Macro.cpp while a macro is playing back.
    inline bool macroPlaying = false;

    struct Flag {
        char const* key;
        bool* value;
        bool fallback;
    };
    struct Value {
        char const* key;
        float* value;
        float fallback;
    };
#define FB_FLAG_ENTRY(name, key, fallback) {key, &name, fallback},
#define FB_VALUE_ENTRY(name, key, fallback) {key, &name, fallback},
    inline Flag const kFlags[] = {FB_FLAGS(FB_FLAG_ENTRY)};
    inline Value const kValues[] = {FB_VALUES(FB_VALUE_ENTRY)};
#undef FB_FLAG_ENTRY
#undef FB_VALUE_ENTRY

    // Left out of Lite because they add work every frame.
    inline char const* const kLiteExcluded[] = {
        "hitboxes", "hitboxes-on-death", "hitborders", "fps-unlock", "audio-sync",
        "pitch-shift", "solid-wave", "practice-coins",
    };

    inline bool excluded(char const* key) {
#ifdef FROSTBYTE_LITE
        for (auto k : kLiteExcluded) {
            if (std::strcmp(k, key) == 0) return true;
        }
#endif
        return false;
    }

    inline bool* flag(char const* key) {
        if (excluded(key)) return nullptr;
        for (auto const& f : kFlags) {
            if (std::strcmp(f.key, key) == 0) return f.value;
        }
        return nullptr;
    }

    inline float* value(char const* key) {
        for (auto const& v : kValues) {
            if (std::strcmp(v.key, key) == 0) return v.value;
        }
        return nullptr;
    }

    // How many hacks are on, leaving out settings that are normally left on.
    inline int activeCount() {
        int count = 0;
        for (auto const& f : kFlags) {
            if (f.value == &safeMode || f.value == &animations) continue;
            count += *f.value;
        }
        return count;
    }

    // Hacks that should stop a run from counting (used by safe mode).
    inline bool cheatActive() {
        return noclip || jumpHack || autoclicker || (speedhack && speed != 1.0f) ||
            forcePlatformer || legacyReverse || zeroPercentPractice || practiceCoins ||
            checkpointLimit || noHideTrigger || macroPlaying;
    }

    inline void load() {
        auto mod = geode::Mod::get();
        for (auto const& f : kFlags) *f.value = !excluded(f.key) && mod->getSavedValue<bool>(f.key, f.fallback);
        for (auto const& v : kValues) *v.value = mod->getSavedValue<float>(v.key, v.fallback);
        accent[0] = mod->getSavedValue<float>("accent-r", accent[0]);
        accent[1] = mod->getSavedValue<float>("accent-g", accent[1]);
        accent[2] = mod->getSavedValue<float>("accent-b", accent[2]);
    }

    inline void save() {
        auto mod = geode::Mod::get();
        for (auto const& f : kFlags) {
            if (!excluded(f.key)) mod->setSavedValue(f.key, *f.value);
        }
        for (auto const& v : kValues) mod->setSavedValue(v.key, *v.value);
        mod->setSavedValue("accent-r", accent[0]);
        mod->setSavedValue("accent-g", accent[1]);
        mod->setSavedValue("accent-b", accent[2]);
    }

    // Defined in Overlay.cpp: shows/hides the FPS counter to match showFps.
    void updateFpsLabel();

    // Defined in Hooks.cpp: applies the FPS cap (or GD's own) right away.
    void applyFpsCap();
}
