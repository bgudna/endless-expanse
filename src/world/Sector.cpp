#include "world/Sector.h"

namespace ee {

std::uint64_t mixSector(std::uint64_t z) {
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return z ^ (z >> 31);
}

std::uint64_t hashSector(std::uint64_t galaxySeed, SectorCoord c) {
    const std::uint64_t packed = static_cast<std::uint64_t>(static_cast<std::uint32_t>(c.x)) |
                                 (static_cast<std::uint64_t>(static_cast<std::uint32_t>(c.y)) << 32);
    return mixSector(galaxySeed ^ mixSector(packed + 0x9E3779B97F4A7C15ull));
}

Sector generateSector(std::uint64_t, SectorCoord c) {
    return Sector{.coord = c, .objects = {}, .starIndex = -1};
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
