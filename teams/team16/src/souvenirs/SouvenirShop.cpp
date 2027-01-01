#include "souvenirs/SouvenirShop.h"

#include <citylab/CityLab.h>
#include "ScenePalette.h"
#include "passengers/Passenger.h"
#include <cmath>

namespace team16 {
namespace {
using namespace citylab;

constexpr float DISPLAY_DEGREES_PER_SECOND = 18.0f;

void boxAt(float x, float y, float z, float w, float h, float d) {
    glPushMatrix();
    glTranslatef(x, y, z);
    shapes::box(w, h, d);
    glPopMatrix();
}

void cylinderAt(float y, float radius, float height) {
    glPushMatrix();
    glTranslatef(0.0f, y, 0.0f);
    shapes::cylinder(radius, height, 16);
    glPopMatrix();
}

void drawMiniature() {
    // The suspension and body follow the rotating display arm.
    palette::apply(palette::charcoal);
    boxAt(0.0f, 0.19f, 0.0f, 0.045f, 0.38f, 0.045f);
    palette::apply(palette::orange);
    boxAt(0.0f, -0.02f, 0.0f, 0.53f, 0.08f, 0.38f);
    boxAt(0.0f, -0.40f, 0.0f, 0.53f, 0.12f, 0.38f);
    for (float x : {-0.23f, 0.23f}) {
        for (float z : {-0.16f, 0.16f}) {
            boxAt(x, -0.20f, z, 0.035f, 0.32f, 0.035f);
        }
    }
    palette::apply(palette::glass);
    boxAt(0.0f, -0.20f, 0.0f, 0.43f, 0.25f, 0.29f);
}

// A flat quad facing +Z, centred at (x, y) on the plane z.
void decalQuad(float x, float y, float w, float h, float z) {
    glNormal3f(0.0f, 0.0f, 1.0f);
    glBegin(GL_QUADS);
    glVertex3f(x - w / 2, y - h / 2, z); glVertex3f(x + w / 2, y - h / 2, z);
    glVertex3f(x + w / 2, y + h / 2, z); glVertex3f(x - w / 2, y + h / 2, z);
    glEnd();
}

// A small cable-car illustration printed on merchandise, facing +Z. It is a
// decal, so it is made of flat quads rather than boxes.
void drawCableCarPrint(float x, float y, float z, float scale) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(scale, scale, scale);
    palette::apply(palette::charcoal);
    glPushMatrix();
    glRotatef(12.0f, 0.0f, 0.0f, 1.0f);
    decalQuad(0.0f, 0.14f, 0.72f, 0.025f, 0.010f);
    glPopMatrix();
    decalQuad(0.0f, 0.04f, 0.035f, 0.21f, 0.010f);
    palette::apply(palette::orange);
    decalQuad(0.0f, -0.15f, 0.38f, 0.27f, 0.012f);
    palette::apply(palette::glass);
    decalQuad(-0.09f, -0.11f, 0.14f, 0.13f, 0.026f);
    decalQuad(0.09f, -0.11f, 0.14f, 0.13f, 0.026f);
    glPopMatrix();
}

void drawMug(float x, float y, float z) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(0.4f, 0.4f, 0.4f);
    palette::apply(palette::cream);
    shapes::cylinder(0.13f, 0.25f, 14);
    glPushMatrix();
    glTranslatef(0.15f, 0.13f, 0.0f);
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    shapes::torus(0.075f, 0.025f, 8, 6);
    glPopMatrix();
    drawCableCarPrint(0.0f, 0.14f, 0.132f, 0.27f);
    glPopMatrix();
}

void drawCounter(float centerX, bool mugs) {
    palette::apply(palette::wood);
    boxAt(centerX, 0.72f, 0.10f, 2.10f, 0.98f, 1.45f);
    palette::apply(palette::ivory);
    boxAt(centerX, 1.25f, 0.10f, 2.25f, 0.14f, 1.65f);
    const float top = 1.32f;
    for (int row = 0; row < 2; ++row) {
        for (int col = 0; col < 3; ++col) {
            const float x = centerX + (col - 1) * 0.67f;
            const float z = -0.30f + row * 0.80f;
            if (mugs) {
                drawMug(x, top, z);
            } else {
                glPushMatrix();
                glTranslatef(x, top + 0.345f, z);
                glScalef(0.75f, 0.75f, 0.75f);
                drawMiniature();
                glPopMatrix();
            }
        }
    }
}

void drawGarment(float x, bool hoodie, int color) {
    constexpr float colors[4][3] = {
        {0.25f, 0.42f, 0.46f}, {0.78f, 0.37f, 0.22f},
        {0.75f, 0.66f, 0.49f}, {0.34f, 0.39f, 0.30f}
    };
    glPushMatrix();
    glTranslatef(x, 2.13f, -4.55f);
    glColor3f(colors[color][0], colors[color][1], colors[color][2]);
    boxAt(0.0f, 0.0f, 0.0f, 0.88f, 1.18f, 0.15f);
    for (float side : {-1.0f, 1.0f}) {
        glPushMatrix();
        glTranslatef(side * 0.49f, 0.39f, 0.0f);
        glRotatef(side * 30.0f, 0.0f, 0.0f, 1.0f);
        boxAt(0.0f, hoodie ? -0.32f : -0.18f, 0.0f,
              0.26f, hoodie ? 0.75f : 0.45f, 0.15f);
        glPopMatrix();
    }
    if (hoodie) {
        glColor3f(colors[color][0] * 0.8f, colors[color][1] * 0.8f,
                  colors[color][2] * 0.8f);
        boxAt(0.0f, 0.71f, -0.01f, 0.60f, 0.30f, 0.24f);
        boxAt(0.0f, -0.38f, 0.09f, 0.56f, 0.22f, 0.05f);
    }
    drawCableCarPrint(0.0f, 0.15f, 0.09f, 0.70f);
    palette::apply(palette::wood);
    boxAt(0.0f, 0.66f, -0.04f, 0.035f, 0.20f, 0.035f);
    glPopMatrix();
}

void drawMerchandise() {
    drawCounter(-3.0f, true);
    drawCounter(3.0f, false);
    palette::apply(palette::wood);
    boxAt(0.0f, 2.94f, -4.55f, 10.8f, 0.06f, 0.06f);
    for (int i = 0; i < 5; ++i) {
        drawGarment((i - 2) * 2.15f, i % 2 == 1, i % 4);
    }
}

void drawSign() {
    // Block lettering facing the pedestrian path.
    constexpr unsigned char letters[9][7] = {
        {15, 16, 16, 14, 1, 1, 30},
        {14, 17, 17, 17, 17, 17, 14},
        {17, 17, 17, 17, 17, 17, 14},
        {17, 17, 17, 17, 17, 10, 4},
        {31, 16, 16, 30, 16, 16, 31},
        {17, 25, 25, 21, 19, 19, 17},
        {31, 4, 4, 4, 4, 4, 31},
        {30, 17, 17, 30, 20, 18, 17},
        {15, 16, 16, 14, 1, 1, 30}
    };
    constexpr float pixel = 0.075f;
    palette::apply(palette::forest);
    boxAt(0.0f, 3.65f, 5.18f, 4.65f, 0.72f, 0.14f);
    palette::apply(palette::ivory);
    // Each lit pixel is one flat quad on the front face of the sign board.
    const float half = pixel * 0.45f;
    const float frontZ = 5.2775f;
    glNormal3f(0.0f, 0.0f, 1.0f);
    glBegin(GL_QUADS);
    for (int letter = 0; letter < 9; ++letter) {
        for (int row = 0; row < 7; ++row) {
            for (int col = 0; col < 5; ++col) {
                if (letters[letter][row] & (1 << (4 - col))) {
                    const float cx = (letter * 6 + col - 26) * pixel;
                    const float cy = 3.65f + (3 - row) * pixel;
                    glVertex3f(cx - half, cy - half, frontZ);
                    glVertex3f(cx + half, cy - half, frontZ);
                    glVertex3f(cx + half, cy + half, frontZ);
                    glVertex3f(cx - half, cy + half, frontZ);
                }
            }
        }
    }
    glEnd();
}
} // namespace

SouvenirShop::SouvenirShop(float x, float z) : x_(x), z_(z) {}

void SouvenirShop::update(float dt) {
    angle_ = std::fmod(angle_ + DISPLAY_DEGREES_PER_SECOND * dt, 360.0f);
}

void SouvenirShop::reset() {
    angle_ = 0.0f;
}

void SouvenirShop::drawBuilding() const {
    glPushAttrib(GL_CURRENT_BIT | GL_ENABLE_BIT);
    glPushMatrix();
    glTranslatef(x_, 0.0f, z_);

    palette::apply(palette::stone);
    boxAt(0.0f, 0.13f, 0.0f, 12.0f, 0.20f, 10.0f);
    palette::apply(palette::terracotta);
    boxAt(0.0f, 1.90f, -4.85f, 11.8f, 3.35f, 0.20f);
    for (float side : {-1.0f, 1.0f}) {
        boxAt(side * 5.85f, 0.85f, 0.0f, 0.20f, 1.25f, 9.7f);
        boxAt(side * 4.0f, 0.85f, 4.85f, 3.6f, 1.25f, 0.20f);
    }
    palette::apply(palette::charcoal);
    for (float x : {-5.85f, 5.85f}) {
        for (float z : {-4.85f, 0.0f, 4.85f}) {
            boxAt(x, 1.92f, z, 0.18f, 3.4f, 0.18f);
        }
    }
    palette::apply(palette::forest);
    boxAt(0.0f, 3.72f, 0.0f, 12.4f, 0.26f, 10.3f);
    palette::apply(palette::darkGreen);
    boxAt(0.0f, 3.91f, 0.0f, 11.9f, 0.13f, 9.8f);
    drawSign();
    drawMerchandise();
    Passenger::drawStanding(-3.0f, 0.23f, -1.75f);

    glPopMatrix();
    glPopAttrib();
}

void SouvenirShop::drawDisplay() const {
    glPushAttrib(GL_CURRENT_BIT | GL_ENABLE_BIT);
    glPushMatrix();
    glTranslatef(x_, 0.0f, z_);
    palette::apply(palette::steel);
    cylinderAt(0.24f, 1.15f, 0.18f);
    cylinderAt(0.42f, 0.13f, 2.45f);
    glPushMatrix();
    glRotatef(angle_, 0.0f, 1.0f, 0.0f);
    palette::apply(palette::ochre);
    cylinderAt(2.48f, 0.25f, 0.18f);
    for (int i = 0; i < 4; ++i) {
        glPushMatrix();
        glRotatef(90.0f * i, 0.0f, 1.0f, 0.0f);
        palette::apply(palette::ochre);
        boxAt(0.0f, 2.57f, 0.68f, 0.07f, 0.07f, 1.36f);
        glTranslatef(0.0f, 2.57f, 1.30f);
        glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
        drawMiniature();
        glPopMatrix();
    }
    glPopMatrix();
    glPopMatrix();
    glPopAttrib();
}

} // namespace team16
