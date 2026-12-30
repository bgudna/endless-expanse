#include "vector/Shapes.h"

#include "core/Random.h"

#include <algorithm>
#include <cmath>

namespace ee::shapes {

namespace {
constexpr float kPi = 3.14159265358979f;
constexpr float kTau = 2.0f * kPi;

glm::vec2 polar(float r, float a) { return {r * std::cos(a), r * std::sin(a)}; }

Polyline ellipse(int segments, float rx, float ry, float tilt) {
    Polyline p;
    p.closed = true;
    const float c = std::cos(tilt);
    const float s = std::sin(tilt);
    for (int i = 0; i < segments; ++i) {
        const float a = 2.0f * kPi * static_cast<float>(i) / static_cast<float>(segments);
        const float x = rx * std::cos(a);
        const float y = ry * std::sin(a);
        p.points.emplace_back(c * x - s * y, s * x + c * y);
    }
    return p;
}
} // namespace

VectorShape ship() {
    // Outline from playership2.svg. The notch centre is the origin, the nose (the single tip) faces +X,
    // and the vertices are divided by the farthest distance so the bounding radius is 1.
    VectorShape s;
    Polyline hull;
    hull.closed = true;
    hull.points = {{0.28387f, 0.73175f},   {0.76659f, 0.0f},     {0.28387f, -0.73175f},  {-0.68157f, -0.73175f},
                   {-0.87323f, -0.44127f}, {-0.29108f, -0.44127f}, {0.0f, 0.0f},          {-0.29108f, 0.44127f},
                   {-0.87323f, 0.44127f},  {-0.68157f, 0.73175f}};
    s.add(std::move(hull));
    return s;
}

VectorShape wreck() {
    // A broken hull: open plates with gaps and a strut, so it never reads as the player's closed delta.
    VectorShape s;
    const auto plate = [&s](std::initializer_list<glm::vec2> pts) {
        Polyline p;
        p.points = pts;
        p.intensity = 0.9f;
        s.add(std::move(p));
    };
    plate({{-0.8f, -0.5f}, {0.5f, -0.5f}, {0.8f, -0.2f}});
    plate({{0.8f, 0.25f}, {0.55f, 0.5f}, {-0.8f, 0.5f}, {-0.8f, -0.1f}});
    plate({{-0.2f, -0.5f}, {-0.2f, 0.1f}, {0.3f, 0.1f}});
    return s;
}

VectorShape circle(int segments) {
    VectorShape s;
    s.add(ellipse(std::max(segments, 3), 1.0f, 1.0f, 0.0f));
    return s;
}

VectorShape ngon(int sides) { return circle(sides); }

VectorShape asteroid(std::uint64_t seed, int vertices) {
    Random rng(seed);
    vertices = std::max(vertices, 5);
    Polyline p;
    p.closed = true;
    for (int i = 0; i < vertices; ++i) {
        const float a = 2.0f * kPi * static_cast<float>(i) / static_cast<float>(vertices);
        const float r = rng.range(0.65f, 1.0f);
        p.points.emplace_back(r * std::cos(a), r * std::sin(a));
    }
    VectorShape s;
    s.add(std::move(p));
    return s;
}

VectorShape starCross() {
    VectorShape s;
    Polyline h;
    h.points = {{-1.0f, 0.0f}, {1.0f, 0.0f}};
    Polyline v;
    v.points = {{0.0f, -1.0f}, {0.0f, 1.0f}};
    s.add(std::move(h));
    s.add(std::move(v));
    return s;
}

VectorShape planet() {
    VectorShape s;
    s.add(ellipse(48, 1.0f, 1.0f, 0.0f));
    Polyline ring = ellipse(48, 1.0f, 0.25f, -0.35f);
    ring.intensity = 0.6f;
    s.add(std::move(ring));
    return s;
}

VectorShape station() {
    // A DS9-style station: a double habitat ring with window bands, a central core with a
    // spindle and a truss-braced hub, a promenade ring, three docking pylons and sensor masts.
    // Everything fits inside the unit radius except the pylons, which reach 1.35.
    VectorShape s;
    const auto arc = [&s](float r, float a0, float span, int steps, float intensity) {
        Polyline p;
        p.intensity = intensity;
        for (int k = 0; k <= steps; ++k) {
            p.points.push_back(polar(r, a0 + span * static_cast<float>(k) / static_cast<float>(steps)));
        }
        s.add(std::move(p));
    };

    // Habitat ring: outer rim, inner rim and a band of window ticks between them.
    s.add(ellipse(96, 1.0f, 1.0f, 0.0f));
    Polyline rim = ellipse(96, 0.9f, 0.9f, 0.0f);
    rim.intensity = 0.7f;
    s.add(std::move(rim));
    for (int i = 0; i < 24; ++i) {
        arc(0.95f, kTau * static_cast<float>(i) / 24.0f + 0.03f, 0.1f, 1, 0.5f);
    }

    // Core: a ringed hub with a bright centre.
    s.add(ellipse(32, 0.3f, 0.3f, 0.0f));
    Polyline core = ellipse(24, 0.18f, 0.18f, 0.0f);
    core.intensity = 0.8f;
    s.add(std::move(core));
    Polyline hub = ellipse(16, 0.07f, 0.07f, 0.0f);
    hub.intensity = 1.0f;
    s.add(std::move(hub));

    // Six spokes, each with a zigzag truss braced against the next spoke.
    for (int i = 0; i < 6; ++i) {
        const float a = kTau * static_cast<float>(i) / 6.0f;
        Polyline spoke;
        spoke.points = {polar(0.18f, a), polar(0.9f, a)};
        spoke.intensity = 0.6f;
        s.add(std::move(spoke));

        Polyline truss;
        truss.intensity = 0.5f;
        for (int k = 0; k <= 4; ++k) {
            const float ta = a + (kTau / 6.0f) * static_cast<float>(k) / 4.0f;
            truss.points.push_back(polar(k % 2 == 0 ? 0.32f : 0.82f, ta));
        }
        s.add(std::move(truss));
    }

    // Promenade: a broken inner ring of five dashes.
    for (int i = 0; i < 5; ++i) {
        arc(0.62f, kTau * static_cast<float>(i) / 5.0f + 0.05f, kTau / 5.0f - 0.1f, 4, 0.5f);
    }

    // Three docking pylons, each ending in a curved pad.
    for (int i = 0; i < 3; ++i) {
        const float a = kTau * (static_cast<float>(i) + 0.5f) / 3.0f;
        Polyline pylon;
        pylon.closed = true;
        pylon.points = {polar(1.0f, a - 0.05f), polar(1.3f, a - 0.05f), polar(1.3f, a + 0.05f),
                        polar(1.0f, a + 0.05f)};
        pylon.intensity = 1.0f;
        s.add(std::move(pylon));
        arc(1.3f, a - 0.22f, 0.44f, 4, 1.0f);
        arc(1.2f, a - 0.12f, 0.24f, 2, 0.6f);
    }

    // Sensor masts between the pylons, each with a crossbar.
    for (int i = 0; i < 3; ++i) {
        const float a = kTau * static_cast<float>(i) / 3.0f;
        Polyline mast;
        mast.points = {polar(1.0f, a), polar(1.18f, a)};
        mast.intensity = 0.8f;
        s.add(std::move(mast));
        Polyline bar;
        bar.points = {polar(1.12f, a - 0.07f), polar(1.12f, a + 0.07f)};
        bar.intensity = 0.8f;
        s.add(std::move(bar));
    }
    return s;
}

VectorShape alien(int kind) {
    VectorShape s;
    auto closed = [&](std::initializer_list<glm::vec2> pts, float intensity = 1.0f) {
        Polyline p;
        p.closed = true;
        p.points = pts;
        p.intensity = intensity;
        s.add(std::move(p));
    };
    auto open = [&](std::initializer_list<glm::vec2> pts, float intensity) {
        Polyline p;
        p.points = pts;
        p.intensity = intensity;
        s.add(std::move(p));
    };
    switch (kind) {
    case 0: // dart: a thin needle with a spine
        closed({{1.0f, 0.0f}, {0.0f, 0.22f}, {-0.6f, 0.0f}, {0.0f, -0.22f}});
        open({{-0.6f, 0.0f}, {0.6f, 0.0f}}, 0.5f);
        break;
    case 1: // claw: two forward pincers around a core
        closed({{0.9f, 0.7f}, {0.2f, 0.35f}, {-0.7f, 0.5f}, {-0.7f, -0.5f}, {0.2f, -0.35f}, {0.9f, -0.7f},
                {0.35f, 0.0f}});
        open({{-0.7f, 0.0f}, {0.2f, 0.0f}}, 0.5f);
        break;
    case 2: // cruiser: long hull with fins and a bridge
        closed({{1.0f, 0.0f}, {0.5f, 0.25f}, {-0.4f, 0.3f}, {-0.9f, 0.8f}, {-0.7f, 0.0f}, {-0.9f, -0.8f},
                {-0.4f, -0.3f}, {0.5f, -0.25f}});
        open({{-0.4f, 0.0f}, {0.6f, 0.0f}}, 0.5f);
        open({{0.1f, 0.18f}, {0.1f, -0.18f}}, 0.5f);
        break;
    case 3: // freighter: boxy with cargo bays
        closed({{0.8f, 0.35f}, {0.8f, -0.35f}, {-0.9f, -0.5f}, {-0.9f, 0.5f}});
        open({{0.2f, 0.4f}, {0.2f, -0.4f}}, 0.5f);
        open({{-0.35f, 0.45f}, {-0.35f, -0.45f}}, 0.5f);
        break;
    case 5: // triangle: a plain arrowhead with a spine, as the passers have always been
        closed({{1.0f, 0.0f}, {-0.8f, 0.6f}, {-0.8f, -0.6f}});
        open({{-0.8f, 0.0f}, {0.3f, 0.0f}}, 0.5f);
        break;
    default: { // saucer: disc with a dome
        s.add(ellipse(24, 1.0f, 0.55f, 0.0f));
        Polyline dome = ellipse(16, 0.4f, 0.25f, 0.0f);
        dome.intensity = 0.6f;
        s.add(std::move(dome));
        break;
    }
    }
    return s;
}

VectorShape mine() {
    VectorShape s;
    s.add(ellipse(10, 0.55f, 0.55f, 0.0f));
    for (int i = 0; i < 8; ++i) {
        const float a = 2.0f * kPi * static_cast<float>(i) / 8.0f;
        Polyline spike;
        spike.points = {{0.55f * std::cos(a), 0.55f * std::sin(a)}, {std::cos(a), std::sin(a)}};
        s.add(std::move(spike));
    }
    return s;
}

VectorShape blackHole() {
    VectorShape s;
    s.add(ellipse(32, 1.0f, 1.0f, 0.0f));
    for (int k = 1; k <= 3; ++k) {
        // A broken spiral arm per ring gives a swirling look when the shape rotates.
        Polyline arm;
        const float r0 = 1.0f - 0.25f * static_cast<float>(k);
        for (int i = 0; i <= 18; ++i) {
            const float a = 3.5f * static_cast<float>(i) / 18.0f + static_cast<float>(k);
            const float r = r0 * (0.6f + 0.4f * static_cast<float>(i) / 18.0f);
            arm.points.emplace_back(r * std::cos(a), r * std::sin(a));
        }
        arm.intensity = 0.7f;
        s.add(std::move(arm));
    }
    return s;
}

} // namespace ee::shapes
