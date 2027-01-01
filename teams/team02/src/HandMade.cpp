// Hand-made shapes, modelled vertex by vertex (no shapes:: call).

#include "HandMade.h"
#include "Helpers.h"

namespace team02 {

namespace {

// HAND-MADE SHAPE 2: hemispherical dome shell (24 x 6 quads).
// Points come from rotating a quarter-circle profile about y.
struct DomePoint {
    float x, y, z;
};

// Ring 0 is the apex, ring == kDomeRings is the base.
DomePoint domePoint(float radius, int ring, int seg) {
    const float phi   = 0.5f * kPi * static_cast<float>(ring) / kDomeRings;
    const float theta = 2.0f * kPi * static_cast<float>(seg) / kDomeSegments;
    return {radius * std::sin(phi) * std::cos(theta),
            radius * std::cos(phi),
            radius * std::sin(phi) * std::sin(theta)};
}

}  // namespace

// HAND-MADE SHAPE 1: wedge (right triangular prism, 5 faces).
// Unit size, centred on x/z, base at y = 0, sloping down towards +z.
void drawWedge() {
    // Bottom corners a b c d, top-back edge e f.
    const float a[3] = {-0.5f, 0.0f, -0.5f};
    const float b[3] = { 0.5f, 0.0f, -0.5f};
    const float c[3] = { 0.5f, 0.0f,  0.5f};
    const float d[3] = {-0.5f, 0.0f,  0.5f};
    const float e[3] = {-0.5f, 1.0f, -0.5f};
    const float f[3] = { 0.5f, 1.0f, -0.5f};

    glBegin(GL_QUADS);
    // Bottom (faces down).
    glNormal3f(0.0f, -1.0f, 0.0f);
    glVertex3fv(a); glVertex3fv(b); glVertex3fv(c); glVertex3fv(d);
    // Back (faces -z).
    glNormal3f(0.0f, 0.0f, -1.0f);
    glVertex3fv(a); glVertex3fv(e); glVertex3fv(f); glVertex3fv(b);
    // Slope (faces up and +z).
    glNormal3f(0.0f, 0.7071f, 0.7071f);
    glVertex3fv(e); glVertex3fv(d); glVertex3fv(c); glVertex3fv(f);
    glEnd();

    glBegin(GL_TRIANGLES);
    // Right side (faces +x).
    glNormal3f(1.0f, 0.0f, 0.0f);
    glVertex3fv(b); glVertex3fv(f); glVertex3fv(c);
    // Left side (faces -x).
    glNormal3f(-1.0f, 0.0f, 0.0f);
    glVertex3fv(a); glVertex3fv(d); glVertex3fv(e);
    glEnd();
}

// Base at y = 0, apex at y = radius. The outer shell has a chequer of silver
// panels and a few blue glass bands; the inner shell is a dark screen.
void drawDomeShell(float radius, bool facesInward) {
    const float normalSign = facesInward ? -1.0f : 1.0f;

    glBegin(GL_QUADS);
    for (int ring = 0; ring < kDomeRings; ++ring) {
        for (int seg = 0; seg < kDomeSegments; ++seg) {
            const DomePoint a = domePoint(radius, ring,     seg);
            const DomePoint b = domePoint(radius, ring + 1, seg);
            const DomePoint c = domePoint(radius, ring + 1, seg + 1);
            const DomePoint d = domePoint(radius, ring,     seg + 1);

            // Counter-clockwise as seen from the visible side.
            const DomePoint outer[4] = {a, d, c, b};
            const DomePoint inner[4] = {a, b, c, d};
            const DomePoint* quad = facesInward ? inner : outer;

            if (facesInward) {
                glColor3f(0.03f, 0.05f, 0.12f);
            } else if (seg % kGlassEvery == 0) {
                glColor3f(0.08f, 0.26f, 0.52f);
            } else if ((ring + seg) % 2 == 0) {
                glColor3f(0.84f, 0.88f, 0.92f);
            } else {
                glColor3f(0.76f, 0.80f, 0.85f);
            }

            for (int i = 0; i < 4; ++i) {
                glNormal3f(normalSign * quad[i].x / radius,
                           normalSign * quad[i].y / radius,
                           normalSign * quad[i].z / radius);
                glVertex3f(quad[i].x, quad[i].y, quad[i].z);
            }
        }
    }
    glEnd();
}

// HAND-MADE SHAPE 3: hexagonal crystal, 18 faces (6 side quads, 6 point
// triangles, 6 base triangles). Base centre at the origin, radius 0.5, side
// height 0.7, point at y = 1.0. Scale it to get tall or squat crystals.
void drawCrystal() {
    const float radius = 0.5f;
    const float sideH  = 0.7f;
    const float tipH   = 1.0f;

    float px[7];
    float pz[7];
    for (int k = 0; k <= 6; ++k) {
        const float a = k * 60.0f * kDegToRad;
        px[k] = radius * std::cos(a);
        pz[k] = radius * std::sin(a);
    }

    glBegin(GL_QUADS);
    for (int k = 0; k < 6; ++k) {
        const float mid = (k + 0.5f) * 60.0f * kDegToRad;
        glNormal3f(std::cos(mid), 0.0f, std::sin(mid));
        glVertex3f(px[k],     0.0f,  pz[k]);
        glVertex3f(px[k],     sideH, pz[k]);
        glVertex3f(px[k + 1], sideH, pz[k + 1]);
        glVertex3f(px[k + 1], 0.0f,  pz[k + 1]);
    }
    glEnd();

    glBegin(GL_TRIANGLES);
    for (int k = 0; k < 6; ++k) {                       // pointed top
        const float mid = (k + 0.5f) * 60.0f * kDegToRad;
        glNormal3f(0.57f * std::cos(mid), 0.82f, 0.57f * std::sin(mid));
        glVertex3f(px[k],     sideH, pz[k]);
        glVertex3f(0.0f,      tipH,  0.0f);
        glVertex3f(px[k + 1], sideH, pz[k + 1]);
    }
    glNormal3f(0.0f, -1.0f, 0.0f);                      // flat base
    for (int k = 0; k < 6; ++k) {
        glVertex3f(0.0f,      0.0f, 0.0f);
        glVertex3f(px[k],     0.0f, pz[k]);
        glVertex3f(px[k + 1], 0.0f, pz[k + 1]);
    }
    glEnd();
}

// HAND-MADE SHAPE 4: fan-shaped stair tread (6 faces). Top face at y = 0,
// the slab hangs below it. Spans angle 0..spanDeg around the y axis
// (x = r cos a, z = r sin a), between innerR and outerR.
void drawTread(float innerR, float outerR, float spanDeg, float thickness) {
    const float a1 = spanDeg * kDegToRad;
    const float c1 = std::cos(a1);
    const float s1 = std::sin(a1);
    const float mid = 0.5f * a1;
    const float top = 0.0f;
    const float bot = -thickness;

    glBegin(GL_QUADS);
    // Top (faces up).
    glNormal3f(0.0f, 1.0f, 0.0f);
    glVertex3f(innerR, top, 0.0f);
    glVertex3f(innerR * c1, top, innerR * s1);
    glVertex3f(outerR * c1, top, outerR * s1);
    glVertex3f(outerR, top, 0.0f);
    // Bottom (faces down).
    glNormal3f(0.0f, -1.0f, 0.0f);
    glVertex3f(innerR, bot, 0.0f);
    glVertex3f(outerR, bot, 0.0f);
    glVertex3f(outerR * c1, bot, outerR * s1);
    glVertex3f(innerR * c1, bot, innerR * s1);
    // Outer rim.
    glNormal3f(std::cos(mid), 0.0f, std::sin(mid));
    glVertex3f(outerR, bot, 0.0f);
    glVertex3f(outerR, top, 0.0f);
    glVertex3f(outerR * c1, top, outerR * s1);
    glVertex3f(outerR * c1, bot, outerR * s1);
    // Inner rim.
    glNormal3f(-std::cos(mid), 0.0f, -std::sin(mid));
    glVertex3f(innerR, bot, 0.0f);
    glVertex3f(innerR * c1, bot, innerR * s1);
    glVertex3f(innerR * c1, top, innerR * s1);
    glVertex3f(innerR, top, 0.0f);
    // Start side.
    glNormal3f(0.0f, 0.0f, -1.0f);
    glVertex3f(innerR, bot, 0.0f);
    glVertex3f(innerR, top, 0.0f);
    glVertex3f(outerR, top, 0.0f);
    glVertex3f(outerR, bot, 0.0f);
    // End side.
    glNormal3f(-s1, 0.0f, c1);
    glVertex3f(innerR * c1, bot, innerR * s1);
    glVertex3f(outerR * c1, bot, outerR * s1);
    glVertex3f(outerR * c1, top, outerR * s1);
    glVertex3f(innerR * c1, top, innerR * s1);
    glEnd();
}

// HAND-MADE SHAPE 5: a long pointed leaf, 6 triangles. It starts at the origin,
// grows towards +x, rises and then droops. Visible from both sides.
void drawLeaf(float length, float width) {
    const float xs[4] = {0.0f, 0.33f, 0.70f, 1.0f};
    const float ys[4] = {0.0f, 0.19f, 0.15f, -0.08f};
    const float ws[4] = {0.05f, 0.50f, 0.40f, 0.02f};
    glNormal3f(0.0f, 1.0f, 0.0f);
    glBegin(GL_TRIANGLE_STRIP);
    for (int i = 0; i < 4; ++i) {
        glVertex3f(xs[i] * length, ys[i] * length, -ws[i] * width);
        glVertex3f(xs[i] * length, ys[i] * length,  ws[i] * width);
    }
    glEnd();
}

// HAND-MADE SHAPE 6: half-cylinder vault along x, with half-disc end walls.
// Origin: middle of the eave plane.
void drawVaultGlass(float halfLength, float radius) {
    glBegin(GL_QUADS);
    for (int k = 0; k < kVaultSegments; ++k) {
        const float a0 = kPi * k / kVaultSegments;
        const float a1 = kPi * (k + 1) / kVaultSegments;
        const float mid = 0.5f * (a0 + a1);
        glNormal3f(0.0f, std::sin(mid), std::cos(mid));
        glVertex3f(-halfLength, radius * std::sin(a0), radius * std::cos(a0));
        glVertex3f( halfLength, radius * std::sin(a0), radius * std::cos(a0));
        glVertex3f( halfLength, radius * std::sin(a1), radius * std::cos(a1));
        glVertex3f(-halfLength, radius * std::sin(a1), radius * std::cos(a1));
    }
    glEnd();
    for (int side = -1; side <= 1; side += 2) {
        glNormal3f(static_cast<float>(side), 0.0f, 0.0f);
        glBegin(GL_TRIANGLE_FAN);
        glVertex3f(side * halfLength, 0.0f, 0.0f);
        for (int k = 0; k <= kVaultSegments; ++k) {
            const float a = kPi * (side > 0 ? k : kVaultSegments - k) / kVaultSegments;
            glVertex3f(side * halfLength, radius * std::sin(a), radius * std::cos(a));
        }
        glEnd();
    }
}

// HAND-MADE SHAPE 7: butterfly wing (see HandMade.h).
// Outline in units of the wing length, as (x forward, z outwards). It is
// convex, so a fan from the hinge covers it. Listed anticlockwise in (x, z),
// which seen from above (+y) is clockwise: the listed order faces down.
namespace {

constexpr int kWingPoints = 7;
constexpr float kWingOutline[kWingPoints][2] = {
    { 0.00f, 0.00f},   // hinge
    { 0.55f, 0.15f},   // leading edge of the forewing
    { 0.70f, 0.70f},   // forewing tip
    { 0.15f, 1.00f},   // outer edge
    {-0.30f, 0.90f},   // hindwing tip
    {-0.55f, 0.45f},   // hindwing tail
    {-0.25f, 0.10f},   // back edge
};
constexpr float kWingSpotCentre[2] = {0.12f, 0.50f};
constexpr float kWingSpotScale = 0.45f;
constexpr float kWingGap = 0.002f;          // m, between top and bottom faces

// One face of the fan. up = the face that looks at +y. Heights differ by a few
// millimetres so top and bottom never fight for the same pixels.
void wingFace(float length, float side, bool up, float lift, float scale, const float c[2]) {
    glNormal3f(0.0f, up ? 1.0f : -1.0f, 0.0f);
    // Listed order faces down for the right wing; mirroring (side < 0) flips it.
    const bool listed = (!up) == (side > 0.0f);
    glBegin(GL_TRIANGLE_FAN);
    for (int k = 0; k < kWingPoints; ++k) {
        // The hinge stays first; the rest run forwards or backwards.
        const int idx = (k == 0 || listed) ? k : kWingPoints - k;
        const float x = c[0] + (kWingOutline[idx][0] - c[0]) * scale;
        const float z = c[1] + (kWingOutline[idx][1] - c[1]) * scale;
        glVertex3f(x * length, (up ? lift : -lift), side * z * length);
    }
    glEnd();
}

}  // namespace

void drawButterflyWing(float length, float side, const Rgb& wing, const Rgb& spot) {
    const float hinge[2] = {0.0f, 0.0f};      // the main outline scales about the hinge, by 1
    glColor3f(wing.r, wing.g, wing.b);
    wingFace(length, side, true,  kWingGap, 1.0f, hinge);
    wingFace(length, side, false, kWingGap, 1.0f, hinge);
    glColor3f(spot.r, spot.g, spot.b);
    wingFace(length, side, true,  3.0f * kWingGap, kWingSpotScale, kWingSpotCentre);
    wingFace(length, side, false, 3.0f * kWingGap, kWingSpotScale, kWingSpotCentre);
}

}  // namespace team02
