#include "sim/Simulation.h"

namespace ee {

Simulation::Simulation(std::uint64_t citySeed) : streamer_(citySeed) {
    streamer_.update(origin_, lo_, hi_, 4);
}

void Simulation::update(double dt) {
    time_ += dt;
    streamer_.update(origin_, lo_, hi_, 4);
}

void Simulation::setStreamBox(SectorCoord lo, SectorCoord hi) {
    lo_ = lo;
    hi_ = hi;
}

} // namespace ee
