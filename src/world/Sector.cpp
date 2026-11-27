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

struct AxisBand {
    float lo;
    float hi;
};

std::vector<glm::vec2> blockIntervals(float half, const std::vector<AxisBand>& roadBands) {
    std::vector<AxisBand> bands = roadBands;
    std::sort(bands.begin(), bands.end(), [](const AxisBand& a, const AxisBand& b) {
        return a.lo < b.lo;
    });
    for (std::size_t i = 0; i < bands.size();) {
        std::size_t j = i + 1;
        while (j < bands.size() && bands[j].lo <= bands[i].hi + 20.0f) {
            bands[i].hi = std::max(bands[i].hi, bands[j].hi);
            ++j;
        }
        if (j != i + 1) bands.erase(bands.begin() + static_cast<std::ptrdiff_t>(i + 1),
                                     bands.begin() + static_cast<std::ptrdiff_t>(j));
        ++i;
    }

    std::vector<glm::vec2> intervals;
    float cursor = -half;
    for (const AxisBand& band : bands) {
        if (band.lo - cursor >= 300.0f) intervals.emplace_back(cursor, band.lo);
        cursor = std::max(cursor, band.hi);
    }
    if (half - cursor >= 300.0f) intervals.emplace_back(cursor, half);
    return intervals;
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

    // Two main avenues are straight and continuous across sector borders.
    // The local streets are one vertical and one horizontal lane, also straight.
    // All roads intersect every road in the street graph, so there are no dead ends.
    const float mainX = 650.0f * signedFraction(citySeed, hashSector(citySeed, {c.x, 0}) ^ 0xA11EULL);
    const float mainY = 650.0f * signedFraction(citySeed, hashSector(citySeed, {0, c.y}) ^ 0xB12EULL);
    s.roads.push_back(RoadSegment{{mainX, -kSectorHalf}, {mainX, kSectorHalf}, kMainRoadWidth});
    s.roads.push_back(RoadSegment{{-kSectorHalf, mainY}, {kSectorHalf, mainY}, kMainRoadWidth});

    const float localX = 1550.0f * signedFraction(citySeed, hashSector(citySeed, {c.x, 0}) ^ 0xC13EULL);
    const float localY = 1550.0f * signedFraction(citySeed, hashSector(citySeed, {0, c.y}) ^ 0xD14EULL);
    s.roads.push_back(RoadSegment{{localX, -kSectorHalf}, {localX, kSectorHalf}, kAlleyWidth});
    s.roads.push_back(RoadSegment{{-kSectorHalf, localY}, {kSectorHalf, localY}, kAlleyWidth});

    Random rng(hashSector(citySeed, c) ^ 0x0C17ULL);

    const std::vector<AxisBand> xBands = {{mainX - kMainRoadWidth, mainX + kMainRoadWidth},
                                          {localX - kAlleyWidth, localX + kAlleyWidth}};
    const std::vector<AxisBand> yBands = {{mainY - kMainRoadWidth, mainY + kMainRoadWidth},
                                          {localY - kAlleyWidth, localY + kAlleyWidth}};
    const std::vector<glm::vec2> xBlocks = blockIntervals(kSectorHalf, xBands);
    const std::vector<glm::vec2> yBlocks = blockIntervals(kSectorHalf, yBands);

    for (const glm::vec2& xb : xBlocks)
        for (const glm::vec2& yb : yBlocks) {
            const float blockWidth = xb.y - xb.x;
            const float blockHeight = yb.y - yb.x;
            if (blockWidth < 600.0f || blockHeight < 600.0f) continue;

            const int buildingCount = 1 + static_cast<int>(rng.nextU64() % 3u);
            for (int i = 0; i < buildingCount; ++i) {
                bool placed = false;
                for (int attempt = 0; attempt < 24 && !placed; ++attempt) {
                    const float hx = rng.range(blockWidth * 0.16f, blockWidth * 0.34f);
                    const float hy = rng.range(blockHeight * 0.16f, blockHeight * 0.34f);
                    if (hx * 2.0f > blockWidth - 160.0f || hy * 2.0f > blockHeight - 160.0f)
                        continue;
                    const glm::vec2 pos{
                        rng.range(xb.x + hx + 80.0f, xb.y - hx - 80.0f),
                        rng.range(yb.x + hy + 80.0f, yb.y - hy - 80.0f),
                    };

                    bool overlap = false;
                    for (const Building& other : s.buildings) {
                        if (std::abs(pos.x - other.pos.x) < hx + other.halfSize.x + 55.0f &&
                            std::abs(pos.y - other.pos.y) < hy + other.halfSize.y + 55.0f) {
                            overlap = true;
                            break;
                        }
                    }
                    if (overlap) continue;

                    s.buildings.push_back(Building{
                        pos,
                        {hx, hy},
                        rng.range(180.0f, 650.0f),
                        static_cast<int>(rng.nextU64() % kShapeVariants),
                    });
                    placed = true;
                }
            }
        }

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
            for (const Building& building : s.buildings) {
                if (std::abs(pos.x - building.pos.x) < radius + building.halfSize.x + 20.0f &&
                    std::abs(pos.y - building.pos.y) < radius + building.halfSize.y + 20.0f) {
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
