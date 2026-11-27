#include "world/Sector.h"

#include "core/Random.h"

#include <algorithm>

namespace ee {

namespace {

std::uint64_t mixSector(std::uint64_t z) {
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return z ^ (z >> 31);
}

float boundaryCrossing(std::uint64_t seed, int fixedIndex, int boundaryIndex) {
    const std::uint64_t h = hashSector(seed, {fixedIndex, boundaryIndex});
    const float unit = static_cast<float>(h & 0x00FFFFFFull) / 16777215.0f;
    return (unit * 2.0f - 1.0f) * 1400.0f;
}

float signedFraction(std::uint64_t seed, std::uint64_t salt) {
    const std::uint64_t h = mixSector(seed ^ salt);
    return (static_cast<float>(h & 0x00FFFFFFull) / 16777215.0f) * 2.0f - 1.0f;
}

float roadDistancePoint(glm::vec2 point, const RoadSegment& road) {
    const glm::vec2 d = road.to - road.from;
    const float dd = glm::dot(d, d);
    if (dd < 1e-6f) return glm::length(point - road.from);
    const float t = std::clamp(glm::dot(point - road.from, d) / dd, 0.0f, 1.0f);
    return glm::length(point - (road.from + d * t));
}

bool roadFree(glm::vec2 point, float radius,
              const std::vector<RoadSegment>& roads) {
    for (const RoadSegment& road : roads)
        if (roadDistancePoint(point, road) < road.halfWidth + radius + 25.0f)
            return false;
    return true;
}

glm::vec2 clampToSector(glm::vec2 p, float margin) {
    const float h = kSectorHalf - margin;
    return {std::clamp(p.x, -h, h), std::clamp(p.y, -h, h)};
}

} // namespace

std::uint64_t hashSector(std::uint64_t galaxySeed, SectorCoord c) {
    const std::uint64_t packed = static_cast<std::uint64_t>(static_cast<std::uint32_t>(c.x)) |
                                 (static_cast<std::uint64_t>(static_cast<std::uint32_t>(c.y)) << 32);
    return mixSector(galaxySeed ^ mixSector(packed + 0x9E3779B97F4A7C15ull));
}

RoadCrossings roadCrossings(std::uint64_t citySeed, SectorCoord coord) {
    return {
        boundaryCrossing(citySeed, coord.x, coord.y),
        boundaryCrossing(citySeed, coord.x, coord.y + 1),
        boundaryCrossing(citySeed, coord.x, coord.y),
        boundaryCrossing(citySeed, coord.x + 1, coord.y),
    };
}

float roadDistance(glm::vec2 point, const RoadSegment& road) {
    return roadDistancePoint(point, road);
}

Sector generateSector(std::uint64_t citySeed, SectorCoord c) {
    Sector s;
    s.coord = c;
    s.starIndex = -1;


    constexpr float kMainRoadWidth = 150.0f;
    constexpr float kAlleyWidth = 78.0f;

    // Main avenues are straight, axis-aligned and continuous from sector to sector.
    // Their positions depend on the sector column/row, never on individual road RNG.
    const float mainX = 650.0f * signedFraction(citySeed, hashSector(citySeed, {c.x, 0}) ^ 0xA11EULL);
    const float mainY = 650.0f * signedFraction(citySeed, hashSector(citySeed, {0, c.y}) ^ 0xB12EULL);
    s.roads.push_back(RoadSegment{{mainX, -kSectorHalf}, {mainX, kSectorHalf}, kMainRoadWidth});
    s.roads.push_back(RoadSegment{{-kSectorHalf, mainY}, {kSectorHalf, mainY}, kMainRoadWidth});

    // Nonuniform orthogonal side streets give blocks varying widths/heights.
    // They are placed from a fixed lane template; no route is random or diagonal.
    const float jitterBase = signedFraction(citySeed, hashSector(citySeed, c) ^ 0xC13EULL);
    const float verticalXs[3] = {
        -2100.0f + 350.0f * jitterBase,
         100.0f + 500.0f * signedFraction(citySeed, hashSector(citySeed, c) ^ 0xD14EULL),
         2100.0f + 300.0f * signedFraction(citySeed, hashSector(citySeed, c) ^ 0xE15EULL),
    };
    const float horizontalYs[3] = {
        -2000.0f + 400.0f * signedFraction(citySeed, hashSector(citySeed, c) ^ 0xF16EULL),
         150.0f + 550.0f * jitterBase,
         2000.0f + 350.0f * signedFraction(citySeed, hashSector(citySeed, c) ^ 0x0A17ULL),
    };

    for (float x : verticalXs)
        s.roads.push_back(RoadSegment{{x, -kSectorHalf}, {x, kSectorHalf}, kAlleyWidth});
    for (float y : horizontalYs)
        s.roads.push_back(RoadSegment{{-kSectorHalf, y}, {kSectorHalf, y}, kAlleyWidth});

    Random rng(hashSector(citySeed, c) ^ 0x0C17ULL);

    for (int i = 0; i < 24; ++i) {
        float radius = rng.range(4.0f, 12.0f);
        bool placed = false;
        for (int attempt = 0; attempt < 24 && !placed; ++attempt) {
            glm::vec2 pos = clampToSector({rng.range(-kSectorHalf, kSectorHalf),
                                           rng.range(-kSectorHalf, kSectorHalf)}, radius);
            if (!roadFree(pos, radius, s.roads)) continue;

            bool clear = true;
            for (const SectorObject& other : s.objects) {
                if (glm::length(pos - other.pos) < radius + other.radius + 18.0f) {
                    clear = false;
                    break;
                }
            }
            if (!clear) continue;

            s.objects.push_back({ObjectKind::Debris, pos, radius, rng.range(-0.5f, 0.5f),
                                 static_cast<int>(rng.nextU64() % kShapeVariants), Tint::White});
            placed = true;
        }
    }

    return s;
}

const char* objectKindName(ObjectKind kind) {
    switch (kind) {
    case ObjectKind::Star: return "STAR";
    case ObjectKind::Planet: return "PLANET";
    case ObjectKind::Rock: return "ROCK";
    case ObjectKind::Debris: return "DEBRIS";
    case ObjectKind::Derelict: return "DERELICT";
    case ObjectKind::Anomaly: return "ANOMALY";
    case ObjectKind::Nebula: return "NEBULA";
    case ObjectKind::Mine: return "MINE";
    case ObjectKind::BlackHole: return "BLACK HOLE";
    }
    return "OBJECT";
}

} // namespace ee
