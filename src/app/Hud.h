#pragma once

#include "core/InputState.h"
#include "render/Renderer.h"

#include <glm/glm.hpp>

#include <string>

namespace ee {

struct Rect {
    glm::vec2 pos{0.0f};
    glm::vec2 size{0.0f};
    bool contains(glm::vec2 p) const {
        return p.x >= pos.x && p.x <= pos.x + size.x && p.y >= pos.y && p.y <= pos.y + size.y;
    }
};

struct HudState {
    float zoom = 1.0f;
    float zoomUnit = 1.0f;
    int sectorsLoaded = 0;
    int objects = 0;
    bool follow = false;
    bool showGrid = true;
    glm::vec2 mouseWorld{0.0f};
};

struct HudEvents {
    bool consumedMouse = false;
    bool toggleFollow = false;
    bool pause = false;
    bool toggleGrid = false;
    float zoomUnit = -1.0f;
};

class Hud {
public:
    enum Button { Follow, Pause, Grid, ButtonCount };

    void layout(glm::vec2 screenSize, const HudState& state);
    HudEvents handleInput(const InputState& input);
    void render(Renderer& r, const HudState& state) const;

private:
    Rect buttons_[ButtonCount];
    std::string labels_[ButtonCount];
    Rect sliderHit_;
    bool dragging_ = false;
    float sliderTop_ = 0.0f;
    float sliderBottom_ = 0.0f;
    float sliderX_ = 0.0f;
    glm::vec2 screen_{1280.0f, 720.0f};
    glm::vec2 mouse_{0.0f};
};

} // namespace ee
