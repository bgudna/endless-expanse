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

TEST_CASE("P1 main roads and local streets are straight") {
    for (int y = -3; y <= 3; ++y)
        for (int x = -3; x <= 3; ++x) {
            const Sector s = generateSector(27, {x, y});
            REQUIRE(s.roads.size() == 8);

            for (const RoadSegment& road : s.roads) {
                CHECK(road.halfWidth > 0.0f);
                const bool isVertical = road.from.x == road.to.x;
                const bool isHorizontal = road.from.y == road.to.y;
                CHECK(isVertical != isHorizontal);
            }

            CHECK(s.roads[0].from.x == doctest::Approx(s.roads[0].to.x));
            CHECK(s.roads[0].from.y == doctest::Approx(-kSectorHalf));
            CHECK(s.roads[0].to.y == doctest::Approx(kSectorHalf));
            CHECK(s.roads[1].from.y == doctest::Approx(s.roads[1].to.y));
            CHECK(s.roads[1].from.x == doctest::Approx(-kSectorHalf));
            CHECK(s.roads[1].to.x == doctest::Approx(kSectorHalf));
        }
}

TEST_CASE("P1 nonuniform street spacing creates varied block widths and heights") {
    for (int y = -3; y <= 3; ++y)
        for (int x = -3; x <= 3; ++x) {
            const Sector s = generateSector(27, {x, y});

            std::vector<float> xs = {-kSectorHalf};
            for (const RoadSegment& road : s.roads)
                if (road.from.x == road.to.x) xs.push_back(road.from.x);
            xs.push_back(kSectorHalf);
            std::sort(xs.begin(), xs.end());
            xs.erase(std::unique(xs.begin(), xs.end()), xs.end());

            std::vector<float> ys = {-kSectorHalf};
            for (const RoadSegment& road : s.roads)
                if (road.from.y == road.to.y) ys.push_back(road.from.y);
            ys.push_back(kSectorHalf);
            std::sort(ys.begin(), ys.end());
            ys.erase(std::unique(ys.begin(), ys.end()), ys.end());

            bool variedWidth = false;
            for (std::size_t i = 1; i < xs.size(); ++i)
                if (std::abs((xs[i] - xs[i - 1]) - (xs[1] - xs[0])) > 100.0f)
                    variedWidth = true;
            bool variedHeight = false;
            for (std::size_t i = 1; i < ys.size(); ++i)
                if (std::abs((ys[i] - ys[i - 1]) - (ys[1] - ys[0])) > 100.0f)
                    variedHeight = true;

            CHECK(variedWidth);
            CHECK(variedHeight);
        }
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
            CHECK(s->roads.size() == 8);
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
