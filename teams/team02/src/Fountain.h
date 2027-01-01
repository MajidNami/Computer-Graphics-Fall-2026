#pragma once
// The water of the botanical fountain: a particle system on the upper floor.

#include "Config.h"
#include "ParticleSystem.h"

namespace team02 {

// The basin, bowl and nozzle are static (Botanical.cpp). This class only owns
// the moving water. update() changes the state, draw() reads it, reset() (F8)
// puts it back.
class FountainWater {
public:
    void init();
    void reset() { water_.reset(); }
    void update(float dt) { water_.update(dt); }

    // Call with the origin on the upper floor, at the centre of the museum.
    void draw() const { water_.draw(); }

    int aliveCount() const { return water_.aliveCount(); }

private:
    ParticleSystem water_;
};

}  // namespace team02
