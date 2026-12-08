#pragma once

// Shape math for Hitborders (src/hooks/Hitborders.cpp). Plain C++ with nothing
// from GD or Geode, so it can be tested on its own.
//
// Hitborders shrink the player's hitbox to a point and grow every other
// hitbox by the player's size instead (a Minkowski sum). The player then dies,
// lands or hits an orb exactly when that point enters a grown shape, so the
// gaps you see are the real room you have.

#include <vector>

namespace hitborders {
    struct Vec {
        float x = 0.f, y = 0.f;
    };

    // Convex hull of the points, counter-clockwise, no repeated points.
    std::vector<Vec> convexHull(std::vector<Vec> points);

    // A convex shape grown by an axis-aligned box of half size (hw, hh)
    // centered on the point: the hull of every corner offset by (±hw, ±hh).
    std::vector<Vec> growByBox(std::vector<Vec> const& shape, float hw, float hh);

    // A circle as a polygon.
    std::vector<Vec> circle(Vec center, float radius, int segments = 24);

    // Round hazards in levels without "Fix Radius Collision". GD's check there
    // (GJBaseGameLayer::objectIntersectsCircle) only asks whether the circle's
    // center is inside the player's box, or within the radius of one of the
    // box's corners. Where the player's center can't be is then the box
    // around the circle's center plus a circle at each corner: these five
    // convex pieces.
    std::vector<std::vector<Vec>> cornerLobes(Vec center, float radius, float hw, float hh, int segments = 20);

    struct Segment {
        Vec a, b;
    };
    // Outline of the union of convex shapes: their edges, minus the parts
    // inside another shape.
    std::vector<Segment> unionOutline(std::vector<std::vector<Vec>> const& shapes);
}
