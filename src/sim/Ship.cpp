#include "sim/Ship.h"

#include "core/MathUtil.h"

#include <algorithm>
#include <cmath>

namespace ee {

constexpr float kCoastToStopDistance = 220.0f;

void Ship::setCurvedDestination(glm::vec2 world) {
    if (curved_ && !orbit_ && glm::length(world - dest_) < 1e-3f)
        return;

    dest_ = world;
    curveStart_ = pos_;
    orbit_ = false;
    curved_ = true;
    orbitCenterVel_ = {0.0f, 0.0f};

    // The control point sits ahead of the ship's current travel direction, so the route leaves along
    // its momentum. A destination in front gives a near-straight run; one behind becomes a wide arc.
    const glm::vec2 d = dest_ - curveStart_;
    curveLength_ = glm::length(d);
    const float speed = glm::length(vel_);
    const glm::vec2 travel = speed > 1.0f ? vel_ / speed : (curveLength_ > 1e-4f ? d / curveLength_ : glm::vec2(0.0f));
    curveControl_ = curveStart_ + travel * (curveLength_ * 0.5f);
    hasDest_ = true;
}

glm::vec2 Ship::curvePoint(float t) const {
    const float u = 1.0f - t;
    return curveStart_ * (u * u) + curveControl_ * (2.0f * u * t) + dest_ * (t * t);
}

glm::vec2 Ship::curveTangent(float t) const {
    const glm::vec2 tangent =
        (curveControl_ - curveStart_) * (2.0f * (1.0f - t)) +
        (dest_ - curveControl_) * (2.0f * t);
    const float len = glm::length(tangent);
    return len > 1e-4f ? tangent / len : glm::vec2(0.0f);
}

void Ship::setOrbitDestination(glm::vec2 center, float radius, glm::vec2 centerVelocity) {
    // Keep the current circling direction while the caller re-issues the same orbit each frame.
    if (!orbit_) orbitDir_ = 0;
    dest_ = center;
    orbitRadius_ = std::max(radius, p_.minOrbitRadius);
    orbitCenterVel_ = centerVelocity;
    hasDest_ = true;
    orbit_ = true;
    curved_ = false;
}

void Ship::teleport(glm::vec2 position, float heading) {
    pos_ = prevPos_ = position;
    heading_ = prevHeading_ = wrapAngle(heading);
    vel_ = glm::vec2(0.0f);
    clearDestination();
    orbitDir_ = 0;
}

void Ship::update(double dtSeconds) {
    const float dt = static_cast<float>(dtSeconds);
    prevPos_ = pos_;
    prevHeading_ = heading_;
    thrusting_ = false;
    stopping_ = false;

    float desiredAngle = heading_;
    float throttle = 0.0f;
    bool steer = false;

    if (hasDest_) {
        const glm::vec2 toDest = dest_ - pos_;
        const float dist = glm::length(toDest);
        const float speed = glm::length(vel_);

        if (!orbit_ && dist <= p_.arriveRadius && speed <= p_.arriveSpeed) {
            pos_ = dest_;
            vel_ = glm::vec2(0.0f);
            hasDest_ = false;
        } else if (!orbit_ && dist <= kCoastToStopDistance) {
            stopping_ = true;
            // Coast into the point. Do not set desiredAngle or thrust here: freeze the
            // visual heading and settle the velocity until the ship reaches the point.
            const glm::vec2 dir = dist > 1e-4f ? toDest / dist : glm::vec2(0.0f);
            const float aBrake = p_.thrust * p_.brakeFraction;
            const float stopSpeed = std::min(p_.maxSpeed, std::sqrt(2.0f * aBrake * dist));
            const glm::vec2 desiredVel = dir * stopSpeed;
            const float blend = std::clamp(8.0f * dt, 0.0f, 1.0f);
            vel_ += (desiredVel - vel_) * blend;
        } else {
            glm::vec2 desiredVel;
            if (orbit_ && dist <= orbitRadius_ + p_.orbitEntry) {
                desiredVel = orbitVelocity(toDest, dist);
            } else {
                // Speed profile: sqrt(2*a*d) lets us stop exactly at the stop point while braking at
                // `aBrake`; inside `crossover` it becomes linear so the final approach is smooth.
                // The turn-around time is subtracted from the available distance. An orbit's stop
                // point is its circle, so the profile brings the ship to the circle at rest.
                glm::vec2 dir = dist > 1e-4f ? toDest / dist : glm::vec2(0.0f);
                if (curved_ && dist > p_.arriveRadius) {
                    float nearestProgress = 0.0f;
                    float nearestDistance = 1e30f;
                    for (int i = 0; i <= 64; ++i) {
                        const float t = static_cast<float>(i) / 64.0f;
                        const glm::vec2 point = curvePoint(t);
                        const float dPoint = glm::length(pos_ - point);
                        if (dPoint < nearestDistance) {
                            nearestDistance = dPoint;
                            nearestProgress = t;
                        }
                    }
                    if (nearestProgress < 0.92f)
                        dir = curveTangent(std::clamp(nearestProgress + 0.06f, 0.0f, 1.0f));
                    else
                        dir = dist > 1e-4f ? toDest / dist : glm::vec2(0.0f);
                }
                const float stopDist = orbit_ ? orbitRadius_ : 0.0f;
                const float aBrake = p_.thrust * p_.brakeFraction;
                const float turnLag = p_.omnidirectional ? 0.0f : glm::length(vel_ - orbitCenterVel_) * (0.75f * kPi / p_.turnRate);
                const float effective = std::max(0.0f, dist - stopDist - turnLag);
                constexpr float kCrossover = 20.0f;
                const float k = std::sqrt(2.0f * aBrake / kCrossover);
                const float profile = effective < kCrossover ? k * effective
                                                             : std::sqrt(2.0f * aBrake * effective);
                desiredVel = dir * std::min(profile, p_.maxSpeed) + orbitCenterVel_;
            }

            const glm::vec2 dv = desiredVel - vel_;
            const float dvLen = glm::length(dv);
            if (p_.omnidirectional) {
                // The nose tracks the bearing to the destination; thrust follows the desired velocity.
                if (dist > 1e-4f) {
                    const float maxTurn = p_.turnRate * dt;
                    const float bearing = std::atan2(toDest.y, toDest.x);
                    heading_ = wrapAngle(heading_ + std::clamp(wrapAngle(bearing - heading_), -maxTurn, maxTurn));
                }
                if (dvLen > p_.deadzone) {
                    vel_ += dv / dvLen * std::min(dvLen * p_.throttleGain, p_.thrust) * dt;
                    thrusting_ = true;
                }
            } else if (dvLen > p_.deadzone) {
                desiredAngle = std::atan2(dv.y, dv.x);
                throttle = std::clamp(dvLen * p_.throttleGain / p_.thrust, 0.0f, 1.0f);
                steer = true;
            }
        }
    } else if (assist_) {
        vel_ *= std::exp(-p_.assistDrag * dt);
        if (glm::length(vel_) < 0.5f) vel_ = glm::vec2(0.0f);
    }

    if (steer) {
        const float maxTurn = p_.turnRate * dt;
        heading_ = wrapAngle(heading_ + std::clamp(wrapAngle(desiredAngle - heading_), -maxTurn, maxTurn));

        // Thrust only once roughly pointing the right way (full at 0 deg, none beyond 60 deg).
        const float alignment =
            std::clamp((std::cos(wrapAngle(desiredAngle - heading_)) - 0.5f) / 0.5f, 0.0f, 1.0f);
        const float accel = p_.thrust * throttle * alignment;
        if (accel > 0.01f) {
            vel_ += forward() * accel * dt;
            thrusting_ = true;
        }
    }

    const float speed = glm::length(vel_);
    if (speed > p_.maxSpeed) vel_ *= p_.maxSpeed / speed;
    pos_ += vel_ * dt;
}

glm::vec2 Ship::orbitVelocity(glm::vec2 toDest, float dist) {
    const glm::vec2 outward = dist > 1e-3f ? -toDest / dist : glm::vec2(1.0f, 0.0f);
    if (orbitDir_ == 0) {
        const glm::vec2 relVel = vel_ - orbitCenterVel_;
        const float side = outward.x * relVel.y - outward.y * relVel.x;
        orbitDir_ = side < 0.0f ? -1 : 1;
    }
    const glm::vec2 tangent = static_cast<float>(orbitDir_) * glm::vec2(-outward.y, outward.x);
    const float radialError = dist - orbitRadius_;
    const float radialSpeed =
        std::clamp(p_.orbitGain * radialError, -0.5f * p_.orbitSpeed, 0.5f * p_.orbitSpeed);
    return tangent * p_.orbitSpeed - outward * radialSpeed + orbitCenterVel_;
}

} // namespace ee
