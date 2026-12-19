// Ground, paths, plazas, trees and benches (plot level).

#include "Grounds.h"
#include "Helpers.h"

namespace team02 {

namespace {

// Tree: origin on the ground. The canopy is a leaf node, so its
// non-uniform scale does not distort anything else.
void drawTree() {
    glColor3f(0.36f, 0.25f, 0.16f);
    shapes::cylinder(kTreeTrunkR, kTreeTrunkH, 4, false);

    glColor3f(0.20f, 0.45f, 0.22f);
    glPushMatrix();
    glTranslatef(0.0f, kTreeCanopyY, 0.0f);
    glScalef(1.0f, kTreeCanopyStretch, 1.0f); // taller than wide
    shapes::sphere(kTreeCanopyR, 5, 3);
    glPopMatrix();
}

// Park bench: origin on the ground, front of the seat towards +z. The back
// rest leans away from the sitter (a rotation about x, not about y).
void drawBench() {
    glColor3f(0.30f, 0.32f, 0.36f);                       // steel side frames
    for (int side = -1; side <= 1; side += 2) {
        boxAt(side * kBenchHalfW * 0.9f, kBenchSeatH * 0.5f, 0.0f, 0.06f, kBenchSeatH, 0.46f);
    }
    glColor3f(0.58f, 0.40f, 0.24f);                       // timber
    boxAt(0.0f, kBenchSeatH, 0.0f, 2.0f * kBenchHalfW, 0.06f, 0.50f);   // seat
    glPushMatrix();
    glTranslatef(0.0f, kBenchSeatH + 0.28f, -0.23f);
    glRotatef(-10.0f, 1.0f, 0.0f, 0.0f);
    shapes::box(2.0f * kBenchHalfW, 0.40f, 0.05f);        // back rest
    glPopMatrix();
}

// Low light kerb along the edge of a walkway, a thin box on top of the path.
void kerbAlongZ(float x, float z0, float z1) {
    if (z1 <= z0) return;
    glColor3f(0.88f, 0.87f, 0.84f);
    boxAt(x, kPathY + 0.5f * kKerbH, 0.5f * (z0 + z1), kKerbW, kKerbH, z1 - z0);
}
void kerbAlongX(float z, float x0, float x1) {
    if (x1 <= x0) return;
    glColor3f(0.88f, 0.87f, 0.84f);
    boxAt(0.5f * (x0 + x1), kPathY + 0.5f * kKerbH, z, x1 - x0, kKerbH, kKerbW);
}

}  // namespace

// Grass over the whole plot, then paths and plazas on top of it.
void drawGround(const Layout& layout) {
    const float halfW = layout.halfW;
    const float halfD = layout.halfD;

    glColor3f(0.36f, 0.52f, 0.29f);
    flatAt(0.0f, kGrassY, 0.0f, 2.0f * halfW, 2.0f * halfD);

    // Mown stripes along the main axis: every second band a little lighter.
    glColor3f(0.41f, 0.58f, 0.33f);
    for (float x0 = -halfW + kStripeWidth; x0 < halfW; x0 += 2.0f * kStripeWidth) {
        const float w = std::min(kStripeWidth, halfW - x0);
        flatAt(x0 + 0.5f * w, kStripeY, 0.0f, w, 2.0f * halfD);
    }

    // Walkways: main axis from the gate to the back plaza, and a cross
    // walkway joining the two side buildings.
    glColor3f(0.72f, 0.70f, 0.66f);
    const float walkEndZ = kWalkEndFz * halfD;
    flatAt(0.0f, kPathY, 0.5f * (walkEndZ + halfD),
           kWalkWidth, halfD - walkEndZ);
    flatAt(0.5f * (layout.planX + layout.cafeX), kPathY, kCrossWalkFz * halfD,
           layout.cafeX - layout.planX, kCrossWalkWidth);

    // Plazas: gate, back of the main axis, atom sculpture, and a
    // forecourt in front of each building.
    glColor3f(0.80f, 0.78f, 0.73f);
    flatAt(0.0f, kPlazaY, halfD - 0.5f * kGatePlazaDepth,
           kGatePlazaWidth, kGatePlazaDepth);
    flatAt(0.0f, kPlazaY, kBackPlazaFz * halfD, kBackPlazaW, kBackPlazaD);
    flatAt(layout.atomX, kPlazaY, layout.atomZ, kAtomPlazaSize, kAtomPlazaSize);
    flatAt(layout.planX, kPlazaY, kRowZ + kForecourtZ, kPlanForecourtWidth, kForecourtDepth);
    flatAt(layout.cafeX, kPlazaY, kRowZ + kForecourtZ, kCafeTerraceWidth, kForecourtDepth);
    // Museum forecourt, in front of its steps.
    flatAt(layout.museumX, kPlazaY, layout.museumZ + kMuseumHalfD + kMuseumForecourtOff,
           kMuseumForecourtW, kMuseumForecourtD);

    // Kerbs along both walkways. They stop short of plazas and crossings, so they
    // never stand on a plaza that the path runs beside.
    const float crossZ = kCrossWalkFz * halfD;
    const float crossHalf = 0.5f * kCrossWalkWidth;
    const float sideX = 0.5f * kWalkWidth;
    const float gap = kKerbGapZ;
    const float backPlazaEnd = kBackPlazaFz * halfD + 0.5f * kBackPlazaD;
    const float gateStart = halfD - kGatePlazaDepth;
    const float atomLo = layout.atomZ - 0.5f * kAtomPlazaSize - gap;   // atom plaza touches the left kerb
    const float atomHi = layout.atomZ + 0.5f * kAtomPlazaSize + gap;

    for (int side = -1; side <= 1; side += 2) {
        // Main walkway: from the back plaza to the crossing, then on to the gate.
        kerbAlongZ(side * sideX, backPlazaEnd + gap, crossZ - crossHalf - gap);
        if (side < 0) {
            kerbAlongZ(-sideX, crossZ + crossHalf + gap, atomLo);
            kerbAlongZ(-sideX, atomHi, gateStart - gap);
        } else {
            kerbAlongZ(sideX, crossZ + crossHalf + gap, gateStart - gap);
        }
    }
    // Cross walkway: the side facing +z is free; the side facing -z runs between
    // the two forecourts.
    const float crossLeft  = layout.planX;
    const float crossRight = layout.cafeX;
    kerbAlongX(crossZ + crossHalf, crossLeft, -sideX - gap);
    kerbAlongX(crossZ + crossHalf, sideX + gap, crossRight);
    kerbAlongX(crossZ - crossHalf, crossLeft + 0.5f * kPlanForecourtWidth + gap, -sideX - gap);
    kerbAlongX(crossZ - crossHalf, sideX + gap, crossRight - 0.5f * kCafeTerraceWidth - gap);
}

// One tree geometry, many placements (data from makeTrees). Each tree stands in a
// disc of mulch, which is drawn before the tree is scaled.
void drawTrees(const std::vector<TreeSpec>& trees) {
    for (const TreeSpec& t : trees) {
        glPushMatrix();
        glTranslatef(t.x, kPitY, t.z);
        glColor3f(0.30f, 0.22f, 0.15f);
        shapes::disk(kTreePitR * t.scale, 10);
        glTranslatef(0.0f, -kPitY, 0.0f);
        glScalef(t.scale, t.scale, t.scale);
        drawTree();
        glPopMatrix();
    }
}

// One bench geometry, many placements (data from makeBenches).
void drawBenches(const std::vector<BenchSpec>& benches) {
    for (const BenchSpec& b : benches) {
        glPushMatrix();
        glTranslatef(b.x, 0.0f, b.z);
        glRotatef(b.yawDeg, 0.0f, 1.0f, 0.0f);
        drawBench();
        glPopMatrix();
    }
}

void addTreeColliders(Context& ctx, const std::vector<TreeSpec>& trees) {
    const float c = kTreeColliderHalf;
    for (const TreeSpec& t : trees) {
        ctx.addCollider({t.x - c, 0.0f, t.z - c}, {t.x + c, kTreeColliderH, t.z + c});
    }
}

void addBenchColliders(Context& ctx, const std::vector<BenchSpec>& benches) {
    for (const BenchSpec& b : benches) {
        const float a = b.yawDeg * kDegToRad;
        const float ex = std::fabs(std::cos(a)) * kBenchHalfW + std::fabs(std::sin(a)) * kBenchHalfD;
        const float ez = std::fabs(std::sin(a)) * kBenchHalfW + std::fabs(std::cos(a)) * kBenchHalfD;
        ctx.addCollider({b.x - ex, 0.0f, b.z - ez}, {b.x + ex, kBenchHeight, b.z + ez});
    }
}

}  // namespace team02
