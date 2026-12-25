#pragma once

#include <citylab/Context.h>

namespace team22 {
void buildWaitingTerrace(citylab::Context& ctx);
void drawMovingEv(float x,float z,float spin,float door);
void buildParkedEv(citylab::Context& ctx, float x, float z);
void buildFuelCar(citylab::Context& ctx, float x, float z);
}
