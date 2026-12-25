#include "PlazaMotion.h"

namespace team15 {
namespace {
constexpr float plazaY = 0.04f;
constexpr Color soil{0.33f, 0.24f, 0.16f};
constexpr Color stone{0.62f, 0.60f, 0.56f};
constexpr Color flowers[] = {{0.85f, 0.18f, 0.22f}, {0.95f, 0.78f, 0.15f}, {0.93f, 0.93f, 0.90f},
                             {0.78f, 0.25f, 0.62f}, {0.95f, 0.52f, 0.12f}};
constexpr Color leafGreen{0.24f, 0.46f, 0.24f};
constexpr Color taxiYellow{0.96f, 0.76f, 0.10f};

// Bench for two or three people. The front faces +x, the back stands at -x.
void bench(float x, float z, float yawDeg, float y = plazaY) {
    place(x, y, z, yawDeg);
    box(0, 0.45f, 0, 0.5f, 0.07f, 1.7f, wood);
    box(-0.27f, 0.75f, 0, 0.07f, 0.5f, 1.7f, wood);
    for (const float side : {-0.72f, 0.72f}) box(0, 0.22f, side, 0.4f, 0.44f, 0.08f, steel);
    endPlace();
}

// Rectangular flower bed: a low stone kerb with a chequer of flowers.
void bed(float x, float z, float w, float d) {
    constexpr int cols = 6, rows = 3;
    box(x, 0.11f + plazaY, z, w, 0.22f, d, stone);
    plane(x, 0.23f + plazaY, z, w - 0.3f, d - 0.3f, soil);
    const float cw = (w - 0.5f) / cols, cd = (d - 0.5f) / rows;
    for (int i = 0; i < cols; ++i)
        for (int j = 0; j < rows; ++j)
            plane(x - (w - 0.5f) / 2.0f + (static_cast<float>(i) + 0.5f) * cw, 0.25f + plazaY,
                  z - (d - 0.5f) / 2.0f + (static_cast<float>(j) + 0.5f) * cd, cw * 0.85f, cd * 0.85f,
                  flowers[(i + 2 * j) % 5]);
}

// Round flower bed with a ring of flowers and a bush in the middle.
void roundBed(float x, float z, float r) {
    cylinder(x, plazaY, z, r, 0.22f, stone, 12);
    cylinder(x, plazaY + 0.22f, z, r - 0.18f, 0.02f, soil, 12);
    for (int i = 0; i < 10; ++i) {
        const float a = 2.0f * kPi * static_cast<float>(i) / 10.0f;
        const float ring = (i % 2 == 0) ? r * 0.7f : r * 0.4f;
        plane(x + ring * std::cos(a), plazaY + 0.26f, z + ring * std::sin(a), 0.5f, 0.5f, flowers[i % 5]);
    }
    place(x, plazaY + 0.3f, z);
    color(leafGreen);
    glScalef(1.0f, 0.7f, 1.0f);
    citylab::shapes::sphere(0.45f, 6, 3);
    endPlace();
}

// A small round tree in a square planter.
void tree(float x, float z) {
    box(x, plazaY + 0.18f, z, 1.5f, 0.36f, 1.5f, stone);
    box(x, plazaY + 1.3f, z, 0.18f, 2.0f, 0.18f, wood);
    place(x, plazaY + 3.0f, z);
    color(leafGreen);
    glScalef(1.0f, 1.2f, 1.0f);
    citylab::shapes::sphere(1.25f, 6, 3);
    endPlace();
}

void taxi(float x, float z, float yawDeg) {
    place(x, plazaY, z, yawDeg);
    box(0, 0.65f, 0, 4.3f, 0.7f, 1.8f, taxiYellow);
    box(-0.2f, 1.2f, 0, 2.3f, 0.55f, 1.6f, taxiYellow);
    box(-0.2f, 1.22f, 0, 2.32f, 0.4f, 1.62f, glass);
    box(-0.2f, 1.55f, 0, 0.6f, 0.15f, 0.3f, white);  // roof sign
    for (const float wx : {-1.4f, 1.4f})
        for (const float wz : {-0.85f, 0.85f}) box(wx, 0.32f, wz, 0.7f, 0.64f, 0.2f, asphalt);
    endPlace();
}

void kiosk(float x, float z) {
    box(x, plazaY + 1.2f, z, 3.0f, 2.4f, 2.2f, ivory);
    box(x, plazaY + 2.5f, z + 0.3f, 3.6f, 0.12f, 3.0f, navy);              // awning over the counter
    box(x, plazaY + 1.2f, z + 1.12f, 2.4f, 0.9f, 0.05f, glass);            // service window
    box(x, plazaY + 0.95f, z + 1.35f, 2.6f, 0.08f, 0.5f, wood);            // counter
    for (const float tx : {-2.2f, 2.2f}) {                                 // two small tables with stools
        box(x + tx, plazaY + 0.75f, z + 3.2f, 0.8f, 0.05f, 0.8f, white);
        box(x + tx, plazaY + 0.37f, z + 3.2f, 0.08f, 0.74f, 0.08f, steel);
        for (const float sx : {-0.7f, 0.7f}) box(x + tx + sx, plazaY + 0.25f, z + 3.2f, 0.3f, 0.5f, 0.3f, navy);
    }
}

void guardBooth(float x, float z) {
    box(x, plazaY + 1.2f, z, 2.2f, 2.4f, 1.9f, ivory);
    box(x - 1.12f, plazaY + 1.5f, z, 0.05f, 0.9f, 1.5f, glass);  // window towards the gate path
    box(x, plazaY + 2.5f, z, 2.7f, 0.12f, 2.4f, navy);
    box(x + 0.3f, plazaY + 1.05f, z + 0.97f, 0.9f, 2.0f, 0.04f, steel);  // door
}
}  // namespace

void drawForecourt(const Layout& l) {
    const float zBack = l.z(0.52f), zMid = l.z(0.72f), zFront = l.z(0.88f);
    // Benches along the entrance axis, facing the people who walk in.
    for (const float side : {-1.0f, 1.0f})
        for (const float z : {zBack, zMid, zFront}) bench(side * 6.2f, z, side > 0 ? 180.0f : 0.0f);
    // Benches by the fountains.
    for (const float side : {-1.0f, 1.0f}) {
        bench(side * l.x(0.35f), l.z(0.62f) - 5.0f, 90.0f);
        bench(side * l.x(0.35f), l.z(0.62f) + 5.0f, -90.0f);
    }
    // Flower beds between the axis and the lamps.
    for (const float side : {-1.0f, 1.0f})
        for (const float z : {l.z(0.53f), l.z(0.80f)}) bed(side * 9.8f, z, 3.0f, 5.0f);
    // A row of small trees along the front of the plaza.
    for (const float side : {-1.0f, 1.0f})
        for (const float f : {0.2f, 0.42f, 0.62f}) tree(side * l.x(f), l.z(0.91f));
    // Right side: kiosk with tables, and the taxi rank.
    kiosk(l.x(0.52f), l.z(0.50f));
    box(l.x(0.54f), plazaY + 1.4f, l.z(0.88f), 0.1f, 2.8f, 0.1f, steel);
    box(l.x(0.54f), plazaY + 2.9f, l.z(0.88f), 1.1f, 0.5f, 0.12f, taxiYellow);  // taxi sign
    // taxi(l.x(0.46f), l.z(0.80f), 90.0f);
    taxi(l.x(0.62f), l.z(0.80f), 90.0f);
    // Gate guard's booth next to the entrance path.
    guardBooth(9.6f, l.z(0.92f));
    // Front gardens: a round flower bed with benches, and trees at the corners.
    for (const float side : {-1.0f, 1.0f}) {
        const float x = side * l.x(0.79f);
        roundBed(x, l.z(0.66f), 2.6f);
        bench(x, l.z(0.48f), -90.0f, 0.02f);
        bench(x, l.z(0.84f), 90.0f, 0.02f);
        tree(side * 64.5f, l.z(0.94f));
    }
}

}  // namespace team15
