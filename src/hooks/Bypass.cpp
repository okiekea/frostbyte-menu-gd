#include "../Hacks.hpp"

#include <Geode/modify/CCTextInputNode.hpp>
#include <Geode/modify/CreatorLayer.hpp>
#include <Geode/modify/GameLevelManager.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/modify/GameStatsManager.hpp>
#include <Geode/modify/LevelPage.hpp>
#include <Geode/modify/OptionsLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/ProfilePage.hpp>
#include <Geode/modify/SecretLayer2.hpp>
#include <Geode/modify/UILayer.hpp>

using namespace geode::prelude;

// Bypasses: unlocks, text limits, volume, pausing.

namespace {
    // Unlock vaults: the next unlock check (or stat read) passes once.
    bool s_passNextCheck = false;
    bool s_passNextStat = false;
    int s_statValue = 0;
}

class $modify(FBBypassGM, GameManager) {
    bool getUGV(char const* key) {
        bool result = GameManager::getUGV(key);
        if (hacks::unlockVaults && s_passNextCheck) {
            s_passNextCheck = false;
            return true;
        }
        // ---- Unlock shops: the "shop is open" flags ----
        if (hacks::unlockShops && key &&
            (!std::strcmp(key, "11") || !std::strcmp(key, "20") || !std::strcmp(key, "34") || !std::strcmp(key, "35"))) {
            return true;
        }
        return result;
    }
};

class $modify(FBBypassGSM, GameStatsManager) {
    int getStat(char const* key) {
        int value = GameStatsManager::getStat(key);
        if (!hacks::unlockVaults || !s_passNextStat) return value;
        s_passNextStat = false;
        return std::max(value, s_statValue);
    }
};

// ---- Unlock vaults: get past each vault's requirement ----
class $modify(FBBypassCreatorLayer, CreatorLayer) {
    bool init() {
        if (hacks::unlockVaults) {
            s_passNextCheck = true;
            s_passNextStat = true;
            s_statValue = 51;
        }
        return CreatorLayer::init();
    }
    void onSecretVault(CCObject* sender) {
        if (hacks::unlockVaults) {
            s_passNextStat = true;
            s_statValue = 51;
        }
        CreatorLayer::onSecretVault(sender);
    }
    void onTreasureRoom(CCObject* sender) {
        if (hacks::unlockVaults) s_passNextCheck = true;
        CreatorLayer::onTreasureRoom(sender);
    }
};

class $modify(FBBypassSecretLayer2, SecretLayer2) {
    void onDoor(CCObject* sender) {
        if (hacks::unlockVaults) s_passNextCheck = true;
        SecretLayer2::onDoor(sender);
    }
};

class $modify(FBBypassLevelPage, LevelPage) {
    void addSecretDoor() {
        if (hacks::unlockVaults) s_passNextCheck = true;
        LevelPage::addSecretDoor();
    }
};

// ---- Unlock main levels: no coin requirement ----
class $modify(FBBypassGLM, GameLevelManager) {
    GJGameLevel* getMainLevel(int levelID, bool dontGetLevelString) {
        auto* level = GameLevelManager::getMainLevel(levelID, dontGetLevelString);
        if (hacks::unlockMainLevels && level && level->m_requiredCoins > 0) level->m_requiredCoins = 0;
        return level;
    }
};

// ---- Text inputs: any character, any length ----
class $modify(FBBypassTextInput, CCTextInputNode) {
    void updateLabel(std::string text) {
        if (hacks::charFilter) {
            this->setAllowedChars(
                "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"
                "0123456789!@#$%^&*()-=_+`~[]{}/?.>,<\\|;:'\" "
            );
        }
        if (hacks::charLimit) m_maxLabelLength = 99999;
        CCTextInputNode::updateLabel(text);
    }
};

// ---- Comment history: view anyone's, even if they hid it ----
class $modify(FBBypassProfilePage, ProfilePage) {
    void loadPageFromUserInfo(GJUserScore* score) {
        if (!hacks::commentHistory || !score) return ProfilePage::loadPageFromUserInfo(score);
        int original = score->m_commentHistoryStatus;
        score->m_commentHistoryStatus = 0;
        ProfilePage::loadPageFromUserInfo(score);
        score->m_commentHistoryStatus = original;
    }
};

// ---- Allow low volume: GD snaps very low volumes to 0 ----
// OptionsLayer and PauseLayer share one sfx slider function in 2.2091, so
// it's hooked once here.
class $modify(FBBypassOptionsLayer, OptionsLayer) {
    void musicSliderChanged(CCObject* sender) {
        auto* thumb = typeinfo_cast<SliderThumb*>(sender);
        if (!hacks::allowLowVolume || !thumb) return OptionsLayer::musicSliderChanged(sender);
        auto* audio = FMODAudioEngine::get();
        float before = audio->getBackgroundMusicVolume();
        float value = thumb->getValue();
        audio->setBackgroundMusicVolume(value);
        if (before <= 0.f && value > 0.f) GameManager::get()->playMenuMusic();
    }
    void sfxSliderChanged(CCObject* sender) {
        auto* thumb = typeinfo_cast<SliderThumb*>(sender);
        if (!hacks::allowLowVolume || !thumb) return OptionsLayer::sfxSliderChanged(sender);
        FMODAudioEngine::get()->setEffectsVolume(thumb->getValue());
    }
};

class $modify(FBBypassPauseLayer, PauseLayer) {
    void musicSliderChanged(CCObject* sender) {
        auto* thumb = typeinfo_cast<SliderThumb*>(sender);
        if (!hacks::allowLowVolume || !thumb) return PauseLayer::musicSliderChanged(sender);
        FMODAudioEngine::get()->setBackgroundMusicVolume(thumb->getValue());
    }
};

// ---- Pause buffering: pause again right after unpausing ----
class $modify(FBBypassUILayer, UILayer) {
    void onPause(CCObject* sender) {
        auto* pl = PlayLayer::get();
        if (!hacks::pauseBuffering || !pl) return UILayer::onPause(sender);
        auto original = pl->m_gameState.m_pauseCounter;
        pl->m_gameState.m_pauseCounter = 0;
        UILayer::onPause(sender);
        pl->m_gameState.m_pauseCounter = original;
    }
};
