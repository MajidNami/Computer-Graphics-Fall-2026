#pragma once

// Vehicles reused from the SV-5 logistics hub (team23). The car body, glass,
// roof and wheels are the same sizes and colours.

#include <citylab/CityLab.h>

namespace team26 {
namespace sv5 {

struct Rgb {
    float r, g, b;
};

inline void paint(const Rgb& c) { glColor3f(c.r, c.g, c.b); }

namespace palette {
constexpr Rgb darkGlass{0.20f, 0.30f, 0.38f};
constexpr Rgb rubber{0.09f, 0.09f, 0.10f};
constexpr Rgb cars[] = {
    {0.92f, 0.92f, 0.92f}, {0.15f, 0.16f, 0.18f}, {0.70f, 0.12f, 0.12f},
    {0.20f, 0.36f, 0.62f}, {0.62f, 0.64f, 0.66f}, {0.85f, 0.70f, 0.25f},
};
constexpr int kCarColours = sizeof(cars) / sizeof(cars[0]);
}  // namespace palette

inline void scaledBox(float sx, float sy, float sz) {
    glPushMatrix();
    glScalef(sx, sy, sz);
    citylab::shapes::box(1.0f, 1.0f, 1.0f);
    glPopMatrix();
}

inline void wheel(float x, float z, float radius, float width) {
    glPushMatrix();
    glTranslatef(x, radius, z);
    glRotatef(90.0f, 0.0f, 0.0f, 1.0f);
    glTranslatef(0.0f, -width * 0.5f, 0.0f);
    citylab::shapes::cylinder(radius, width, 8);
    glPopMatrix();
}

// A car, 4.4 m long, nose towards +z. Same model as SV-5.
inline void drawCar(const Rgb& body) {
    paint(body);
    glPushMatrix();
    glTranslatef(0.0f, 0.6f, 0.0f);
    scaledBox(1.8f, 0.6f, 4.4f);
    glPopMatrix();

    paint(palette::darkGlass);
    glPushMatrix();
    glTranslatef(0.0f, 1.15f, -0.25f);
    scaledBox(1.62f, 0.5f, 2.2f);
    glPopMatrix();

    paint(body);
    glPushMatrix();
    glTranslatef(0.0f, 1.42f, -0.25f);
    scaledBox(1.6f, 0.06f, 2.0f);
    glPopMatrix();

    paint(palette::rubber);
    for (int sz = -1; sz <= 1; sz += 2) {
        wheel(-0.82f, sz * 1.35f, 0.33f, 0.22f);
        wheel(0.82f, sz * 1.35f, 0.33f, 0.22f);
    }
}

}  // namespace sv5
}  // namespace team26
