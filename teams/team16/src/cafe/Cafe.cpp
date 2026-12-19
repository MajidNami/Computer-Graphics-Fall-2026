#include "cafe/Cafe.h"

#include <citylab/CityLab.h>

namespace team16 {
namespace {
using namespace citylab;

void boxAt(float x, float y, float z, float w, float h, float d) {
    glPushMatrix();
    glTranslatef(x, y, z);
    shapes::box(w, h, d);
    glPopMatrix();
}

void cylinderAt(float x, float y, float z, float radius, float height) {
    glPushMatrix();
    glTranslatef(x, y, z);
    shapes::cylinder(radius, height, 20);
    glPopMatrix();
}

void drawTable(float x, float z) {
    glColor3f(0.28f, 0.23f, 0.19f);
    cylinderAt(x, 0.24f, z, 0.32f, 0.06f);
    cylinderAt(x, 0.30f, z, 0.07f, 0.66f);
    glColor3f(0.67f, 0.40f, 0.23f);
    cylinderAt(x, 0.96f, z, 0.65f, 0.09f);

    for (float side : {-1.0f, 1.0f}) {
        const float chairZ = z + side * 0.98f;
        glColor3f(0.28f, 0.23f, 0.19f);
        cylinderAt(x, 0.24f, chairZ, 0.16f, 0.05f);
        cylinderAt(x, 0.29f, chairZ, 0.045f, 0.40f);
        glColor3f(0.50f, 0.25f, 0.15f);
        boxAt(x, 0.72f, chairZ, 0.48f, 0.09f, 0.48f);
        boxAt(x, 0.96f, chairZ + side * 0.20f, 0.48f, 0.43f, 0.07f);
    }
}
} // namespace

Cafe::Cafe(float x, float z) : x_(x), z_(z) {}

void Cafe::draw() const {
    glPushAttrib(GL_CURRENT_BIT | GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glPushMatrix();
    glTranslatef(x_, 0.0f, z_);
    drawBuilding();
    drawInterior();
    drawEntranceSign();
    glPopMatrix();
    glPopAttrib();
}

void Cafe::drawBuilding() const {
    // Foundation and floor
    glColor3f(0.40f, 0.35f, 0.29f);
    boxAt(0.0f, 0.12f, 0.0f, 12.0f, 0.24f, 10.0f);
    glColor3f(0.76f, 0.65f, 0.49f);
    boxAt(0.0f, 0.245f, 0.0f, 11.7f, 0.01f, 9.7f);

    // Rear wall and low window bases
    glColor3f(0.70f, 0.48f, 0.30f);
    boxAt(0.0f, 1.88f, 4.86f, 12.0f, 3.28f, 0.20f);
    for (float side : {-1.0f, 1.0f}) {
        boxAt(side * 5.88f, 0.62f, 0.0f, 0.24f, 0.76f, 9.7f);
        boxAt(side * 3.53f, 0.48f, -4.86f, 4.94f, 0.48f, 0.20f);
    }

    // Window posts and beams leave a central entrance open.
    glColor3f(0.25f, 0.16f, 0.11f);
    for (float x : {-5.88f, -3.50f, -1.05f, 1.05f, 3.50f, 5.88f}) {
        boxAt(x, 1.87f, -4.86f, 0.12f, 3.26f, 0.16f);
    }
    for (float side : {-1.0f, 1.0f}) {
        for (float z : {-2.4f, 0.0f, 2.4f}) {
            boxAt(side * 5.88f, 2.17f, z, 0.14f, 2.35f, 0.12f);
        }
        boxAt(side * 5.88f, 3.40f, 0.0f, 0.18f, 0.18f, 9.8f);
    }
    boxAt(0.0f, 3.40f, -4.86f, 11.9f, 0.18f, 0.18f);

    // Roof and entrance canopy
    glColor3f(0.32f, 0.20f, 0.14f);
    boxAt(0.0f, 3.62f, 0.0f, 12.5f, 0.28f, 10.4f);
    glColor3f(0.63f, 0.31f, 0.18f);
    boxAt(0.0f, 3.35f, -5.35f, 3.4f, 0.14f, 1.15f);

    // Glass is drawn after the interior by drawInterior's caller.
}

void Cafe::drawInterior() const {
    // Service counter and worktop
    glColor3f(0.48f, 0.27f, 0.16f);
    boxAt(0.0f, 0.78f, 1.8f, 8.0f, 1.06f, 1.35f);
    glColor3f(0.82f, 0.70f, 0.53f);
    boxAt(0.0f, 1.36f, 1.8f, 8.2f, 0.14f, 1.48f);

    // A separate rear counter keeps the machine clear of the arm.
    glColor3f(0.48f, 0.27f, 0.16f);
    boxAt(1.7f, 0.78f, 3.75f, 3.2f, 1.06f, 1.8f);
    glColor3f(0.82f, 0.70f, 0.53f);
    boxAt(1.7f, 1.36f, 3.75f, 3.35f, 0.14f, 1.8f);

    // Coffee machine, front panel and drip tray
    glColor3f(0.23f, 0.25f, 0.27f);
    boxAt(1.7f, 1.82f, 3.30f, 1.25f, 0.78f, 0.62f);
    glColor3f(0.68f, 0.70f, 0.70f);
    boxAt(1.7f, 2.22f, 3.25f, 1.32f, 0.12f, 0.72f);
    boxAt(1.7f, 1.49f, 2.88f, 1.22f, 0.10f, 0.55f);
    boxAt(1.7f, 1.94f, 2.95f, 0.18f, 0.17f, 0.23f);
    glColor3f(0.22f, 0.68f, 0.39f);
    boxAt(1.95f, 2.09f, 2.96f, 0.18f, 0.18f, 0.08f);

    drawTable(-3.5f, -1.7f);
    drawTable(3.5f, -1.7f);

    // Window panes in front and along both sides
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glColor4f(0.52f, 0.76f, 0.79f, 0.24f);
    for (float side : {-1.0f, 1.0f}) {
        boxAt(side * 3.47f, 2.04f, -4.86f, 4.70f, 2.54f, 0.035f);
        boxAt(side * 5.88f, 2.18f, 0.0f, 0.035f, 2.33f, 9.55f);
    }
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void Cafe::drawEntranceSign() const {
    glColor3f(0.27f, 0.15f, 0.09f);
    boxAt(0.0f, 3.02f, -5.01f, 2.15f, 0.52f, 0.12f);
    glColor3f(0.96f, 0.79f, 0.47f);
    // Block letters facing the entrance path.
    const float z = -5.085f;
    const float h = 0.34f;
    const float t = 0.055f;
    const float w = 0.25f;
    const float centers[] = {0.72f, 0.24f, -0.24f, -0.72f};
    for (int i = 0; i < 4; ++i) {
        const float x = centers[i];
        const float left = x + w / 2.0f - t / 2.0f;
        const float right = x - w / 2.0f + t / 2.0f;
        // The sign faces -Z, so +X is the reader's left.
        boxAt(left, 3.02f, z, t, h, 0.035f);
        boxAt(x, 3.02f + h / 2.0f - t / 2.0f, z, w, t, 0.035f);
        if (i == 0 || i == 3)
            boxAt(x, 3.02f - h / 2.0f + t / 2.0f, z, w, t, 0.035f);
        if (i != 0) boxAt(x, 3.02f, z, w, t, 0.035f);
        if (i == 1) boxAt(right, 3.02f, z, t, h, 0.035f);
    }
}

} // namespace team16
