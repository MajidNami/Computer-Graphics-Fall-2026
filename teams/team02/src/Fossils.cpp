// Fossil hall of the museum: T. rex, ammonite and trilobite on plinths.

#include "Fossils.h"
#include "Helpers.h"
#include "HandMade.h"

namespace team02 {

namespace {

// Spine height and slope of the T. rex (hips at z = -0.5).
float rexSpineY(float z) {
    if (z < -0.5f) {
        const float d = -0.5f - z;
        return 2.3f - 0.09f * d * d;                // tail sinks
    }
    const float d = z + 0.5f;
    return 2.3f + 0.12f * d * d;                    // neck rises
}

float rexSpineSlope(float z) {
    return (z < -0.5f) ? 0.18f * (-0.5f - z) : 0.24f * (z + 0.5f);
}

// T. rex skeleton on a plinth. Origin on the floor, head towards +z.
void drawTRex() {
    glColor3f(0.24f, 0.22f, 0.20f);
    boxAt(0.0f, 0.15f, 0.0f, 2.0f * kRexPlinthHalfX, 0.3f, 2.0f * kRexPlinthHalfZ);

    glColor3f(0.90f, 0.87f, 0.76f);                 // bone

    // Spine: one vertebra shape, many placements along the curve.
    for (int i = 0; i < kRexVertebrae; ++i) {
        const float z = -4.0f + i * (6.6f / (kRexVertebrae - 1));
        const float w = (z < -0.5f) ? 0.34f - 0.24f * ((-0.5f - z) / 3.5f)
                                    : 0.34f - 0.14f * ((z + 0.5f) / 3.1f);
        glPushMatrix();
        glTranslatef(0.0f, rexSpineY(z), z);
        glRotatef(-std::atan(rexSpineSlope(z)) / kDegToRad, 1.0f, 0.0f, 0.0f);
        shapes::box(w, w, 0.32f);
        glPopMatrix();
    }

    // Rib cage: a bent rib on each side of seven vertebrae.
    for (int i = 0; i < kRexRibPairs; ++i) {
        const float z = -0.1f + i * 0.28f;
        const float len = 1.5f - 0.16f * std::fabs(i - 3.0f);
        for (int side = -1; side <= 1; side += 2) {
            glPushMatrix();
            glTranslatef(side * 0.12f, rexSpineY(z) - 0.05f, z);
            glRotatef(side * 30.0f, 0.0f, 0.0f, 1.0f);
            glTranslatef(0.0f, -len * 0.5f, 0.0f);
            shapes::box(0.06f, len, 0.07f);
            glTranslatef(0.0f, -len * 0.5f, 0.0f);   // lower, bent-in part
            glRotatef(side * -35.0f, 0.0f, 0.0f, 1.0f);
            glTranslatef(0.0f, -len * 0.3f, 0.0f);
            shapes::box(0.05f, len * 0.6f, 0.06f);
            glPopMatrix();
        }
    }

    // Hind legs: thigh, shin and foot, each in the frame of the one above.
    for (int side = -1; side <= 1; side += 2) {
        glPushMatrix();
        glTranslatef(side * 0.62f, 2.3f, -0.5f);
        shapes::sphere(0.2f, 6, 4);                  // hip
        glRotatef(-25.0f, 1.0f, 0.0f, 0.0f);
        glTranslatef(0.0f, -0.55f, 0.0f);
        shapes::box(0.26f, 1.1f, 0.30f);             // thigh
        glTranslatef(0.0f, -0.55f, 0.0f);
        shapes::sphere(0.16f, 6, 4);                 // knee
        glRotatef(55.0f, 1.0f, 0.0f, 0.0f);
        glTranslatef(0.0f, -0.575f, 0.0f);
        shapes::box(0.18f, 1.15f, 0.20f);            // shin
        glTranslatef(0.0f, -0.575f, 0.0f);
        glRotatef(-30.0f, 1.0f, 0.0f, 0.0f);         // foot lies flat again
        boxAt(0.0f, 0.05f, 0.3f, 0.30f, 0.10f, 0.80f);
        glPopMatrix();
    }

    // Tiny arms.
    for (int side = -1; side <= 1; side += 2) {
        glPushMatrix();
        glTranslatef(side * 0.30f, rexSpineY(1.5f) - 0.25f, 1.5f);
        glRotatef(-40.0f, 1.0f, 0.0f, 0.0f);
        glTranslatef(0.0f, -0.25f, 0.0f);
        shapes::box(0.07f, 0.5f, 0.07f);
        glPopMatrix();
    }

    // Skull: cranium, tapered snout (the wedge), lower jaw and teeth.
    glPushMatrix();
    glTranslatef(0.0f, 3.5f, 3.0f);
    glRotatef(12.0f, 1.0f, 0.0f, 0.0f);              // head nods down
    boxAt(0.0f, 0.1f, 0.0f, 0.55f, 0.6f, 0.9f);
    glPushMatrix();
    glTranslatef(0.0f, -0.28f, 0.45f);
    glScalef(0.45f, 0.5f, 0.95f);
    drawWedge();
    glPopMatrix();
    boxAt(0.0f, -0.38f, 0.4f, 0.32f, 0.12f, 1.0f);   // lower jaw
    glColor3f(0.98f, 0.97f, 0.92f);
    for (int j = 0; j < 5; ++j) {
        for (int side = -1; side <= 1; side += 2) {
            boxAt(side * 0.17f, -0.34f, 0.10f + j * 0.17f, 0.04f, 0.14f, 0.04f);
        }
    }
    glColor3f(0.08f, 0.07f, 0.06f);                   // eye sockets
    for (int side = -1; side <= 1; side += 2) {
        boxAt(side * 0.28f, 0.15f, 0.15f, 0.04f, 0.10f, 0.10f);
    }
    glPopMatrix();
}

// Giant ammonite standing on a plinth: a log spiral of box segments whose
// size doubles every turn. Origin on the floor; the shell faces +z.
void drawAmmonite() {
    glColor3f(0.24f, 0.22f, 0.20f);
    boxAt(0.0f, 0.25f, 0.0f, 2.0f * kAmmonitePlinthHalfX, 0.5f,
          2.0f * kAmmonitePlinthHalfZ);
    glColor3f(0.35f, 0.36f, 0.40f);                  // support rod behind the shell
    glPushMatrix();
    glTranslatef(0.0f, 0.5f, -0.35f);
    shapes::cylinder(0.07f, kAmmoniteCentreY - 0.5f, 8);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0.0f, kAmmoniteCentreY, 0.0f);
    for (int i = 0; i < kAmmoniteSegments; ++i) {
        const float theta = i * kAmmoniteStepDeg;
        const float r = kAmmoniteR0 * std::pow(2.0f, theta / 360.0f);
        const float tube = 0.52f * r + 0.05f;        // whorl grows with radius
        const float arc  = r * kAmmoniteStepDeg * kDegToRad * 1.25f;

        if (i % 2 == 0) glColor3f(0.78f, 0.62f, 0.38f);
        else            glColor3f(0.55f, 0.40f, 0.24f);

        glPushMatrix();
        glRotatef(theta, 0.0f, 0.0f, 1.0f);          // step round the spiral
        glTranslatef(r, 0.0f, 0.0f);
        glScalef(tube, arc, tube * 1.1f + (i % 2) * 0.012f); // radial, tangent, depth
        shapes::box(1.0f, 1.0f, 1.0f);
        glPopMatrix();
    }
    glPopMatrix();
}

// Trilobite: head shield, eleven thorax segments (axis + two pleura each),
// tail shield. Origin on the floor, head towards +z.
void drawTrilobite() {
    glColor3f(0.24f, 0.22f, 0.20f);
    boxAt(0.0f, 0.2f, 0.0f, 2.0f * kTrilobitePlinthHalfX, 0.4f,
          2.0f * kTrilobitePlinthHalfZ);
    const float base = 0.4f;

    glColor3f(0.45f, 0.40f, 0.34f);                  // head shield
    glPushMatrix();
    glTranslatef(0.0f, base + 0.1f, 1.3f);
    glScalef(1.15f, 0.38f, 0.9f);
    shapes::sphere(1.0f, 8, 5);
    glPopMatrix();

    glColor3f(0.52f, 0.46f, 0.38f);                  // central ridge
    glPushMatrix();
    glTranslatef(0.0f, base + 0.33f, 1.3f);
    glScalef(0.35f, 0.2f, 0.6f);
    shapes::sphere(1.0f, 8, 5);
    glPopMatrix();

    glColor3f(0.20f, 0.18f, 0.15f);                  // eyes
    for (int side = -1; side <= 1; side += 2) {
        glPushMatrix();
        glTranslatef(side * 0.45f, base + 0.35f, 1.45f);
        shapes::sphere(0.12f, 6, 4);
        glPopMatrix();
    }

    for (int i = 0; i < kTrilobiteSegments; ++i) {
        const float z = 0.7f - i * 0.17f;
        const float taper = 1.0f - 0.45f * i / (kTrilobiteSegments - 1);
        glColor3f(0.52f, 0.46f, 0.38f);
        boxAt(0.0f, base + 0.15f, z, 0.5f * taper, 0.3f, 0.16f);   // axis

        glColor3f(0.40f, 0.36f, 0.31f);
        const float len = 0.6f * taper;
        for (int side = -1; side <= 1; side += 2) {                // pleura
            glPushMatrix();
            glTranslatef(side * 0.25f * taper, base + 0.28f, z);
            glRotatef(-side * 25.0f, 0.0f, 0.0f, 1.0f);
            glTranslatef(side * len * 0.5f, 0.0f, 0.0f);
            shapes::box(len, 0.08f, 0.15f);
            glPopMatrix();
        }
    }

    glColor3f(0.45f, 0.40f, 0.34f);                  // tail shield
    glPushMatrix();
    glTranslatef(0.0f, base + 0.1f, -1.4f);
    glScalef(0.65f, 0.3f, 0.55f);
    shapes::sphere(1.0f, 8, 5);
    glPopMatrix();
}

// Slanted information plaque on a stem. Origin on the floor; reads from +z.
void drawPlaque() {
    glColor3f(0.40f, 0.42f, 0.48f);
    shapes::cylinder(0.04f, 0.9f, 6);
    glColor3f(0.92f, 0.90f, 0.82f);
    glPushMatrix();
    glTranslatef(0.0f, 0.95f, 0.0f);
    glRotatef(55.0f, 1.0f, 0.0f, 0.0f);              // tilt the board towards the reader
    shapes::box(0.7f, 0.04f, 0.45f);
    glPopMatrix();
}

}  // namespace

// Three fossils on plinths, each with a plaque in front of it.
void drawFossils() {
    glPushMatrix();
    glTranslatef(0.0f, kMuseumBase, 0.0f);

    glPushMatrix();
    glTranslatef(kRexPose.x, 0.0f, kRexPose.z);
    glRotatef(kRexPose.yawDeg, 0.0f, 1.0f, 0.0f);
    drawTRex();
    glTranslatef(0.0f, 0.0f, kRexPlinthHalfZ + 0.6f);
    drawPlaque();
    glPopMatrix();

    glPushMatrix();
    glTranslatef(kAmmonitePose.x, 0.0f, kAmmonitePose.z);
    glRotatef(kAmmonitePose.yawDeg, 0.0f, 1.0f, 0.0f);
    drawAmmonite();
    glTranslatef(0.0f, 0.0f, kAmmonitePlinthHalfZ + 0.6f);
    drawPlaque();
    glPopMatrix();

    glPushMatrix();
    glTranslatef(kTrilobitePose.x, 0.0f, kTrilobitePose.z);
    glRotatef(kTrilobitePose.yawDeg, 0.0f, 1.0f, 0.0f);
    drawTrilobite();
    glTranslatef(0.0f, 0.0f, kTrilobitePlinthHalfZ + 0.6f);
    drawPlaque();
    glPopMatrix();

    glPopMatrix();
}

}  // namespace team02
