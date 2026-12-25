#pragma once

#include "PrisonTypes.h"

namespace team24 {

// Draws the opaque structure, open door, furnished interior, rooftop sign, and full-width boom barrier.
void drawSecurityGatehouse(const GatehouseSpec& spec, unsigned int signTexture);

// Draws the transparent see-through window glass panes for the Gatehouse (call during GL_BLEND pass).
void drawGatehouseGlass(const GatehouseSpec& spec);

// Phase 2: one boom barrier (pedestal + arm) with the arm raised by -angleDeg about its hinge
// (negative = raised, -42 is the phase 1 pose, -90 is straight up).
void drawGatehouseBarrier(const GatehouseSpec& spec, float angleDeg);

// Draws the vehicle checkpoint boom barrier with pivot rotation around local hinge p.
void drawBoomBarrier(float angleDeg);

}  // namespace team24
