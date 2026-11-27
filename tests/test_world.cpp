#include <doctest/doctest.h>

#include "camera/Camera2D.h"
#include "world/Galaxy.h"
#include "world/Sector.h"
#include "world/SectorStreamer.h"

#include <algorithm>
#include <cmath>
#include <vector>

using namespace ee;

namespace {
bool sameRoad(const RoadSegment& a, const RoadSegment& b) {
    return a.from == b.from && a.to == b.to && a.halfWidth == b.halfWidth;
}

bool sameSector(const Sector& a, const Sector& b) {
    if (a.coord != b.coord || a.roads.size() != b.roads.size() ||
        a.objects.size() != b.objects.size() || a.starIndex != b.starIndex)
        return false;
    for (std::size_t i = 0; i < a.roads.size(); ++i)
        if (!sameRoad(a.roads[i], b.roads[i])) return false;
    if (a.buildings.size() != b.buildings.size()) return false;
    for (std::size_t i = 0; i < a.buildings.size(); ++i) {
        const Building& p = a.buildings[i];
        const Building& q = b.buildings[i];
        if (p.pos != q.pos || p.halfSize != q.halfSize || p.height != q.height || p.variant != q.variant)
            return false;
    }
    for (std::size_t i = 0; i < a.objects.size(); ++i) {
        const SectorObject& p = a.objects[i];
        const SectorObject& q = b.objects[i];
        if (p.kind != q.kind || p.pos != q.pos || p.radius != q.radius ||
            p.spin != q.spin || p.variant != q.variant || p.tint != q.tint)
            return false;
    }
    return true;
}
} // namespace

TEST_CASE("P1 sector generation is deterministic") {
    for (int y = -3; y <= 3; ++y)
        for (int x = -3; x <= 3; ++x)
            CHECK(sameSector(generateSector(42, {x, y}), generateSector(42, {x, y})));
}

TEST_CASE("P1 sectors contain the same road crossings on shared borders") {
    for (std::uint64_t seed = 1; seed <= 100; ++seed)
        for (int y = -5; y <= 5; ++y)
            for (int x = -5; x <= 5; ++x) {
                const SectorCoord c{x, y};
                const RoadCrossings here = roadCrossings(seed, c);

                const RoadCrossings north = roadCrossings(seed, {x, y - 1});
                CHECK(here.north == doctest::Approx(north.south));

                const RoadCrossings west = roadCrossings(seed, {x - 1, y});
                CHECK(here.west == doctest::Approx(west.east));

                CHECK(std::abs(here.north) <= 1400.0f);
                CHECK(std::abs(here.south) <= 1400.0f);
                CHECK(std::abs(here.west) <= 1400.0f);
                CHECK(std::abs(here.east) <= 1400.0f);
            }
}

TEST_CASE("P1 has fewer straight roads and every road intersects the graph") {
    for (int y = -3; y <= 3; ++y)
        for (int x = -3; x <= 3; ++x) {
            const Sector s = generateSector(27, {x, y});
            REQUIRE(s.roads.size() == 4);

            for (const RoadSegment& road : s.roads) {
                CHECK(road.halfWidth > 0.0f);
                const bool isVertical = road.from.x == road.to.x;
                const bool isHorizontal = road.from.y == road.to.y;
                CHECK(isVertical != isHorizontal);
            }

            for (const RoadSegment& vertical : s.roads) {
                if (vertical.from.x != vertical.to.x) continue;
                for (const RoadSegment& horizontal : s.roads) {
                    if (horizontal.from.y != horizontal.to.y) continue;
                    const glm::vec2 intersection{vertical.from.x, horizontal.from.y};
                    CHECK(vertical.from.y <= intersection.y);
                    CHECK(vertical.to.y >= intersection.y);
                    CHECK(horizontal.from.x <= intersection.x);
                    CHECK(horizontal.to.x >= intersection.x);
                }
            }
        }
}

TEST_CASE("P1 lane positions continue across sector borders") {
    for (int y = -5; y <= 5; ++y)
        for (int x = -5; x <= 5; ++x) {
            const Sector here = generateSector(27, {x, y});
            const Sector above = generateSector(27, {x, y - 1});
            const Sector left = generateSector(27, {x - 1, y});

            for (const RoadSegment& road : here.roads)
                if (road.from.x == road.to.x)
                    CHECK(std::find_if(above.roads.begin(), above.roads.end(), [&](const RoadSegment& n) {
                              return n.from.x == n.to.x && n.from.x == road.from.x;
                          }) != above.roads.end());

            for (const RoadSegment& road : here.roads)
                if (road.from.y == road.to.y)
                    CHECK(std::find_if(left.roads.begin(), left.roads.end(), [&](const RoadSegment& n) {
                              return n.from.y == n.to.y && n.from.y == road.from.y;
                          }) != left.roads.end());
        }
}

TEST_CASE("P2 buildings are deterministic and kept out of roads") {
    for (int y = -3; y <= 3; ++y)
        for (int x = -3; x <= 3; ++x) {
            const Sector a = generateSector(27, {x, y});
            const Sector b = generateSector(27, {x, y});
            CHECK(sameSector(a, b));
            CHECK(a.buildings.size() >= 1);
            CHECK(a.buildings.size() <= 27);

            for (const Building& building : a.buildings) {
                CHECK(building.height >= 180.0f);
                CHECK(building.height <= 650.0f);
                CHECK(building.variant >= 0);
                CHECK(building.variant < kShapeVariants);
                CHECK(std::abs(building.pos.x) <= kSectorHalf);
                CHECK(std::abs(building.pos.y) <= kSectorHalf);
                for (const RoadSegment& road : a.roads) {
                    if (road.from.x == road.to.x)
                        CHECK(std::abs(building.pos.x - road.from.x) >=
                              road.halfWidth + building.halfSize.x);
                    else
                        CHECK(std::abs(building.pos.y - road.from.y) >=
                              road.halfWidth + building.halfSize.y);
                }
            }
        }
}

TEST_CASE("P2 building shadows point down-right at 45 degrees") {
    Building b{.pos = {100.0f, 200.0f}, .halfSize = {50.0f, 40.0f}, .height = 400.0f, .variant = 0};
    const glm::vec2 shadow = buildingShadowOffset(b);
    CHECK(shadow.x == doctest::Approx(300.0f));
    CHECK(shadow.y == doctest::Approx(300.0f));
    CHECK(shadow.x == doctest::Approx(shadow.y));
}

TEST_CASE("P1 debris stays outside roads") {
    for (int y = -3; y <= 3; ++y)
        for (int x = -3; x <= 3; ++x) {
            const Sector s = generateSector(55, {x, y});
            CHECK(s.objects.size() >= 1);
            for (const SectorObject& debris : s.objects) {
                CHECK(debris.kind == ObjectKind::Debris);
                CHECK(std::abs(debris.pos.x) <= kSectorHalf);
                CHECK(std::abs(debris.pos.y) <= kSectorHalf);
                for (const RoadSegment& road : s.roads)
                    CHECK(roadDistance(debris.pos, road) >= road.halfWidth + debris.radius);
            }
        }
}

TEST_CASE("P1 road map remains connected across streamed sectors") {
    SectorStreamer st(5);
    st.update({0, 0}, {-4, -4}, {4, 4}, 3);
    for (int i = 0; i < 40; ++i) st.update({0, 0}, {-4, -4}, {4, 4}, 3);

    for (int y = -1; y <= 1; ++y)
        for (int x = -1; x <= 1; ++x) {
            const Sector* s = st.find({x, y});
            REQUIRE(s != nullptr);
            CHECK(s->roads.size() == 4);
        }
}

TEST_CASE("galaxy home remains far away and deterministic") {
    const Galaxy g = makeGalaxy(99);
    const double d = std::hypot(g.home.x, g.home.y);
    CHECK(d >= 29.0);
    CHECK(d <= 46.0);
    CHECK(makeGalaxy(99).home == g.home);
}

TEST_CASE("camera origin shift keeps floating geometry stable") {
    Camera2D cam;
    cam.snapTo({100.0f, 50.0f}, 1.0f);
    cam.shiftOrigin({-30.0f, 20.0f});
    CHECK(cam.current().center.x == doctest::Approx(70.0f));
    CHECK(cam.current().center.y == doctest::Approx(70.0f));
}
