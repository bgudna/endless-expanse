#pragma once

#include "app/Hud.h"
#include "render/Renderer.h"

#include <glm/glm.hpp>

namespace ee {

// What the ship status panel shows.
struct ShipStatusState {
    float hull = 0.0f;
    float maxHull = 1.0f;
    float shield = 0.0f;
    float maxShield = 1.0f;
    float speed = 0.0f;
    float topSpeed = 0.0f;
    int engineLevel = 0;
    int holdLevel = 0;
    int holdUsed = 0;
    int holdCapacity = 0;
    long long credits = 0;
    bool dragAssist = false;
};

// Read-only ship readout, toggled with Tab. Owns no game state.
class ShipStatusPanel {
public:
    void layout(glm::vec2 screenSize);
    void render(Renderer& r, const ShipStatusState& state) const;

private:
    Rect panel_;
};

} // namespace ee
