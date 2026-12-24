#include "flower_shop/FlowerShop.h"
#include <citylab/CityLab.h>
#include "ScenePalette.h"
#include "passengers/Passenger.h"
#include <array>
#include <cmath>

namespace team16 {
namespace {
using namespace citylab;
using palette::Color;
constexpr float SHOP_X = 25.0f, SHOP_Z = -20.5f;
constexpr float PI = 3.14159265f;
constexpr Color PINK{0.87f, 0.47f, 0.55f};
constexpr Color GREEN{0.25f, 0.43f, 0.32f};
constexpr std::array<Color, 4> FLOWERS{{
    {0.95f, 0.35f, 0.47f}, {0.71f, 0.42f, 0.86f},
    {1.0f, 0.75f, 0.24f}, {0.96f, 0.83f, 0.76f}
}};

void box(float x, float y, float z, float w, float h, float d, Color color) {
    palette::apply(color);
    glPushMatrix();
    glTranslatef(x, y, z);
    shapes::box(w, h, d);
    glPopMatrix();
}

void pot(float x, float z, float baseY, int variety) {
    glPushMatrix();
    glTranslatef(x, baseY, z);
    palette::apply(palette::terracotta);
    shapes::cylinder(0.23f, 0.32f, 12);
    glTranslatef(0, 0.31f, 0);
    for (int i = 0; i < 4; ++i) {
        const float a = 2 * PI * float(i) / 4;
        const float xx = 0.12f * std::cos(a), zz = 0.12f * std::sin(a);
        palette::apply(GREEN);
        // The stem is one thin triangle instead of a cylinder.
        glBegin(GL_TRIANGLES);
        glNormal3f(0, 0, 1);
        glVertex3f(xx - 0.02f, 0.0f, zz); glVertex3f(xx + 0.02f, 0.0f, zz);
        glVertex3f(xx, 0.38f, zz);
        glEnd();
        palette::apply(FLOWERS[(variety + i % 2) % FLOWERS.size()]);
        glBegin(GL_TRIANGLES);
        glNormal3f(0, 1, 0);
        for (int p = 0; p < 4; ++p) {
            const float t = a + 2 * PI * float(p) / 4;
            const float c = std::cos(t), s = std::sin(t);
            glVertex3f(xx, 0.37f, zz);
            glVertex3f(xx + 0.13f*c - 0.05f*s, 0.43f, zz + 0.13f*s + 0.05f*c);
            glVertex3f(xx + 0.13f*c + 0.05f*s, 0.43f, zz + 0.13f*s - 0.05f*c);
        }
        glEnd();
    }
    glPopMatrix();
}

void sign() {
    // Five-by-seven lettering on the shop fascia.
    constexpr unsigned char glyphs[7][7] = {
        {31,16,16,30,16,16,16}, {16,16,16,16,16,16,31},
        {14,17,17,17,17,17,14}, {17,17,17,21,21,21,10},
        {31,16,16,30,16,16,31}, {30,17,17,30,20,18,17},
        {15,16,16,14,1,1,30}
    };
    box(0, 3.28f, 2.12f, 3.7f, 0.68f, 0.13f, GREEN);
    palette::apply(palette::cream);
    constexpr float pixel = 0.065f;
    glBegin(GL_QUADS);
    glNormal3f(0, 0, 1);
    for (int l = 0; l < 7; ++l) for (int r = 0; r < 7; ++r)
        for (int c = 0; c < 5; ++c) if (glyphs[l][r] & (1 << (4-c))) {
            const float x = (float(l * 6 + c) - 20.5f) * pixel;
            const float y = 3.28f + (3.5f - float(r)) * pixel;
            glVertex3f(x, y-pixel, 2.19f); glVertex3f(x+pixel, y-pixel, 2.19f);
            glVertex3f(x+pixel, y, 2.19f); glVertex3f(x, y, 2.19f);
        }
    glEnd();
}
} // namespace

void FlowerShop::draw() const {
    glPushAttrib(GL_CURRENT_BIT | GL_ENABLE_BIT | GL_LIGHTING_BIT);
    glDisable(GL_TEXTURE_2D);
    glPushMatrix();
    glTranslatef(SHOP_X, 0, SHOP_Z);
    glRotatef(90, 0, 1, 0);
    box(0, 0.12f, 0, 6.4f, 0.24f, 4.3f, palette::stone);
    box(0, 1.65f, -1.96f, 6.1f, 3.0f, 0.18f, PINK);
    for (float x : {-3.0f, 3.0f}) {
        box(x, 0.62f, 0, 0.18f, 0.8f, 4.0f, PINK);
        for (float z : {-1.9f, 1.9f})
            box(x, 1.65f, z, 0.16f, 3.0f, 0.16f, GREEN);
    }
    box(0, 3.13f, 0, 6.55f, 0.22f, 4.55f, GREEN);
    box(0, 3.34f, -0.15f, 6.1f, 0.20f, 4.05f, palette::darkGreen);
    // Striped canopy above the open counter.
    for (int i = 0; i < 12; ++i) {
        const float x = -3.0f + (float(i) + 0.5f) * 0.5f;
        const Color col = i % 2 ? palette::cream : PINK;
        box(x, 2.88f, 2.44f, 0.5f, 0.10f, 1.12f, col);
        box(x, 2.72f, 2.96f, 0.5f, 0.28f, 0.10f, col);
    }
    box(0, 0.69f, 1.15f, 5.55f, 0.9f, 0.70f, palette::wood);
    box(0, 1.16f, 1.15f, 5.75f, 0.12f, 0.85f, palette::ivory);
    for (int i = 0; i < 6; ++i) pot(-2.2f + i * 0.88f, 1.15f, 1.22f, i % 4);
    for (int i = 0; i < 5; ++i) pot(-2.0f + i, -1.1f, 0.24f, (i + 1) % 4);
    Passenger::drawStanding(0.0f, 0.24f, -0.25f);
    sign();
    glPopMatrix();
    glPopAttrib();
}

void FlowerShop::addColliders(citylab::Context& ctx) const {
    // Local +Z faces the promenade along world +X.
    ctx.addCollider({SHOP_X - 2.05f, 0.24f, SHOP_Z - 3.1f},
                    {SHOP_X - 1.85f, 3.15f, SHOP_Z + 3.1f});
    for (float side : {-3.0f, 3.0f})
        ctx.addCollider({SHOP_X - 2.0f, 0.24f, SHOP_Z + side - 0.09f},
                        {SHOP_X + 2.0f, 1.05f, SHOP_Z + side + 0.09f});
    ctx.addCollider({SHOP_X + 0.8f, 0.24f, SHOP_Z - 2.8f},
                    {SHOP_X + 1.6f, 1.22f, SHOP_Z + 2.8f});
}

} // namespace team16
