#include "sim/Economy.h"

#include <algorithm>

namespace ee {

namespace {

constexpr std::array<long long, kMaxUpgradeLevel> kUpgradeCosts = {500, 1200, 2500};
constexpr float kEnginePerLevel = 0.15f;

} // namespace

int itemValue(Item item) {
    switch (item) {
    case Item::Scrap: return 5;
    case Item::Salvage: return 20;
    case Item::Count: break;
    }
    return 0;
}

const char* itemName(Item item) {
    switch (item) {
    case Item::Scrap: return "SCRAP";
    case Item::Salvage: return "SALVAGE";
    case Item::Count: break;
    }
    return "";
}

const char* upgradeName(Upgrade u) {
    switch (u) {
    case Upgrade::HoldSize: return "HOLD";
    case Upgrade::Engine: return "ENGINE";
    case Upgrade::Count: break;
    }
    return "";
}

int Cargo::used() const {
    int total = 0;
    for (int c : counts_) total += c;
    return total;
}

int Cargo::add(Item item, int n) {
    if (n <= 0) return 0;
    const int accepted = std::min(n, std::max(0, free()));
    counts_[static_cast<std::size_t>(item)] += accepted;
    return accepted;
}

int Cargo::remove(Item item, int n) {
    if (n <= 0) return 0;
    int& have = counts_[static_cast<std::size_t>(item)];
    const int removed = std::min(n, have);
    have -= removed;
    return removed;
}

bool Wallet::trySpend(long long amount) {
    if (amount < 0 || amount > credits_) return false;
    credits_ -= amount;
    return true;
}

long long Upgrades::nextCost(Upgrade u) const {
    if (maxed(u)) return -1;
    return kUpgradeCosts[static_cast<std::size_t>(level(u))];
}

bool Upgrades::buy(Upgrade u, Wallet& wallet) {
    if (maxed(u) || !wallet.trySpend(nextCost(u))) return false;
    ++levels_[static_cast<std::size_t>(u)];
    return true;
}

Economy::Economy() : cargo(kBaseHoldSlots) {}

long long Economy::sell(Item item) {
    const int n = cargo.remove(item, cargo.count(item));
    const long long earned = static_cast<long long>(n) * itemValue(item);
    wallet.add(earned);
    return earned;
}

long long Economy::sellAll() {
    long long total = 0;
    for (int i = 0; i < static_cast<int>(Item::Count); ++i) total += sell(static_cast<Item>(i));
    return total;
}

bool Economy::buyUpgrade(Upgrade u) {
    if (!upgrades.buy(u, wallet)) return false;
    if (u == Upgrade::HoldSize)
        cargo.setCapacity(kBaseHoldSlots + kHoldSlotsPerLevel * upgrades.level(Upgrade::HoldSize));
    return true;
}

float engineMultiplier(int level) {
    return 1.0f + kEnginePerLevel * static_cast<float>(level);
}

} // namespace ee
