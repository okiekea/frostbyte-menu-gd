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

std::vector<hitborders::Vec> hitborders::circle(Vec center, float radius, int segments) {
    std::vector<Vec> out;
    segments = std::max(3, segments);
    out.reserve(static_cast<std::size_t>(segments));
    for (int i = 0; i < segments; ++i) {
        float a = 6.2831853f * i / segments;
        out.push_back({center.x + radius * std::cos(a), center.y + radius * std::sin(a)});
    }
    return out;
}

std::vector<std::vector<hitborders::Vec>> hitborders::cornerLobes(Vec center, float radius, float hw, float hh, int segments) {
    std::vector<std::vector<Vec>> out;
    out.push_back({{center.x - hw, center.y - hh}, {center.x + hw, center.y - hh},
        {center.x + hw, center.y + hh}, {center.x - hw, center.y + hh}});
    for (Vec d : {Vec{hw, hh}, Vec{-hw, hh}, Vec{-hw, -hh}, Vec{hw, -hh}}) {
        out.push_back(circle({center.x + d.x, center.y + d.y}, radius, segments));
    }
    return out;
}

namespace {
    // Strictly inside a convex counter-clockwise polygon.
    bool strictlyInside(std::vector<hitborders::Vec> const& shape, hitborders::Vec p) {
        if (shape.size() < 3) return false;
        for (std::size_t i = 0; i < shape.size(); ++i) {
            auto a = shape[i], b = shape[(i + 1) % shape.size()];
            if ((b.x - a.x) * (p.y - a.y) - (b.y - a.y) * (p.x - a.x) <= 1e-4f) return false;
        }
        return true;
    }
}

std::vector<hitborders::Segment> hitborders::unionOutline(std::vector<std::vector<Vec>> const& shapes) {
    // Each edge is cut into short pieces; a piece is kept unless its middle is
    // inside another shape. Pieces are short enough (a quarter of the edge,
    // at most 2 units) that the error where outlines cross is invisible.
    std::vector<Segment> out;
    for (std::size_t s = 0; s < shapes.size(); ++s) {
        auto const& shape = shapes[s];
        for (std::size_t i = 0; i < shape.size(); ++i) {
            Vec a = shape[i], b = shape[(i + 1) % shape.size()];
            float length = std::hypot(b.x - a.x, b.y - a.y);
            int pieces = std::max(4, static_cast<int>(std::ceil(length / 2.f)));
            for (int k = 0; k < pieces; ++k) {
                float t0 = float(k) / pieces, t1 = float(k + 1) / pieces, tm = (t0 + t1) / 2.f;
                Vec mid = {a.x + (b.x - a.x) * tm, a.y + (b.y - a.y) * tm};
                bool covered = false;
                for (std::size_t o = 0; o < shapes.size() && !covered; ++o) {
                    covered = o != s && strictlyInside(shapes[o], mid);
                }
                if (covered) continue;
                Vec p0 = {a.x + (b.x - a.x) * t0, a.y + (b.y - a.y) * t0};
                Vec p1 = {a.x + (b.x - a.x) * t1, a.y + (b.y - a.y) * t1};
                // Join onto the last piece when it continues the same edge.
                if (!out.empty() && out.back().b.x == p0.x && out.back().b.y == p0.y && k > 0) out.back().b = p1;
                else out.push_back({p0, p1});
            }
        }
    }
    return out;
}
