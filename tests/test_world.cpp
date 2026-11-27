#include <doctest/doctest.h>

#include "camera/Camera2D.h"
#include "world/Galaxy.h"
#include "world/Sector.h"
#include "world/SectorStreamer.h"

#include <cmath>

using namespace ee;

TEST_CASE("sector generation is deterministic") {
    for (int y = -3; y <= 3; ++y)
        for (int x = -3; x <= 3; ++x)
            CHECK(hashSector(42, {x, y}) == hashSector(42, {x, y}));
}

TEST_CASE("P0 sectors are empty and in-bounds") {
    for (int y = -10; y < 10; ++y)
        for (int x = -10; x < 10; ++x) {
            const Sector s = generateSector(7, {x, y});
            CHECK(s.coord == SectorCoord{x, y});
            CHECK(s.objects.empty());
            CHECK(s.starIndex == -1);
        }
}

TEST_CASE("galaxy home is far away and the hint is consistent") {
    const Galaxy g = makeGalaxy(99);
    const double d = std::hypot(g.home.x, g.home.y);
    CHECK(d >= 29.0);
    CHECK(d <= 46.0);
    CHECK(makeGalaxy(99).home == g.home);

    Galaxy east{1, {40, 0}};
    CHECK(std::string(homeHint(east, {0, 0}).compass) == "EAST");
    CHECK(homeHint(east, {0, 0}).roughSectors == 40);
}

TEST_CASE("streamer loads and evicts sectors") {
    SectorStreamer st(5);
    st.update({0, 0}, {-4, -4}, {4, 4}, 3);
    CHECK(st.find({1, 1}) != nullptr);
    CHECK(st.find({-1, 0}) != nullptr);

    for (int i = 0; i < 40; ++i) st.update({20, 20}, {18, 18}, {22, 22}, 3);
    CHECK(st.find({0, 0}) == nullptr);
    CHECK(st.find({20, 20}) != nullptr);
}

TEST_CASE("camera origin shift keeps floating geometry stable") {
    Camera2D cam;
    cam.snapTo({100.0f, 50.0f}, 1.0f);
    cam.shiftOrigin({-30.0f, 20.0f});
    CHECK(cam.current().center.x == doctest::Approx(70.0f));
    CHECK(cam.current().center.y == doctest::Approx(70.0f));
}
