// Ground, paths, plazas, trees and benches (plot level).

#include "Grounds.h"
#include "Helpers.h"

namespace team02 {

namespace {

// Tree: origin on the ground. The canopy is a leaf node, so its
// non-uniform scale does not distort anything else.
void drawTree() {
    glColor3f(0.36f, 0.25f, 0.16f);
    shapes::cylinder(0.15f, 1.8f, 4, false);

    glColor3f(0.20f, 0.45f, 0.22f);
    glPushMatrix();
    glTranslatef(0.0f, 2.8f, 0.0f);
    glScalef(1.0f, 1.3f, 1.0f);               // taller than wide
    shapes::sphere(1.2f, 5, 3);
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

}  // namespace

// Grass over the whole plot, then paths and plazas on top of it.
void drawGround(const Layout& layout) {
    const float halfW = layout.halfW;
    const float halfD = layout.halfD;

    glColor3f(0.36f, 0.52f, 0.29f);
    flatAt(0.0f, kGrassY, 0.0f, 2.0f * halfW, 2.0f * halfD);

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
    flatAt(0.0f, kPlazaY, kBackPlazaFz * halfD, 18.0f, 7.0f);
    flatAt(layout.atomX, kPlazaY, layout.atomZ, kAtomPlazaSize, kAtomPlazaSize);
    flatAt(layout.planX, kPlazaY, kRowZ + kForecourtZ, kPlanForecourtWidth, kForecourtDepth);
    flatAt(layout.cafeX, kPlazaY, kRowZ + kForecourtZ, kCafeTerraceWidth, kForecourtDepth);
    // Museum forecourt, in front of its steps.
    flatAt(layout.museumX, kPlazaY,
           layout.museumZ + kMuseumHalfD + 3.0f, 14.0f, 6.0f);
}

// One tree geometry, many placements (data in kTrees).
void drawTrees(const Layout& layout) {
    for (const TreeSpec& t : kTrees) {
        glPushMatrix();
        glTranslatef(t.fx * layout.halfW, 0.0f, t.fz * layout.halfD);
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

void addTreeColliders(Context& ctx, const Layout& layout) {
    for (const TreeSpec& t : kTrees) {
        const float x = t.fx * layout.halfW;
        const float z = t.fz * layout.halfD;
        ctx.addCollider({x - 0.3f, 0.0f, z - 0.3f}, {x + 0.3f, 3.0f, z + 0.3f});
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
