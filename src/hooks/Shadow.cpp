#include "../Hacks.hpp"

#include <Geode/modify/GameObject.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <unordered_set>

using namespace geode::prelude;

// Shadow mode: everything solid is pure black on a gray world, and only
// objects that have a hitbox are drawn. Colors follow the toggle live;
// hiding decoration and removing glow happens when the level loads.

namespace {
    ccColor3B const kBlack = {0, 0, 0};
    ccColor3B const kWhite = {255, 255, 255};
    ccColor3B const kBackground = {120, 120, 120};
    ccColor3B const kGround = {90, 90, 90};

    // Decoration hidden in this level. GD shows objects again as you reach
    // them, so the hooks below keep these invisible.
    std::unordered_set<GameObject*> s_hidden;

    bool shadowActive() {
        return hacks::shadowMode && PlayLayer::get();
    }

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

    // Colors a node and everything under it (icon layers, the white "extra"
    // and whitener sprites, glows, robot and spider parts).
    void paintTree(CCNode* node, ccColor3B color) {
        if (!node) return;
        if (auto* rgba = typeinfo_cast<CCRGBAProtocol*>(node)) rgba->setColor(color);
        for (auto* child : CCArrayExt<CCNode*>(node->getChildren())) paintTree(child, color);
    }
}

// Every color GD gives a level object becomes black while shadow mode is on.
class $modify(FBShadowObject, GameObject) {
    void setVisible(bool visible) {
        if (visible && shadowActive() && s_hidden.contains(this)) visible = false;
        GameObject::setVisible(visible);
    }
    void setOpacity(GLubyte opacity) {
        if (shadowActive() && s_hidden.contains(this)) opacity = 0;
        GameObject::setOpacity(opacity);
    }
    void updateMainColor(ccColor3B const& color) {
        GameObject::updateMainColor(shadowActive() ? kBlack : color);
    }
    void updateSecondaryColor(ccColor3B const& color) {
        GameObject::updateSecondaryColor(shadowActive() ? kBlack : color);
    }
    void setGlowColor(ccColor3B const& color) {
        GameObject::setGlowColor(shadowActive() ? kBlack : color);
    }
};

class $modify(FBShadowPL, PlayLayer) {
    struct Fields {
        bool applied = false;
        ccColor3B background;
        ccColor3B ground;
        ccColor3B line;
        bool lineBlend = true;
        bool customGlow[2] = {};
        ccColor3B glow[2];
    };

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        s_hidden.clear();
        return PlayLayer::init(level, dontCreateObjects);
    }

    void onQuit() {
        s_hidden.clear();
        PlayLayer::onQuit();
    }

    void addObject(GameObject* object) {
        if (hacks::shadowMode && object) {
            if (!hasHitbox(object)) {
                s_hidden.insert(object);
                object->m_hasNoGlow = true;
                object->m_hasParticles = false;
                PlayLayer::addObject(object);
                object->setVisible(false);
                object->setOpacity(0);
                return;
            }
            else {
                // No glow outline, no colored particles, and black even for
                // objects GD never recolors (portals, orbs, pads, coins).
                object->m_hasNoGlow = true;
                object->m_hasParticles = false;
                paintTree(object, kBlack);
            }
        }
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
            player->updateGlowColor();
            paintTree(player, kBlack);
            if (player->m_regularTrail) player->m_regularTrail->setColor(kBlack);
            if (player->m_waveTrail) player->m_waveTrail->setColor(kBlack);
            return;
        }
        // Back to normal: extra layers are white by default, then GD's own colors.
        paintTree(player, kWhite);
        player->setColor(player->m_playerColor1);
        player->setSecondColor(player->m_playerColor2);
        if (f.customGlow[index]) player->enableCustomGlowColor(f.glow[index]);
        else player->disableCustomGlowColor();
        player->updateGlowColor();
        if (player->m_robotSprite) player->m_robotSprite->updateColors();
        if (player->m_spiderSprite) player->m_spiderSprite->updateColors();
        if (player->m_regularTrail) player->m_regularTrail->setColor(player->m_playerColor2);
        if (player->m_waveTrail) player->m_waveTrail->setColor(player->m_playerColor2);
    }

    void paintGround(ccColor3B ground, ccColor3B line, bool blend) {
        for (auto* layer : {m_groundLayer, m_groundLayer2}) {
            if (!layer) continue;
            layer->updateGround01Color(ground);
            layer->updateGround02Color(ground);
            if (layer->m_lineSprite) {
                layer->updateLineBlend(blend);
                layer->m_lineSprite->setColor(line);
            }
        }
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        auto& f = *m_fields.self();
        if (!hacks::shadowMode && !f.applied) return;

        if (hacks::shadowMode) {
            if (!f.applied) {
                if (m_background) f.background = m_background->getColor();
                if (m_groundLayer) {
                    if (m_groundLayer->m_ground1Sprite) f.ground = m_groundLayer->m_ground1Sprite->getColor();
                    if (m_groundLayer->m_lineSprite) f.line = m_groundLayer->m_lineSprite->getColor();
                    f.lineBlend = m_groundLayer->m_blendLine;
                }
            }
            this->paintPlayer(m_player1, 0, true);
            this->paintPlayer(m_player2, 1, true);
            f.applied = true;
            if (m_background) m_background->setColor(kBackground);
            this->paintGround(kGround, kBlack, false);
            if (m_middleground) m_middleground->setVisible(false);
            return;
        }

        // Turned off mid-level: put the colors back.
        this->paintPlayer(m_player1, 0, false);
        this->paintPlayer(m_player2, 1, false);
        if (m_background) m_background->setColor(f.background);
        this->paintGround(f.ground, f.line, f.lineBlend);
        if (m_middleground) m_middleground->setVisible(true);
        f.applied = false;
    }
};
