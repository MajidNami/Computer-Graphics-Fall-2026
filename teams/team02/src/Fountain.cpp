// The water of the botanical fountain: a particle system on the upper floor.

#include "Fountain.h"

namespace team02 {

void FountainWater::init() {
    EmitterSpec spec{};
    spec.position     = {0.0f, kFountainNozzleY, 0.0f};
    spec.spawnRadius  = 0.05f;
    spec.muzzleOffset = 0.0f;
    spec.startAimDeg  = 0.0f;
    spec.spinDegPerSec = 0.0f;                     // the nozzle does not turn
    spec.nozzles      = 1;
    spec.azimuthDeg   = {0.0f, 360.0f};            // sprays all round the nozzle
    spec.elevationDeg = kFountainElevDeg;
    spec.speed        = kFountainSpeed;
    spec.lifeSec      = kFountainLifeSec;
    spec.ratePerSec   = kFountainRate;
    spec.gravity      = {0.0f, -kGravity, 0.0f};
    spec.wind         = {kFountainDraftX, 0.0f, kFountainDraftZ};
    spec.dragPerSec   = kFountainDrag;
    spec.floorY       = kFountainWaterY;           // drops end when they hit the basin
    spec.sizeStart    = kFountainDropStart;
    spec.sizeEnd      = kFountainDropEnd;
    spec.colorYoung   = kWaterYoung;
    spec.colorOld     = kWaterOld;
    spec.maxParticles = kFountainPool;
    spec.seed         = kFountainSeed;
    water_.init(spec);
}

}  // namespace team02
