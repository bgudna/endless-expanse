#pragma once

#include "world/Galaxy.h"
#include "world/SectorStreamer.h"

#include <cstdint>

namespace ee {

// P0 headless city shell. P1 will generate roads and blocks; P3 will add the tumbler.
// No SDL or GL types are included here.
class Simulation {
public:
    explicit Simulation(std::uint64_t citySeed);

    void update(double dt);
    void setStreamBox(SectorCoord lo, SectorCoord hi);

    SectorCoord origin() const { return origin_; }
    const SectorStreamer& streamer() const { return streamer_; }
    double time() const { return time_; }

private:
    SectorCoord origin_{0, 0};
    SectorCoord lo_{-1, -1};
    SectorCoord hi_{1, 1};
    SectorStreamer streamer_;
    double time_ = 0.0;
};

} // namespace ee
