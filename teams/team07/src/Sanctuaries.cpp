#include "Sanctuaries.h"

#include <algorithm>
#include <cmath>

#include "Surfaces.h"

namespace team07 {
namespace {
using namespace surface;
constexpr float tau = 6.2831853f, center = 2.5f, bay = 3.1f;
constexpr V iron{.055f, .082f, .143f}, silver{.57f, .79f, .94f}, moon{.49f, .81f, 1};
constexpr V brass{.82f, .53f, .21f}, coal{.18f, .11f, .093f}, flame{1, .30f, .049f};
constexpr Block seat{{center, .58f, -2.53f}, {2.55f, 1.16f, .77f}};
constexpr Block pyre{{center, .62f, -.92f}, {1.65f, 1.24f, 1.65f}};

void glow(const Finishes& f, V p, V eye, float radius, V color) {
    const float a = std::atan2(eye.x - p.x, eye.z - p.z);
    const V u{radius * std::cos(a), 0, -radius * std::sin(a)}, v{0, radius, 0};
    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDepthMask(GL_FALSE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE);
    tile(f.south, 20, p - u - v, 2.f * u, 2.f * v, color);
    glPopAttrib();
}

// An extruded band follows a pointed arch. Independent UVs keep the stones upright.
void arch(GLuint stone, V tint, V edge) {
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, stone);
    for (float sign : {-1.f, 1.f}) {
        for (int face = 0; face < 3; ++face) {
            const bool reverse = (sign < 0) != (face == 2);
            glBegin(GL_QUAD_STRIP);
            for (int j = 0; j <= 14; ++j) {
                const float a = (reverse ? 14 - j : j) * 1.28f / 14;
                const float x = sign * (bay * .5f - 2.174f * (1 - std::cos(a)));
                const float y = 1.79f + 1.15f * std::sin(a);
                const V n = glm::normalize(V{-sign * 1.15f * std::cos(a), -2.174f * std::sin(a), 0});
                if (face == 1) glNormal3fv(&n.x);
                else glNormal3f(0, 0, face == 0 ? 1 : -1);
                for (int i = 0; i < 2; ++i) {
                    const float z = (face == 1 ? (i ? 1 : -1) : (face == 0 ? 1 : -1)) * .24f;
                    const float h = face == 1 || !i ? y : 3.14f;
                    const V c = tint * (face == 1 ? .49f : i ? .56f : 1.12f);
                    glTexCoord2f(x * .54f, (h + (face == 1 ? z : 0)) * .54f);
                    glColor3fv(&c.x);
                    glVertex3f(x, h, z);
                }
            }
            glEnd();
        }
    }
    glDisable(GL_TEXTURE_2D);
    for (float sign : {-1.f, 1.f}) {
        glBegin(GL_QUAD_STRIP);
        glNormal3f(0, 0, 1);
        for (int j = 0; j <= 16; ++j) {
            const float a = 1.28f * (sign < 0 ? 16 - j : j) / 16;
            const float x = sign * (bay * .5f - 2.174f * (1 - std::cos(a)));
            const float y = 1.79f + 1.15f * std::sin(a);
            glColor3fv(&edge.x);
            glVertex3f(x, y, .248f);
            glColor3f(edge.x * .32f, edge.y * .32f, edge.z * .32f);
            glVertex3f(x + sign * .063f * std::cos(a), y + .072f, .25f);
        }
        glEnd();
    }
}

void arcade(const Finishes& f, bool cavern, bool windows, float time) {
    const V trim = cavern ? silver * .73f : brass;
    const V stone = cavern ? V{.23f, .38f, .63f} : V{.83f, .70f, .57f};
    if (windows) {
        const V window{-4.95f, .15f, -.63f}, width{9.9f, 0, 0};
        const float t = cavern ? .51f : .01f;
        quad(f.vistas, window, width, {0, 2.96f, 0}, white * .73f, white, .99f, .48f, .005f, t);
        block({0, .15f, 0}, {9.76f, .30f, .52f}, stone, f.stone);
        block({0, .33f, 0}, {9.8f, .06f, .58f}, trim);
        if (cavern) {
            glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            glEnable(GL_BLEND);
            glDepthMask(GL_FALSE);
            glBlendFunc(GL_ONE, GL_ONE);
            quad(f.vistas, {-4.92f, .02f, .25f}, width, {0, 0, 3.9f}, moon * .49f, V{0}, 1, .47f, 0, t);
            glBegin(GL_LINES);
            glNormal3f(0, 0, 1);
            for (int i = 0; i < 224; i++) {
                const float y = 2.98f - std::fmod(i * 1.39f + time * (3 + .34f * (i % 7)), 2.64f);
                const float x = (i * 97 % 227 - 113) * .042f;
                glColor3f(.16f, .26f, .33f);
                glVertex3f(x, y, -.34f);
                glColor3f(0, 0, 0);
                glVertex3f(x + .013f, y + .14f, -.34f);
            }
            glEnd();
            glPopAttrib();
        }
    }
    for (int i = 0; i < 4; ++i) {
        const ModelMatrix column;
        glTranslatef((i - 1.5f) * bay, 0, 0);
        block({0, .16f, 0}, {.63f, .32f, .63f}, stone, f.stone);
        block({0, 1.07f, 0}, {.41f, 1.58f, .41f}, stone, f.stone, 1.9f);
        for (float y : {.34f, 1.75f, 1.9f}) block({0, y, 0}, {.57f, .072f, .57f}, trim);
        for (float x : {-.14f, .14f}) roundPart({x, .39f, .213f}, .062f, 1.33f, stone, 1.2f, 8);
        if (i < 3) {
            glTranslatef(bay * .5f, 0, 0);
            arch(f.stone, stone, trim);
        }
    }
}

void lantern(const Finishes& f, V p, V eye, float time) {
    const V light = moon * (.91f + .14f * std::sin(time * 1.8f + p.z));
    const float length = 3.14f - p.y;
    const ModelMatrix chain;
    glTranslatef(p.x, 3.14f, p.z);
    const float angle = .074f * std::sin(1.7f * time + p.x);
    glRotatef(glm::degrees(angle), 0, 0, 1);
    block({0, -length * .5f, 0}, {.019f, length, .019f}, iron);
    glTranslatef(0, -length, 0);
    roundPart({0, -.24f, 0}, .185f, .22f, white, .23f, 12);
    roundPart({0, -.02f, 0}, .11f, .21f, white, 1.68f, 12);
    roundPart({0, .19f, 0}, .036f, .13f, iron, 4.2f, 12);
    roundPart({0, -.32f, 0}, .071f, .11f, iron, .19f, 10);
    for (int k = 0; k < 5; ++k) {
        const ModelMatrix cage;
        glRotatef(k * 72.f, 0, 1, 0);
        for (int j = 0; j < 2; ++j) {
            const ModelMatrix rib;
            glTranslatef(.18f, -.02f, 0);
            glRotatef(j ? -31 : 19, 0, 0, 1);
            block({0, j ? -.126f : .11f, 0}, {.021f, j ? .26f : .23f, .02f}, iron);
        }
    }
    const V front = (eye - p) / std::max(.01f, glm::length(eye - p));
    glow(f, front * .195f, eye - p, .96f, light);
}

void bench(const Finishes& f) {
    const ModelMatrix furniture;
    glTranslatef(center, 0, seat.center.z);
    for (float side : {-1.f, 1.f}) {
        for (float z : {-.23f, .23f}) {
            roundPart({side * 1.02f, .022f, z}, .05f, .46f, iron, 1.9f, 10);
            roundPart({side * 1.02f, .09f, z}, .076f, .038f, silver, 1, 10);
        }
        block({side * 1.12f, .79f, -.253f}, {.08f, .83f, .084f}, iron);
        roundPart({side * 1.12f, 1.20f, -.25f}, .013f, .17f, silver, 5, 10);
        for (int j = 0; j < 3; j++) {
            const ModelMatrix loop;
            glTranslatef(side * (.37f + j * .302f), .82f, -.245f);
            glRotatef(90, 1, 0, 0);
            glScalef(.51f, 1, 1);
            glColor3fv(&silver.x);
            citylab::shapes::torus(.26f, .023f, 16, 4);
        }
        for (int j = 0; j < 8; ++j) {
            const ModelMatrix arm;
            glTranslatef(1.12f * side, .54f, .019f);
            glRotatef(22.5f * j + 11.25f, 1, 0, 0);
            block({0, .274f, 0}, {.069f, .065f, .119f}, iron);
        }
    }
    for (int i = 0; i < 6; i++) {
        block({0, .484f, -.246f + i * .106f}, {2.33f, .064f, .094f}, iron);
        block({0, .52f, -.21f + i * .106f}, {2.31f, .009f, .015f}, silver);
    }
    block({0, 1.116f, -.25f}, {2.31f, .083f, .091f}, iron);
    block({0, .921f, -.246f}, {.72f, .71f, .084f}, iron);
    tile(f.south, 21, {-.35f, .58f, -.20f}, {.70f, 0, 0}, {0, .68f, 0});
    drawSign(f.south, 30, {0, .89f, -.294f}, .66f, 180);
}

void grove(const Finishes& f, V p, V eye, float time) {
    for (int i = 0; i < 8; ++i) {
        const float a = i * 2.4f, r = .47f * std::sin(a * 4);
        const V foot = p + V{r * std::cos(a), 0, r * std::sin(a)};
        const float h = .18f + .46f * std::abs(std::sin(a + p.z));
        const V cap = foot + V{0, h, 0};
        roundPart(foot, .02f, h, silver, 1.6f, 7);
        roundPart(cap, .028f, h * .23f, moon, h * 8, 9);
        glow(f, cap, eye, .43f, moon * (.67f + .18f * std::cos(time + a)));
    }
    glBegin(GL_TRIANGLES);
    for (int i = 0; i < 75; ++i) {
        const float a = i * 2.4f, r = .59f * std::sin(i * 17.f);
        const V base = p + V{r * std::cos(a), 0, r * std::sin(a)};
        const V u{.043f * std::sin(a), 0, -.043f * std::cos(a)};
        const V v{.22f * std::cos(a), .29f + .15f * std::sin(5 * a), .22f * std::sin(a)};
        const V n = glm::normalize(glm::cross(u, v));
        glNormal3fv(&n.x);
        glColor3fv(&iron.x);
        const V left = base - u, right = base + u, tip = base + v;
        glVertex3fv(&left.x);
        glVertex3fv(&right.x);
        glColor3f(.22f, .56f, .68f);
        glVertex3fv(&tip.x);
    }
    glEnd();
}

void sword() {
    const ModelMatrix blade;
    glRotatef(-13, 0, 0, 1);
    for (int i = 0; i < 2; ++i) {
        glBegin(GL_QUAD_STRIP);
        for (int j = 0; j <= 32; ++j) {
            const float t = j / 32.f, a = i * tau / 2 + 2.5f * tau * t;
            const float r = .073f - .04f * t;
            const V n{std::cos(a), 0, std::sin(a)};
            glNormal3fv(&n.x);
            glColor3f(.97f - t * .76f, .39f - t * .24f, .14f);
            glVertex3f(n.x * r, t * 1.54f, n.z * r);
            glColor3f(.97f, .72f, .39f);
            glVertex3f(n.x * r - n.z * .064f, t * 1.54f, n.z * r + n.x * .064f);
        }
        glEnd();
    }
    roundPart({}, .053f, 1.59f, coal, 1.2f, 8);
    for (float s : {-1.f, 1.f}) {
        const ModelMatrix guard;
        glTranslatef(0, 1.56f, 0);
        glRotatef(-s * 16, 0, 0, 1);
        block({s * .21f, 0, 0}, {.44f, .072f, .096f}, brass);
        block({s * .42f, .02f, 0}, {.064f, .136f, .113f}, coal);
    }
    roundPart({0, 1.57f, 0}, .046f, .44f, coal, 1.14f, 12);
    for (int i = 0; i < 8; i++) roundPart({0, 1.58f + .057f * i, 0}, .058f, .019f, brass, 1, 8);
    roundPart({0, 2, 0}, .097f, .098f, brass, .64f, 10);
    roundPart({0, 2.098f, 0}, .021f, .115f, brass, 4.62f, 10);
}

void fire(const Finishes& f, V eye, float time, float boost) {
    const V p{center, .04f, pyre.center.z};
    const float heat = .82f + .12f * std::sin(time * 7) + .06f * std::cos(time * 13);
    pool(p, 3.58f + boost, 3.58f + boost, flame, heat * (.76f + .22f * boost));
    const ModelMatrix hearth;
    glTranslatef(p.x, p.y, p.z);
    roundPart({}, .59f, .17f, coal, 1.42f);
    for (int j = 0; j < 16; ++j) {
        const ModelMatrix stones;
        glRotatef(22.5f * j, 0, 1, 0);
        block({0, .1f, .79f}, {.305f, .21f + .064f * std::cos(j * 3.f), .25f}, {.75f, .52f, .32f}, f.stone);
        glRotatef(25, 0, 0, 1);
        block({-.21f, .267f, .134f}, {.74f, .138f, .14f}, coal, f.stone);
        block({-.16f, .342f, .135f}, {.61f, .019f, .035f}, flame);
    }
    sword();
    eye -= p;
    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_BLEND);
    glDepthMask(GL_FALSE);
    glBlendFunc(GL_ONE, GL_ONE);
    for (int j = 0; j < 31 + int(20 * boost); ++j) {
        const float a = j * 2.4f, phase = time * 4 + a, r = .44f * std::sin(a * 7);
        const V foot{r * std::cos(a), .26f, r * std::sin(a)};
        const V u{.40f * std::cos(a), 0, .40f * std::sin(a)};
        const V v{.12f * std::sin(phase), (.86f + .92f * boost - std::abs(r)) * (1 + .35f * std::sin(phase * 1.7f)), 0};
        tile(f.south, 23, foot - u / 2.f, u, v, (flame + V{0, .18f, .06f} * boost) * (.51f + .19f * std::cos(phase)));
    }
    glPopAttrib();
    glow(f, {0, .59f, 0}, eye, 2.17f + boost, flame * heat);
}

void candles(const Finishes& f, V p, V eye, float time) {
    pool(p, 1.13f, 1.13f, flame, .55f);
    for (int i = 0; i < 6; ++i) {
        const V wax = p + V{.30f * std::sin(i * 2.4f), 0, .21f * std::cos(i * 2.4f)};
        const float h = .19f + .11f * std::sin(i * 4.f);
        const V tip = wax + V{0, h, 0};
        roundPart(wax, .042f, h, {.86f, .68f, .43f}, 1, 8);
        roundPart(tip, .005f, .094f + .024f * std::cos(time * 8 + i), {1, .86f, .37f}, 6, 7);
        glow(f, tip, eye, .34f, flame * .85f);
    }
}

void garden(const Finishes& f, V eye, float time, float ring) {
    // Drooping tendrils curl down from the lintels, away from the stair route.
    for (int i = 0; i < 43; ++i) {
        const float x = -1.94f + .212f * i, length = .46f + .86f * std::pow(std::cos(1.61f * i), 4.f);
        const V top{x, 3.13f, -5.51f + .37f * std::cos(i * 2.4f)};
        V p = top;
        for (int j = 1; j < 9; j++) {
            const float t = j * .125f;
            const V q = top + V{t * .12f * std::sin(6 * t + i + .42f * time), -length * t, 0};
            quad(0, p, {.012f, 0, 0}, q - p, iron, iron);
            const float side = j % 2 ? 1 : -1;
            const V along{side * (.13f - .054f * t), -.138f, .038f};
            const V across{side * .039f, .029f, -.017f};
            quad(0, q, along * .5f + across, along * .5f - across, {.025f, .09f, .14f}, {.10f, .39f, .43f});
            p = q;
        }
        if (i % 4 == 0) glow(f, p, eye, .16f, moon);
    }
    for (float x : {-.63f, 5.63f}) {
        pool({x, .023f, 4.46f}, 1.75f, 1.34f, moon, .52f);
        grove(f, {x, .03f, 4.46f}, eye, time);
    }
    // Bronze station bell and its swinging clapper.
    const ModelMatrix bell;
    glTranslatef(2.5f, 0, 6.88f);
    for (float x : {-.9f, .9f}) {
        roundPart({x, .02f, 0}, .116f, 2.58f, iron, 1.68f, 12);
        for (float h : {.19f, .32f, 2.38f, 2.51f}) roundPart({x, h, 0}, .19f, .074f, silver, 1, 12);
    }
    block({0, 2.56f, 0}, {2.32f, .12f, .16f}, iron);
    const float swing = ring * ring * std::sin(9 * (3 - ring));
    glTranslatef(0, 2.52f, 0);
    glRotatef(2.9f * swing, 0, 0, 1);
    glTranslatef(0, -2.52f, 0);
    roundPart({0, 2.18f, 0}, .12f, .36f, brass, 3);
    roundPart({0, 1.48f, 0}, .36f, .70f, brass, 1.35f);
    roundPart({0, 1.34f, 0}, .49f, .14f, brass, 1.27f);
    for (float h : {1.66f, 1.76f}) roundPart({0, h, 0}, .48f, .034f, coal);
    glTranslatef(0, 1.42f, 0);
    glRotatef(6 * std::sin(time * 2) - 6 * swing, 0, 0, 1);
    roundPart({0, -.36f, 0}, .053f, .37f, iron, 1, 12);
    roundPart({0, -.47f, 0}, .115f, .15f, brass, .71f, 14);
}

void altar(const Finishes& f, V eye, float time) {
    const V stone{.67f, .57f, .48f};
    block({7.14f, .26f, 0}, {1.43f, .52f, 6.84f}, stone, f.stone);
    block({7.28f, .64f, 0}, {1.12f, .26f, 6.41f}, stone, f.stone);
    for (float z : {-3.f, -1.1f, 1.1f, 3.f}) {
        block({7.46f, 1.93f, z}, {.68f, 2.42f, .58f}, stone, f.stone);
        for (float h : {.86f, 2.76f}) block({7.34f, h, z}, {.89f, .17f, .76f}, stone, f.stone);
        candles(f, {6.96f, .79f, z * .69f}, eye, time);
    }
    block({7.44f, 1.81f, 0}, {.60f, 1.06f, 1.96f}, stone, f.stone);
    drawSign(f.south, 31, {7.13f, 1.81f, 0}, 1.79f, -90);
    for (float z : {-2.f, 2.f})
        tile(f.south, 22, {7.24f, 1.03f, z - .46f}, {0, 0, .92f}, {0, 1.98f, 0});
    roundPart({6.97f, .77f, 0}, .19f, .29f, kAmber, .84f, 16);
    roundPart({6.97f, 1.06f, 0}, .077f, .17f, brass, 2.47f, 16);
    roundPart({6.97f, 1.23f, 0}, .095f, .12f, kAmber, .8f, 16);
    glow(f, {6.81f, 1.03f, 0}, eye, .79f, flame);
    for (int i = 0; i < 52; i++) {
        const ModelMatrix debris;
        const float a = i * 2.4f, r = 1.02f + .29f * std::sin(a * 3);
        glTranslatef(center + r * std::cos(a), .046f, pyre.center.z + r * std::sin(a));
        glRotatef(137.f * i, 0, 1, 0);
        block({}, {.152f + .07f * std::cos(a), .09f, .13f}, stone, f.stone);
    }
    // Orange soapstone strokes on the approach.
    for (int i = 0; i < 24; ++i) {
        const float x = center - .51f + (i % 8) * .137f, z = 2.24f + (i / 8) * .16f;
        quad(0, {x, .024f, z}, {.033f, 0, 0}, {.09f * std::sin(i * 9.f), 0, .119f}, brass, flame);
    }
    pool({center, .028f, 2.48f}, 1.24f, .74f, flame, .39f);
}

void particles(const Finishes& f, V eye, float time, bool cavern) {
    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDepthMask(GL_FALSE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE);
    for (int i = 0; i < 124; ++i) {
        const float t = std::fmod(.618f * i + time * (cavern ? .064f : .39f) * (1 + .081f * (i % 7)), 1.f);
        const float a = i * 2.4f + t * 1.7f;
        const float r = (cavern ? 4.34f : .61f + .87f * t) * std::sin(7.f * i);
        const V p{center + r * std::cos(a), .24f + t * 2.73f, -.92f + r * std::sin(a)};
        const float b = std::atan2(eye.x - p.x, eye.z - p.z);
        const float size = cavern ? .084f : .054f;
        const V u{size * std::cos(b), 0, -size * std::sin(b)}, v{0, cavern ? size : size * 1.9f, 0};
        tile(f.south, 20, p, u, v, (cavern ? moon : flame) * std::sin(t * tau * .5f));
    }
    glPopAttrib();
}
}  // namespace

void addSanctuaryColliders(citylab::Context& ctx, int level, const V& origin) {
    addBlockCollider(ctx, origin, level == 2 ? seat : pyre);
    addBlockCollider(ctx, origin, {{center, 1.57f, -7.18f}, {9.96f, 3.14f, 1.19f}});
    if (level == 2) {
        addBlockCollider(ctx, origin, {{7.18f, 1.57f, 0}, {1.19f, 3.14f, 9.96f}});
        addBlockCollider(ctx, origin, {{center, 1.31f, 6.88f}, {2.17f, 2.62f, 1.07f}});
        for (float x : {.28f, 4.72f}) addBlockCollider(ctx, origin, {{x, .36f, -2.56f}, {.90f, .72f, .90f}});
        for (float x : {-.63f, 5.63f}) addBlockCollider(ctx, origin, {{x, .36f, 4.46f}, {.90f, .72f, .90f}});
    } else addBlockCollider(ctx, origin, {{7.05f, 1.57f, 0}, {1.47f, 3.14f, 6.84f}});
    for (int i = 0; i < 4; ++i)
        addBlockCollider(ctx, origin, {{-2.14f, 1.57f, (i - 1.5f) * bay}, {.63f, 3.14f, .63f}});
}

void drawSanctuary(const Finishes& f, int level, V eye, float time, const Interactions& actions) {
    // Below the landing only the ceiling and the walls at the stair opening are visible.
    if (eye.y < -.44f || eye.y > 3.62f) return;
    const bool cavern = level == 2;
    {
        const ModelMatrix rear;
        glTranslatef(center, 0, -6.94f);
        arcade(f, cavern, true, time);
    }
    for (float x : {-2.14f, 6.94f}) {
        if (!cavern && x > 0) continue;
        const ModelMatrix side;
        glTranslatef(x, 0, 0);
        glRotatef(x > 0 ? -90 : 90, 0, 1, 0);
        arcade(f, cavern, x > 0, time);
    }
    for (float x : {-.60f, 2.5f, 5.60f}) {
        block({x, 3.066f, -.03f}, {.21f, .14f, 15.54f}, cavern ? iron : coal, f.stone);
        for (float z : {-4.65f, -1.55f, 1.55f, 4.65f})
            block({x, 3.05f, z}, {3.09f, .17f, .18f}, cavern ? iron : coal, f.stone);
    }
    for (float side : {-1.f, 1.f}) {
        const float x = center + side * 2.22f;
        const V p{x, .024f, -2.56f};
        if (cavern) {
            if (eye.y > .35f) grove(f, p, eye, time);
            pool(p, 1.69f, 1.69f, moon, .53f);
            for (float z : {-2.58f, 3.38f}) lantern(f, {x, 2.41f, z}, eye, time);
        } else {
            candles(f, {x, .026f, -.92f}, eye, time);
            candles(f, {x, .026f, -5.69f}, eye, time);
        }
        for (float z : {-6.56f, 7.58f}) {
            const ModelMatrix banner;
            glTranslatef(x + .84f * side, 1.93f, z);
            if (z > 0) glRotatef(180, 0, 1, 0);
            block({0, 1.01f, 0}, {1.19f, .059f, .055f}, cavern ? silver : brass);
            tile(f.south, cavern ? 21 : 22, {-.44f, -.91f, 0}, {.88f, 0, 0}, {0, 1.92f, 0});
        }
    }
    if (cavern) {
        pool({center, .027f, -2.63f}, 2.18f, 1.04f, iron, .89f);
        if (eye.y > .35f) garden(f, eye, time, actions.ring);
        bench(f);
        for (bool station : {true, false}) {
            const float left = station ? actions.ring : actions.soul;
            if (left == 0) continue;
            const V source{center, station ? 1.43f : .56f, station ? 6.63f : -2.4f};
            const float pulse = std::sin(left * tau / 6);
            pool({center, .038f, source.z}, 2.8f, 2.8f, moon, pulse * .76f);
            for (int i = 0; i < 90; ++i) {
                const float t = std::fmod((3 - left) * .81f + i % 3 * .333f, 1.f);
                const float a = i * tau / 90 + t * 2;
                const float r = station ? 2.68f * t : 1.45f * (1 - t);
                const V p = source + V{r * std::cos(a), station ? .21f * t : 2.34f * t, r * std::sin(a)};
                glow(f, p, eye, .16f, moon * (pulse * std::sin(t * tau * .5f)));
            }
        }
        lantern(f, {center, 2.38f, -3.26f}, eye, time);
    } else {
        altar(f, eye, time);
        fire(f, eye, time, actions.heat);
    }
    particles(f, eye, time, cavern);
}
}  // namespace team07
