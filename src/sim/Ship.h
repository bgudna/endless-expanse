#pragma once

#include <glm/glm.hpp>

namespace ee {

struct ShipParams {
    float maxSpeed = 450.0f;     // world units / s
    float thrust = 260.0f;       // forward acceleration, units / s^2
    float turnRate = 3.2f;       // rad / s
    float assistDrag = 0.8f;     // 1/s velocity damping when idle with drag assist on
    float arriveRadius = 4.0f;   // autopilot finishes inside this radius...
    float arriveSpeed = 30.0f;   // ...and below this speed
    float brakeFraction = 0.55f; // autopilot plans to brake at this share of full thrust
    float deadzone = 4.0f;       // ignore velocity errors smaller than this (stops flip-flopping)
    float throttleGain = 3.0f;   // velocity error -> acceleration request
    float orbitSpeed = 120.0f;   // tangential speed while circling an orbit destination
    bool omnidirectional = true; // thrust in any direction without turning the nose (player); false steers (aliens)
    float orbitEntry = 40.0f;    // switch to orbit control this far outside the orbit radius
    float orbitGain = 1.5f;      // 1/s correction of the radial error while orbiting
    float minOrbitRadius = 60.0f; // keeps the turning circle (orbitSpeed / turnRate) well inside the orbit
};

// Newtonian-lite starship: it has inertia, turns at a limited rate and can only
// thrust forward, so stopping means turning around and braking. An autopilot flies
// it to a destination (turn, accelerate, coast, flip, brake). Optional drag assist
// bleeds off speed when no destination is set.
//
// No SDL/GL: fully deterministic and unit-testable.
class Ship {
public:
    explicit Ship(ShipParams params = {}) : p_(params) {}

    void update(double dt);

    void setDestination(glm::vec2 world) {
        dest_ = world;
        hasDest_ = true;
        orbit_ = false;
        curved_ = false;
        orbitCenterVel_ = {0.0f, 0.0f};
    }
    // Player route: a smooth quadratic bend that still finishes exactly at `world`.
    void setCurvedDestination(glm::vec2 world);
    // Fly to the circle of `radius` around `center` and keep circling it until the
    // destination is changed or cleared. `centerVelocity` lets the orbit follow a moving body.
    void setOrbitDestination(glm::vec2 center, float radius, glm::vec2 centerVelocity = {0.0f, 0.0f});
    void clearDestination() {
        hasDest_ = false;
        orbit_ = false;
        curved_ = false;
    }
    bool hasDestination() const { return hasDest_; }
    bool orbiting() const { return hasDest_ && orbit_; }
    bool curvedDestination() const { return hasDest_ && curved_ && !orbit_; }
    glm::vec2 curveControl() const { return curveControl_; }
    glm::vec2 destination() const { return dest_; }
    glm::vec2 curvedPoint(float t) const { return curvePoint(t); }
    float distanceToDestination() const { return hasDest_ ? glm::length(dest_ - pos_) : 0.0f; }

    void setDragAssist(bool on) { assist_ = on; }
    bool dragAssist() const { return assist_; }

    void teleport(glm::vec2 position, float heading);
    void setVelocity(glm::vec2 v) { vel_ = v; }
    // Instantly move the ship (e.g. collision push-out) without disturbing interpolation.
    void nudge(glm::vec2 delta) {
        pos_ += delta;
        prevPos_ += delta;
    }
    // Floating-origin rebase: move everything the ship remembers by `delta` (no visible jump).
    void shiftOrigin(glm::vec2 delta) {
        pos_ += delta;
        prevPos_ += delta;
        dest_ += delta;
        curveControl_ += delta;
        curveStart_ += delta;
    }

    glm::vec2 position() const { return pos_; }
    glm::vec2 velocity() const { return vel_; }
    float speed() const { return glm::length(vel_); }
    float heading() const { return heading_; }
    bool thrusting() const { return thrusting_; }
    bool stopping() const { return stopping_; }
    glm::vec2 forward() const { return {std::cos(heading_), std::sin(heading_)}; }

    // Previous-step state, for render interpolation.
    glm::vec2 previousPosition() const { return prevPos_; }
    float previousHeading() const { return prevHeading_; }

    const ShipParams& params() const { return p_; }
    void setParams(const ShipParams& p) { p_ = p; }

private:
    glm::vec2 orbitVelocity(glm::vec2 toDest, float dist);
    glm::vec2 curvePoint(float t) const;
    glm::vec2 curveTangent(float t) const;

    ShipParams p_;
    glm::vec2 pos_{0.0f}, vel_{0.0f}, prevPos_{0.0f}, dest_{0.0f};
    glm::vec2 curveStart_{0.0f}, curveControl_{0.0f};
    float curveLength_ = 0.0f;
    bool curved_ = false;
    float heading_ = 0.0f, prevHeading_ = 0.0f;
    bool hasDest_ = false;
    bool orbit_ = false;
    float orbitRadius_ = 0.0f;
    glm::vec2 orbitCenterVel_{0.0f};
    int orbitDir_ = 0; // +1 / -1 once an orbit is entered; 0 until then
    bool assist_ = true;
    bool thrusting_ = false;
    bool stopping_ = false;
};

} // namespace ee
