#include "tickets/TicketPavilion.h"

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

// Five by seven lettering, facing the street (+Z).
void drawSign() {
    constexpr unsigned char letters[7][7] = {
        {31, 4, 4, 4, 4, 4, 4},
        {31, 4, 4, 4, 4, 4, 31},
        {15, 16, 16, 16, 16, 16, 15},
        {17, 18, 20, 24, 20, 18, 17},
        {31, 16, 16, 30, 16, 16, 31},
        {31, 4, 4, 4, 4, 4, 4},
        {15, 16, 16, 14, 1, 1, 30}
    };
    constexpr float pixel = 0.065f;
    glColor3f(0.13f, 0.23f, 0.27f);
    boxAt(0.0f, 2.85f, 1.88f, 3.25f, 0.65f, 0.12f);
    glColor3f(0.98f, 0.85f, 0.55f);
    for (int letter = 0; letter < 7; ++letter) {
        for (int row = 0; row < 7; ++row) {
            for (int col = 0; col < 5; ++col) {
                if (letters[letter][row] & (1 << (4 - col))) {
                    const float x = (letter * 6 + col - 20) * pixel;
                    const float y = 2.85f + (3 - row) * pixel;
                    boxAt(x, y, 1.955f, pixel * 0.90f, pixel * 0.90f, 0.025f);
                }
            }
        }
    }
}
} // namespace

TicketPavilion::TicketPavilion(float x, float z) : x_(x), z_(z) {}

void TicketPavilion::draw() const {
    glPushAttrib(GL_CURRENT_BIT | GL_ENABLE_BIT);
    glPushMatrix();
    glTranslatef(x_, 0.0f, z_);
    glRotatef(-90.0f, 0.0f, 1.0f, 0.0f);

    glColor3f(0.38f, 0.41f, 0.43f);
    boxAt(0.0f, 0.13f, 0.0f, 4.4f, 0.20f, 3.3f);
    glColor3f(0.66f, 0.43f, 0.26f);
    boxAt(0.0f, 1.46f, -1.42f, 4.0f, 2.5f, 0.16f);
    for (float side : {-1.0f, 1.0f}) {
        boxAt(side * 1.93f, 0.79f, 0.0f, 0.14f, 1.16f, 2.85f);
    }
    glColor3f(0.83f, 0.61f, 0.36f);
    boxAt(0.0f, 0.79f, 1.40f, 3.9f, 1.16f, 0.16f);
    glColor3f(0.28f, 0.32f, 0.34f);
    boxAt(0.0f, 1.41f, 1.48f, 4.05f, 0.12f, 0.42f);

    glColor3f(0.24f, 0.33f, 0.35f);
    for (float x : {-1.93f, 1.93f}) {
        for (float z : {-1.42f, 1.42f}) {
            boxAt(x, 1.49f, z, 0.14f, 2.52f, 0.14f);
        }
    }
    boxAt(0.0f, 2.66f, 1.42f, 4.0f, 0.18f, 0.16f);
    glColor3f(0.23f, 0.47f, 0.48f);
    boxAt(0.0f, 2.85f, 0.0f, 4.65f, 0.23f, 3.65f);
    glColor3f(0.18f, 0.32f, 0.34f);
    boxAt(0.0f, 3.01f, 0.0f, 4.15f, 0.12f, 3.15f);
    drawSign();

    glPopMatrix();
    glPopAttrib();
}

} // namespace team16
