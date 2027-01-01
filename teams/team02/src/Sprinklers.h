#pragma once
// Rotary lawn sprinklers (plot level): static riser pipes, turning heads, and
// water as one particle system per head.

#include "Config.h"
#include "Layout.h"
#include "ParticleSystem.h"

namespace team02 {

class Sprinklers {
public:
    void init(const Layout& layout);
    void reset();
    void update(float dt);

    // Riser pipes never move; they go into the scenery display list.
    void drawStatic() const;
    // Turning arms and water; drawn every frame, in the plot frame.
    void draw() const;

    int   count() const { return static_cast<int>(heads_.size()); }
    float x(int i) const { return heads_[i].x; }
    float z(int i) const { return heads_[i].z; }

private:
    struct Head {
        float x = 0.0f, z = 0.0f;       // on the lawn (plot frame)
        ParticleSystem water;           // also owns the head angle (turns in update())
    };
    std::vector<Head> heads_;
};

// A small collider round each riser pipe.
void addSprinklerColliders(Context& ctx, const Sprinklers& sprinklers);

}  // namespace team02
