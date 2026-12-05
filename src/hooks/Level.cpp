#include "../Hacks.hpp"

#include <Geode/modify/CCCircleWave.hpp>
#include <Geode/modify/CCLightFlash.hpp>
#include <Geode/modify/EditLevelLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/ShaderLayer.hpp>

using namespace geode::prelude;

// Level hacks: practice, physics, effects and the level's own UI.

class $modify(FBLevelPL, PlayLayer) {
    struct Fields {
        bool originalFixGravityBug = false;
        bool fromZero = true;
        int totalAttempts = 0;
    };

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        m_fields->totalAttempts = GameStatsManager::get()->getStat("2");
        if (!PlayLayer::init(level, dontCreateObjects)) return false;
        if (m_levelSettings) {
            m_fields->originalFixGravityBug = m_levelSettings->m_fixGravityBug;
            if (hacks::legacyReverse) m_levelSettings->m_fixGravityBug = false;
        }
        // ---- Auto practice mode ----
        if (hacks::autoPractice && !m_isPracticeMode) this->togglePracticeMode(true);
        return true;
    }

    void resetLevel() {
        // ---- Legacy reverse physics (also picks up the toggle mid-level) ----
        if (m_levelSettings) {
            m_levelSettings->m_fixGravityBug = hacks::legacyReverse ? false : m_fields->originalFixGravityBug;
        }
        // ---- Force platformer: reload settings when the toggle changed ----
        if (hacks::forcePlatformer != m_isPlatformer && !m_levelSettings->m_platformerMode) {
            this->loadLevelSettings();
        }
        // ---- Freeze attempts: GD adds one on reset, so take it back first ----
        if (hacks::freezeAttempts) {
            m_level->m_attempts = m_level->m_attempts - 1;
        }
        m_fields->fromZero = m_gameState.m_currentProgress == 0;
        PlayLayer::resetLevel();
    }

    void updateAttempts() {
        if (hacks::freezeAttempts) return;
        PlayLayer::updateAttempts();
    }

    void onQuit() {
        if (hacks::freezeAttempts) GameStatsManager::get()->setStat("2", m_fields->totalAttempts);
        PlayLayer::onQuit();
    }

    // ---- 0% practice completion: a practice run from the start counts. ----
    void levelComplete() {
        if (hacks::zeroPercentPractice && m_fields->fromZero && m_isPracticeMode) m_isPracticeMode = false;
        PlayLayer::levelComplete();
    }

    // ---- Accurate percentage ----
    void updateProgressbar() {
        PlayLayer::updateProgressbar();
        if (!hacks::accuratePercent || !m_percentageLabel || m_isPlatformer) return;
        m_percentageLabel->setString(fmt::format("{:.2f}%", this->getCurrentPercent()).c_str());
    }

    // ---- Pause during the level complete animation ----
    void pauseGame(bool unfocused) {
        if (!hacks::pauseDuringComplete) return PlayLayer::pauseGame(unfocused);
        bool ended = m_levelEndAnimationStarted;
        m_levelEndAnimationStarted = false;
        PlayLayer::pauseGame(unfocused);
        m_levelEndAnimationStarted = ended;
    }

    // ---- No object glow ----
    void addObject(GameObject* object) {
        if (hacks::noGlow && object) object->m_hasNoGlow = true;
        PlayLayer::addObject(object);
    }

    // ---- Checkpoint limit: keep every checkpoint instead of GD's last 50. ----
    void storeCheckpoint(CheckpointObject* checkpoint) {
        if (!hacks::checkpointLimit || !checkpoint || !m_checkpointArray) return PlayLayer::storeCheckpoint(checkpoint);
        m_checkpointArray->addObject(checkpoint);
        if (checkpoint->m_physicalCheckpointObject) this->addToSection(checkpoint->m_physicalCheckpointObject);
    }
};

class $modify(FBLevelBGL, GJBaseGameLayer) {
    // ---- Force platformer ----
    void loadLevelSettings() {
        if (!hacks::forcePlatformer || !PlayLayer::get() || m_levelSettings->m_platformerMode) {
            return GJBaseGameLayer::loadLevelSettings();
        }
        m_levelSettings->m_platformerMode = true;
        int length = m_levelSettings->m_level->m_levelLength;
        GJBaseGameLayer::loadLevelSettings();
        m_levelSettings->m_level->m_levelLength = length;
        m_levelSettings->m_platformerMode = false;
    }

    // ---- No particles (level particles, not the player's) ----
    CCParticleSystemQuad* spawnParticle(char const* plist, int zOrder, tCCPositionType positionType, CCPoint position) {
        if (hacks::noParticles) return nullptr;
        return GJBaseGameLayer::spawnParticle(plist, zOrder, positionType, position);
    }

    // ---- No portal lightning ----
    void lightningFlash(CCPoint from, CCPoint to, ccColor3B color, float lineWidth, float duration, int displacement, bool flash, float opacity) {
        if (hacks::noPortalLightning) return;
        GJBaseGameLayer::lightningFlash(from, to, color, lineWidth, duration, displacement, flash, opacity);
    }

#ifndef FROSTBYTE_LITE
    // ---- Practice coins: collect coins in practice mode. ----
    void collisionCheckObjects(PlayerObject* player, std::vector<GameObject*>* objects, int count, float dt) {
        if (hacks::practiceCoins && m_isPracticeMode && player && objects) {
            auto const& playerRect = player->GameObject::getObjectRect();
            for (int i = 0; i < count && i < static_cast<int>(objects->size()); ++i) {
                auto* object = objects->at(i);
                if (!object) continue;
                if (object->m_objectType != GameObjectType::SecretCoin && object->m_objectType != GameObjectType::UserCoin) continue;
                auto* coin = typeinfo_cast<EffectGameObject*>(object);
                if (!coin || coin->getOpacity() == 0) continue;
                if (!playerRect.intersectsRect(coin->getObjectRect())) continue;
                coin->triggerObject(this, player->m_uniqueID, nullptr);
                this->destroyObject(coin);
                this->gameEventTriggered(GJGameEvent::UserCoin, 0, 0);
            }
        }
        GJBaseGameLayer::collisionCheckObjects(player, objects, count, dt);
    }
#endif
};

// ---- No shaders ----
class $modify(FBShaderLayer, ShaderLayer) {
    void performCalculations() {
        if (hacks::noShaders) {
            m_state.m_usesShaders = false;
            return;
        }
        ShaderLayer::performCalculations();
    }
};

// ---- Hide level complete effects (circles and light flashes) ----
class $modify(FBCircleWave, CCCircleWave) {
    void setPosition(CCPoint const& position) {
        CCCircleWave::setPosition(position);
        if (!hacks::hideCompleteVfx) return;
        auto* pl = PlayLayer::get();
        if (pl && pl->m_levelEndAnimationStarted && !typeinfo_cast<CurrencyRewardLayer*>(this->getParent())) {
            this->setVisible(false);
        }
    }
};

class $modify(FBLightFlash, CCLightFlash) {
    void playEffect(CCPoint pos, ccColor3B col, float p2, float p3, float p4, float p5, float p6, float p7, float p8, float p9,
                    float p10, float p11, float p12, float p13, float p14, float p15, int p16, bool p17, bool p18, float p19) {
        CCLightFlash::playEffect(pos, col, p2, p3, p4, p5, p6, p7, p8, p9, p10, p11, p12, p13, p14, p15, p16, p17, p18, p19);
        auto* pl = PlayLayer::get();
        if (hacks::hideCompleteVfx && pl && pl->m_levelEndAnimationStarted) this->setVisible(false);
    }
};

// ---- Hide the pause menu (Esc still resumes) ----
class $modify(FBPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        this->setVisible(!hacks::hidePauseMenu);
        this->schedule(schedule_selector(FBPauseLayer::updateHidden));
    }
    void updateHidden(float) {
        if (this->isVisible() == hacks::hidePauseMenu) this->setVisible(!hacks::hidePauseMenu);
    }
};

// ---- Auto low detail mode, auto song download ----
class $modify(FBLevelInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (hacks::autoLdm && level) level->m_lowDetailModeToggled = true;
        return LevelInfoLayer::init(level, challenge);
    }
    void levelDownloadFinished(GJGameLevel* level) {
        LevelInfoLayer::levelDownloadFinished(level);
        if (!hacks::autoSongDownload || !m_songWidget || !m_songWidget->m_downloadBtn) return;
        if (m_songWidget->m_downloadBtn->isVisible()) m_songWidget->m_downloadBtn->activate();
    }
};

class $modify(FBLevelEditLevelLayer, EditLevelLayer) {
    bool init(GJGameLevel* level) {
        if (hacks::autoLdm && level) level->m_lowDetailModeToggled = true;
        return EditLevelLayer::init(level);
    }
};
