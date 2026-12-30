#pragma once

#include "app/Hud.h"
#include "core/InputState.h"
#include "render/Renderer.h"
#include "sim/Economy.h"

#include <glm/glm.hpp>

#include <optional>
#include <string>

namespace ee {

// What the station panel shows. A cost of -1 means the upgrade is maxed.
struct StationState {
    long long credits = 0;
    int scrapCount = 0;
    int salvageCount = 0;
    int holdUsed = 0;
    int holdCapacity = 0;
    int holdLevel = 0;
    int engineLevel = 0;
    long long holdCost = -1;
    long long engineCost = -1;
};

// What the player asked for this frame.
struct StationEvents {
    std::optional<Item> sell;
    bool sellAll = false;
    std::optional<Upgrade> buy;
    bool undock = false;
    bool consumedMouse = false; // pointer is over the panel
};

// Trade panel shown while docked: sell cargo, buy upgrades, undock. Owns no game state.
class StationPanel {
public:
    void layout(glm::vec2 screenSize);
    StationEvents handleInput(const InputState& input, const StationState& state);
    void render(Renderer& r, const StationState& state) const;

private:
    enum Button { SellScrap, SellSalvage, SellAll, BuyHold, BuyEngine, Undock, ButtonCount };

    bool enabled(Button b, const StationState& s) const;
    std::string label(Button b, const StationState& s) const;

    Rect panel_;
    Rect buttons_[ButtonCount];
    glm::vec2 mouse_{0.0f};
};

} // namespace ee
