#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace ee {

// Tradeable goods. Salvage is picked up from wrecks and debris; the station buys it.
enum class Item : std::uint8_t { Scrap, Salvage, Count };

int itemValue(Item item);
const char* itemName(Item item);

// Fixed-slot hold. Each unit of any item takes one slot.
class Cargo {
public:
    explicit Cargo(int capacity = 0) : capacity_(capacity) {}

    int capacity() const { return capacity_; }
    void setCapacity(int capacity) { capacity_ = capacity; }
    int used() const;
    int free() const { return capacity_ - used(); }
    int count(Item item) const { return counts_[static_cast<std::size_t>(item)]; }

    // Adds up to `n` units; returns how many fit.
    int add(Item item, int n = 1);
    // Removes up to `n` units; returns how many were removed.
    int remove(Item item, int n = 1);
    void clear() { counts_.fill(0); }

private:
    int capacity_;
    std::array<int, static_cast<std::size_t>(Item::Count)> counts_{};
};

// Credits earned from selling cargo and spent on upgrades.
class Wallet {
public:
    long long credits() const { return credits_; }
    void add(long long amount) { if (amount > 0) credits_ += amount; }
    // Spends `amount` only if affordable; returns false and changes nothing otherwise.
    bool trySpend(long long amount);

private:
    long long credits_ = 0;
};

enum class Upgrade : std::uint8_t { HoldSize, Engine, Count };

constexpr int kMaxUpgradeLevel = 3;

const char* upgradeName(Upgrade u);

// Level 0 is the stock ship. Each purchase raises a level by one; the cost table
// is indexed by the level being bought (0 -> 1 costs costs[0]).
class Upgrades {
public:
    int level(Upgrade u) const { return levels_[static_cast<std::size_t>(u)]; }
    bool maxed(Upgrade u) const { return level(u) >= kMaxUpgradeLevel; }
    long long nextCost(Upgrade u) const;
    // Buys the next level if affordable. Returns false when maxed or short of credits.
    bool buy(Upgrade u, Wallet& wallet);

private:
    std::array<int, static_cast<std::size_t>(Upgrade::Count)> levels_{};
};

// Everything the player owns in a run. A new run starts from a default-constructed Economy.
struct Economy {
    Economy();

    Cargo cargo;
    Wallet wallet;
    Upgrades upgrades;

    // Sells all cargo of one item at the item's value; returns credits earned.
    long long sell(Item item);
    // Sells every item in the hold; returns credits earned.
    long long sellAll();
    // Buys the next level of an upgrade and applies its effect to the hold.
    bool buyUpgrade(Upgrade u);
};

// Hold slots at upgrade level 0, and the slots gained per hold upgrade level.
constexpr int kBaseHoldSlots = 10;
constexpr int kHoldSlotsPerLevel = 4;

// Engine multiplier applied to maxSpeed and thrust at a given engine level.
float engineMultiplier(int level);

} // namespace ee
