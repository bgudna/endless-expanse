#pragma once

#include "app/Hud.h"
#include "camera/Camera2D.h"
#include "core/StateStack.h"
#include "render/Renderer.h"
#include "sim/Simulation.h"

#include <glm/glm.hpp>

#include <cstdint>

namespace ee {

class BootState : public GameState {
public:
    explicit BootState(Renderer& r) : r_(r) {}
    void handleInput(const InputState&, StateStack&) override {}
    void update(double dt, StateStack& stack) override;
    void render(double alpha) override;

private:
    Renderer& r_;
    double elapsed_ = 0.0;
};

class MainMenuState : public GameState {
public:
    explicit MainMenuState(Renderer& r);
    void handleInput(const InputState& input, StateStack& stack) override;
    void update(double dt, StateStack&) override;
    void render(double alpha) override;

private:
    Renderer& r_;
    double time_ = 0.0;
    double prevTime_ = 0.0;
};

class PlayingState : public GameState {
public:
    explicit PlayingState(Renderer& r, std::uint64_t citySeed = 20260101);
    void handleInput(const InputState& input, StateStack& stack) override;
    void update(double dt, StateStack& stack) override;
    void render(double alpha) override;

private:
    void visibleRange(const CameraView& v, SectorCoord& lo, SectorCoord& hi) const;
    void drawGrid(const CameraView& v);
    void drawSectorBorders(const CameraView& v);

    Renderer& r_;
    Camera2D camera_;
    Hud hud_;
    Simulation sim_;
    glm::vec2 mouse_{0.0f};
    bool follow_ = false;
    bool showGrid_ = true;
    bool leftOnWorld_ = false;
    bool middleOnWorld_ = false;
    float leftTravel_ = 0.0f;
    float middleTravel_ = 0.0f;
};

class PausedState : public GameState {
public:
    explicit PausedState(Renderer& r) : r_(r) {}
    void handleInput(const InputState& input, StateStack& stack) override;
    void update(double, StateStack&) override {}
    void render(double alpha) override;
    bool isOverlay() const override { return true; }

private:
    Renderer& r_;
};

} // namespace ee
