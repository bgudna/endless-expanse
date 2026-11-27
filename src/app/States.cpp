#include "app/States.h"


#include <algorithm>
#include <cmath>
#include <memory>

namespace ee {

namespace {
constexpr int kMaxLoadRadius = 4;
constexpr float kGridBaseSpacing = 500.0f;
constexpr float kMinGridPixels = 24.0f;
constexpr float kDragThreshold = 4.0f;
constexpr float kZoomPerWheelTick = 1.15f;

std::uint64_t gridCellHash(int gx, int gy) {
    std::uint64_t z = static_cast<std::uint64_t>(static_cast<std::uint32_t>(gx)) |
                      (static_cast<std::uint64_t>(static_cast<std::uint32_t>(gy)) << 32);
    z ^= z >> 30;
    z *= 0xBF58476D1CE4E5B9ull;
    z ^= z >> 27;
    z *= 0x94D049BB133111EBull;
    return z ^ (z >> 31);
}

glm::vec4 gridCellColor(int gx, int gy) {
    const float t = static_cast<float>(gridCellHash(gx, gy) & 0x00FFFFFFull) / 16777215.0f;
    const float dark = 68.0f / 255.0f;
    const float light = 119.0f / 255.0f;
    const float value = dark + (light - dark) * t;
    return {value, value, value, 1.0f};
}

void drawRect(LineBatch& lines, glm::vec2 pos, glm::vec2 size,
              const glm::vec4& color, float width) {
    const glm::vec2 a = pos;
    const glm::vec2 b = pos + glm::vec2(size.x, 0.0f);
    const glm::vec2 c = pos + size;
    const glm::vec2 d = pos + glm::vec2(0.0f, size.y);
    lines.line(a, b, color, width);
    lines.line(b, c, color, width);
    lines.line(c, d, color, width);
    lines.line(d, a, color, width);
}


} // namespace

void BootState::update(double dt, StateStack& stack) {
    elapsed_ += dt;
    if (elapsed_ >= 0.5) stack.replace(std::make_unique<MainMenuState>(r_));
}
void BootState::render(double) {}

MainMenuState::MainMenuState(Renderer& r) : r_(r) {}

void MainMenuState::handleInput(const InputState& input, StateStack& stack) {
    if (input.pressed[InputState::Left]) stack.replace(std::make_unique<PlayingState>(r_));
}

void MainMenuState::update(double dt, StateStack&) {
    prevTime_ = time_;
    time_ += dt;
}

void MainMenuState::render(double alpha) {
    const double t = prevTime_ + (time_ - prevTime_) * alpha;
    const glm::vec2 size = r_.logicalSize();
    const glm::vec2 center = size * 0.5f;

    r_.lines().setView(r_.screenView());
    drawRect(r_.lines(), center - glm::vec2(110.0f, 55.0f), {220.0f, 110.0f},
             colors::scaled(colors::white, 0.8f), 1.5f);
    r_.drawTextCentered("ENDLESS EXPANSE", center - glm::vec2(0.0f, 140.0f),
                        54.0f, colors::amber, 2.5f);
    r_.drawTextCentered("POST-APOCALYPTIC CITY", center - glm::vec2(0.0f, 100.0f),
                        16.0f, colors::scaled(colors::white, 0.7f), 1.4f);
    if (std::fmod(t, 1.2) < 0.8)
        r_.drawTextCentered("CLICK TO START", center + glm::vec2(0.0f, 140.0f),
                            20.0f, colors::amber, 1.8f);
}

PlayingState::PlayingState(Renderer& r, std::uint64_t citySeed)
    : r_(r), sim_(citySeed) {
    camera_.snapTo({0.0f, 0.0f}, 1.0f);
}

void PlayingState::visibleRange(const CameraView& v, SectorCoord& lo, SectorCoord& hi) const {
    const SectorCoord origin = sim_.origin();
    const glm::vec2 tl = v.screenToWorld({0.0f, 0.0f});
    const glm::vec2 br = v.screenToWorld(v.viewport);
    const auto index = [](float w) {
        return static_cast<int>(std::floor((w + kSectorHalf) / kSectorSize));
    };
    lo = {std::clamp(origin.x + index(tl.x), origin.x - kMaxLoadRadius, origin.x + kMaxLoadRadius),
          std::clamp(origin.y + index(tl.y), origin.y - kMaxLoadRadius, origin.y + kMaxLoadRadius)};
    hi = {std::clamp(origin.x + index(br.x), origin.x - kMaxLoadRadius, origin.x + kMaxLoadRadius),
          std::clamp(origin.y + index(br.y), origin.y - kMaxLoadRadius, origin.y + kMaxLoadRadius)};
}

void PlayingState::handleInput(const InputState& input, StateStack& stack) {
    mouse_ = {input.mouseX, input.mouseY};

    HudState hs;
    hs.zoom = camera_.current().zoom;
    hs.zoomUnit = Camera2D::zoomToUnit(camera_.targetZoom());
    hs.sectorsLoaded = static_cast<int>(sim_.streamer().loadedCount());
    hs.follow = follow_;
    hs.showGrid = showGrid_;
    hs.mouseWorld = camera_.current().screenToWorld(mouse_);
    hud_.layout(r_.logicalSize(), hs);
    const HudEvents he = hud_.handleInput(input);

    if (he.pause) {
        stack.push(std::make_unique<PausedState>(r_));
        return;
    }
    if (he.toggleFollow) follow_ = !follow_;
    if (he.toggleGrid) showGrid_ = !showGrid_;
    if (he.zoomUnit >= 0.0f)
        camera_.setZoomAt(mouse_, Camera2D::unitToZoom(he.zoomUnit));

    if (he.consumedMouse) return;

    if (input.pressed[InputState::Middle]) middleTravel_ = 0.0f;
    if (input.down[InputState::Middle]) {
        middleTravel_ += std::hypot(input.deltaX, input.deltaY);
        camera_.panByScreenDelta({input.deltaX, input.deltaY});
        follow_ = false;
    }

    if (input.pressed[InputState::Left]) leftTravel_ = 0.0f;
    if (input.down[InputState::Left]) {
        leftTravel_ += std::hypot(input.deltaX, input.deltaY);
        if (leftTravel_ >= kDragThreshold) {
            camera_.panByScreenDelta({input.deltaX, input.deltaY});
            follow_ = false;
        }
    }

    if (input.wheelY != 0.0f) {
        const float factor = input.wheelY > 0.0f ? kZoomPerWheelTick : 1.0f / kZoomPerWheelTick;
        camera_.zoomAt(mouse_, factor);
    }
}

void PlayingState::update(double dt, StateStack&) {
    camera_.setViewport(r_.logicalSize());
    if (follow_) camera_.setFollowTarget({0.0f, 0.0f});
    camera_.update(dt);

    const CameraView v = camera_.current();
    SectorCoord lo, hi;
    visibleRange(v, lo, hi);
    sim_.setStreamBox(lo, hi);
    sim_.update(dt);
}

void PlayingState::drawGrid(const CameraView& v) {
    LineBatch& lines = r_.lines();
    lines.setView(r_.worldView(v.center, v.zoom));

    float spacing = kGridBaseSpacing;
    while (spacing * v.zoom < kMinGridPixels) spacing *= 10.0f;

    const glm::vec2 tl = v.screenToWorld({0.0f, 0.0f});
    const glm::vec2 br = v.screenToWorld(v.viewport);
    const int left = static_cast<int>(std::floor(tl.x / spacing));
    const int right = static_cast<int>(std::ceil(br.x / spacing));
    const int top = static_cast<int>(std::floor(tl.y / spacing));
    const int bottom = static_cast<int>(std::ceil(br.y / spacing));

    for (int gy = top; gy < bottom; ++gy)
        for (int gx = left; gx < right; ++gx) {
            const float x0 = static_cast<float>(gx) * spacing;
            const float y0 = static_cast<float>(gy) * spacing;
            const glm::vec2 a{x0, y0};
            const glm::vec2 b{x0 + spacing, y0};
            const glm::vec2 c{x0 + spacing, y0 + spacing};
            const glm::vec2 d{x0, y0 + spacing};
            lines.polygon({a, b, c, d}, gridCellColor(gx, gy));
        }
}

void PlayingState::drawRoadsAndDebris(const CameraView& v) {
    LineBatch& lines = r_.lines();
    lines.setView(r_.worldView(v.center, v.zoom));

    SectorCoord lo, hi;
    visibleRange(v, lo, hi);
    for (int sy = lo.y; sy <= hi.y; ++sy)
        for (int sx = lo.x; sx <= hi.x; ++sx) {
            const Sector* sector = sim_.streamer().find({sx, sy});
            if (!sector) continue;
            const glm::vec2 offset = sectorOffset(sector->coord, sim_.origin());

            for (const RoadSegment& road : sector->roads) {
                const glm::vec2 a = road.from + offset;
                const glm::vec2 b = road.to + offset;
                const float radius = road.halfWidth + glm::length(b - a) * 0.5f;
                if (!v.isVisible((a + b) * 0.5f, radius)) continue;

                const glm::vec2 d = b - a;
                const float length = glm::length(d);
                if (length < 1e-5f) continue;

                const float roadPixels = std::max(2.0f, road.halfWidth * 2.0f * v.zoom);
                lines.line(a, b, colors::roadFill, roadPixels);
            }


            for (const SectorObject& debris : sector->objects) {
                if (debris.kind != ObjectKind::Debris) continue;
                const glm::vec2 p = debris.pos + offset;
                if (!v.isVisible(p, debris.radius)) continue;

                const float r = debris.radius;
                lines.line(p + glm::vec2(-r, -r * 0.45f), p + glm::vec2(r, r * 0.45f),
                           colors::scaled(colors::white, 0.72f), 1.2f);
                lines.line(p + glm::vec2(r, -r * 0.45f), p + glm::vec2(-r, r * 0.45f),
                           colors::scaled(colors::amber, 0.45f), 1.0f);
            }
        }
}

void PlayingState::drawBuildings(const CameraView& v) {
    LineBatch& lines = r_.lines();
    lines.setView(r_.worldView(v.center, v.zoom));

    SectorCoord lo, hi;
    visibleRange(v, lo, hi);
    for (int sy = lo.y; sy <= hi.y; ++sy)
        for (int sx = lo.x; sx <= hi.x; ++sx) {
            const Sector* sector = sim_.streamer().find({sx, sy});
            if (!sector) continue;
            const glm::vec2 offset = sectorOffset(sector->coord, sim_.origin());

            for (const Building& building : sector->buildings) {
                const glm::vec2 pos = building.pos + offset;
                const float cullRadius = glm::length(building.halfSize) + building.height * 0.75f;
                if (!v.isVisible(pos, cullRadius)) continue;

                const float lx = pos.x - building.halfSize.x;
                const float rx = pos.x + building.halfSize.x;
                const float ty = pos.y - building.halfSize.y;
                const float by = pos.y + building.halfSize.y;

                const glm::vec2 tl{lx, ty};
                const glm::vec2 tr{rx, ty};
                const glm::vec2 br{rx, by};
                const glm::vec2 bl{lx, by};

                const glm::vec2 d = buildingShadowOffset(building);
                lines.polygon({tl, tr, tr + d, br + d, bl + d, bl}, colors::buildingShadow);

                lines.polygon({tl, tr, br, bl}, colors::buildingRoof);
            }
        }
}

void PlayingState::render(double alpha) {
    const CameraView v = camera_.view(alpha);

    // P1/P2 ground is a grid of deterministic greys. Roads, debris and rooftops sit over it.
    if (showGrid_) drawGrid(v);
    drawRoadsAndDebris(v);
    drawBuildings(v);

    HudState hs;
    hs.zoom = v.zoom;
    hs.zoomUnit = Camera2D::zoomToUnit(camera_.targetZoom());
    hs.sectorsLoaded = static_cast<int>(sim_.streamer().loadedCount());
    hs.follow = follow_;
    hs.showGrid = showGrid_;
    hs.mouseWorld = v.screenToWorld(mouse_);
    hud_.layout(r_.logicalSize(), hs);
    hud_.render(r_, hs);
}

void PausedState::handleInput(const InputState& input, StateStack& stack) {
    if (input.pressed[InputState::Left]) stack.pop();
    if (input.pressed[InputState::Right]) stack.replace(std::make_unique<MainMenuState>(r_));
}

void PausedState::render(double) {
    const glm::vec2 size = r_.logicalSize();
    r_.lines().setView(r_.screenView());
    drawRect(r_.lines(), size * 0.5f - glm::vec2(150.0f, 80.0f), {300.0f, 160.0f},
             colors::amber, 1.5f);
    r_.drawTextCentered("PAUSED", size * 0.5f - glm::vec2(0.0f, 20.0f),
                        36.0f, colors::amber, 2.0f);
    r_.drawTextCentered("LEFT-CLICK: RESUME   RIGHT-CLICK: MENU",
                        size * 0.5f + glm::vec2(0.0f, 24.0f),
                        12.0f, colors::scaled(colors::white, 0.8f), 1.2f);
}

} // namespace ee
