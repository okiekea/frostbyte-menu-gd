#include "Hacks.hpp"

#include <Geode/modify/AppDelegate.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/modify/CCTransitionFade.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/modify/GameStatsManager.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <array>

using namespace geode::prelude;

// ---- FPS unlock: our own frame cap, or GD's when it's off. ----
void hacks::applyFpsCap() {
    if (hacks::fpsUnlock) {
        CCDirector::get()->setAnimationInterval(1.0 / std::clamp(hacks::fpsCap, 30.f, 1000.f));
    }
    else {
        GameManager::get()->updateCustomFPS();
    }
}

// ---- Speedhack: scale the time step of the whole game. ----
class $modify(HPScheduler, CCScheduler) {
    void update(float dt) {
        if (hacks::speedhack) {
            dt *= hacks::speed;
        }
        CCScheduler::update(dt);
    }
};

// ---- No transitions: scene fades take no time. ----
class $modify(HPTransitionFade, CCTransitionFade) {
    static CCTransitionFade* create(float duration, CCScene* scene) {
        return CCTransitionFade::create(hacks::noTransitions ? 0.f : duration, scene);
    }
};

// ---- Keep running in background: don't pause when the window loses focus. ----
class $modify(HPAppDelegate, AppDelegate) {
    void applicationWillResignActive() {
        if (hacks::runInBackground) return;
        AppDelegate::applicationWillResignActive();
    }
};

// ---- Unlock all icons and colors (only in your own icon kit). ----
class $modify(HPGameManager, GameManager) {
    bool isIconUnlocked(int id, IconType type) {
        return hacks::unlockIcons || GameManager::isIconUnlocked(id, type);
    }
    bool isColorUnlocked(int id, UnlockType type) {
        return hacks::unlockIcons || GameManager::isColorUnlocked(id, type);
    }
};

// ---- Practice music sync: the shop item that plays the real song in practice. ----
class $modify(HPGameStatsManager, GameStatsManager) {
    bool isItemUnlocked(UnlockType type, int id) {
        if (type == UnlockType::GJItem) {
            if (hacks::practiceMusic && id == 17) return true;
            if (hacks::musicUnlocker && id == 16) return true;
            // The vault keys (unlock-vaults, in hooks/Bypass.cpp).
            if (hacks::unlockVaults && id >= 1 && id <= 4) return true;
        }
        return GameStatsManager::isItemUnlocked(type, id);
    }
};

// ---- Camera shake and mirror portals. ----
class $modify(HPBaseGameLayer, GJBaseGameLayer) {
    void shakeCamera(float duration, float strength, float interval) {
        if (hacks::noShake) return;
        GJBaseGameLayer::shakeCamera(duration, strength, interval);
    }
    void toggleFlipped(bool flip, bool noEffects) {
        GJBaseGameLayer::toggleFlipped(hacks::noMirror ? false : flip, noEffects || hacks::instantMirror);
    }
};

// ---- Player: death/respawn effects and the jump hack. ----
class $modify(HPPlayerObject, PlayerObject) {
    void playDeathEffect() {
        if (hacks::noDeathEffect) return;
        PlayerObject::playDeathEffect();
    }
    void playSpawnEffect() {
        if (hacks::noRespawnBlink) return;
        PlayerObject::playSpawnEffect();
    }
    // Jump hack: count as standing on the ground whenever jump is pressed,
    // so you can jump again in mid-air.
    bool pushButton(PlayerButton button) {
        if (hacks::jumpHack && button == PlayerButton::Jump && PlayLayer::get()) {
            m_isOnGround = true;
        }
        return PlayerObject::pushButton(button);
    }
};

class $modify(HPPlayLayer, PlayLayer) {
    struct Fields {
        bool originalTestMode = false;
        bool cheatedThisAttempt = false;
        bool forcedHitboxes = false;
        // What we hid, so turning a hack off shows it again.
        bool hidAttempts = false;
        bool hidProgress = false;
        bool hidPause = false;
        bool hidPlayer = false;
        bool hidPlayer2 = false;
    };

    // Hides a node while `hide` is on; shows it again once when it's turned off.
    static void hideNode(CCNode* node, bool hide, bool& hidden) {
        if (!node) return;
        if (hide) {
            node->setVisible(false);
            hidden = true;
        }
        else if (hidden) {
            node->setVisible(true);
            hidden = false;
        }
    }

    // Safe mode: GD does not save progress in test mode (start pos runs),
    // so flag the attempt as test mode once a cheat is used.
    void markCheatedIfNeeded() {
        if (hacks::safeMode && hacks::cheatActive()) {
            m_fields->cheatedThisAttempt = true;
        }
        if (m_fields->cheatedThisAttempt) {
            m_isTestMode = true;
        }
    }

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) return false;
        m_fields->originalTestMode = m_isTestMode;
        return true;
    }

    void resetLevel() {
        m_isTestMode = m_fields->originalTestMode;
        m_fields->cheatedThisAttempt = false;
        PlayLayer::resetLevel();
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        this->markCheatedIfNeeded();

        auto& f = *m_fields.self();
        hideNode(m_attemptLabel, hacks::hideAttempts, f.hidAttempts);
        hideNode(m_progressBar, hacks::hideProgress, f.hidProgress);
        bool hidPercent = f.hidProgress;
        hideNode(m_percentageLabel, hacks::hideProgress, hidPercent);
        if (m_uiLayer) hideNode(m_uiLayer->m_pauseBtn, hacks::hidePauseButton, f.hidPause);
        hideNode(m_player1, hacks::hidePlayer, f.hidPlayer);
        // Player 2 only exists on screen in dual mode, so only show it again then.
        if (m_player2) {
            if (hacks::hidePlayer) {
                m_player2->setVisible(false);
                f.hidPlayer2 = true;
            }
            else if (f.hidPlayer2) {
                if (m_gameState.m_isDualMode) m_player2->setVisible(true);
                f.hidPlayer2 = false;
            }
        }

        // Show hitboxes outside practice mode.
        bool dead = m_player1 && m_player1->m_isDead;
        if (hacks::hitboxes || (hacks::hitboxesOnDeath && dead)) {
            this->drawHitboxes();
        }
        else if (m_fields->forcedHitboxes) {
            m_fields->forcedHitboxes = false;
            this->updateDebugDrawSettings();
            if (!m_isDebugDrawEnabled && m_debugDrawNode) {
                m_debugDrawNode->clear();
            }
        }
    }

    // GD only creates its hitbox draw node when you turn hitboxes on in
    // practice mode, so outside practice it's usually missing. Make it
    // ourselves, then run GD's own hitbox drawing.
    void drawHitboxes() {
        if (!m_objectLayer) return;
        if (!m_debugDrawNode) {
            m_debugDrawNode = CCDrawNode::create();
            m_objectLayer->addChild(m_debugDrawNode, 1000);
        }
        if (!m_debugDrawPoints) {
            m_debugDrawPoints = new std::array<CCPoint, 400>();
        }
        m_fields->forcedHitboxes = true;
        m_isDebugDrawEnabled = true;
        m_debugDrawNode->setVisible(true);
        m_debugDrawNode->m_bUseArea = false; // don't cull hitboxes off a stale area
        this->updateDebugDraw();
    }

    // Noclip: ignore deaths, except GD's anticheat spike (skipping that one
    // gets the run flagged).
    void destroyPlayer(PlayerObject* player, GameObject* object) {
        if (hacks::noclip && !hacks::forceDeath && object != m_anticheatSpike) {
            return;
        }
        this->markCheatedIfNeeded();
        PlayLayer::destroyPlayer(player, object);
    }

    void showNewBest(bool newReward, int orbs, int diamonds, bool demonKey, bool noRetry, bool noTitle) {
        if (hacks::noNewBest) return;
        PlayLayer::showNewBest(newReward, orbs, diamonds, demonKey, noRetry, noTitle);
    }

    void levelComplete() {
        this->markCheatedIfNeeded();
        PlayLayer::levelComplete();
    }
};
