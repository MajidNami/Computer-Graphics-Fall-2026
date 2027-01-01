#pragma once

#include <citylab/Context.h>
#include "RefuelMotion.h"

namespace team22 {
void buildStaffFacilities(citylab::Context& ctx, float pumpX, float pumpZ);
void drawRefueling(float pumpX, float pumpZ, const RefuelPose& pose);
void buildTankerBay(citylab::Context& ctx);
}
