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

inline void drawRect(LineBatch& lines, const Rect& r, const glm::vec4& color, float width) {
    const glm::vec2 a = r.pos;
    const glm::vec2 b = r.pos + glm::vec2(r.size.x, 0.0f);
    const glm::vec2 c = r.pos + r.size;
    const glm::vec2 d = r.pos + glm::vec2(0.0f, r.size.y);
    lines.line(a, b, color, width);
    lines.line(b, c, color, width);
    lines.line(c, d, color, width);
    lines.line(d, a, color, width);
}

// The batch only draws strokes, so a fill is built from horizontal scanlines spaced 1 point
// apart and 2 points thick. The overlap keeps anti-aliased row edges from leaving gaps.
inline void fillRect(LineBatch& lines, const Rect& r, const glm::vec4& color) {
    for (float y = 0.0f; y <= r.size.y; y += 1.0f) {
        const glm::vec2 p = r.pos + glm::vec2(0.0f, y);
        lines.line(p, p + glm::vec2(r.size.x, 0.0f), color, 2.0f);
    }
}

// Opaque panel background (#222222), drawn over whatever is behind the panel.
inline constexpr glm::vec4 kPanelFill{0x22 / 255.0f, 0x22 / 255.0f, 0x22 / 255.0f, 1.0f};

// Over-blending hides what is behind the panel. Everything else stays additive.
inline void fillPanel(LineBatch& lines, const Rect& r) {
    lines.setBlend(LineBatch::Blend::Over);
    fillRect(lines, r, kPanelFill);
    lines.setBlend(LineBatch::Blend::Additive);
}

// Values the HUD displays (it owns no game state).
struct HudState {
    float zoom = 1.0f;
    float zoomUnit = 1.0f; // 0 = far out, 1 = close in
    BloomQuality bloom = BloomQuality::High;
    int objects = 0; // loaded sector objects (debug readout)
    int sectorsLoaded = 0;
    bool follow = true;
    bool showGrid = true;
    bool dragAssist = true;
    bool weaponsFree = false;
    bool canOrbit = false; // something is selected to orbit
    bool orbiting = false;
    bool canJump = false;
    bool canDock = false; // station selected, in the same sector, and not yet docked
    float hull = 1.0f;   // 0..1
    float shield = 1.0f; // 0..1
    int holdUsed = 0;
    int holdCapacity = 0;
    int holdScrap = 0;
    int holdSalvage = 0;
    std::string status;  // short warning under the bars (nebula, radiation, ...)
    std::string message; // latest event message, fades with messageAlpha
    float messageAlpha = 0.0f;
    bool shipDestroyed = false;
    // Incoming hail (trader / distress call); shown as a panel with two buttons.
    bool hailActive = false;
    std::string hailTitle;
    std::string hailText;
    std::string hailAccept;
    glm::vec2 mouseWorld{0.0f};
    std::string info; // multi-line ship / selection readout (left side)
};

// What the player asked for this frame.
struct HudEvents {
    bool consumedMouse = false; // pointer is over / dragging a HUD element
    bool toggleFollow = false;
    bool toggleAssist = false;
    bool pause = false;
    bool cycleBloom = false;
    bool toggleGrid = false;
    bool toggleWeapons = false;
    bool orbitSelected = false;
    bool jump = false;
    bool dock = false;
    bool hailAccept = false;
    bool hailDecline = false;
    float zoomUnit = -1.0f; // >= 0 when the slider moved
};

// Mouse-driven HUD for the demo scene: a zoom slider and a row of buttons.
// (A reusable UI toolkit arrives in M9.)
class Hud {
public:
    enum Button { Follow, Assist, Pause, Bloom, Grid, Weapons, Orbit, Jump, Dock, ButtonCount };

    void layout(glm::vec2 screenSize, const HudState& state);
    HudEvents handleInput(const InputState& input);
    void render(Renderer& r, const HudState& state) const;

private:
    Rect buttons_[ButtonCount];
    std::string labels_[ButtonCount];
    bool enabled_[ButtonCount] = {};
    bool dockShown_ = false; // the DOCK button only appears when docking is possible
    Rect sliderHit_;
    Rect hailPanel_, hailAcceptBtn_, hailDeclineBtn_;
    bool hailShown_ = false;
    float sliderTop_ = 0.0f;
    float sliderBottom_ = 0.0f;
    float sliderX_ = 0.0f;
    glm::vec2 screen_{1280.0f, 720.0f};

    glm::vec2 mouse_{0.0f};
    bool dragging_ = false;
};

} // namespace ee
