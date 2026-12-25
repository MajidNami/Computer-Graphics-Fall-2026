#pragma once
// The atom sculpture: static landmark and its orbiting electrons.

#include "Config.h"
#include "Layout.h"

namespace team02 {

// Electrons going round the atom sculpture. update() changes the state,
// draw() only reads it, reset() puts it back to the start (F8).
class Electrons {
public:
    Electrons() { reset(); }
    void reset();
    void update(float dt);
    void draw(float atomX, float atomZ) const;

private:
    float angleDeg_[kElectronCount];
};


void drawAtomLandmark(const Layout& layout);

void addAtomCollider(Context& ctx, const Layout& layout);

}  // namespace team02
