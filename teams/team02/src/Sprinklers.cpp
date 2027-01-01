// Rotary lawn sprinklers (plot level).
//
// Hierarchy of one sprinkler:
//   level 1  base      T(x, 0, z)                       riser pipe
//   level 2  head      T(0, riser height, 0) * Ry(spin)  turns with time
//   level 3  arm       Ry(360 k / nozzles) * T(arm) * Rz(elevation)   nozzle tip
// The water is not part of this tree: particles are born at the nozzle tip and
// then live in the plot frame, so a turning head leaves a spiral of spray.

#include "Sprinklers.h"
#include "Helpers.h"

namespace team02 {

namespace {

// Mean launch elevation of the spray; the nozzle tip is tilted by the same angle.
constexpr float kNozzleTiltDeg = 0.5f * (kSprinklerElevDeg.lo + kSprinklerElevDeg.hi);

void drawArm() {
    glColor3f(0.20f, 0.22f, 0.25f);
    boxAt(0.5f * kSprinklerArmLen, 0.0f, 0.0f, kSprinklerArmLen, 0.035f, 0.035f);
    glPushMatrix();
    glTranslatef(kSprinklerArmLen, 0.0f, 0.0f);
    glRotatef(kNozzleTiltDeg, 0.0f, 0.0f, 1.0f);       // nozzle points up and outwards
    glColor3f(0.85f, 0.70f, 0.20f);
    boxAt(0.04f, 0.0f, 0.0f, 0.08f, 0.045f, 0.045f);
    glPopMatrix();
}

}  // namespace

void Sprinklers::init(const Layout& layout) {
    heads_.assign(kSprinklerCount, Head{});
    for (int i = 0; i < kSprinklerCount; ++i) {
        Head& h = heads_[i];
        h.x = kSprinklers[i].fx * layout.halfW;
        h.z = kSprinklers[i].fz * layout.halfD;

        EmitterSpec spec{};
        // The spray is born at the tip of the arm that is pointing that way.
        spec.position     = {h.x, kSprinklerHeadY, h.z};
        spec.spawnRadius  = 0.01f;
        spec.muzzleOffset = kSprinklerArmLen;
        spec.startAimDeg  = kSprinklers[i].startDeg;
        spec.spinDegPerSec = kSprinklerSpinDegPerSec;   // angle += rate * dt, inside update()
        spec.nozzles      = kSprinklerNozzles;
        spec.azimuthDeg   = kSprinklerScatterDeg;
        spec.elevationDeg = kSprinklerElevDeg;
        spec.speed        = kSprinklerSpeed;
        spec.lifeSec      = kSprinklerLifeSec;
        spec.ratePerSec   = kSprinklerRate;
        spec.gravity      = {0.0f, -kGravity, 0.0f};
        spec.wind         = {kSprinklerWindX, 0.0f, kSprinklerWindZ};
        spec.dragPerSec   = kSprinklerDrag;
        spec.floorY       = kSprinklerGroundY;
        spec.sizeStart    = kSprinklerDropStart;
        spec.sizeEnd      = kSprinklerDropEnd;
        spec.colorYoung   = kWaterYoung;
        spec.colorOld     = kWaterOld;
        spec.maxParticles = kSprinklerPool;
        spec.seed         = kSprinklerSeed + static_cast<unsigned>(i);   // heads differ
        h.water.init(spec);
    }
}

void Sprinklers::reset() {
    for (Head& h : heads_) h.water.reset();       // also puts the head back to its start angle
}

void Sprinklers::update(float dt) {
    for (Head& h : heads_) h.water.update(dt);
}

void Sprinklers::drawStatic() const {
    for (const Head& h : heads_) {
        glPushMatrix();
        glTranslatef(h.x, 0.0f, h.z);
        glColor3f(0.25f, 0.27f, 0.30f);
        shapes::cylinder(kSprinklerBaseR, kSprinklerBaseH, 8);       // riser pipe
        glPopMatrix();
    }
}

void Sprinklers::draw() const {
    for (const Head& h : heads_) {
        glPushMatrix();
        glTranslatef(h.x, kSprinklerHeadY, h.z);                      // level 1 -> 2
        glRotatef(h.water.aimDeg(), 0.0f, 1.0f, 0.0f);                      // the head turns
        for (int k = 0; k < kSprinklerNozzles; ++k) {
            glPushMatrix();
            glRotatef(k * 360.0f / kSprinklerNozzles, 0.0f, 1.0f, 0.0f);   // level 3
            drawArm();
            glPopMatrix();
        }
        glPopMatrix();
        h.water.draw();
    }
}

void addSprinklerColliders(Context& ctx, const Sprinklers& sprinklers) {
    const float c = kSprinklerColliderHalf;
    for (int i = 0; i < sprinklers.count(); ++i) {
        const float x = sprinklers.x(i);
        const float z = sprinklers.z(i);
        ctx.addCollider({x - c, 0.0f, z - c}, {x + c, kSprinklerHeadY + 0.1f, z + c});
    }
}

}  // namespace team02
