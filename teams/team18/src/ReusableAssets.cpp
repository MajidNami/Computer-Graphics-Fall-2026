#include "ReusableAssets.h"

#include <citylab/CityLab.h>

namespace team18 {
namespace {

using namespace citylab;

void drawBoxAt(float x, float yBase, float z, float w, float h, float d) {
    glPushMatrix();
    glTranslatef(x, yBase + h * 0.5f, z);
    shapes::box(w, h, d);
    glPopMatrix();
}

void drawBusWheelAssembly(float x, float y, float z, bool leftSide) {
    // Hierarchy: Bus -> WheelAssembly -> Tire & Rim & Hub
    glPushMatrix();
    glTranslatef(x, y, z);
    glRotatef(leftSide ? -90.0f : 90.0f, 0.0f, 1.0f, 0.0f);

    // Tire (torus in XZ plane rotated into YZ plane)
    glPushMatrix();
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    setColor(kSteelDark);
    shapes::torus(0.36f, 0.14f, 14, 8);
    glPopMatrix();

    // Inner wheel rim & hub cap (centred inside the tire)
    glPushMatrix();
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    glTranslatef(0.0f, -0.12f, 0.0f);
    setColor(kConcreteLight);
    shapes::cylinder(0.24f, 0.24f, 12, true);
    glTranslatef(0.0f, 0.22f, 0.0f);
    setColor(kConcreteMid);
    shapes::cylinder(0.10f, 0.06f, 10, true);
    glPopMatrix();

    glPopMatrix();
}

void drawBusPassengerDoorLeaf(const Rgb& stripeColor) {
    // Defined in Passenger Door Hinge local space:
    // hinge axis at (0, y, 0), closed door blade spans z in [-1.12, 0.0], y in [0.0, 2.08].
    setColor(kSteelDark);
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 0.0f);
    shapes::cylinder(0.045f, 2.08f, 10, true);  // vertical hinge post
    glPopMatrix();

    // Door frame stiles and rails
    drawBoxAt(0.0f, 0.0f, -0.56f, 0.07f, 0.08f, 1.12f);     // bottom rail
    drawBoxAt(0.0f, 2.00f, -0.56f, 0.07f, 0.08f, 1.12f);    // top rail
    drawBoxAt(0.0f, 0.08f, -1.08f, 0.07f, 1.92f, 0.08f);    // latch stile
    drawBoxAt(0.0f, 0.80f, -0.56f, 0.07f, 0.08f, 1.04f);    // mid transom bar

    // Lower painted door skirt matching bus livery
    setColor(stripeColor);
    drawBoxAt(0.0f, 0.08f, -0.54f, 0.055f, 0.72f, 1.00f);

    // Upper door window glass
    setColor(kGlassTint);
    drawBoxAt(0.0f, 0.88f, -0.54f, 0.045f, 1.12f, 1.00f);

    // Exterior orange grab bar on outer (-x) face
    setColor(kTransitOrange);
    drawBoxAt(-0.055f, 0.90f, -0.94f, 0.03f, 0.55f, 0.04f);
}

void drawBoardingRampThreshold() {
    // Stage-1 threshold deck attached inside Door Hinge space (x in [0.10, 0.82], z in [-1.06, -0.04]).
    // When doorAngleDeg == 0, sits inside bus stepwell; at 90 deg, bridges doorway outward along -x.
    setColor(kSteelDark);
    drawBoxAt(0.46f, -0.05f, -0.55f, 0.72f, 0.05f, 1.02f);
}

void drawTelescopicBoardingRampLeaf() {
    // Stage-2 telescopic ramp leaf in Boarding Ramp Pivot frame:
    // spans x in [-0.34, +0.34], y in [-0.045, 0.0], z in [-1.04, 0.0].
    setColor(kConcreteMid);
    drawBoxAt(0.0f, -0.045f, -0.52f, 0.68f, 0.045f, 1.04f);

    // Left and right safety side curbs
    setColor(kTransitOrange);
    drawBoxAt(-0.32f, 0.0f, -0.52f, 0.04f, 0.045f, 1.04f);
    drawBoxAt(0.32f, 0.0f, -0.52f, 0.04f, 0.045f, 1.04f);

    // High-visibility yellow tactile lip at outer boarding edge
    setColor(kMarkingYellow);
    drawBoxAt(0.0f, 0.0f, -0.98f, 0.60f, 0.015f, 0.12f);
}

}  // namespace

void drawPlatformColumn(float radialScale) {
    // 1. Concrete footing plinth (non-uniformly scaled at leaf)
    setColor(kConcreteMid);
    glPushMatrix();
    glScalef(radialScale, 1.0f, radialScale);
    drawBoxAt(0.0f, 0.0f, 0.0f, 0.90f, 0.45f, 0.90f);
    glPopMatrix();

    // 2. Main vertical steel column shaft
    setColor(kSteelDark);
    glPushMatrix();
    glTranslatef(0.0f, 0.45f, 0.0f);
    glScalef(radialScale, 1.0f, radialScale);
    shapes::cylinder(0.22f, 2.75f, 12, true);
    glPopMatrix();

    // 3. Decorative collar ring
    setColor(kTransitOrange);
    glPushMatrix();
    glTranslatef(0.0f, 3.15f, 0.0f);
    glScalef(radialScale, 1.0f, radialScale);
    shapes::cylinder(0.28f, 0.20f, 12, true);
    glPopMatrix();

    // 4 & 5. Two angled Y-struts reaching front (-z / +z) to support the canopy
    setColor(kSteelDark);
    for (const float dir : {-1.0f, 1.0f}) {
        glPushMatrix();
        glTranslatef(0.0f, 3.25f, 0.0f);
        glRotatef(dir * 38.0f, 1.0f, 0.0f, 0.0f);  // non-Y axis rotation
        shapes::cylinder(0.12f, 1.85f, 10, true);
        glPopMatrix();
    }

    // 6. Top spreader beam linking the two strut tips
    setColor(kConcreteLight);
    drawBoxAt(0.0f, 4.48f, 0.0f, 0.45f * radialScale, 0.14f, 2.8f);
}

void drawTransitLamp() {
    // 1. Hexagonal/octagonal concrete base plinth
    setColor(kConcreteMid);
    shapes::cylinder(0.26f, 0.45f, 8, true);

    // 2. Main steel mast
    setColor(kSteelDark);
    glPushMatrix();
    glTranslatef(0.0f, 0.45f, 0.0f);
    shapes::cylinder(0.09f, 4.55f, 10, true);
    glPopMatrix();

    // 3. Cantilever bracket arm reaching toward +z (non-Y rotation)
    glPushMatrix();
    glTranslatef(0.0f, 4.95f, 0.0f);
    glRotatef(75.0f, 1.0f, 0.0f, 0.0f);
    shapes::cylinder(0.06f, 1.35f, 8, true);
    glPopMatrix();

    // 4. Luminaire housing hood
    setColor(kTransitBlue);
    drawBoxAt(0.0f, 5.26f, 1.35f, 0.46f, 0.14f, 0.85f);

    // 5. Light diffuser lens
    setColor(kLampGlow);
    drawBoxAt(0.0f, 5.19f, 1.35f, 0.36f, 0.07f, 0.70f);
}

void drawStylizedTree() {
    // 1. Square raised planter curb
    setColor(kConcreteLight);
    drawBoxAt(0.0f, 0.0f, 0.0f, 2.2f, 0.30f, 2.2f);

    // 2. Soil bed
    setColor(kTrunkBrown);
    drawBoxAt(0.0f, 0.30f, 0.0f, 1.9f, 0.06f, 1.9f);

    // 3. Trunk
    setColor(kTrunkBrown);
    glPushMatrix();
    glTranslatef(0.0f, 0.35f, 0.0f);
    shapes::cylinder(0.20f, 2.15f, 10, true);
    glPopMatrix();

    // 4, 5, 6. Three layered foliage clusters (non-uniform scales on leaf nodes)
    setColor(kLeafGreenA);
    glPushMatrix();
    glTranslatef(0.0f, 3.05f, 0.0f);
    glScalef(1.55f, 1.10f, 1.45f);
    shapes::sphere(1.0f, 10, 6);
    glPopMatrix();

    setColor(kLeafGreenB);
    glPushMatrix();
    glTranslatef(0.55f, 3.60f, 0.35f);
    glScalef(1.05f, 0.90f, 1.05f);
    shapes::sphere(0.95f, 10, 6);
    glPopMatrix();

    setColor(kLeafGreenA);
    glPushMatrix();
    glTranslatef(-0.45f, 4.05f, -0.25f);
    glScalef(0.95f, 1.10f, 0.90f);
    shapes::sphere(0.85f, 10, 6);
    glPopMatrix();
}

void drawWaitingBenchUnit() {
    // 1 & 2. Two concrete leg pedestals
    setColor(kConcreteMid);
    drawBoxAt(-0.85f, 0.0f, 0.0f, 0.18f, 0.42f, 0.56f);
    drawBoxAt(0.85f, 0.0f, 0.0f, 0.18f, 0.42f, 0.56f);

    // 3, 4, 5. Three wooden seat slats
    setColor(kWoodWarm);
    for (int i = 0; i < 3; ++i) {
        const float z = -0.16f + 0.16f * static_cast<float>(i);
        drawBoxAt(0.0f, 0.42f, z, 2.10f, 0.06f, 0.12f);
    }

    // 6. Angled backrest (non-Y rotation)
    glPushMatrix();
    glTranslatef(0.0f, 0.72f, -0.25f);
    glRotatef(-14.0f, 1.0f, 0.0f, 0.0f);
    shapes::box(2.10f, 0.38f, 0.06f);
    glPopMatrix();

    // 7. Central metal armrest divider
    setColor(kSteelDark);
    drawBoxAt(0.0f, 0.48f, -0.02f, 0.06f, 0.22f, 0.48f);
}

void drawCoachBus(const BusPlacement& spec, const BusDoorAnim& doorAnim) {
    // Level 1 (Root): Bus Root Transform = T(spec.x, spec.y, spec.z) * Ry(spec.yawDeg).
    // Local +Z is forward (windshield/headlights), +Y is up, -X is curbside (passenger side).
    glPushMatrix();
    glTranslatef(spec.x, spec.y, spec.z);
    glRotatef(spec.yawDeg, 0.0f, 1.0f, 0.0f);

    // 1. Lower chassis skirt (y = 0.35 .. 1.30)
    setColor(spec.stripeColor);
    drawBoxAt(0.0f, 0.35f, 0.0f, 2.76f, 0.95f, 10.9f);

    // 2. Main passenger cabin (y = 1.30 .. 3.05)
    setColor(spec.bodyColor);
    drawBoxAt(0.0f, 1.30f, 0.0f, 2.78f, 1.75f, 10.95f);

    // 3. Roof crown cap
    setColor(kConcreteLight);
    drawBoxAt(0.0f, 3.05f, 0.0f, 2.55f, 0.14f, 10.4f);

    // 4 & 5. Two roof HVAC pods
    setColor(kConcreteMid);
    drawBoxAt(0.0f, 3.19f, -1.8f, 1.40f, 0.24f, 2.1f);
    drawBoxAt(0.0f, 3.19f, 2.0f, 1.40f, 0.24f, 2.1f);

    // 6 & 7. Front and rear bumpers
    setColor(kSteelDark);
    drawBoxAt(0.0f, 0.32f, 5.52f, 2.76f, 0.32f, 0.22f);
    drawBoxAt(0.0f, 0.32f, -5.52f, 2.76f, 0.32f, 0.22f);

    // 8. Front panoramic windshield & rear window
    setColor(kGlassTint);
    drawBoxAt(0.0f, 1.45f, 5.49f, 2.52f, 1.30f, 0.06f);
    drawBoxAt(0.0f, 1.65f, -5.49f, 2.30f, 0.95f, 0.06f);

    // 9..18. Side window bays: 5 on +x (driver side), 4 + shortened front-wheel bay on -x (door side)
    for (int i = 0; i < 5; ++i) {
        const float wz = -3.6f + 1.8f * static_cast<float>(i);
        drawBoxAt(1.40f, 1.55f, wz, 0.04f, 1.05f, 1.45f);
        if (i < 4) {
            drawBoxAt(-1.40f, 1.55f, wz, 0.04f, 1.05f, 1.45f);
        } else {
            drawBoxAt(-1.40f, 1.55f, 3.25f, 0.04f, 1.05f, 1.05f);
        }
    }

    // Recessed curbside passenger doorway frame & interior vestibule backing (z in [3.95, 5.15], x = -1.40)
    setColor(kSteelDark);
    drawBoxAt(-1.39f, 0.42f, 4.55f, 0.03f, 2.12f, 1.18f);  // dark vestibule backing
    drawBoxAt(-1.40f, 2.54f, 4.55f, 0.07f, 0.07f, 1.24f);  // doorway lintel
    drawBoxAt(-1.40f, 0.42f, 3.97f, 0.07f, 2.12f, 0.06f);  // rear jamb

    // 19 & 20. Front headlights (non-uniform scale on spheres)
    setColor(kLampGlow);
    for (const float hx : {-0.98f, 0.98f}) {
        glPushMatrix();
        glTranslatef(hx, 0.80f, 5.49f);
        glScalef(0.22f, 0.14f, 0.08f);
        shapes::sphere(1.0f, 8, 6);
        glPopMatrix();
    }

    // 21 & 22. Rear taillights
    setColor({0.88f, 0.18f, 0.16f});
    for (const float tx : {-0.98f, 0.98f}) {
        drawBoxAt(tx, 0.72f, -5.50f, 0.36f, 0.22f, 0.06f);
    }

    // 23..26. Four wheel assemblies (hierarchical sub-assemblies)
    drawBusWheelAssembly(-1.32f, 0.50f, 3.4f, true);
    drawBusWheelAssembly(1.32f, 0.50f, 3.4f, false);
    drawBusWheelAssembly(-1.32f, 0.50f, -3.3f, true);
    drawBusWheelAssembly(1.32f, 0.50f, -3.3f, false);

    // -----------------------------------------------------------------------
    // 4-Level Moving Hierarchical Passenger Door & Telescopic Boarding Ramp:
    //   Level 1: Bus Root                [T(spec.pos) * Ry(spec.yaw)]
    //   Level 2: Passenger Door Hinge    [T(-1.40, 0.46, 5.15) * Ry(doorAngleDeg)]
    //   Level 3: Door Leaf + Ramp Pivot  [T(0.46, -0.05, -0.04 - rampExtM) * Rx(-rampTiltDeg)]
    //   Level 4: Boarding Ramp Geometry
    //
    // OpenGL postmultiplies matrix calls, so calls appear top-down from Root
    // to Leaf: vertices are tilted by Rx, shifted outward by rampExtensionM,
    // swung around the front door hinge (-1.40, 0.46, 5.15) by Ry(doorAngleDeg),
    // and finally placed in plot space by the Bus Root transform.
    // -----------------------------------------------------------------------
    glPushMatrix();
    glTranslatef(-1.40f, 0.46f, 5.15f);
    glRotatef(doorAnim.doorAngleDeg, 0.0f, 1.0f, 0.0f);

    drawBusPassengerDoorLeaf(spec.stripeColor);
    drawBoardingRampThreshold();

    // Level 3 -> Level 4: Telescopic Boarding Ramp extending along hinge -Z (outward -X when open).
    glPushMatrix();
    glTranslatef(0.46f, -0.05f, -0.04f - doorAnim.rampExtensionM);
    glRotatef(-doorAnim.rampTiltDeg, 1.0f, 0.0f, 0.0f);
    drawTelescopicBoardingRampLeaf();
    glPopMatrix();

    glPopMatrix();  // end Passenger Door Hinge

    glPopMatrix();  // end Bus Root
}

void drawAllReusableAssets(bool includeBuses) {
    // 1. Platform columns (5 instances)
    for (const auto& col : kPlatformColumns) {
        glPushMatrix();
        glTranslatef(col.x, kPlatformDeckY, col.z);
        glRotatef(col.yawDeg, 0.0f, 1.0f, 0.0f);
        drawPlatformColumn(col.radialScale);
        glPopMatrix();
    }

    // 2. Transit lamps (6 instances)
    for (const auto& lamp : kTransitLamps) {
        glPushMatrix();
        glTranslatef(lamp.x, lamp.y, lamp.z);
        glRotatef(lamp.yawDeg, 0.0f, 1.0f, 0.0f);
        glScalef(lamp.heightScale, lamp.heightScale, lamp.heightScale);
        drawTransitLamp();
        glPopMatrix();
    }

    // 3. Stylized trees (6 instances)
    for (const auto& tree : kStylizedTrees) {
        glPushMatrix();
        glTranslatef(tree.x, tree.y, tree.z);
        glRotatef(tree.yawDeg, 0.0f, 1.0f, 0.0f);
        glScalef(tree.scaleX, tree.scaleY, tree.scaleZ);
        drawStylizedTree();
        glPopMatrix();
    }

    // 4. Waiting benches (5 instances)
    for (const auto& bench : kWaitingBenches) {
        glPushMatrix();
        glTranslatef(bench.x, bench.y, bench.z);
        glRotatef(bench.yawDeg, 0.0f, 1.0f, 0.0f);
        glScalef(bench.lengthScale, 1.0f, 1.0f);
        drawWaitingBenchUnit();
        glPopMatrix();
    }

    // 5. Static coach buses (when compiled into static display list)
    if (includeBuses) {
        for (const auto& bus : kStaticBuses) {
            drawCoachBus(bus);
        }
    }
}

void drawBranchRecursive(int depth, float length, float radius) {
    setColor(kTrunkBrown);
    shapes::cylinder(radius, length, 6, true);

    glPushMatrix();
    glTranslatef(0.0f, length, 0.0f);

    if (depth <= 1) {
        setColor(kLeafGreenA);
        glScalef(1.25f, 0.85f, 1.25f);
        shapes::sphere(length * 0.55f, 6, 4);
        glPopMatrix();
        return;
    }

    for (int i = 0; i < 3; ++i) {
        glPushMatrix();
        const float yawDeg = 120.0f * static_cast<float>(i) + 25.0f * static_cast<float>(depth);
        glRotatef(yawDeg, 0.0f, 1.0f, 0.0f);
        glRotatef(32.0f, 0.0f, 0.0f, 1.0f);
        drawBranchRecursive(depth - 1, length * 0.72f, radius * 0.66f);
        glPopMatrix();
    }
    glPopMatrix();
}

void drawRecursiveTree(int depth) {
    // Optional raised planter base
    setColor(kConcreteLight);
    drawBoxAt(0.0f, 0.0f, 0.0f, 1.8f, 0.25f, 1.8f);

    glPushMatrix();
    glTranslatef(0.0f, 0.25f, 0.0f);
    drawBranchRecursive(depth, 1.35f, 0.14f);
    glPopMatrix();
}

}  // namespace team18
