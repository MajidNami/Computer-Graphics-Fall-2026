#include "waterfall/Waterfall.h"

#include <citylab/CityLab.h>
#include <algorithm>
#include <cmath>
#include <iterator>

namespace team16 {
namespace {

constexpr float PI = 3.14159265f;

// ---- Plunge pool (ellipse) ----
constexpr float POOL_RX = 3.6f;
constexpr float POOL_RZ = 3.0f;
constexpr int   POOL_SEGMENTS = 40;
constexpr int   POOL_RINGS = 6;
constexpr float POOL_Y = 0.06f;
constexpr float SHORE_Y = 0.03f;
constexpr float SHORE_INNER_SCALE = 0.95f;
constexpr float SHORE_OUTER_SCALE = 1.12f;

// ---- Cliff: lower block with a ledge, upper block behind it ----
constexpr float LOWER_WIDTH = 9.0f;
constexpr float LOWER_HEIGHT = 4.5f;
constexpr float LOWER_DEPTH = 5.0f;
constexpr float LOWER_FRONT_Z = -POOL_RZ;
constexpr float LOWER_CENTER_Z = LOWER_FRONT_Z - LOWER_DEPTH / 2.0f;

constexpr float UPPER_WIDTH = 6.4f;
constexpr float UPPER_HEIGHT = 5.5f;
constexpr float UPPER_DEPTH = 2.6f;
constexpr float LEDGE_DEPTH = 2.4f;
constexpr float UPPER_FRONT_Z = LOWER_FRONT_Z - LEDGE_DEPTH;
constexpr float UPPER_CENTER_Z = UPPER_FRONT_Z - UPPER_DEPTH / 2.0f;
constexpr float UPPER_TOP_Y = LOWER_HEIGHT + UPPER_HEIGHT;

// ---- Water sheets ----
constexpr float UPPER_FALL_WIDTH = 2.6f;
constexpr float LOWER_FALL_WIDTH = 4.0f;
constexpr float UPPER_FALL_OUTWARD = 0.34f;   // z = lip + k * sqrt(drop)
constexpr float LOWER_FALL_OUTWARD = 0.45f;
constexpr float SURFACE_LIFT = 0.04f;
constexpr int   FALL_SEGMENTS = 10;
constexpr float PLUNGE_Z = LOWER_FRONT_Z
    + LOWER_FALL_OUTWARD * 2.1213203f;        // sqrt(LOWER_HEIGHT)

// ---- Stream ----
constexpr float STREAM_START_HALF_WIDTH = 1.3f;   // 2.6 m wide at the pool
constexpr float STREAM_END_HALF_WIDTH = 1.8f;     // 3.6 m wide at the lake
constexpr float STREAM_BOW = 1.0f;                // slight sideways curve, metres
constexpr int   STREAM_COLUMNS = 6;               // water mesh across the width
constexpr float STREAM_START_Y = 0.045f;          // just under the pool surface
constexpr float STREAM_END_Y = 0.16f;             // meets the lake's shore ramp
constexpr float STREAM_OUTLET_X = -0.8f;          // pool frame
constexpr float STREAM_OUTLET_Z = 2.4f;
constexpr int   STREAM_SAMPLES_PER_SEGMENT = 40;
constexpr float STREAM_ROCK_SPACING = 1.5f;

// ---- Animation (real units: metres, seconds) ----
constexpr float WAVE_OMEGA = 1.0f;            // rad/s; wave n runs at n * omega
constexpr float RIPPLE_RATE = 0.45f;          // ripple cycles per second
constexpr int   RIPPLE_COUNT = 3;
constexpr float MAX_DT = 0.05f;

// ---- Water surface waves (same recipe as the lake: a few sine waves) ----
struct Wave {
    float amplitude;   // metres
    float ku, kv;      // wave numbers (rad/m) along the two surface axes
    int   n;           // frequency multiplier, keeps the loop seamless
};
// Stream: u = distance along the flow, v = distance across it.
constexpr Wave STREAM_WAVES[3] = {
    {0.018f, 2.4f, 1.3f, 3}, {0.012f, 4.2f, -1.6f, 4}, {0.006f, 6.5f, 5.2f, 6}};
// Pool: u = x, v = z. Slower and calmer.
constexpr Wave POOL_WAVES[3] = {
    {0.012f, 2.4f, 1.3f, 1}, {0.009f, -1.6f, 4.5f, 2}, {0.005f, 7.5f, 5.2f, 1}};

// Falling sheets: u = drop below the lip, v = distance across the sheet.
// Waves run down the sheet at ~5 m/s (n / ku).
constexpr Wave FALL_WAVES[3] = {
    {0.030f, 1.2f, 2.0f, 6}, {0.020f, 2.6f, -3.1f, 13}, {0.010f, 5.0f, 6.0f, 25}};

// ---- Curved cliff (a smooth height field, built from two tiers) ----
constexpr float CLIFF_X_HALF = 4.8f;
constexpr float CLIFF_Z_MIN = -9.6f;
constexpr float CLIFF_Z_MAX = -1.2f;
constexpr float CLIFF_STEP = 0.20f;  // smoother mesh

constexpr float CLIFF_BACK_FLAT_Z = -8.0f;
constexpr float CLIFF_BACK_END_Z = -9.4f;

// Softer, rounder front face
constexpr float FACE_TOP_OFFSET = 0.25f;
constexpr float FACE_BASE_OFFSET = 0.85f;

constexpr float LOWER_FLAT_HALF = 2.6f;
constexpr float LOWER_ROLL_HALF = 4.6f;
constexpr float LOWER_WATER_HALF = 2.2f;
constexpr float LOWER_LIP_CURVE = 1.45f;

constexpr float UPPER_FLAT_HALF = 1.6f;
constexpr float UPPER_ROLL_HALF = 3.4f;
constexpr float UPPER_WATER_HALF = 1.5f;
constexpr float UPPER_LIP_CURVE = 1.10f;

constexpr float CLIFF_LUMP = 0.12f;
constexpr float NORMAL_EPS = 0.10f;

// ---- Spray particles ----
constexpr float GRAVITY = 9.81f;              // m/s^2
constexpr float DRAG = 1.6f;                  // 1/s, a = -DRAG * v
constexpr float BREEZE_X = 0.35f;             // m/s^2, gentle wind
constexpr float BREEZE_Z = 0.45f;
constexpr float SPRAY_RATE = 800.0f;          // particles per second
constexpr float SPRAY_LIFE_MIN = 0.5f;
constexpr float SPRAY_LIFE_MAX = 1.1f;
constexpr float SPRAY_UP_MIN = 2.5f;          // m/s
constexpr float SPRAY_UP_MAX = 5.5f;
constexpr float SPRAY_SIDE_MIN = 0.3f;
constexpr float SPRAY_SIDE_MAX = 1.5f;
constexpr float SPRAY_SPAWN_HALF_X = 2.0f;
constexpr float SPRAY_SIZE_START = 0.08f;     // half-extent, metres
constexpr float SPRAY_SIZE_END = 0.34f;
constexpr float SPRAY_ALPHA = 0.55f;
constexpr int   SPRAY_PREWARM_STEPS = 90;
constexpr unsigned SPRAY_SEED = 16u;

// ---- Rocks: rounded domes (size = width, height, depth in metres) ----
struct RockSpec {
    float x, z;            // position in the pool frame
    float w, h, d;         // overall size
    float yawDeg;
};

// Large rounded masses on the flanks of the cliff (these get colliders).
constexpr RockSpec CLIFF_ROCKS[] = {
    {-4.6f, LOWER_CENTER_Z + 0.3f, 3.4f, 4.0f, 4.6f,  15.0f},
    { 4.6f, LOWER_CENTER_Z + 0.3f, 3.4f, 3.6f, 4.6f, -20.0f},
    {-5.4f, LOWER_FRONT_Z - 1.0f,  2.2f, 1.8f, 2.6f,  20.0f},
    { 5.4f, LOWER_FRONT_Z - 0.8f,  2.0f, 1.6f, 2.4f, -25.0f},
    {-4.9f, LOWER_FRONT_Z + 0.3f,  1.4f, 1.0f, 1.6f,  40.0f},
    { 4.9f, LOWER_FRONT_Z + 0.2f,  1.3f, 0.9f, 1.5f, -15.0f},
};

// Rocks that keep the water on the ledge and on the top.
constexpr RockSpec LIP_ROCKS[] = {
    {-2.4f, -4.4f, 0.9f, 0.6f, 1.0f,  10.0f},
    { 2.4f, -4.4f, 0.9f, 0.6f, 1.0f, -20.0f},
    {-2.5f, -3.5f, 0.8f, 0.5f, 0.9f,  35.0f},
    { 2.5f, -3.5f, 0.8f, 0.5f, 0.9f, -40.0f},
};

// Boulders around the pool, clear of the cliff and the stream outlet.
struct ShoreRock { float angleDeg, w, h, d, yawDeg; };
constexpr ShoreRock POOL_ROCKS[] = {
    {   0.0f, 1.2f, 0.6f, 0.9f,  15.0f},
    {  30.0f, 0.9f, 0.5f, 1.0f, -20.0f},
    {  60.0f, 1.3f, 0.7f, 0.9f,  40.0f},
    { 150.0f, 1.0f, 0.5f, 0.8f,  10.0f},
    { 180.0f, 1.3f, 0.7f, 1.0f, -30.0f},
    { 205.0f, 1.0f, 0.6f, 1.1f,  25.0f},
    { 230.0f, 1.1f, 0.8f, 1.0f, -45.0f},
    { 310.0f, 1.1f, 0.7f, 0.9f,  20.0f},
    { 335.0f, 0.9f, 0.5f, 0.9f, -15.0f},
};

float smoothstep(float a, float b, float x) {
    const float t = std::clamp((x - a) / (b - a), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

float lerp(float a, float b, float t) { return a + (b - a) * t; }

// Deterministic pseudo-random number in [0, 1).
float hash01(int i, int salt) {
    unsigned n = static_cast<unsigned>(i) * 374761393u
        + static_cast<unsigned>(salt) * 668265263u + 1442695041u;
    n = (n ^ (n >> 13u)) * 1274126177u;
    n ^= n >> 16u;
    return static_cast<float>(n & 1023u) / 1024.0f;
}

// Unit cube centred at the origin; the caller sizes it with glScalef.
void drawUnitBox() {
    glBegin(GL_QUADS);
    glNormal3f(0, 0, 1);
    glVertex3f(-0.5f, -0.5f, 0.5f); glVertex3f(0.5f, -0.5f, 0.5f);
    glVertex3f(0.5f, 0.5f, 0.5f);   glVertex3f(-0.5f, 0.5f, 0.5f);
    glNormal3f(0, 0, -1);
    glVertex3f(0.5f, -0.5f, -0.5f); glVertex3f(-0.5f, -0.5f, -0.5f);
    glVertex3f(-0.5f, 0.5f, -0.5f); glVertex3f(0.5f, 0.5f, -0.5f);
    glNormal3f(-1, 0, 0);
    glVertex3f(-0.5f, -0.5f, -0.5f); glVertex3f(-0.5f, -0.5f, 0.5f);
    glVertex3f(-0.5f, 0.5f, 0.5f);   glVertex3f(-0.5f, 0.5f, -0.5f);
    glNormal3f(1, 0, 0);
    glVertex3f(0.5f, -0.5f, 0.5f);  glVertex3f(0.5f, -0.5f, -0.5f);
    glVertex3f(0.5f, 0.5f, -0.5f);  glVertex3f(0.5f, 0.5f, 0.5f);
    glNormal3f(0, 1, 0);
    glVertex3f(-0.5f, 0.5f, 0.5f);  glVertex3f(0.5f, 0.5f, 0.5f);
    glVertex3f(0.5f, 0.5f, -0.5f);  glVertex3f(-0.5f, 0.5f, -0.5f);
    glNormal3f(0, -1, 0);
    glVertex3f(-0.5f, -0.5f, -0.5f); glVertex3f(0.5f, -0.5f, -0.5f);
    glVertex3f(0.5f, -0.5f, 0.5f);   glVertex3f(-0.5f, -0.5f, 0.5f);
    glEnd();
}

// Box centred at (x, y, z), size (w, h, d), yaw in degrees.
void drawBlock(float x, float y, float z, float w, float h, float d,
               float yawDeg = 0.0f) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glRotatef(yawDeg, 0.0f, 1.0f, 0.0f);
    glScalef(w, h, d);
    drawUnitBox();
    glPopMatrix();
}

// A rounded, slightly lumpy dome sitting on the ground at (x, z). The upper
// half of an ellipsoid whose radius is varied by two sine terms, so every
// rock (different seed) has its own shape. Vertices are sized directly, not
// with glScalef, so the normals stay correct.
void drawRock(float x, float z, float w, float h, float d, float yawDeg,
              int seed) {
    constexpr int bands = 4;       // from the top pole down to the equator
    constexpr int slices = 10;
    const float rx = w * 0.5f, rz = d * 0.5f;
    const float ry = h * 1.08f;    // equator sunk a little below ground
    const float baseY = -0.08f * h;
    const float p1 = 6.28f * hash01(seed, 11), p2 = 6.28f * hash01(seed, 12);

    glPushMatrix();
    glTranslatef(x, 0.0f, z);
    glRotatef(yawDeg, 0.0f, 1.0f, 0.0f);
    auto vertex = [&](int band, int slice) {
        const float theta = 0.5f * PI * band / bands;
        const float phi = 2.0f * PI * (slice % slices) / slices;
        const float st = std::sin(theta), ct = std::cos(theta);
        const float lump = 1.0f + 0.12f * std::sin(3.0f * phi + 2.0f * theta + p1)
                                + 0.07f * std::sin(5.0f * phi - 4.0f * theta + p2);
        const float dx = st * std::cos(phi), dy = ct, dz = st * std::sin(phi);
        // Ellipsoid normal: gradient of (x/rx)^2 + (y/ry)^2 + (z/rz)^2.
        float nx = dx / rx, ny = dy / ry, nz = dz / rz;
        const float nl = std::sqrt(nx * nx + ny * ny + nz * nz);
        glNormal3f(nx / nl, ny / nl, nz / nl);
        glVertex3f(rx * lump * dx, baseY + ry * dy * (0.9f + 0.1f * lump),
                   rz * lump * dz);
    };
    for (int band = 0; band < bands; ++band) {
        glBegin(GL_QUAD_STRIP);
        for (int slice = 0; slice <= slices; ++slice) {
            vertex(band + 1, slice);    // lower ring first, then upper ring
            vertex(band, slice);
        }
        glEnd();
    }
    glPopMatrix();
}

void drawWaterFlat(float cx, float width, float y, float zBack, float zFront) {
    const float hw = width / 2.0f;
    glNormal3f(0.0f, 1.0f, 0.0f);
    glBegin(GL_QUADS);
    glVertex3f(cx - hw, y, zFront);
    glVertex3f(cx + hw, y, zFront);
    glVertex3f(cx + hw, y, zBack);
    glVertex3f(cx - hw, y, zBack);
    glEnd();
}

// Part of a falling sheet between drops dA < dB (metres below the lip).
// The jet moves outward like a thrown stream: z = zLip + outward * sqrt(drop).
void drawCurtainBand(float cx, float width, float yTop, float zLip,
                     float outward, float dA, float dB, int segments) {
    if (dB <= dA) return;
    const float hw = width / 2.0f;
    glNormal3f(0.0f, 0.0f, 1.0f);
    glBegin(GL_QUAD_STRIP);
    for (int k = 0; k <= segments; ++k) {            // bottom -> top
        const float drop = lerp(dB, dA, static_cast<float>(k) / segments);
        const float z = zLip + outward * std::sqrt(drop);
        glVertex3f(cx - hw, yTop - drop, z);
        glVertex3f(cx + hw, yTop - drop, z);
    }
    glEnd();
}

void drawFoam(float cx, float cz, float rx, float rz, float y) {
    glNormal3f(0.0f, 1.0f, 0.0f);
    glBegin(GL_TRIANGLE_FAN);
    glVertex3f(cx, y, cz);
    for (int i = 0; i <= 16; ++i) {
        const float a = -2.0f * PI * i / 16.0f;
        glVertex3f(cx + rx * std::cos(a), y, cz + rz * std::sin(a));
    }
    glEnd();
}

// 1 on the flat part of a tier, easing to 0 at the edge (rounded flank).
float roll(float ax, float flat, float half) {
    const float t = std::clamp((ax - flat) / (half - flat), 0.0f, 1.0f);
    return 1.0f - t * t * (3.0f - 2.0f * t);
}

// One rock tier: a plateau with rounded flanks, a rounded lip at the front
// that curves forward away from the water, and a rounded back.
float tierHeight(float x, float z, float height, float flatHalf, float rollHalf,
                 float lipZ, float lipCurve, float waterHalf) {
    const float ax = std::fabs(x);
    const float bend = std::clamp((ax - waterHalf) / (rollHalf - waterHalf),
                                  0.0f, 1.0f);
    const float lip = lipZ + lipCurve * bend * bend;
    const float front = 1.0f - smoothstep(lip - FACE_TOP_OFFSET,
                                          lip + FACE_BASE_OFFSET, z);
    const float back = smoothstep(CLIFF_BACK_END_Z, CLIFF_BACK_FLAT_Z, z);
    return height * roll(ax, flatHalf, rollHalf) * front * back;
}

// Height of the cliff surface at (x, z) in the pool frame.
float cliffHeight(float x, float z) {
    const float h =
        tierHeight(x, z, LOWER_HEIGHT, LOWER_FLAT_HALF, LOWER_ROLL_HALF,
                   LOWER_FRONT_Z, LOWER_LIP_CURVE, LOWER_WATER_HALF)
      + tierHeight(x, z, UPPER_HEIGHT, UPPER_FLAT_HALF, UPPER_ROLL_HALF,
                   UPPER_FRONT_Z, UPPER_LIP_CURVE, UPPER_WATER_HALF);
    // Roughness only away from the water and never at ground level.
    const float lumps = std::sin(1.9f * x + 0.7f * z) * std::sin(1.3f * z - 1.1f * x)
                      + 0.5f * std::sin(4.1f * x - 2.3f * z);
    const float weight = smoothstep(2.4f, 3.4f, std::fabs(x)) * std::clamp(h, 0.0f, 1.0f);
    return h + CLIFF_LUMP * lumps * weight;
}

struct Bounds { float halfX, halfZ; };

// Axis-aligned half extents of a yawed rectangular footprint.
Bounds yawedHalfExtents(float w, float d, float yawDeg) {
    const float a = yawDeg * PI / 180.0f;
    const float c = std::fabs(std::cos(a)), s = std::fabs(std::sin(a));
    return {0.5f * (c * w + s * d), 0.5f * (s * w + c * d)};
}

struct SurfacePoint { float h, du, dv; };

// Height and slopes of the summed waves at (u, v), phase in radians.
SurfacePoint waveField(const Wave (&waves)[3], float u, float v, float phase) {
    SurfacePoint p{0.0f, 0.0f, 0.0f};
    for (const Wave& w : waves) {
        const float arg = w.ku * u + w.kv * v - w.n * phase;
        p.h += w.amplitude * std::sin(arg);
        p.du += w.amplitude * w.ku * std::cos(arg);
        p.dv += w.amplitude * w.kv * std::cos(arg);
    }
    return p;
}

// Emits one lit water vertex in the lake's colours: deeper blue in the
// middle, lighter and greener towards the edge, with a glint on wave crests.
void waterVertex(float x, float baseY, float z, const SurfacePoint& wave,
                 float nx, float nz, float shallow) {
    const float normalLength = std::sqrt(1.0f + nx * nx + nz * nz);
    glNormal3f(-nx / normalLength, 1.0f / normalLength, -nz / normalLength);
    const float glint = 4.0f * std::max(wave.h, 0.0f);
    glColor3f(0.10f + 0.18f * shallow + glint,
              0.34f + 0.20f * shallow + glint,
              0.42f + 0.13f * shallow + glint);
    glVertex3f(x, baseY + wave.h, z);
}

// A falling sheet of water: lit, translucent, animated like the lake. Waves
// run down the sheet; the water turns whiter (more aerated) as it falls, and
// pale bands slide down it.
void drawFallSheet(float cx, float width, float yTop, float zLip,
                   float outward, float height, float phase) {
    constexpr int cols = 32;
    constexpr int rows = 36;

    for (int r = 0; r < rows; ++r) {
        glBegin(GL_QUAD_STRIP);

        for (int c = 0; c <= cols; ++c) {
            for (int k = 0; k < 2; ++k) {
                const float t =
                    static_cast<float>(r + k) / rows;

                const float drop = t * height;
                const float s = -1.0f + 2.0f * c / cols;

                // Slightly irregular edges, especially near the bottom.
                const float edgeNoise =
                    0.035f * std::sin(9.0f * drop - 5.0f * phase
                                      + 8.0f * s)
                  + 0.018f * std::sin(17.0f * drop + 11.0f * s);

                const float x =
                    cx + 0.5f * width * s *
                    (1.0f + 0.07f * drop)
                    + edgeNoise * std::fabs(s);

                const SurfacePoint w =
                    waveField(FALL_WAVES, drop, x - cx, phase);

                const float root = std::sqrt(drop);

                const float z =
                    zLip + outward * root + w.h;

                const float dzdd =
                    outward / (2.0f * std::max(root, 0.35f))
                    + w.du;

                const float dzdx = w.dv;

                const float nl = std::sqrt(
                    dzdx * dzdx + dzdd * dzdd + 1.0f
                );

                glNormal3f(
                    -dzdx / nl,
                    dzdd / nl,
                    1.0f / nl
                );

                // Irregular vertical water streaks.
                const float streak =
                    0.5f + 0.5f *
                    std::sin(
                        8.0f * x
                        + 2.5f * std::sin(1.2f * drop - phase)
                    );

                const float fineStreak =
                    0.5f + 0.5f *
                    std::sin(19.0f * x + 5.0f * drop);

                const float pulse =
                    0.5f + 0.5f *
                    std::sin(2.5f * drop - 9.0f * phase);

                // More aeration towards the bottom.
                const float air = std::clamp(
                    0.16f + 0.48f * t
                    + 0.22f * streak * pulse
                    + 0.14f * fineStreak,
                    0.0f, 1.0f
                );

                const float edge =
                    1.0f - smoothstep(0.78f, 1.0f, std::fabs(s));

                const float alpha =
                    edge * lerp(0.48f, 0.90f, air);

                glColor4f(
                    lerp(0.32f, 0.96f, air),
                    lerp(0.62f, 0.99f, air),
                    lerp(0.84f, 1.0f, air),
                    alpha
                );

                glVertex3f(x, yTop - drop, z);
            }
        }

        glEnd();
    }
}

// Flat stretch of flowing water (the stream on top of the cliff and the
// ledge pool). The flow runs towards +z.
void drawFlatWater(float cx, float width, float y, float zBack, float zFront,
                   float phase) {
    constexpr int cols = 6, rows = 6;
    for (int r = 0; r < rows; ++r) {
        glBegin(GL_QUAD_STRIP);
        for (int c = 0; c <= cols; ++c) {
            const float s = -1.0f + 2.0f * c / cols;
            const float shallow = std::fabs(s) * std::fabs(s) * std::fabs(s);
            for (int k = 0; k < 2; ++k) {
                const float z = lerp(zBack, zFront, static_cast<float>(r + k) / rows);
                const float v = 0.5f * width * s;
                const float edge = 1.0f - 0.7f * shallow;
                SurfacePoint w = waveField(STREAM_WAVES, z, v, phase);
                w.h *= edge;
                waterVertex(cx + v, y, z, w, w.dv * edge, w.du * edge, shallow);
            }
        }
        glEnd();
    }
}

void drawDroplet(float x, float y, float z,
                 float radius, float stretch,
                 float alpha) {
    constexpr int rings = 5;
    constexpr int slices = 8;

    glPushMatrix();
    glTranslatef(x, y, z);

    // Stretch vertically to make the particles look like water droplets.
    glScalef(radius, radius * stretch, radius);

    for (int r = 0; r < rings; ++r) {
        const float a0 = PI * r / rings;
        const float a1 = PI * (r + 1) / rings;

        glBegin(GL_QUAD_STRIP);

        for (int s = 0; s <= slices; ++s) {
            const float phi = 2.0f * PI * s / slices;

            for (float theta : {a0, a1}) {
                const float nx = std::sin(theta) * std::cos(phi);
                const float ny = std::cos(theta);
                const float nz = std::sin(theta) * std::sin(phi);

                const float nl = std::sqrt(
                    nx * nx + ny * ny + nz * nz
                );

                glNormal3f(nx / nl, ny / nl, nz / nl);

                glColor4f(
                    0.90f, 0.96f, 1.0f,
                    alpha
                );

                glVertex3f(nx, ny, nz);
            }
        }

        glEnd();
    }

    glPopMatrix();
}

} // namespace

Waterfall::Waterfall(float poolX, float poolZ, float lakeX, float lakeZ)
    : poolX_(poolX), poolZ_(poolZ) {
    // Stream centre line: two cubic Bezier segments joined with C1
    // continuity at the middle point M. M is bowed slightly sideways so the
    // path is almost straight but not rigid. At M the incoming and outgoing
    // handles lie on one line at equal distance, which gives C1.
    struct P { float x, z; };
    auto sub = [](P a, P b) { return P{a.x - b.x, a.z - b.z}; };
    auto len = [](P a) { return std::sqrt(a.x * a.x + a.z * a.z); };
    const P start{STREAM_OUTLET_X, STREAM_OUTLET_Z};
    const P end{lakeX - poolX, lakeZ - poolZ};
    const P chord = sub(end, start);
    const float chordLength = len(chord);
    const P tangent{chord.x / chordLength, chord.z / chordLength};
    const P side{-tangent.z, tangent.x};                 // chord normal
    const P mid{(start.x + end.x) / 2.0f + side.x * STREAM_BOW,
                (start.z + end.z) / 2.0f + side.z * STREAM_BOW};
    const float handle = chordLength / 6.0f;
    const P toMid = sub(mid, start), fromMid = sub(end, mid);
    const P startDir{toMid.x / len(toMid), toMid.z / len(toMid)};
    const P endDir{fromMid.x / len(fromMid), fromMid.z / len(fromMid)};
    const P segment[2][4] = {
        {start, {start.x + startDir.x * handle, start.z + startDir.z * handle},
         {mid.x - tangent.x * handle, mid.z - tangent.z * handle}, mid},
        {mid, {mid.x + tangent.x * handle, mid.z + tangent.z * handle},
         {end.x - endDir.x * handle, end.z - endDir.z * handle}, end},
    };

    const int total = 2 * STREAM_SAMPLES_PER_SEGMENT + 1;
    float distance = 0.0f;
    for (int part = 0; part < 2; ++part) {
        const P* c = segment[part];
        for (int i = (part == 0 ? 0 : 1); i <= STREAM_SAMPLES_PER_SEGMENT; ++i) {
            const float t = static_cast<float>(i) / STREAM_SAMPLES_PER_SEGMENT;
            const float u = 1.0f - t;
            const float b0 = u * u * u, b1 = 3 * u * u * t,
                        b2 = 3 * u * t * t, b3 = t * t * t;
            const float x = b0 * c[0].x + b1 * c[1].x + b2 * c[2].x + b3 * c[3].x;
            const float z = b0 * c[0].z + b1 * c[1].z + b2 * c[2].z + b3 * c[3].z;
            // The cubic's derivative gives the flow direction.
            const float tx = 3 * u * u * (c[1].x - c[0].x)
                + 6 * u * t * (c[2].x - c[1].x) + 3 * t * t * (c[3].x - c[2].x);
            const float tz = 3 * u * u * (c[1].z - c[0].z)
                + 6 * u * t * (c[2].z - c[1].z) + 3 * t * t * (c[3].z - c[2].z);
            const float tl = std::sqrt(tx * tx + tz * tz);
            if (!stream_.empty()) {
                const StreamSample& prev = stream_.back();
                distance += std::sqrt((x - prev.x) * (x - prev.x)
                                      + (z - prev.z) * (z - prev.z));
            }
            const float g = static_cast<float>(stream_.size()) / (total - 1);
            stream_.push_back({x, z, -tz / tl, tx / tl,
                lerp(STREAM_START_HALF_WIDTH, STREAM_END_HALF_WIDTH, g),
                lerp(STREAM_START_Y, STREAM_END_Y, smoothstep(0.55f, 1.0f, g)),
                distance});
        }
    }
    streamLength_ = distance;
    reset();
}

float Waterfall::uniform(float lo, float hi) {
    return std::uniform_real_distribution<float>(lo, hi)(rng_);
}

Waterfall::StreamSample Waterfall::streamAt(float s) const {
    s = std::clamp(s, 0.0f, streamLength_);
    auto it = std::upper_bound(stream_.begin(), stream_.end(), s,
        [](float value, const StreamSample& a) { return value < a.s; });
    if (it == stream_.begin()) return stream_.front();
    if (it == stream_.end()) return stream_.back();
    const StreamSample& b = *it;
    const StreamSample& a = *(it - 1);
    const float t = (b.s > a.s) ? (s - a.s) / (b.s - a.s) : 0.0f;
    return {lerp(a.x, b.x, t), lerp(a.z, b.z, t), lerp(a.nx, b.nx, t),
            lerp(a.nz, b.nz, t), lerp(a.halfWidth, b.halfWidth, t),
            lerp(a.y, b.y, t), s};
}

// -------------------------------------------------------------- animation

void Waterfall::spawnParticle(Particle& p) {
    const float angle = uniform(0.0f, 2.0f * PI);
    const float side = uniform(SPRAY_SIDE_MIN, SPRAY_SIDE_MAX);
    p.x = uniform(-SPRAY_SPAWN_HALF_X, SPRAY_SPAWN_HALF_X);
    p.y = POOL_Y + 0.05f;
    p.z = PLUNGE_Z + uniform(-0.3f, 0.4f);
    p.vx = side * std::cos(angle);
    p.vy = uniform(SPRAY_UP_MIN, SPRAY_UP_MAX);
    // Keep the mist away from the cliff face behind the fall.
    p.vz = std::max(side * std::sin(angle), -0.3f);
    p.age = 0.0f;
    p.life = uniform(SPRAY_LIFE_MIN, SPRAY_LIFE_MAX);
    p.alive = true;
}

void Waterfall::stepSpray(float dt) {
    emitAccumulator_ = std::min(emitAccumulator_ + SPRAY_RATE * dt,
                                static_cast<float>(SPRAY_CAPACITY));
    for (Particle& p : spray_) {
        if (p.alive) {
            // Explicit Euler: a = gravity + drag + breeze.
            const float ax = -DRAG * p.vx + BREEZE_X;
            const float ay = -GRAVITY - DRAG * p.vy;
            const float az = -DRAG * p.vz + BREEZE_Z;
            p.vx += ax * dt;
            p.vy += ay * dt;
            p.vz += az * dt;
            p.x += p.vx * dt;
            p.y += p.vy * dt;
            p.z = std::max(p.z + p.vz * dt, LOWER_FRONT_Z + 0.2f);
            p.age += dt;
            if (p.age >= p.life || p.y < POOL_Y) p.alive = false;
        }
        if (!p.alive && emitAccumulator_ >= 1.0f) {
            spawnParticle(p);
            emitAccumulator_ -= 1.0f;
        }
    }
}

void Waterfall::reset() {
    rng_.seed(SPRAY_SEED);
    wavePhase_ = 0.0f;
    ripplePhase_ = 0.0f;
    emitAccumulator_ = 0.0f;
    for (Particle& p : spray_) p = Particle{};
    // Run the emitter briefly so the mist is already steady on frame one.
    for (int i = 0; i < SPRAY_PREWARM_STEPS; ++i) stepSpray(1.0f / 30.0f);
}

void Waterfall::update(float dt) {
    dt = std::clamp(dt, 0.0f, MAX_DT);
    wavePhase_ = std::fmod(wavePhase_ + WAVE_OMEGA * dt, 2.0f * PI);
    ripplePhase_ = std::fmod(ripplePhase_ + RIPPLE_RATE * dt, 1.0f);
    stepSpray(dt);
}

// ----------------------------------------------------------- static scenery

void Waterfall::draw() const {
    glPushAttrib(GL_CURRENT_BIT | GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT
                 | GL_DEPTH_BUFFER_BIT | GL_LIGHTING_BIT);
    glPushMatrix();
    glTranslatef(poolX_, 0.0f, poolZ_);   // pool frame
    drawPool();                           // sandy rim only; water is in drawFlow
    drawCliff();
    drawRocks();
    drawStreamBanks();
    glPopMatrix();
    glPopAttrib();
}

void Waterfall::drawPool() const {
    glNormal3f(0.0f, 1.0f, 0.0f);
    glColor3f(0.76f, 0.70f, 0.55f);       // sandy rim
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= POOL_SEGMENTS; ++i) {
        const float a = -2.0f * PI * i / POOL_SEGMENTS;
        const float c = std::cos(a), s = std::sin(a);
        glVertex3f(POOL_RX * SHORE_INNER_SCALE * c, SHORE_Y,
                   POOL_RZ * SHORE_INNER_SCALE * s);
        glVertex3f(POOL_RX * SHORE_OUTER_SCALE * c, SHORE_Y,
                   POOL_RZ * SHORE_OUTER_SCALE * s);
    }
    glEnd();
}

void Waterfall::drawStreamBanks() const {
    // Rounded stones along both banks, varied in size and colour.
    int index = 0;
    for (float s = 1.4f; s < streamLength_ - 1.6f; s += STREAM_ROCK_SPACING) {
        const StreamSample p = streamAt(s);
        for (float side : {-1.0f, 1.0f}) {
            const float shade = 0.44f + 0.12f * hash01(index, 7);
            glColor3f(shade, shade * 0.96f, shade * 0.90f);
            const float offset = p.halfWidth + 0.1f + 0.25f * hash01(index, 1);
            drawRock(p.x + side * p.nx * offset, p.z + side * p.nz * offset,
                     0.5f + 0.5f * hash01(index, 3),
                     0.22f + 0.22f * hash01(index, 4),
                     0.45f + 0.4f * hash01(index, 5),
                     360.0f * hash01(index, 6), index);
            ++index;
        }
    }
}

void Waterfall::drawCliff() const {
    // Smooth, curved rock: a height field with two tiers. Rows run along x
    // and are emitted in +z order, which winds the faces counter-clockwise
    // seen from above.
    const int cols = static_cast<int>(std::lround(2.0f * CLIFF_X_HALF / CLIFF_STEP));
    const int rows = static_cast<int>(std::lround((CLIFF_Z_MAX - CLIFF_Z_MIN) / CLIFF_STEP));
    auto emit = [&](int i, int j) {
        const float x = -CLIFF_X_HALF + i * CLIFF_STEP;
        const float z = CLIFF_Z_MIN + j * CLIFF_STEP;
        const float y = cliffHeight(x, z);
        const float e = NORMAL_EPS;
        const float dx = cliffHeight(x + e, z) - cliffHeight(x - e, z);
        const float dz = cliffHeight(x, z + e) - cliffHeight(x, z - e);
        const float nl = std::sqrt(dx * dx + dz * dz + 4.0f * e * e);
        const float ny = 2.0f * e / nl;
        glNormal3f(-dx / nl, ny, -dz / nl);
        // Grey rock with banding; flat tops pick up moss.
        const float band = 0.5f + 0.5f * std::sin(5.0f * y + 0.8f * x);
        const float rock = 0.36f + 0.10f * band;
        const float moss = smoothstep(0.80f, 0.95f, ny) * smoothstep(0.3f, 1.5f, y);
        glColor3f(lerp(rock, 0.30f, moss), lerp(rock * 0.96f, 0.42f, moss),
                  lerp(rock * 0.90f, 0.24f, moss));
        glVertex3f(x, y, z);
    };
    for (int j = 0; j < rows; ++j) {
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= cols; ++i) {
            emit(i, j);
            emit(i, j + 1);
        }
        glEnd();
    }
}

void Waterfall::drawRocks() const {
    int seed = 100;
    for (const RockSpec& r : CLIFF_ROCKS) {
        const float shade = 0.40f + 0.08f * hash01(seed, 2);
        glColor3f(shade, shade * 0.96f, shade * 0.90f);
        drawRock(r.x, r.z, r.w, r.h, r.d, r.yawDeg, seed++);
    }
    // Lip rocks on the ledge sit on top of the lower block.
    glPushMatrix();
    glTranslatef(0.0f, LOWER_HEIGHT, 0.0f);
    glColor3f(0.50f, 0.47f, 0.42f);
    for (const RockSpec& r : LIP_ROCKS)
        drawRock(r.x, r.z, r.w, r.h, r.d, r.yawDeg, seed++);
    glPopMatrix();

    for (const ShoreRock& r : POOL_ROCKS) {
        const float shade = 0.50f + 0.06f * hash01(seed, 2);
        glColor3f(shade, shade * 0.97f, shade * 0.92f);
        const float a = r.angleDeg * PI / 180.0f;
        drawRock(POOL_RX * 1.08f * std::cos(a), POOL_RZ * 1.08f * std::sin(a),
                 r.w, r.h, r.d, r.yawDeg, seed++);
    }
}

void Waterfall::drawFalls() const {
    // The two falling sheets (translucent, lit, animated).
    drawFallSheet(0.0f, UPPER_FALL_WIDTH, UPPER_TOP_Y + SURFACE_LIFT,
                  UPPER_FRONT_Z, UPPER_FALL_OUTWARD, UPPER_HEIGHT, wavePhase_);
    drawFallSheet(0.0f, LOWER_FALL_WIDTH, LOWER_HEIGHT + SURFACE_LIFT,
                  LOWER_FRONT_Z, LOWER_FALL_OUTWARD,
                  LOWER_HEIGHT + SURFACE_LIFT - POOL_Y, wavePhase_);

    // Foam where the falls land; it breathes slowly (wave n = 3).
    const float foam = 0.55f + 0.15f * std::sin(3.0f * wavePhase_);
    glColor4f(1.0f, 1.0f, 1.0f, foam);
    drawFoam(0.0f, PLUNGE_Z, 2.4f, 0.8f, POOL_Y + 0.02f);
    drawFoam(0.0f, UPPER_FRONT_Z + UPPER_FALL_OUTWARD * 1.8708287f,
             1.4f, 0.4f, LOWER_HEIGHT + 2.0f * SURFACE_LIFT);
}

// --------------------------------------------------------- animated water

void Waterfall::drawFlow() const {
    glPushAttrib(GL_CURRENT_BIT | GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT
                 | GL_DEPTH_BUFFER_BIT | GL_LIGHTING_BIT);
    glPushMatrix();
    glTranslatef(poolX_, 0.0f, poolZ_);

    drawWaterSurfaces();                  // opaque, lit, depth-writing

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    drawFalls();
    drawRipples();
    glDisable(GL_LIGHTING);               // spray is unlit mist
    drawSpray();

    glPopMatrix();
    glPopAttrib();
}

void Waterfall::drawWaterSurfaces() const {
    // Same look as the lake: smooth shading, a specular highlight and wave
    // normals. Here the waves move with the phase set in update().
    const float specular[] = {0.35f, 0.45f, 0.48f, 1.0f};
    glShadeModel(GL_SMOOTH);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 38.0f);

    // ---- Pool: concentric rings, like the lake mesh ----
    for (int ring = 0; ring < POOL_RINGS; ++ring) {
        const float inner = static_cast<float>(ring) / POOL_RINGS;
        const float outer = static_cast<float>(ring + 1) / POOL_RINGS;
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= POOL_SEGMENTS; ++i) {
            const float a = -2.0f * PI * i / POOL_SEGMENTS;
            for (float r : {inner, outer}) {
                const float x = POOL_RX * r * std::cos(a);
                const float z = POOL_RZ * r * std::sin(a);
                const float calm = std::min(1.0f, (1.0f - r) * 6.0f);
                SurfacePoint w = waveField(POOL_WAVES, x, z, wavePhase_);
                w.h *= calm;
                waterVertex(x, POOL_Y, z, w, w.du * calm, w.dv * calm,
                            r * r * r);
            }
        }
        glEnd();
    }

    // ---- Stream on top of the cliff and the pool on the ledge ----
    drawFlatWater(0.0f, UPPER_FALL_WIDTH, UPPER_TOP_Y + SURFACE_LIFT,
                  CLIFF_BACK_FLAT_Z, UPPER_FRONT_Z, wavePhase_);
    drawFlatWater(0.0f, LOWER_FALL_WIDTH, LOWER_HEIGHT + SURFACE_LIFT,
                  UPPER_FRONT_Z + FACE_BASE_OFFSET, LOWER_FRONT_Z, wavePhase_);

    // ---- Stream: u runs along the flow, v across it ----
    for (std::size_t i = 0; i + 1 < stream_.size(); ++i) {
        glBegin(GL_QUAD_STRIP);
        for (int j = 0; j <= STREAM_COLUMNS; ++j) {
            const float c = -1.0f + 2.0f * j / STREAM_COLUMNS;
            const float shallow = std::fabs(c) * std::fabs(c) * std::fabs(c);
            for (std::size_t k : {i, i + 1}) {
                const StreamSample& p = stream_[k];
                const float v = c * p.halfWidth;
                // Increasing c moves along -normal (see the ribbon winding).
                const float x = p.x - p.nx * v, z = p.z - p.nz * v;
                const float edge = 1.0f - 0.7f * shallow;   // calmer at banks
                SurfacePoint w = waveField(STREAM_WAVES, p.s, v, wavePhase_);
                w.h *= edge;
                // Slopes along (tangent, lateral axis) -> world x/z.
                const float tx = p.nz, tz = -p.nx;
                const float lx = -p.nx, lz = -p.nz;
                const float gx = (w.du * tx + w.dv * lx) * edge;
                const float gz = (w.du * tz + w.dv * lz) * edge;
                waterVertex(x, p.y, z, w, gx, gz, shallow);
            }
        }
        glEnd();
    }
}

void Waterfall::drawRipples() const {
    // Half-rings spreading from the plunge point towards the pool's front.
    constexpr int segments = 20;
    constexpr float maxRadius = 2.6f;
    constexpr float halfWidth = 0.07f;
    constexpr float squash = 0.7f;
    glNormal3f(0.0f, 1.0f, 0.0f);
    for (int k = 0; k < RIPPLE_COUNT; ++k) {
        const float u = std::fmod(ripplePhase_ + static_cast<float>(k) / RIPPLE_COUNT, 1.0f);
        const float r = 0.5f + (maxRadius - 0.5f) * u;
        glColor4f(1.0f, 1.0f, 1.0f, 0.55f * (1.0f - u));
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= segments; ++i) {
            const float a = PI * (1.0f - static_cast<float>(i) / segments);
            const float c = std::cos(a), s = std::sin(a);
            glVertex3f((r - halfWidth) * c, POOL_Y + 0.03f,
                       PLUNGE_Z + squash * (r - halfWidth) * s);
            glVertex3f((r + halfWidth) * c, POOL_Y + 0.03f,
                       PLUNGE_Z + squash * (r + halfWidth) * s);
        }
        glEnd();
    }
}

void Waterfall::drawSpray() const {
    for (const Particle& p : spray_) {
        if (!p.alive) continue;

        const float u = std::clamp(
            p.age / p.life, 0.0f, 1.0f
        );

        const float radius = lerp(
            SPRAY_SIZE_START * 0.45f,
            SPRAY_SIZE_END * 0.35f,
            u
        );

        const float stretch =
            1.0f + 1.2f * (1.0f - u);

        const float alpha =
            SPRAY_ALPHA * (1.0f - u) * (1.0f - u);

        drawDroplet(
            p.x, p.y, p.z,
            radius,
            stretch,
            alpha
        );
    }
}

// -------------------------------------------------------------- colliders

void Waterfall::addColliders(citylab::Context& ctx) const {
    auto box = [&](float cx, float cz, float halfX, float halfZ, float height) {
        ctx.addCollider(glm::vec3(poolX_ + cx - halfX, 0.0f, poolZ_ + cz - halfZ),
                        glm::vec3(poolX_ + cx + halfX, height, poolZ_ + cz + halfZ));
    };
    // The tiers roll off at the sides, so the boxes are a little narrower
    // than the nominal tier widths.
    box(0.0f, -6.1f, 3.6f, 3.3f, LOWER_HEIGHT);
    box(0.0f, -7.2f, 2.4f, 2.2f, UPPER_TOP_Y);
    for (const RockSpec& r : CLIFF_ROCKS) {
        const Bounds b = yawedHalfExtents(r.w, r.d, r.yawDeg);
        box(r.x, r.z, 0.85f * b.halfX, 0.85f * b.halfZ, r.h);
    }
}

} // namespace team16
