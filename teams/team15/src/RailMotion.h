#pragma once
// Phase 2 motions on the railway side: platform ramp barrier, track signal,
// hanging lanterns, inspection drone and the locomotive steam.
#include <array>

#include "BezierPath.h"
#include "Easing.h"
#include "Layout.h"
#include "Particles.h"
#include "Wind.h"

namespace team15 {

// Ramp barrier. Key B opens or closes it with an eased turn about its hinge.
class Barrier {
public:
    void init(const Layout& l);
    void update(const citylab::Frame& frame);
    void toggle() { move_.toggle(now_); }
    void reset();
    void draw() const;

private:
    EasedMove move_{1.2f};  // full travel time in seconds
    double now_ = 0.0;
    glm::vec3 hinge_{0.0f};
};

// Semaphore signal behind the track. The arm drops 45 degrees and rises again
// in a repeating cycle driven only by time.
class Semaphore {
public:
    void init(const Layout& l);
    void update(const citylab::Frame& frame) { cycleValue_ = cycle_.value(frame.time); }
    void reset() { cycleValue_ = 0.0f; }
    void draw() const;

private:
    HoldMoveCycle cycle_{6.0f, 1.6f, 5.0f, 1.6f};
    float cycleValue_ = 0.0f;  // 0 = stop (arm level), 1 = proceed (arm down)
    glm::vec3 base_{0.0f};
};

// Six pendant lanterns under the platform canopy. Each swings like a pendulum
// about the beam; the wind sets how far.
class Lanterns {
public:
    static constexpr int count = 6;
    void init(const Layout& l);
    void update(const citylab::Frame& frame, const Wind& wind);
    void reset() { angles_.fill(0.0f); }
    void draw() const;

private:
    std::array<glm::vec3, count> pivots_{};
    std::array<float, count> angles_{};
    float periodSeconds_ = 2.0f;
};

// Inspection drone flying a closed Catmull-Rom loop at constant speed.
class Drone {
public:
    void init(const Layout& l);
    void update(const citylab::Frame& frame);
    void reset();
    void draw() const;
    const BezierPath& path() const { return path_; }

private:
    BezierPath path_{true};
    float distanceMeters_ = 0.0f;
    float rotorDeg_ = 0.0f;
    double elapsed_ = 0.0;
};

// Steam vented by the idling locomotive: emitter settings and the stack it leaves.
EmitterConfig steamEmitter(const Layout& l);
void drawExhaustStack(const Layout& l);

}  // namespace team15
