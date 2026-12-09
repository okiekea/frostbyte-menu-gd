#include "../Hacks.hpp"
#include "../hitborders/Geometry.hpp"

#include <Geode/modify/PlayLayer.hpp>
#include <deque>

using namespace geode::prelude;

// ---- Hitborders: the player's hitbox as a dot, every other hitbox grown to
// match (see src/hitborders/Geometry.hpp). Red: hazards, grown by the
// player's outer (red) hitbox, which is what they kill. Blue: solid blocks,
// grown by the inner (blue) hitbox, the one that gets crushed. Green: orbs,
// pads, portals and collectibles, grown by the outer hitbox that triggers
// them. Round hazards follow GD's own circle checks (drawRoundHazard).
// Slopes: GD snaps the corner of the player's outer box to the slope's
// surface (GameObject::slopeYPos(CCRect)), so each slope's triangle is grown
// by the outer box, and the dot rides its sloped edge. Blue, or red for
// hazard slopes.

#ifndef FROSTBYTE_LITE
namespace {
    using hitborders::Vec;

    enum class Kind { None, Hazard, Solid, Trigger, Slope };

    Kind kindOf(GameObject* object) {
        if (object->m_isNoTouch || object->m_isDisabled || object->m_isDisabled2) return Kind::None;
        switch (object->m_objectType) {
            case GameObjectType::Hazard:
            case GameObjectType::AnimatedHazard:
                return Kind::Hazard;
            case GameObjectType::Solid:
            case GameObjectType::Breakable:
                return Kind::Solid;
            case GameObjectType::Slope:
                return Kind::Slope;
            case GameObjectType::Decoration:
            case GameObjectType::Modifier:
            case GameObjectType::Special:
            case GameObjectType::EnterEffectObject:
            case GameObjectType::CollisionObject:
                return Kind::None;
            default:
                return Kind::Trigger;
        }
    }

    // Inner (blue) hitbox side in units, from the GD docs' player hitbox table:
    // 9 normal, 10 mini, 3 for the wave.
    float innerSize(PlayerObject* player) {
        if (player->m_isDart) return 3.f;
        return player->m_vehicleSize < 1.f ? 10.f : 9.f;
    }

    // The object's own hitbox as a convex shape (empty if it has none).
    std::vector<Vec> shapeOf(GameObject* object) {
        if (!object->m_isRotationAligned) {
            if (object->m_isOrientedBoxDirty) object->updateOrientedBox();
            if (auto* box = object->getOrientedBox()) {
                std::vector<Vec> out;
                for (auto const& c : box->m_corners) out.push_back({c.x, c.y});
                return out;
            }
        }
        auto const& r = object->getObjectRect();
        if (r.size.width <= 0.f || r.size.height <= 0.f) return {};
        return {{r.getMinX(), r.getMinY()}, {r.getMaxX(), r.getMinY()}, {r.getMaxX(), r.getMaxY()}, {r.getMinX(), r.getMaxY()}};
    }

    // A slope's triangle, from its rect and GD's own surface height at each
    // end (GameObject::slopeYPos). The right-angle corner sits under the high
    // end of a floor slope, or over the low end of a ceiling slope. Empty for
    // slopes at odd angles, which GD collides another way
    // (PlayerObject::handleRotatedSlopeCollision).
    std::vector<Vec> slopeTriangle(GameObject* object) {
        if (!object->m_isRotationAligned) return {};
        auto const& r = object->getObjectRect();
        if (r.size.width <= 0.f || r.size.height <= 0.f) return {};
        float x0 = r.getMinX(), x1 = r.getMaxX();
        float y0 = static_cast<float>(object->slopeYPos(x0));
        float y1 = static_cast<float>(object->slopeYPos(x1));
        bool floorTop = object->slopeFloorTop();
        // the end farther from the solid side: higher for a floor, lower for a ceiling
        bool farIsRight = floorTop ? y1 > y0 : y1 < y0;
        Vec corner = {farIsRight ? x1 : x0, floorTop ? r.getMinY() : r.getMaxY()};
        return {{x0, y0}, {x1, y1}, corner};
    }

    void drawShape(CCDrawNode* node, std::vector<Vec> const& shape, ccColor4F const& color) {
        if (shape.size() < 3) return;
        std::vector<CCPoint> points;
        points.reserve(shape.size());
        for (auto const& v : shape) points.emplace_back(v.x, v.y);
        ccColor4F fill = {color.r, color.g, color.b, 0.12f};
        node->drawPolygon(points.data(), static_cast<unsigned>(points.size()), fill, 0.6f, color);
    }

    // Several overlapping convex pieces filled, with one outline around them all.
    void drawUnion(CCDrawNode* node, std::vector<std::vector<Vec>> const& pieces, ccColor4F const& color) {
        ccColor4F fill = {color.r, color.g, color.b, 0.12f};
        ccColor4F none = {0.f, 0.f, 0.f, 0.f};
        for (auto const& piece : pieces) {
            std::vector<CCPoint> points;
            for (auto const& v : piece) points.emplace_back(v.x, v.y);
            node->drawPolygon(points.data(), static_cast<unsigned>(points.size()), fill, 0.f, none);
        }
        for (auto const& seg : hitborders::unionOutline(pieces)) {
            node->drawSegment({seg.a.x, seg.a.y}, {seg.b.x, seg.b.y}, 0.3f, color);
        }
    }

    // Round hazards (saws), using GD's own two checks. GD scales the radius
    // by the larger of the object's scales (GameObject::getObjectRadius).
    void drawRoundHazard(CCDrawNode* node, GameObject* object, float hw, float hh, bool fixedRadius, ccColor4F const& color) {
        float radius = object->m_objectRadius * std::max(object->m_scaleX, object->m_scaleY);
        auto pos = object->getRealPosition();
        Vec center = {pos.x, pos.y};
        if (fixedRadius) {
            // GJBaseGameLayer::playerIntersectsCircle: the player counts as a
            // circle half its width across, so the border is one bigger circle.
            drawShape(node, hitborders::circle(center, radius + hw, 32), color);
        }
        else {
            drawUnion(node, hitborders::cornerLobes(center, radius, hw, hh), color);
        }
    }

    CCPoint dotCenter(PlayerObject* player) {
        auto const& r = player->getObjectRect();
        return {r.getMidX(), r.getMidY()};
    }

    void drawDot(CCDrawNode* node, PlayerObject* player) {
        CCPoint center = dotCenter(player);
        node->drawDot(center, 0.9f, {0.f, 0.f, 0.f, 0.85f});
        node->drawDot(center, 0.6f, {1.f, 1.f, 1.f, 1.f});
    }

    // The dot's path: a thin white line that fades out toward its oldest end.
    constexpr std::size_t kTrailPoints = 300;
    constexpr float kTrailStep = 1.5f;  // units moved before a new point
    constexpr float kTrailBreak = 60.f; // a jump this big (teleport) starts a new line

    void addTrailPoint(std::deque<CCPoint>& trail, CCPoint point) {
        if (!trail.empty() && trail.back().getDistance(point) < kTrailStep) return;
        trail.push_back(point);
        while (trail.size() > kTrailPoints) trail.pop_front();
    }

    void drawTrail(CCDrawNode* node, std::deque<CCPoint> const& trail) {
        if (trail.size() < 2) return;
        float n = static_cast<float>(trail.size());
        for (std::size_t i = 1; i < trail.size(); ++i) {
            if (trail[i - 1].getDistance(trail[i]) > kTrailBreak) continue;
            float alpha = 0.9f * static_cast<float>(i) / n;
            node->drawSegment(trail[i - 1], trail[i], 0.3f, {1.f, 1.f, 1.f, alpha});
        }
    }
}

class $modify(FBHitbordersPL, PlayLayer) {
    struct Fields {
        Ref<CCDrawNode> node;
        std::deque<CCPoint> trail1;
        std::deque<CCPoint> trail2;
    };

    void resetLevel() {
        m_fields->trail1.clear();
        m_fields->trail2.clear();
        PlayLayer::resetLevel();
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        this->drawHitborders();
    }

    void drawHitborders() {
        auto& node = m_fields->node;
        if (!hacks::hitborders || !m_player1 || !m_objectLayer) {
            if (node) {
                node->clear();
                node->setVisible(false);
            }
            return;
        }
        if (!node) {
            node = CCDrawNode::create();
            node->setBlendFunc({GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA});
            m_objectLayer->addChild(node, 1001); // above GD's own hitboxes (1000)
        }
        node->m_bUseArea = false;
        node->setVisible(true);
        node->clear();

        // Player 1's size sets the growth; in dual mode both players get a dot.
        auto const& outer = m_player1->getObjectRect();
        float outerHW = outer.size.width / 2.f, outerHH = outer.size.height / 2.f;
        float innerH = innerSize(m_player1) / 2.f;
        // Which of GD's two round-hazard checks this level uses. Assumed from
        // the setting's description; the code that picks one is inlined.
        bool fixedRadius = m_levelSettings && m_levelSettings->m_fixRadiusCollision;

        ccColor4F const red = {1.f, 0.27f, 0.32f, 0.95f};
        ccColor4F const blue = {0.35f, 0.65f, 1.f, 0.95f};
        ccColor4F const green = {0.35f, 1.f, 0.55f, 0.8f};

        // Only the sections GD has on screen.
        int sectionsX = static_cast<int>(m_sections.size());
        for (int x = std::max(0, m_leftSectionIndex); x <= m_rightSectionIndex && x < sectionsX; ++x) {
            auto* column = m_sections[x];
            auto* sizes = x < static_cast<int>(m_sectionSizes.size()) ? m_sectionSizes[x] : nullptr;
            if (!column || !sizes) continue;
            int sectionsY = static_cast<int>(std::min(column->size(), sizes->size()));
            for (int y = std::max(0, m_bottomSectionIndex); y <= m_topSectionIndex && y < sectionsY; ++y) {
                auto* objects = (*column)[y];
                if (!objects) continue;
                int count = std::min((*sizes)[y], static_cast<int>(objects->size()));
                for (int i = 0; i < count; ++i) {
                    auto* object = (*objects)[i];
                    if (!object) continue;
                    Kind kind = kindOf(object);
                    if (kind == Kind::None) continue;

                    float hw = kind == Kind::Solid ? innerH : outerHW;
                    float hh = kind == Kind::Solid ? innerH : outerHH;
                    auto const& color = kind == Kind::Hazard ? red : kind == Kind::Solid ? blue : green;

                    if (kind == Kind::Slope) {
                        auto tri = slopeTriangle(object);
                        if (!tri.empty()) drawShape(node, hitborders::growByBox(tri, outerHW, outerHH), object->m_slopeIsHazard ? red : blue);
                        continue;
                    }
                    if (object->m_objectRadius > 0.f && kind == Kind::Hazard) {
                        drawRoundHazard(node, object, hw, hh, fixedRadius, color);
                        continue;
                    }
                    auto shape = shapeOf(object);
                    if (!shape.empty()) drawShape(node, hitborders::growByBox(shape, hw, hh), color);
                }
            }
        }

        auto& f = *m_fields.self();
        bool dual = m_gameState.m_isDualMode && m_player2;
        if (!m_player1->m_isDead) addTrailPoint(f.trail1, dotCenter(m_player1));
        if (dual && !m_player2->m_isDead) addTrailPoint(f.trail2, dotCenter(m_player2));
        drawTrail(node, f.trail1);
        drawTrail(node, f.trail2);

        drawDot(node, m_player1);
        if (dual) drawDot(node, m_player2);
    }
};
#endif
