// Ground, paths, plazas, trees and benches (plot level).

#include "Grounds.h"
#include "Helpers.h"

namespace team02 {

namespace {

// A flattened leaf cluster at the current origin. It is the last node of the
// tree hierarchy, so its non-uniform scale distorts nothing else.
void leafCluster(float radius, float squash, const Rgb& green) {
    glColor3f(green.r, green.g, green.b);
    glPushMatrix();
    glScalef(1.0f, squash, 1.0f);
    shapes::sphere(radius, 5, 3);
    glPopMatrix();
}

// One main branch with its twig. Frame: the trunk. Hierarchy:
//   trunk -> branch  T(0, h, 0) * Ry(yaw) * Rz(tilt)   (grows along +y)
//         -> twig    T(0, at * length, 0) * Ry(yaw) * Rz(tilt)
//         -> leaf clusters at the ends of both.
void drawBranch(const BranchSpec& b, int index) {
    const Rgb& greenA = kLeafGreens[index % kLeafGreenCount];
    const Rgb& greenB = kLeafGreens[(index + 1) % kLeafGreenCount];

    glPushMatrix();
    glTranslatef(0.0f, b.height, 0.0f);
    glRotatef(b.yawDeg, 0.0f, 1.0f, 0.0f);
    glRotatef(b.tiltDeg, 0.0f, 0.0f, 1.0f);            // lean away from the trunk

    glColor3f(kBarkUpper.r, kBarkUpper.g, kBarkUpper.b);
    shapes::cylinder(b.radius, b.length, 6, false);

    // Cluster at the branch tip.
    glPushMatrix();
    glTranslatef(0.0f, b.length, 0.0f);
    leafCluster(kLeafClusterR, kLeafClusterSquash, greenA);
    glPopMatrix();

    // Twig, a little way out along the branch.
    glPushMatrix();
    glTranslatef(0.0f, kTwigAt * b.length, 0.0f);
    glRotatef(kTwigYawBaseDeg + kTwigYawStepDeg * index, 0.0f, 1.0f, 0.0f);
    glRotatef(kTwigTiltDeg, 0.0f, 0.0f, 1.0f);
    const float twigLen = kTwigLengthFrac * b.length;
    glColor3f(kBarkUpper.r, kBarkUpper.g, kBarkUpper.b);
    shapes::cylinder(kTwigRadiusFrac * b.radius, twigLen, 6, false);
    glTranslatef(0.0f, twigLen, 0.0f);
    leafCluster(kLeafClusterR * kTwigClusterFrac, kLeafClusterSquash, greenB);
    glPopMatrix();

    glPopMatrix();
}

// Tree: origin on the ground. Root flare, straight trunk and a tapering upper
// trunk, five branches (data in kTreeBranches) with twigs and leaf clusters, and a
// core and top cluster that fill the crown.
void drawTree() {
    glColor3f(kBarkLower.r, kBarkLower.g, kBarkLower.b);
    shapes::cone(kTreeFlareR, kTreeFlareH, kTreeTrunkSlices, false);        // root flare
    shapes::cylinder(kTreeTrunkR, kTreeTrunkH, kTreeTrunkSlices, false);

    glPushMatrix();
    glTranslatef(0.0f, kTreeTrunkH, 0.0f);
    glColor3f(kBarkUpper.r, kBarkUpper.g, kBarkUpper.b);
    shapes::cone(kTreeTrunkR, kTreeUpperTrunkH, kTreeTrunkSlices, false);   // tapers to a tip
    glPopMatrix();

    for (int i = 0; i < kTreeBranchCount; ++i) {
        drawBranch(kTreeBranches[i], i);
    }

    // Crown filler: a core and a top cluster, taller than wide.
    glPushMatrix();
    glTranslatef(0.0f, kCrownCoreY, 0.0f);
    leafCluster(kCrownCoreR, kCrownStretch, kLeafGreens[2]);
    glPopMatrix();
    glPushMatrix();
    glTranslatef(0.0f, kCrownTopY, 0.0f);
    leafCluster(kCrownTopR, kCrownStretch, kLeafGreens[1]);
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
    if (z1 - z0 < kKerbMinLen) return;
    glColor3f(0.88f, 0.87f, 0.84f);
    boxAt(x, kPathY + 0.5f * kKerbH, 0.5f * (z0 + z1), kKerbW, kKerbH, z1 - z0);
}
void kerbAlongX(float z, float x0, float x1) {
    if (x1 - x0 < kKerbMinLen) return;
    glColor3f(0.88f, 0.87f, 0.84f);
    boxAt(0.5f * (x0 + x1), kPathY + 0.5f * kKerbH, z, x1 - x0, kKerbH, kKerbW);
}

// A stretch of z that must stay free of kerb (a junction or a plaza).
struct Gap {
    float z0, z1;
};

// Kerb along z from z0 to z1 at x, leaving out every gap.
void kerbWithGaps(float x, float z0, float z1, std::vector<Gap> gaps) {
    std::sort(gaps.begin(), gaps.end(), [](const Gap& a, const Gap& b) { return a.z0 < b.z0; });
    float start = z0;
    for (const Gap& g : gaps) {
        kerbAlongZ(x, start, std::min(g.z0, z1));
        start = std::max(start, g.z1);
    }
    kerbAlongZ(x, start, z1);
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

    // Main walkway from the gate to the physics department, and the two side paths.
    glColor3f(0.72f, 0.70f, 0.66f);
    flatAt(0.0f, kPathY, 0.5f * (layout.wingFrontZ + halfD), kWalkWidth, halfD - layout.wingFrontZ);
    const std::vector<PathSpec> paths = makePaths(layout);
    for (const PathSpec& p : paths) {
        flatAt(0.5f * (p.x0 + p.x1), kPathY, p.z, p.x1 - p.x0, kBranchWalkWidth);
    }

    // Plazas: gate, museum, one before each small door, and the twin gardens.
    glColor3f(0.80f, 0.78f, 0.73f);
    const float forecourtEnd = layout.wingFrontZ + kMuseumForecourtD;
    flatAt(0.0f, kPlazaY, halfD - 0.5f * kGatePlazaDepth, kGatePlazaWidth, kGatePlazaDepth);
    flatAt(0.0f, kPlazaY, layout.wingFrontZ + 0.5f * kMuseumForecourtD,
           kMuseumForecourtW, kMuseumForecourtD);
    const float doorZ0 = layout.cafeZ + kCafeHalfD;
    const float doorZ1 = layout.pathZ - 0.5f * kBranchWalkWidth;
    for (float x : {layout.planX, layout.cafeX}) {
        flatAt(x, kPlazaY, 0.5f * (doorZ0 + doorZ1), kDoorPlazaW, doorZ1 - doorZ0);
    }
    flatAt(layout.atomX, kPlazaY, layout.atomZ, kGardenPlazaSize, kGardenPlazaSize);
    flatAt(layout.treeX, kPlazaY, layout.treeZ, kGardenPlazaSize, kGardenPlazaSize);

    // Kerbs: the same on both sides of the walkway, open at the side paths.
    const float gap = kKerbGapZ;
    const std::vector<Gap> gaps = {{layout.pathZ - 0.5f * kBranchWalkWidth - gap,
                                    layout.pathZ + 0.5f * kBranchWalkWidth + gap}};
    for (int side = -1; side <= 1; side += 2) {
        kerbWithGaps(side * 0.5f * kWalkWidth, forecourtEnd + gap,
                     halfD - kGatePlazaDepth - gap, gaps);
    }
    for (const PathSpec& p : paths) {
        for (int side = -1; side <= 1; side += 2) {
            kerbAlongX(p.z + side * 0.5f * kBranchWalkWidth, p.x0 + gap, p.x1 - gap);
        }
    }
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
    for (const TreeSpec& t : trees) {
        const float c = kTreeColliderHalf * t.scale;           // the trunk grows with the tree
        ctx.addCollider({t.x - c, 0.0f, t.z - c}, {t.x + c, kTreeColliderH * t.scale, t.z + c});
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
