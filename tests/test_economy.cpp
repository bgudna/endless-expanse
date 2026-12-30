#include <doctest/doctest.h>

#include "sim/Economy.h"
#include "sim/Simulation.h"

using namespace ee;

TEST_CASE("cargo: units take one slot each and the hold rejects overflow") {
    Cargo c(5);
    CHECK(c.add(Item::Scrap, 3) == 3);
    CHECK(c.used() == 3);
    CHECK(c.add(Item::Salvage, 4) == 2); // only two slots left
    CHECK(c.count(Item::Salvage) == 2);
    CHECK(c.free() == 0);
    CHECK(c.add(Item::Scrap) == 0);
}

TEST_CASE("cargo: removal is clamped to what is held") {
    Cargo c(10);
    c.add(Item::Scrap, 2);
    CHECK(c.remove(Item::Scrap, 5) == 2);
    CHECK(c.count(Item::Scrap) == 0);
    CHECK(c.remove(Item::Scrap) == 0);
    CHECK(c.add(Item::Scrap, -1) == 0);
    CHECK(c.remove(Item::Scrap, -1) == 0);
}

TEST_CASE("wallet: spending requires enough credits and changes nothing on failure") {
    Wallet w;
    w.add(100);
    CHECK_FALSE(w.trySpend(101));
    CHECK(w.credits() == 100);
    CHECK(w.trySpend(40));
    CHECK(w.credits() == 60);
    CHECK_FALSE(w.trySpend(-5));
}

TEST_CASE("upgrades: costs rise per level, cap at max, and need credits") {
    Upgrades u;
    Wallet w;
    CHECK(u.level(Upgrade::Engine) == 0);
    CHECK(u.nextCost(Upgrade::Engine) == 500);
    CHECK_FALSE(u.buy(Upgrade::Engine, w));
    CHECK(u.level(Upgrade::Engine) == 0);

    w.add(500 + 1200);
    CHECK(u.buy(Upgrade::Engine, w));
    CHECK(u.level(Upgrade::Engine) == 1);
    CHECK(w.credits() == 1200);
    CHECK(u.buy(Upgrade::Engine, w));
    CHECK(w.credits() == 0);

    w.add(10000);
    CHECK(u.buy(Upgrade::Engine, w));
    CHECK(u.maxed(Upgrade::Engine));
    CHECK_FALSE(u.buy(Upgrade::Engine, w));
    CHECK(u.nextCost(Upgrade::Engine) == -1);
    CHECK(w.credits() == 10000 - 2500);
    // Upgrades are independent of each other.
    CHECK(u.level(Upgrade::HoldSize) == 0);
}

TEST_CASE("economy: selling converts cargo to credits at item value") {
    Economy e;
    e.cargo.add(Item::Scrap, 3);
    e.cargo.add(Item::Salvage, 2);
    CHECK(e.sell(Item::Salvage) == 2 * itemValue(Item::Salvage));
    CHECK(e.cargo.count(Item::Salvage) == 0);
    CHECK(e.cargo.count(Item::Scrap) == 3);
    CHECK(e.sellAll() == 3 * itemValue(Item::Scrap));
    CHECK(e.cargo.used() == 0);
    CHECK(e.wallet.credits() == 2 * itemValue(Item::Salvage) + 3 * itemValue(Item::Scrap));
}

TEST_CASE("economy: hold upgrade grows the hold capacity") {
    Economy e;
    CHECK(e.cargo.capacity() == kBaseHoldSlots);
    e.wallet.add(500);
    CHECK(e.buyUpgrade(Upgrade::HoldSize));
    CHECK(e.cargo.capacity() == kBaseHoldSlots + kHoldSlotsPerLevel);
    CHECK_FALSE(e.buyUpgrade(Upgrade::HoldSize)); // broke
}

TEST_CASE("economy: engine multiplier starts at 1 and grows per level") {
    CHECK(engineMultiplier(0) == doctest::Approx(1.0f));
    CHECK(engineMultiplier(kMaxUpgradeLevel) > engineMultiplier(1));
}

TEST_CASE("simulation: a new run starts with an empty economy") {
    Simulation sim(1234, {}, {});
    CHECK(sim.economy().cargo.used() == 0);
    CHECK(sim.economy().wallet.credits() == 0);
    CHECK(sim.economy().cargo.capacity() == kBaseHoldSlots);
}
