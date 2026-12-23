#pragma once

#include <array>
#include <random>
#include <vector>

namespace citylab { class Context; }

namespace team16 {

// A two-tier waterfall: rock cliff, plunge pool, and a stream that carries
// the water on to a lake.
//
// Frame: the origin is the centre of the plunge pool on the ground. The cliff
// stands behind the pool (towards -z) and the water falls towards +z.
//
// Static scenery goes into the zone's display list through draw(); the moving
// water (streaks, ripples, flow stripes, spray) is drawn every frame by
// drawFlow().
class Waterfall {
public:
    // (poolX, poolZ): plunge pool centre. (lakeX, lakeZ): the point where the
    // stream enters the lake. Both are in plot coordinates (metres).
    Waterfall(float poolX, float poolZ, float lakeX, float lakeZ);

    void update(float dt);
    void reset();
    void draw() const;
    void drawFlow() const;
    void addColliders(citylab::Context& ctx) const;

private:
    struct StreamSample {
        float x, z;        // centre line (pool frame)
        float nx, nz;      // unit normal in the ground plane
        float halfWidth;
        float y;           // water surface height
        float s;           // distance along the stream
    };

    struct Particle {
        float x, y, z;
        float vx, vy, vz;
        float age, life;
        bool alive;
    };

    static constexpr int SPRAY_CAPACITY = 260;

    float poolX_;
    float poolZ_;

    std::vector<StreamSample> stream_;
    float streamLength_ = 0.0f;

    // Animation state (advanced only in update()).
    float wavePhase_ = 0.0f;      // radians, wraps at 2*pi (surface waves)
    float ripplePhase_ = 0.0f;    // 0..1, cycles of the pool ripples
    float emitAccumulator_ = 0.0f;
    std::array<Particle, SPRAY_CAPACITY> spray_{};
    std::mt19937 rng_;

    float uniform(float lo, float hi);
    void spawnParticle(Particle& p);
    void stepSpray(float dt);
    StreamSample streamAt(float s) const;

    void drawPool() const;
    void drawCliff() const;
    void drawRocks() const;
    void drawStreamBanks() const;
    void drawWaterSurfaces() const;
    void drawFalls() const;

    void drawRipples() const;
    void drawSpray() const;
};

} // namespace team16
