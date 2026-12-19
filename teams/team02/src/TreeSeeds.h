#pragma once
// Tiny helicopter seeds that drop from the trees now and then, spin down to the
// grass and sink into it after kSeedLifeSec seconds.

#include <random>

#include "Config.h"
#include "Layout.h"

namespace team02 {

// update() changes the state, draw() only reads it, reset() (F8) restores it.
// Drawn in the plot frame.
class TreeSeeds {
public:
    void init(const Layout& layout, const std::vector<TreeSpec>& trees);
    void reset();
    void update(float dt);
    void draw() const;

    int aliveCount() const;

private:
    struct Seed {
        glm::vec3 position{0.0f};
        glm::vec3 velocity{0.0f};
        float age = 0.0f;
        float spinDeg = 0.0f;           // angle about the vertical axis
        float spinRate = 0.0f;          // deg/s while falling, 0 once landed
        bool  alive = false;
        bool  landed = false;
    };

    float random(const Range& r);
    void  release(const TreeSpec& tree);
    void  step(Seed& s, float dt) const;

    float halfW_ = 0.0f, halfD_ = 0.0f;
    std::vector<TreeSpec> trees_;
    std::vector<float> countdown_;      // s until each tree lets go of its next seed
    std::vector<Seed> pool_;
    std::mt19937 rng_;
};

}  // namespace team02
