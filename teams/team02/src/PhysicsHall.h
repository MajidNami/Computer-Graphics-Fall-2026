#pragma once
// Exhibits of the physics department: Tesla coil in a glass sphere, three ball
// tracks, a large Newton's cradle and the free bay for the light experiment.

#include "Config.h"
#include "Layout.h"

namespace team02 {

class PhysicsHall {
public:
    // Builds the three track curves and their time tables (once).
    void init();

    // Fixed parts (recorded in the zone's display list).
    void drawStatic(const Layout& layout) const;

    // Moving parts and the glass sphere; `time` is seconds since reset.
    void draw(const Layout& layout, float time) const;

private:
    // One track, sampled: point, distance along it and arrival time of a ball.
    struct Sample {
        float x, y;   // x from the start gate, y above the end height
        float s;      // arc length (m)
        float t;      // seconds after release
    };
    struct Track {
        Sample p[kTrackSamples + 1];
        float endSpeed = 0.0f;   // m/s at the end of the curve
        float stopTime = 0.0f;   // s after release, ball at rest on the run-out
    };

    float rolledDistance(const Track& track, float tau) const;
    float ballDistance(const Track& track, float cycleTime) const;
    float cycleSeconds() const;
    void drawBalls(float time) const;

    Track tracks_[kTrackCount];
    float slowestStop_ = 0.0f;
};

void addPhysicsHallColliders(Context& ctx, const Layout& layout);

}  // namespace team02
