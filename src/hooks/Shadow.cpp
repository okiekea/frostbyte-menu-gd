#include "../Hacks.hpp"

#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;

// Shadow mode: black icons on a gray world, and only objects that have a
// hitbox are drawn. Colors follow the toggle live; hiding objects happens
// when the level loads.

namespace {
    ccColor3B const kBlack = {0, 0, 0};
    ccColor3B const kBackground = {120, 120, 120};
    ccColor3B const kGround = {90, 90, 90};

    // Objects you can touch: blocks, hazards, slopes, portals, orbs, pads,
    // coins and collectibles. Everything else is decoration.
    bool hasHitbox(GameObject* object) {
        if (object->m_isNoTouch) return false;
        switch (object->m_objectType) {
            case GameObjectType::Decoration:
            case GameObjectType::Modifier:
            case GameObjectType::Special:
            case GameObjectType::EnterEffectObject:
                return false;
            default:
                return true;
        }
    }
}

class $modify(FBShadowPL, PlayLayer) {
    struct Fields {
        bool applied = false;
        ccColor3B background;
        ccColor3B ground;
        bool customGlow[2] = {};
        ccColor3B glow[2];
    };

    void addObject(GameObject* object) {
        if (hacks::shadowMode && object && !hasHitbox(object)) object->m_isHide = true;
        PlayLayer::addObject(object);
    }

    void paintPlayer(PlayerObject* player, int index, bool shadow) {
        if (!player) return;
        auto& f = *m_fields.self();
        if (shadow) {
            if (!f.applied) {
                f.customGlow[index] = player->m_hasCustomGlowColor;
                f.glow[index] = player->m_glowColor;
            }
            player->setColor(kBlack);
            player->setSecondColor(kBlack);
            player->enableCustomGlowColor(kBlack);
            if (player->m_regularTrail) player->m_regularTrail->setColor(kBlack);
            if (player->m_waveTrail) player->m_waveTrail->setColor(kBlack);
        }
        else {
            player->setColor(player->m_playerColor1);
            player->setSecondColor(player->m_playerColor2);
            if (f.customGlow[index]) player->enableCustomGlowColor(f.glow[index]);
            else player->disableCustomGlowColor();
            if (player->m_regularTrail) player->m_regularTrail->setColor(player->m_playerColor2);
            if (player->m_waveTrail) player->m_waveTrail->setColor(player->m_playerColor2);
        }
        player->updateGlowColor();
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        auto& f = *m_fields.self();
        if (!hacks::shadowMode && !f.applied) return;

        if (hacks::shadowMode) {
            if (!f.applied) {
                if (m_background) f.background = m_background->getColor();
                if (m_groundLayer && m_groundLayer->m_ground1Sprite) f.ground = m_groundLayer->m_ground1Sprite->getColor();
            }
            this->paintPlayer(m_player1, 0, true);
            this->paintPlayer(m_player2, 1, true);
            f.applied = true;
            if (m_background) m_background->setColor(kBackground);
            for (auto* ground : {m_groundLayer, m_groundLayer2}) {
                if (!ground) continue;
                ground->updateGround01Color(kGround);
                ground->updateGround02Color(kGround);
            }
            if (m_middleground) m_middleground->setVisible(false);
            return;
        }

        // Turned off mid-level: put the colors back.
        this->paintPlayer(m_player1, 0, false);
        this->paintPlayer(m_player2, 1, false);
        if (m_background) m_background->setColor(f.background);
        for (auto* ground : {m_groundLayer, m_groundLayer2}) {
            if (!ground) continue;
            ground->updateGround01Color(f.ground);
            ground->updateGround02Color(f.ground);
        }
        if (m_middleground) m_middleground->setVisible(true);
        f.applied = false;
    }
};
