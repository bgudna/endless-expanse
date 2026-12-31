#include "app/ShipStatusPanel.h"

#include "sim/Economy.h"

#include <cstdio>

namespace ee {

namespace {
constexpr float kPanelWidth = 300.0f;
constexpr float kPanelHeight = 260.0f;
constexpr float kPad = 24.0f;
constexpr float kMargin = 16.0f;
constexpr float kRowTextHeight = 11.0f;
constexpr float kFirstRow = 56.0f;
constexpr float kRowSpacing = 26.0f;
} // namespace

void ShipStatusPanel::layout(glm::vec2 screenSize) {
    const glm::vec2 size(kPanelWidth, kPanelHeight);
    panel_ = {{kMargin, screenSize.y * 0.5f - size.y * 0.5f}, size};
}

void ShipStatusPanel::render(Renderer& r, const ShipStatusState& s) const {
    LineBatch& lines = r.lines();
    lines.setView(r.screenView());

    const glm::vec2 p = panel_.pos;
    fillPanel(lines, panel_);
    drawRect(lines, panel_, colors::amber, 1.8f);
    r.drawText("SHIP STATUS", {p.x + kPad, p.y + 22.0f}, 14.0f, colors::amber, 1.4f);

    const glm::vec4 dim = colors::scaled(colors::phosphor, 0.8f);
    char buf[96];
    float y = p.y + kFirstRow;
    auto row = [&]() {
        r.drawText(buf, {p.x + kPad, y}, kRowTextHeight, dim, 1.2f);
        y += kRowSpacing;
    };

    std::snprintf(buf, sizeof buf, "HULL  %.0f / %.0f", static_cast<double>(s.hull), static_cast<double>(s.maxHull));
    row();
    std::snprintf(buf, sizeof buf, "SHIELD  %.0f / %.0f", static_cast<double>(s.shield),
                  static_cast<double>(s.maxShield));
    row();
    std::snprintf(buf, sizeof buf, "SPEED  %.0f / %.0f", static_cast<double>(s.speed),
                  static_cast<double>(s.topSpeed));
    row();
    std::snprintf(buf, sizeof buf, "ENGINE  LV %d/%d  SPEED +%.0f%%", s.engineLevel, kMaxUpgradeLevel,
                  static_cast<double>((engineMultiplier(s.engineLevel) - 1.0f) * 100.0f));
    row();
    std::snprintf(buf, sizeof buf, "HOLD  LV %d/%d  %d / %d", s.holdLevel, kMaxUpgradeLevel, s.holdUsed,
                  s.holdCapacity);
    row();
    std::snprintf(buf, sizeof buf, "CREDITS %lld", s.credits);
    row();
    std::snprintf(buf, sizeof buf, "DRAG ASSIST %s", s.dragAssist ? "ON" : "OFF");
    row();
}

} // namespace ee
