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

    // A circle grown by a box: a rectangle with rounded corners, as a polygon.
    // `segments` points per corner arc.
    std::vector<Vec> roundedBox(Vec center, float radius, float hw, float hh, int segments = 6);
}
