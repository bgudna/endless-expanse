#include "app/StationPanel.h"

#include <cstdio>

namespace ee {

namespace {
constexpr float kPanelWidth = 520.0f;
constexpr float kPanelHeight = 320.0f;
constexpr float kPad = 30.0f;
constexpr float kButtonWidth = 150.0f;
constexpr float kUndockWidth = 180.0f;
constexpr float kButtonHeight = 26.0f;
constexpr float kRowTextHeight = 11.0f;
// Buttons are centred on their text row: the row's text top sits this far below the button top.
constexpr float kRowInset = 7.0f;
// Panel background is fully opaque so the stars don't show through the text.
constexpr float kPanelOpacity = 0.9f;
// #222222: solid and clearly distinct from the near-black space behind it.
constexpr glm::vec3 kPanelTint{0x22 / 255.0f, 0x22 / 255.0f, 0x22 / 255.0f};
} // namespace

void StationPanel::layout(glm::vec2 screenSize) {
    const glm::vec2 size(kPanelWidth, kPanelHeight);
    panel_ = {screenSize * 0.5f - size * 0.5f, size};
    const glm::vec2 p = panel_.pos;
    const float right = p.x + kPanelWidth - kPad - kButtonWidth;
    const glm::vec2 btn(kButtonWidth, kButtonHeight);

    buttons_[SellScrap] = {{right, p.y + 92.0f - kRowInset}, btn};
    buttons_[SellSalvage] = {{right, p.y + 124.0f - kRowInset}, btn};
    buttons_[SellAll] = {{right, p.y + 156.0f - kRowInset}, btn};
    buttons_[BuyHold] = {{right, p.y + 216.0f - kRowInset}, btn};
    buttons_[BuyEngine] = {{right, p.y + 248.0f - kRowInset}, btn};
    buttons_[Undock] = {{p.x + kPanelWidth * 0.5f - kUndockWidth * 0.5f, p.y + kPanelHeight - 44.0f},
                        {kUndockWidth, kButtonHeight}};
}

bool StationPanel::enabled(Button b, const StationState& s) const {
    switch (b) {
    case SellScrap: return s.scrapCount > 0;
    case SellSalvage: return s.salvageCount > 0;
    case SellAll: return s.holdUsed > 0;
    case BuyHold: return s.holdCost >= 0 && s.credits >= s.holdCost;
    case BuyEngine: return s.engineCost >= 0 && s.credits >= s.engineCost;
    case Undock: return true;
    case ButtonCount: break;
    }
    return false;
}

std::string StationPanel::label(Button b, const StationState& s) const {
    switch (b) {
    case SellScrap:
    case SellSalvage: return "SELL";
    case SellAll: return "SELL ALL";
    case BuyHold: return s.holdCost < 0 ? "MAXED" : "BUY " + std::to_string(s.holdCost) + " CR";
    case BuyEngine: return s.engineCost < 0 ? "MAXED" : "BUY " + std::to_string(s.engineCost) + " CR";
    case Undock: return "UNDOCK";
    case ButtonCount: break;
    }
    return {};
}

StationEvents StationPanel::handleInput(const InputState& input, const StationState& state) {
    StationEvents ev;
    mouse_ = {input.mouseX, input.mouseY};
    ev.consumedMouse = panel_.contains(mouse_);
    if (!input.pressed[InputState::Left]) return ev;

    for (int i = 0; i < ButtonCount; ++i) {
        const Button b = static_cast<Button>(i);
        if (!buttons_[i].contains(mouse_) || !enabled(b, state)) continue;
        switch (b) {
        case SellScrap: ev.sell = Item::Scrap; break;
        case SellSalvage: ev.sell = Item::Salvage; break;
        case SellAll: ev.sellAll = true; break;
        case BuyHold: ev.buy = Upgrade::HoldSize; break;
        case BuyEngine: ev.buy = Upgrade::Engine; break;
        case Undock: ev.undock = true; break;
        case ButtonCount: break;
        }
    }
    return ev;
}

void StationPanel::render(Renderer& r, const StationState& s) const {
    LineBatch& lines = r.lines();
    lines.setView(r.screenView());

    const glm::vec2 p = panel_.pos;
    const float cx = p.x + kPanelWidth * 0.5f;
    lines.setBlend(LineBatch::Blend::Over);
    fillRect(lines, panel_, {kPanelTint, kPanelOpacity});
    lines.setBlend(LineBatch::Blend::Additive);
    drawRect(lines, panel_, colors::amber, 1.8f);
    r.drawTextCentered("STATION", {cx, p.y + 22.0f}, 14.0f, colors::amber, 1.4f);

    char buf[96];
    std::snprintf(buf, sizeof buf, "CREDITS %lld", s.credits);
    r.drawTextCentered(buf, {cx, p.y + 46.0f}, 12.0f, colors::cyan, 1.3f);

    const glm::vec4 dim = colors::scaled(colors::phosphor, 0.8f);
    r.drawText("SELL", {p.x + kPad, p.y + 72.0f}, 11.0f, colors::amber, 1.2f);
    std::snprintf(buf, sizeof buf, "SCRAP  x%d  @ %d CR", s.scrapCount, itemValue(Item::Scrap));
    r.drawText(buf, {p.x + kPad, p.y + 92.0f}, kRowTextHeight, dim, 1.2f);
    std::snprintf(buf, sizeof buf, "SALVAGE  x%d  @ %d CR", s.salvageCount, itemValue(Item::Salvage));
    r.drawText(buf, {p.x + kPad, p.y + 124.0f}, kRowTextHeight, dim, 1.2f);
    std::snprintf(buf, sizeof buf, "ALL CARGO  %d/%d", s.holdUsed, s.holdCapacity);
    r.drawText(buf, {p.x + kPad, p.y + 156.0f}, kRowTextHeight, dim, 1.2f);

    r.drawText("UPGRADES", {p.x + kPad, p.y + 196.0f}, 11.0f, colors::amber, 1.2f);
    std::snprintf(buf, sizeof buf, "HOLD  LV %d/%d  CAP %d", s.holdLevel, kMaxUpgradeLevel, s.holdCapacity);
    r.drawText(buf, {p.x + kPad, p.y + 216.0f}, kRowTextHeight, dim, 1.2f);
    std::snprintf(buf, sizeof buf, "ENGINE  LV %d/%d  SPEED +%.0f%%", s.engineLevel, kMaxUpgradeLevel,
                  static_cast<double>((engineMultiplier(s.engineLevel) - 1.0f) * 100.0f));
    r.drawText(buf, {p.x + kPad, p.y + 248.0f}, kRowTextHeight, dim, 1.2f);

    for (int i = 0; i < ButtonCount; ++i) {
        const Button b = static_cast<Button>(i);
        const bool on = enabled(b, s);
        const bool hover = on && buttons_[i].contains(mouse_);
        const glm::vec4 c = !on      ? colors::scaled(colors::phosphor, 0.3f)
                            : hover  ? colors::amber
                                     : colors::scaled(colors::phosphor, 0.7f);
        drawRect(lines, buttons_[i], c, 1.5f);
        r.drawTextCentered(label(b, s), buttons_[i].pos + buttons_[i].size * 0.5f, kRowTextHeight, c, 1.3f);
    }
}

} // namespace ee
