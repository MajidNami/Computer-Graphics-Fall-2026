#pragma once
// Phase 2 entry point. MyZone owns one Animations object and forwards
// init/update/draw/reset/onKey to it; every motion lives in its own class.
#include "FreightYard.h"
#include "Layout.h"
#include "PlazaMotion.h"
#include "RailMotion.h"

namespace team15 {

class Animations {
public:
    void init(const Layout& l, citylab::Context& ctx);
    void update(const citylab::Frame& frame);  // the only place where motion state changes
    void draw(const citylab::Context& ctx) const;  // reads the state, changes nothing
    void reset();                              // F8
    void onKey(int key);

private:
    void restartParticles();

    Wind wind_;
    Radar radar_;
    Barrier barrier_;
    Semaphore semaphore_;
    Lanterns lanterns_;
    Shuttle shuttle_;
    Drone drone_;
    FreightYard yard_;
    Crowd crowd_;
    Flocks flocks_;
    Sprinklers sprinklers_;
    ParticleSystem particles_;
    size_t sprinklerFirstEmitter_ = 0;
    Layout layout_;
    bool showPaths_ = false;  // key P
};

}  // namespace team15
