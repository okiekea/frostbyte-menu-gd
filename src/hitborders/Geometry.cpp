#include "Geometry.hpp"

#include <algorithm>
#include <cmath>

namespace {
    float cross(hitborders::Vec o, hitborders::Vec a, hitborders::Vec b) {
        return (a.x - o.x) * (b.y - o.y) - (a.y - o.y) * (b.x - o.x);
    }
}

std::vector<hitborders::Vec> hitborders::convexHull(std::vector<Vec> points) {
    // Andrew's monotone chain.
    std::sort(points.begin(), points.end(), [](Vec a, Vec b) { return a.x < b.x || (a.x == b.x && a.y < b.y); });
    points.erase(std::unique(points.begin(), points.end(), [](Vec a, Vec b) { return a.x == b.x && a.y == b.y; }), points.end());
    if (points.size() < 3) return points;

    std::vector<Vec> hull(points.size() * 2);
    std::size_t k = 0;
    for (auto const& p : points) {
        while (k >= 2 && cross(hull[k - 2], hull[k - 1], p) <= 0.f) --k;
        hull[k++] = p;
    }
    for (std::size_t i = points.size() - 1, lower = k + 1; i-- > 0;) {
        while (k >= lower && cross(hull[k - 2], hull[k - 1], points[i]) <= 0.f) --k;
        hull[k++] = points[i];
    }
    hull.resize(k - 1); // the last point repeats the first
    return hull;
}

std::vector<hitborders::Vec> hitborders::growByBox(std::vector<Vec> const& shape, float hw, float hh) {
    std::vector<Vec> points;
    points.reserve(shape.size() * 4);
    for (auto const& p : shape) {
        points.push_back({p.x - hw, p.y - hh});
        points.push_back({p.x + hw, p.y - hh});
        points.push_back({p.x + hw, p.y + hh});
        points.push_back({p.x - hw, p.y + hh});
    }
    return convexHull(std::move(points));
}

std::vector<hitborders::Vec> hitborders::roundedBox(Vec center, float radius, float hw, float hh, int segments) {
    std::vector<Vec> out;
    segments = std::max(1, segments);
    out.reserve(static_cast<std::size_t>(segments + 1) * 4);
    // Corner centers counter-clockwise from the bottom right, each with its
    // quarter arc.
    Vec corners[] = {{hw, -hh}, {hw, hh}, {-hw, hh}, {-hw, -hh}};
    constexpr float kHalfPi = 1.5707963f;
    for (int c = 0; c < 4; ++c) {
        float start = -kHalfPi + c * kHalfPi;
        for (int i = 0; i <= segments; ++i) {
            float a = start + kHalfPi * i / segments;
            out.push_back({center.x + corners[c].x + radius * std::cos(a), center.y + corners[c].y + radius * std::sin(a)});
        }
    }
    return out;
}
