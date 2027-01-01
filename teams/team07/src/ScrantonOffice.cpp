#include "ScrantonOffice.h"

#include "Interiors.h"
#include "Surfaces.h"

namespace team07 {
namespace {
using namespace surface;
constexpr V cream{.94f, .91f, .81f}, oak{.81f, .59f, .39f}, trim{.42f, .29f, .20f};
constexpr V ink{.12f, .16f, .20f}, brass{.96f, .73f, .31f};
constexpr float height = 2.73f;
constexpr Block manager{{-1.25f, .4f, 2.63f}, {.87f, .8f, 1.89f}};
constexpr Block conference{{-1.16f, .4f, -1.58f}, {.99f, .8f, 2.69f}};
constexpr Block kitchen{{-.65f, .48f, -7.31f}, {3.86f, .96f, .68f}};
constexpr Block annex{{5.43f, .4f, -6.35f}, {3.78f, .8f, .95f}};
constexpr Block copier{{7.27f, .57f, 3.75f}, {.88f, 1.14f, 1.05f}};
constexpr V sage{.53f, .62f, .50f};
constexpr float salesX = 3.10f;
constexpr float pods[] = {1.975f, -1.655f};

// Enter between the stairwell and the waiting area. Both glass offices face sales.
template <class Visit>
void partitions(Visit wall) {
    wall(-2.70f, -1.73f, .10f, 12.24f);
    wall(-2.70f, 7.01f, .10f, 1.66f);
    wall(-1.18f, 4.35f, 3.04f, .12f, true);
    wall(-1.18f, .96f, 3.04f, .12f);
    wall(.34f, 3.29f, .12f, 2.12f, true);
    wall(.34f, -2.13f, .12f, 3.90f, true);
    wall(-.92f, -4.08f, 3.56f, .12f);
    wall(4.94f, -4.08f, 5.74f, .12f);
    wall(2.92f, -6.61f, .11f, 2.44f);
}

void slats(float width, float lift) {
    const float step = .058f - .052f * lift;
    for (int i = 0; i < 25; ++i) {
        const float y = 2.33f - step * i;
        quad(0, {-width / 2, y, .028f}, {width, 0, 0}, {0, .026f, -.056f}, {.58f, .55f, .48f}, cream);
    }
    block({0, 2.32f - step * 24, 0}, {width, .023f, .064f}, cream);
    for (float side : {-.37f, .37f})
        block({width * side, 2.34f - step * 12, .027f}, {.009f, step * 24, .008f}, steel);
}

void blinds(float x, float z, float width, float yaw, bool fixed) {
    const ModelMatrix frame;
    glTranslatef(x, 0, z);
    glRotatef(yaw, 0, 1, 0);
    for (float y : {.85f, 2.42f}) block({0, y, 0}, {width, .092f, .16f}, trim);
    for (float side : {-.485f, 0.f, .485f})
        block({width * side, 1.63f, 0}, {.054f, 1.56f, .14f}, trim);
    if (fixed) slats(width, .04f);
}

void chair(V p, float yaw, bool guest = false) {
    pool(p + V{0, .026f, 0}, .45f, .49f, dark, .76f, 12);
    const ModelMatrix seat;
    glTranslatef(p.x, 0, p.z);
    glRotatef(yaw, 0, 1, 0);
    block({0, .47f, 0}, {.49f, .10f, .49f}, ink);
    block({0, .76f, .22f}, {.48f, .51f, .087f}, ink);
    block({0, .26f, 0}, {.085f, .38f, .085f}, steel);
    for (float x : {-.248f, .248f}) {
        block({x, .685f, .02f}, {.05f, .036f, .32f}, dark);
        quad(0, {x, .5f, -.028f}, {0, .18f, 0}, {0, 0, .054f}, dark, steel);
    }
    for (int i = 0; i < 5; ++i) {
        glRotatef(72, 0, 1, 0);
        quad(0, {-.026f, .117f, 0}, {.052f, 0, 0}, {0, -.05f, .26f}, steel, dark);
        if (!guest) block({0, .055f, .245f}, {.067f, .081f, .069f}, dark);
    }
}

void computer(const Finishes& f, V p, int screen) {
    const ModelMatrix pc;
    glTranslatef(p.x, p.y, p.z);
    block({0, .013f, 0}, {.25f, .026f, .15f}, dark);
    block({0, .10f, -.03f}, {.061f, .18f, .073f}, steel);
    block({0, .29f, 0}, {.50f, .33f, .075f}, dark);
    block({0, .28f, -.046f}, {.28f, .19f, .042f}, ink);
    for (int j = 0; j < 7; ++j)
        quad(0, {-.10f + j * .03f, .255f, -.069f}, {.012f, 0, 0}, {0, .074f, 0}, dark, dark);
    tile(f.south, screen, {-.229f, .154f, .039f}, {.458f, 0, 0}, {0, .27f, 0});
    block({.204f, .132f, .04f}, {.015f, .005f, .006f}, kAqua);
    block({0, .013f, .299f}, {.45f, .026f, .155f}, dark);
    tile(f.south, 7, {-.22f, .027f, .369f}, {.44f, 0, 0}, {0, 0, -.14f});
    block({.31f, .015f, .30f}, {.056f, .03f, .094f}, ink);
    for (int i = 0; i < 3; i++) {
        const ModelMatrix stack;
        glTranslatef(-.395f, .013f + .027f * i, .106f);
        glRotatef(i * 6.f, 0, 1, 0);
        block({}, {.228f, .026f, .29f}, i == 1 ? brass : white);
    }
    pool({0, .003f, .01f}, .39f, .19f, dark, .62f, 10);
    block({-.172f, .131f, .044f}, {.066f, .067f, .005f}, {1, .91f, .41f});
}

void salesDesk(const Finishes& f, float z, float yaw) {
    const ModelMatrix desk;
    glTranslatef(salesX, 0, z);
    glRotatef(yaw, 0, 1, 0);
    block({0, .76f, 0}, {2.62f, .08f, .86f}, oak, f.wood);
    block({0, .46f, -.39f}, {2.56f, .51f, .06f}, cream);
    for (float x : {-.65f, .65f}) {
        block({1.61f * x, .38f, 0}, {.44f, .72f, .76f}, steel);
        for (float y : {.17f, .40f, .63f}) {
            quad(0, {1.61f * x - .209f, y - .105f, .386f}, {.418f, 0, 0}, {0, .21f, 0}, cream * .65f, cream);
            quad(0, {1.61f * x - .095f, y + .042f, .392f}, {.19f, 0, 0}, {0, .024f, 0}, dark, steel);
        }
        chair({x, 0, .82f}, x * 12, z < 0);
        computer(f, {x, .8f, -.11f}, x < 0 && yaw == 0 && z > 0 ? 6 : x < 0 ? 5 : 4);
        if (x < 0) {
            // Phone and receiver on the outside edge of each sales pod.
            block({-1.14f, .846f, .213f}, {.23f, .082f, .17f}, ink);
            block({-1.14f, .903f, .16f}, {.26f, .049f, .046f}, dark);
            tile(f.south, 7, {-1.22f, .89f, .29f}, {.16f, 0, 0}, {0, 0, -.086f});
        }
        if (yaw == 0 && z > 0) {
            block({x + .395f, .89f, .06f}, {.36f, .18f, .05f}, trim);
            drawSign(f.south, x < 0 ? 17 : 18, {x + .395f, .89f, .088f}, .35f);
        }
    }
}

void jelly(float remaining) {
    const ModelMatrix dish;
    glTranslatef(salesX, .80f, 2.64f);
    roundPart({}, .143f, .014f, cream, 1, 16);
    glTranslatef(0, .014f, 0);
    const float wave = .13f * remaining * std::sin(24 * (1.5f - remaining));
    glScalef(1 - wave * .5f, 1 + wave, 1 - wave * .5f);
    glRotatef(wave * 30, 0, 0, 1);
    block({0, .031f, 0}, {.18f, .024f, .05f}, ink);
    block({.004f, .072f, 0}, {.16f, .035f, .05f}, {.77f, .10f, .05f});
    glPushAttrib(GL_COLOR_BUFFER_BIT | GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT | GL_CURRENT_BIT);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    roundPart({}, .108f, .123f, {1, .75f, .03f}, 1.23f, 16, .45f);
    glPopAttrib();
}

void curvedDesk(const Finishes& f, float radius, float y, float thick, float depth, V color) {
    const auto point = [](float r, float h, int i) {
        return V{3.99f - r * std::cos(i * .07854f), h, 6.79f - r * std::sin(i * .07854f)};
    };
    for (int i = 0; i < 20; ++i) {
        const V a = point(radius, y, i), b = point(radius, y, i + 1);
        const V c = point(radius - depth, y, i), d = point(radius - depth, y, i + 1);
        const V h{0, thick, 0};
        const float shade = .76f + .18f * std::sin(i * .157f);
        quad(f.wood, a, b - a, h, color * (shade - .19f), color * shade, .19f, thick, .19f * i);
        quad(f.wood, d, c - d, h, color * .58f, color * .83f, .15f, thick);
        if (i == 0) quad(f.wood, c, a - c, h, trim, color);
        if (i == 19) quad(f.wood, b, d - b, h, trim, color);
    }
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, f.wood);
    glColor3fv(&color.x);
    glNormal3f(0, 1, 0);
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= 20; ++i) {
        for (float r : {radius - depth, radius}) {
            const V v = point(r, y + thick, i);
            glTexCoord2f(v.x, v.z);
            glVertex3fv(&v.x);
        }
    }
    glEnd();
    glDisable(GL_TEXTURE_2D);
}

void frontDesk(const Finishes& f, bool close) {
    const V maple{1, .79f, .52f};
    curvedDesk(f, 2.45f, .03f, 1.035f, .13f, maple);
    curvedDesk(f, 2.47f, .021f, .085f, .19f, trim);
    curvedDesk(f, 2.52f, 1.065f, .061f, .43f, maple);
    curvedDesk(f, 2.34f, .746f, .054f, .74f, oak);
    if (!close) return;
    block({2.90f, .72f, 7.51f}, {2.62f, 1.44f, .48f}, trim, f.wood);
    for (float x : {2.28f, 3.52f})
        for (float y : {.32f, .75f, 1.18f})
            tile(f.south, 11, {x + .60f, y - .18f, 7.256f}, {-1.2f, 0, 0}, {0, .36f, 0}, {.84f, .84f, .80f});
    for (float x : {2.06f, 3.68f}) {
        block({x, 1.62f, 7.46f}, {.65f, .36f, .44f}, cream);
        drawSign(f.south, 14, {x, 1.62f, 7.226f}, .58f, 180);
    }
    chair({3.31f, 0, 6.25f}, 34);
    {
        const ModelMatrix screen;
        glTranslatef(2.62f, .8f, 5.16f);
        glRotatef(39, 0, 1, 0);
        computer(f, {}, 5);
    }
    block({3.36f, .847f, 4.96f}, {.31f, .094f, .24f}, ink);
    block({3.36f, .947f, 4.92f}, {.35f, .068f, .077f}, dark);
    for (float x : {3.22f, 3.5f}) block({x, .92f, 4.92f}, {.08f, .105f, .084f}, ink);
    for (int i = 0; i < 9; ++i)
        horizontal(0, 3.30f + i % 3 * .058f, .897f, 4.99f + i / 3 * .032f, .036f, .02f, cream, 1);
    for (int i = 0; i < 2; ++i) {
        block({1.23f, .19f + i * .36f, 6.58f}, {.54f, .36f, .47f}, oak);
        block({1.23f, .35f + i * .36f, 6.58f}, {.56f, .06f, .49f}, cream);
    }
    {
        const ModelMatrix plaque;
        glTranslatef(2.80f, 1.197f, 4.76f);
        glRotatef(-150, 0, 1, 0);
        block({}, {.336f, .146f, .042f}, brass);
        drawSign(f.south, 19, {0, 0, .024f}, .303f);
    }
    // Gooseneck desk lamp.
    roundPart({3.56f, 1.13f, 4.54f}, .13f, .025f, ink, 1, 10);
    roundPart({3.56f, 1.15f, 4.54f}, .014f, .38f, dark, 1, 8);
    block({3.56f, 1.53f, 4.69f}, {.032f, .034f, .33f}, steel);
    roundPart({3.56f, 1.42f, 4.86f}, .061f, .12f, ink, 2.86f, 12);
    roundPart({3.56f, 1.412f, 4.86f}, .149f, .014f, {1, .97f, .79f}, 1, 12);
    // Candy dish and the turquoise teapot on the curved ledge.
    const ModelMatrix ledge;
    glTranslatef(2.25f, -.022f, 5.f);
    glRotatef(-126, 0, 1, 0);
    roundPart({.56f, 1.15f, .14f}, .126f, .072f, steel, .64f, 14);
    for (int i = 0; i < 14; ++i)
        block({.56f + .071f * std::sin(i * 4.f), 1.22f + .016f * (i % 2), .14f + .07f * std::cos(i * 4.f)},
              {.041f, .035f, .043f}, i % 3 ? brass : V{.86f, .13f, .32f});
    const V jade{.23f, .72f, .69f};
    roundPart({1.09f, 1.15f, .03f}, .09f, .15f, jade, 1.33f, 16);
    roundPart({1.09f, 1.30f, .03f}, .029f, .04f, jade, 3.4f, 16);
    {
        const ModelMatrix handle;
        glTranslatef(.98f, 1.23f, .03f);
        glRotatef(90, 1, 0, 0);
        glColor3fv(&jade.x);
        citylab::shapes::torus(.056f, .012f, 12, 5);
    }
    glTranslatef(1.20f, 1.23f, .03f);
    glRotatef(-44, 0, 0, 1);
    roundPart({}, .023f, .14f, jade, 2, 10);
}

void managerOffice(const Finishes& f) {
    // Desk faces the aisle, with the credenza on the entrance side.
    const ModelMatrix corner;
    glTranslatef(manager.center.x, 0, manager.center.z);
    glRotatef(90, 0, 1, 0);
    glTranslatef(1.12f, 0, -1.02f);
    block({-1.12f, .37f, 1.02f}, {1.92f, .74f, .82f}, trim, f.wood);
    block({-1.12f, .77f, 1.02f}, {2.02f, .06f, .9f}, oak, f.wood);
    chair({-1.14f, 0, .21f}, 180);
    drawSign(f.south, 16, {-.99f, .63f, 1.44f}, .55f);
    {
        const ModelMatrix screen;
        glRotatef(180, 0, 1, 0);
        computer(f, {1.56f, .8f, -.99f}, 5);
    }
    const V mug{-.48f, .80f, 1.26f};
    roundPart(mug, .077f, .154f, white, 1, 16);
    roundPart(mug + V{0, .154f, 0}, .066f, .001f, trim * .4f, 1, 16);
    tile(f.south, 13, mug + V{-.057f, .016f, .078f}, {.114f, 0, 0}, {0, .122f, 0});
    block(mug + V{.087f, .079f, 0}, {.054f, .080f, .028f}, white);
    chair({-1.44f, 0, 2.12f}, -12, true);
    block({-1.12f, 1.36f, -.354f}, {3.29f, 2.71f, .055f}, sage);
    quad(0, {-2.26f, .86f, -.32f}, {1.91f, 0, 0}, {0, 1.52f, 0}, {.62f, .72f, .61f}, {1, .98f, .91f});
    blinds(-1.3f, -.25f, 1.97f, 0, true);
    for (int i = 0; i < 2; ++i) {
        block({.19f, 1.42f + .52f * i, -.30f}, {.48f, .38f, .04f}, trim);
        drawSign(f.south, i ? 9 : 10, {.19f, 1.42f + .52f * i, -.275f}, .43f);
    }
    // End panels and brass pulls on the filing credenza.
    for (float z : {.11f, .98f, 1.85f}) {
        block({-2.25f, .51f, z}, {.037f, .84f, .813f}, trim, f.wood);
        block({-2.22f, .66f, z}, {.035f, .031f, .20f}, brass);
    }
    // Globe, blotter and pen cup.
    horizontal(0, -1.12f, .804f, 1.13f, .59f, .4f, ink, 1);
    roundPart({-1.94f, .8f, 1.3f}, .092f, .03f, trim, 1, 10);
    roundPart({-1.94f, .83f, 1.3f}, .014f, .11f, brass, 1, 8);
    {
        const ModelMatrix globe;
        glTranslatef(-1.94f, 1.003f, 1.3f);
        glColor3f(.26f, .56f, .63f);
        citylab::shapes::sphere(.117f, 12, 7);
        glRotatef(62, 1, 0, 0);
        glColor3fv(&brass.x);
        citylab::shapes::torus(.138f, .006f, 14, 4);
    }
    roundPart({-.45f, .8f, .87f}, .045f, .094f, ink, 1, 8);
    for (int i = 0; i < 4; ++i)
        block({-.47f + i * .014f, .917f + i * .005f, .87f}, {.008f, .09f, .008f}, i % 2 ? brass : kAqua);
    // Brass Dundies across the credenza.
    block({-2.48f, .5f, .99f}, {.42f, 1, 2.6f}, oak, f.wood);
    for (int i = 0; i < 4; ++i) {
        const V p{-2.48f, 1, .28f + i * .45f};
        block(p + V{0, .046f, 0}, {.178f, .092f, .19f}, trim);
        roundPart(p + V{0, .09f, 0}, .041f, .16f, brass, .63f, 8);
        roundPart(p + V{0, .25f, 0}, .035f, .064f, brass, 1, 8);
        block(p + V{0, .219f, 0}, {.062f, .034f, .17f}, brass);
    }
}

void breakRoom(const Finishes& f) {
    block(kitchen.center, kitchen.size, oak, f.wood);
    block({-.65f, .99f, -7.31f}, {3.96f, .07f, .76f}, cream);
    for (int i = 0; i < 6; ++i) {
        const float x = -2.24f + i * .64f;
        block({x, 1.94f, -7.45f}, {.623f, .73f, .35f}, oak, f.wood);
        block({x + .22f, 1.77f, -7.25f}, {.02f, .16f, .04f}, steel);
    }
    block({-.54f, 1.03f, -7.28f}, {.76f, .03f, .41f}, steel);
    block({-.54f, 1.17f, -7.52f}, {.034f, .31f, .034f}, steel);
    block({-.54f, 1.32f, -7.44f}, {.034f, .034f, .21f}, steel);
    block({-2, 1.22f, -7.29f}, {.62f, .39f, .43f}, ink);
    block({-2, 1.23f, -7.06f}, {.41f, .26f, .04f}, steel);
    drawSign(f.south, 15, {4.68f, 1.69f, -4.f}, 1.53f);
    block({1.91f, .99f, -7.31f}, {.96f, 1.98f, .86f}, cream);
    block({1.91f, 1.32f, -6.87f}, {.94f, .027f, .02f}, steel);
    block({1.57f, 1.02f, -6.83f}, {.04f, .42f, .058f}, steel);
    drawSign(f.south, 10, {1.93f, 1.61f, -6.867f}, .48f);
    block(annex.center, annex.size, oak, f.wood);
    for (float x : {4.44f, 6.42f}) {
        computer(f, {x, .8f, -6.44f}, 4);
        chair({x, 0, -5.54f}, -5, true);
    }
    block({-.99f, 1.10f, -4.16f}, {1.86f, .92f, .06f}, trim);
    drawSign(f.south, 10, {-.99f, 1.10f, -4.2f}, 1.74f, 180);
}

void plant(V at) {
    const ModelMatrix pot;
    glTranslatef(at.x, at.y, at.z);
    roundPart({}, .226f, .38f, trim, .74f, 12);
    for (int i = 0; i < 29; i++) {
        const ModelMatrix leaf;
        glTranslatef(0, .36f, 0);
        glRotatef(137.f * i, 0, 1, 0);
        glRotatef(12.f + (i % 7) * 6, 0, 0, 1);
        const float h = 1.43f - .102f * (i % 7);
        quad(0, {}, {.095f, h * .54f, 0}, {-.105f, h * .46f, .068f}, {.06f, .19f, .09f}, {.36f, .54f, .22f});
    }
}

void conferenceRoom(const Finishes& f, bool close) {
    block({-1.16f, .76f, -1.58f}, {.99f, .08f, 2.69f}, oak, f.wood);
    for (float z : {-2.4f, -.76f}) block({-1.16f, .38f, z}, {.57f, .76f, .24f}, trim);
    block({-1.18f, 1.63f, -4.0f}, {2.54f, 1.39f, .04f}, steel);
    drawSign(f.south, 8, {-1.18f, 1.63f, -3.975f}, 2.47f);
    drawSign(f.south, 12, {-1.18f, 1.77f, .89f}, 2.25f, 180);
    if (!close) return;
    for (int i = 0; i < 3; ++i) {
        for (float x : {-2.03f, -.30f}) chair({x, 0, -2.46f + i * .88f}, x < -1 ? -90 : 90, true);
        horizontal(0, -1.41f, .803f, -2.51f + i * .89f, .29f, .22f, cream, 1);
    }
    for (int i = 0; i < 6; ++i) {
        const ModelMatrix balloon;
        glTranslatef(-2.21f + .4f * i, 2.26f + .073f * (i % 2), .77f);
        block({0, .22f, 0}, {.007f, .42f, .007f}, trim);
        glScalef(.92f, .79f, 1);
        glColor3f(.29f + .22f * (i % 3), .24f + .24f * (i % 3), .24f + .24f * (i % 3));
        citylab::shapes::sphere(.12f, 7, 4);
    }
    // Rolling TV cart.
    block({-2.20f, .49f, .46f}, {.67f, .96f, .58f}, trim, f.wood);
    block({-2.20f, 1.26f, .46f}, {.74f, .58f, .55f}, ink);
    drawSign(f.south, 0, {-2.20f, 1.26f, .18f}, .64f, 180);
}

void waitingArea(const Finishes& f) {
    const V linen{.84f, .79f, .66f};
    block({-.41f, .32f, 7.20f}, {2.39f, .55f, .84f}, linen, f.carpet, .75f);
    block({-.41f, .76f, 7.50f}, {2.32f, .50f, .24f}, linen, f.carpet);
    for (float x : {-1.53f, .71f}) block({x, .62f, 7.16f}, {.19f, .31f, .81f}, linen, f.carpet);
    for (float x : {-1.06f, -.41f, .24f}) block({x, .54f, 7.05f}, {.64f, .165f, .68f}, linen, f.carpet);
    plant({-2.15f, .016f, 7.26f});
    block({-.41f, 1.75f, 7.79f}, {2.20f, 1.25f, .09f}, trim, f.wood);
    drawSign(f.south, 9, {-.41f, 1.75f, 7.736f}, 2.08f, 180);
    // Coat stand on the end of the sofa.
    roundPart({.99f, .02f, 7.51f}, .21f, .036f, steel, 1, 8);
    roundPart({.99f, .055f, 7.51f}, .024f, 1.89f, steel, 1, 8);
    for (int i = 0; i < 4; ++i) {
        const ModelMatrix hook;
        glTranslatef(.99f, 1.63f, 7.51f);
        glRotatef(90.f * i, 0, 1, 0);
        glRotatef(43.f, 0, 0, 1);
        block({.128f, 0, 0}, {.256f, .029f, .03f}, steel);
    }
}

void accounting(const Finishes& f) {
    for (float z : {1.34f, 6.08f}) {
        const ModelMatrix files;
        glTranslatef(7.19f, 0, z);
        glRotatef(-90, 0, 1, 0);
        block({0, .39f, 0}, {2.42f, .78f, .85f}, cream);
        block({0, .78f, 0}, {2.53f, .06f, .91f}, oak, f.wood);
        computer(f, {0, .81f, -.09f}, z > 3 ? 4 : 5);
        chair({0, 0, .86f}, -7, true);
        for (float x : {-.89f, .89f}) {
            block({x, .96f, 0}, {.49f, .30f, .37f}, cream);
            drawSign(f.south, 14, {x, .96f, .19f}, .48f);
        }
    }
    for (int i = 0; i < 3; ++i) {
        const float x = 5.68f + i * .69f;
        block({x, .68f, -3.68f}, {.679f, 1.36f, .65f}, {.60f, .58f, .51f});
        for (int j = 0; j < 4; ++j) {
            const float y = .20f + .326f * j;
            quad(0, {x - .32f, y - .15f, -3.35f}, {.64f, 0, 0}, {0, .30f, 0}, steel, cream);
            block({x, y, -3.336f}, {.215f, .039f, .043f}, ink);
        }
        block({x, 1.52f, -3.67f}, {.58f, .31f, .4f}, cream);
        drawSign(f.south, 14, {x, 1.52f, -3.46f}, .54f);
    }
    plant({7.27f, .016f, -2.66f});
    // Copier drawers, paper slot, display and feeder.
    block(copier.center, copier.size, cream);
    for (float y : {.21f, .47f, .74f})
        block({6.817f, y, 3.75f}, {.04f, .07f, .43f}, steel);
    block({6.82f, .95f, 3.75f}, {.07f, .18f, .64f}, ink);
    block({7.31f, 1.135f, 3.75f}, {.74f, .065f, .96f}, steel);
    block({7.47f, 1.23f, 3.78f}, {.38f, .14f, .74f}, cream);
    block({6.86f, 1.16f, 3.75f}, {.18f, .055f, .61f}, ink);
    horizontal(0, 6.85f, 1.19f, 3.65f, .13f, .25f, kAqua, 1);
    roundPart({6.85f, 1.19f, 3.94f}, .049f, .021f, {.18f, .74f, .24f}, 1, 12);
}
}  // namespace

void drawOfficeActions(const Finishes& f, const Interactions& a, float hour) {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_TEXTURE_BIT);
    glDisable(GL_LIGHTING);
    jelly(a.wobble);
    {
        const ModelMatrix clock;
        glTranslatef(7.715f, 2.04f, 3.62f);
        glRotatef(-90, 0, 1, 0);
        glRotatef(90, 1, 0, 0);
        roundPart({}, .244f, .047f, ink, 1, 24);
        roundPart({0, .048f, 0}, .219f, .005f, cream, 1, 24);
        for (int i = 0; i < 12; ++i) {
            glRotatef(30, 0, 1, 0);
            horizontal(0, 0, .055f, -.188f, .013f, .036f, ink, 1);
        }
        glRotatef(-hour * 30, 0, 1, 0);
        horizontal(0, 0, .058f, -.055f, .022f, .133f, ink, 1);
        glRotatef(-hour * 330, 0, 1, 0);
        horizontal(0, 0, .061f, -.084f, .014f, .18f, ink, 1);
    }
    {
        const ModelMatrix shutter;
        glTranslatef(.34f, 0, 3.29f);
        glRotatef(90, 0, 1, 0);
        slats(2.12f, glm::smoothstep(0.f, 1.f, a.blind));
    }
    if (a.copy > 0) {
        const float t = 2 - a.copy;
        const float scan = 3.75f - .41f * std::cos(5 * t);
        horizontal(0, 7.12f, 1.17f, scan, .29f, .065f, kAqua, 1);
        pool({7.13f, 1.174f, scan}, .27f, .23f, kAqua, .7f);
        const float x = 7.03f - .48f * glm::smoothstep(.33f, 1.54f, t);
        block({x, .91f, 3.75f}, {.49f, .014f, .34f}, white);
        tile(f.south, 8, {x - .21f, .919f, 3.59f}, {0, 0, .32f}, {.406f, 0, 0});
    }
    glPopAttrib();
}

void addScrantonColliders(citylab::Context& ctx, const V& origin) {
    partitions([&](float x, float z, float w, float d, bool = false) {
        addBlockCollider(ctx, origin, {{x, height / 2, z}, {w, height, d}});
    });
    for (float z : pods) {
        addBlockCollider(ctx, origin, {{salesX, .59f, z}, {2.62f, 1.18f, 1.75f}});
        for (float side : {-1.f, 1.f}) {
            for (float x : {2.45f, 3.75f})
                addBlockCollider(ctx, origin, {{x, .51f, z + side * 1.265f}, {.54f, 1.02f, .59f}});
        }
    }
    for (float x : {-2.03f, -.30f}) addBlockCollider(ctx, origin, {{x, .51f, -1.58f}, {.53f, 1.02f, 2.34f}});
    for (float z : {1.34f, 6.08f}) {
        addBlockCollider(ctx, origin, {{7.19f, .55f, z}, {.89f, 1.1f, 2.5f}});
        addBlockCollider(ctx, origin, {{6.33f, .51f, z}, {.59f, 1.02f, .55f}});
    }
    for (const Block& b : {manager, conference, copier, kitchen, annex,
                           Block{{-1.32f, .52f, 3.99f}, {2.6f, 1.04f, .42f}},
                           Block{{-2.06f, .51f, 2.65f}, {.59f, 1.02f, .54f}},
                           Block{{-.15f, .51f, 2.95f}, {.55f, 1.02f, .54f}},
                           Block{{-2.2f, .76f, .46f}, {.74f, 1.52f, .58f}},
                           Block{{-.63f, .51f, 7.24f}, {3.65f, 1.02f, .89f}},
                           Block{{1.23f, .36f, 6.58f}, {.54f, .72f, .47f}},
                           Block{{1.93f, .56f, 6.02f}, {.71f, 1.12f, 1.59f}},
                           Block{{2.48f, .56f, 5.15f}, {.73f, 1.12f, .87f}},
                           Block{{3.34f, .56f, 4.82f}, {1.30f, 1.12f, .86f}},
                           Block{{3.31f, .51f, 6.25f}, {.64f, 1.02f, .64f}},
                           Block{{2.9f, .83f, 7.51f}, {2.62f, 1.66f, .48f}},
                           Block{{6.37f, .79f, -3.68f}, {2.08f, 1.58f, .65f}},
                           Block{{7.27f, .48f, -2.66f}, {.54f, .96f, .54f}},
                           Block{{1.91f, .99f, -7.31f}, {.96f, 1.98f, .86f}},
                           Block{{4.44f, .51f, -5.54f}, {.54f, 1.02f, .54f}},
                           Block{{6.42f, .51f, -5.54f}, {.54f, 1.02f, .54f}}})
        addBlockCollider(ctx, origin, b);
}

void drawScrantonOffice(const Finishes& f, bool close) {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_TEXTURE_BIT);
    glDisable(GL_LIGHTING);
    const V grey{.59f, .58f, .55f};
    horizontal(f.carpet, 0, .012f, 5.05f, 15.9f, 5.6f, grey, 2.4f);
    horizontal(f.carpet, 2.6f, .012f, -2.85f, 10.54f, 10.2f, grey, 2.4f);
    horizontal(f.panels, .08f, .018f, -5.97f, 5.54f, 3.74f, cream, 1.2f);
    horizontal(f.ceiling, 2.62f, height, 0, 10.6f, 15.95f, white, 2.4f, true);
    partitions([&](float x, float z, float w, float d, bool window = false) {
        const float h = window ? .85f : height;
        block({x, h / 2, z}, {w, h, d}, cream);
        block({x, .06f, z}, {w + .02f, .12f, d + .02f}, trim);
        if (window) {
            block({x, 2.57f, z}, {w, .32f, d}, cream);
            blinds(x, z, w > d ? w : d, w > d ? 0 : 90, !close || z != 3.29f);
        }
    });
    // Door casings, transom and sidelights on the stair landing.
    for (float z : {4.39f, 6.18f})
        block({-2.7f, 1.16f, z}, {.17f, 2.32f, .10f}, trim, f.wood);
    block({-2.7f, 2.51f, 5.28f}, {.16f, .43f, 1.91f}, trim, f.wood);
    drawSign(f.south, 0, {-2.76f, 1.6f, 7}, 1.45f, -90);
    drawSign(f.south, 28, {-2.76f, 1.6f, 3.53f}, 1.49f, -90);
    for (float z : {.96f, 2.21f, -.17f}) block({.34f, 1.16f, z}, {.18f, 2.32f, .083f}, trim);
    block({.34f, 2.51f, 1.02f}, {.15f, .43f, 2.39f}, cream);
    block({.34f, 1.37f, .96f}, {.16f, 2.71f, .16f}, trim);
    drawSign(f.south, 16, {.415f, .58f, 2.8f}, .57f, 90);
    drawSign(f.south, 10, {2.98f, 1.68f, -4.f}, 1.51f);
    frontDesk(f, close);
    conferenceRoom(f, close);
    if (close) {
        waitingArea(f);
        accounting(f);
        managerOffice(f);
        breakRoom(f);
        for (const Block& b : {manager, copier, conference, annex})
            pool({b.center.x, .024f, b.center.z}, b.size.x * .75f + .4f, b.size.z * .75f + .4f, dark, .83f);
        pool({2.73f, .024f, 5.54f}, 2.33f, 1.94f, dark, .73f);
        for (float z : {-5.90f, -1.97f, 1.97f, 5.28f}) blinds(7.77f, z, 2.79f, -90, true);
        blinds(5.9f, 7.8f, 2.79f, 180, true);
        // The window returns break up the long grey wall between accounting and sales.
        for (float z : {-3.94f, 0.f, 3.62f}) {
            block({7.84f, 1.36f, z}, {.21f, 2.72f, z > 3 ? .59f : 1.28f}, cream);
        }
        block({7.86f, 2.59f, 0}, {.22f, .25f, 15.64f}, cream);
        block({7.86f, .42f, 0}, {.22f, .82f, 15.64f}, cream);
        block({7.73f, .078f, 0}, {.08f, .14f, 15.64f}, trim);
        block({4.25f, 1.36f, 7.84f}, {.49f, 2.72f, .23f}, cream);
        drawSign(f.south, 0, {4.24f, 1.68f, 7.715f}, .45f, 180);
        for (float z : pods) {
            pool({salesX, .025f, z}, 2.34f, 1.98f, dark, .88f);
            salesDesk(f, z - .445f, 180);
            salesDesk(f, z + .445f, 0);
        }
    } else {
        for (float z : pods) block({salesX, .4f, z}, {2.62f, .8f, 1.75f}, oak, f.wood);
        for (const Block& b : {manager, kitchen, annex, copier}) block(b.center, b.size, oak, f.wood);
    }
    glPopAttrib();
}
}  // namespace team07
