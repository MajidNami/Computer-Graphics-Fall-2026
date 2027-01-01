#include "Plaza.h"

#include <algorithm>
#include <iterator>

namespace team07 {
namespace {
using V = glm::vec3;
constexpr V basalt{.12f, .17f, .19f}, stone{.66f, .64f, .57f}, lawn{.26f, .40f, .29f};
constexpr V bronze{.82f, .49f, .22f}, cedar{.54f, .29f, .14f};
constexpr glm::vec2 trees[] = {{-31, 26}, {-31, 10}, {-31, -6}, {-31, -22}, {-31, -38},
                               {-16, -40}, {0, -40}, {16, -40}, {31, -38}, {31, -22}, {31, -6},
                               {31, 6}, {0, -26}, {15, -26}, {-20, 30}, {-24, 4}, {34, 31}};
constexpr V benches[] = {{-8, 0, 11}, {-10.8f, 0, 11}, {-17.6f, 0, 17}, {-15, 0, 23}, {-10, 0, 23},
                         {9, 0, 18}, {9, 0, 23}};
constexpr float benchYaw[] = {90, 90, 90, 180, 180, -90, -90};

void tree(float scale, bool distant) {
    glScalef(scale, scale, scale);
    drawBlock({{0, .16f, 0}, {3.2f, .32f, 3.2f}}, basalt);
    drawPaving({0, .33f, 0}, {2.9f, 2.9f}, {.15f, .29f, .22f});
    glColor3fv(&cedar.x);
    citylab::shapes::cylinder(.21f, 3.7f, 7, false);
    if (distant) {
        glTranslatef(0, 4.1f, 0);
        glColor3f(.19f, .42f, .24f);
        citylab::shapes::sphere(2.24f, 6, 3);
        return;
    }
    for (int i = 0; i < 3; ++i) {
        const ModelMatrix crown;
        glRotatef(i * 124.f, 0, 1, 0);
        glTranslatef(.83f, i == 2 ? 4.8f : 3.78f, 0);
        glScalef(1, 1.3f, .96f);
        glColor3f(.13f + .062f * i, .35f + .07f * i, .24f);
        citylab::shapes::sphere(1.62f, 7, 4);
    }
}

void bench() {
    for (float x : {-.99f, .99f}) drawBlock({{x, .25f, 0}, {.14f, .48f, .52f}}, basalt);
    for (float z : {-.22f, 0.f, .22f}) drawBlock({{0, .46f, z}, {2.6f, .083f, .20f}}, cedar);
    const ModelMatrix back;
    glTranslatef(0, .50f, -.32f);    // T(p), lower rail
    glRotatef(-12, 1, 0, 0);         // R
    glTranslatef(0, -.50f, .32f);    // T(-p)
    for (float y : {.63f, .88f}) drawBlock({{0, y, -.32f}, {2.6f, .23f, .085f}}, cedar);
}

void bollard(float night) {
    material(matte);
    drawBlock({{0, .37f, 0}, {.21f, .74f, .21f}}, basalt);
    drawBlock({{0, .92f, 0}, {.27f, .06f, .27f}}, bronze);
    material(satin, night * kAmber);
    drawBlock({{0, .813f, 0}, {.19f, .16f, .19f}}, stone);
}

void pavement(float l, float r, float b, float f, float step) {
    glColor3fv(&stone.x);
    glNormal3f(0, 1, 0);
    const auto vertex = [&](float x, float z) {
        glTexCoord2f(x / 2.4f, z / 2.4f);
        glVertex3f(x, .022f, z);
    };
    glBegin(GL_QUADS);
    for (float x = l; x < r; x += step)
        for (float z = b; z < f; z += step) {
            const float end = std::min(x + step, r), front = std::min(z + step, f);
            vertex(x, front);
            vertex(end, front);
            vertex(end, z);
            vertex(x, z);
        }
    glEnd();
}

void banner(int i, float sway, float night) {
    const ModelMatrix pole;
    const V p = bannerPosts[i];
    const float side = (p.x > 0 ? 1.f : -1.f) * (i < 2 ? -1 : 1);
    glTranslatef(p.x, 0, p.z);
    material(matte);
    drawBlock({{0, p.y / 2, 0}, {.145f, p.y, .145f}}, basalt);
    drawBlock({{.84f * side, p.y - .23f, 0}, {1.84f, .088f, .088f}}, bronze);
    material(satin, kAmber * night);
    drawBlock({{0, p.y, 0}, {.33f, .34f, .33f}}, stone);
    glTranslatef(.91f * side, p.y - .23f, 0);
    glRotatef(sway, 1, 0, 0);
    const V dye = p.x < 0 ? V{.02f, .34f, .41f} : V{.78f, .28f, .10f};
    material(matte, dye * (night * .4f));
    drawBlock({{0, -1.38f, 0}, {1.32f, 2.76f, .03f}}, dye);
    material(matte, kAmber * (.72f * night));
    for (float dx : {-.25f, .25f}) {
        const ModelMatrix stripe;
        glTranslatef(dx, -1.91f, .023f);
        glRotatef(dx * 128.f, 0, 0, 1);
        drawBlock({{}, {.61f, .10f, .015f}}, stone);
        drawBlock({{0, -.28f, 0}, {.61f, .05f, .015f}}, stone);
    }
    // 07, cut from the same light metal as the mullions.
    for (float x : {-.46f, -.1f, .43f}) drawBlock({{x, -.88f, .025f}, {.084f, .74f, .02f}}, stone);
    for (float x : {-.28f, .25f}) drawBlock({{x, -.51f, .025f}, {.44f, .084f, .02f}}, stone);
    drawBlock({{-.28f, -1.25f, .025f}, {.44f, .084f, .02f}}, stone);
}
}  // namespace

void addGardenColliders(citylab::Context& ctx) {
    const V base{0, kPodium, 0};
    for (auto p : trees) addBlockCollider(ctx, base, {{p.x, 1.8f, p.y}, {.46f, 3.6f, .46f}});
    for (unsigned i = 0; i < std::size(benches); ++i) {
        const V size = benchYaw[i] == 180 ? V{2.6f, .96f, .73f} : V{.73f, .96f, 2.6f};
        addBlockCollider(ctx, base, {benches[i] + V{0, .48f, 0}, size});
    }
    for (auto p : bannerPosts) addBlockCollider(ctx, base, {V{p.x, p.y * .5f, p.z}, {.15f, p.y, .15f}});
    for (float x : {-4.65f, 4.65f})
        for (float z : {7.f, 16.f, 21.f, 26.f, 34.f}) addBlockCollider(ctx, base, {{x, .48f, z}, {.27f, .96f, .27f}});
    addBlockCollider(ctx, base, {fountain + V{0, .34f, 0}, {6.1f, .68f, 6.1f}});
    for (float side : {-1.f, 1.f}) {
        addBlockCollider(ctx, base, {fountain + V{3.45f * side, .34f, 0}, {1, .68f, 4.3f}});
        addBlockCollider(ctx, base, {fountain + V{0, .34f, 3.45f * side}, {4.3f, .68f, 1}});
    }
}

void drawGarden(const citylab::PlotInfo& plot, const Finishes& f, const V& aircraft, bool distant) {
    const float w = plot.width / 2, d = plot.depth / 2;
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_TEXTURE_BIT | GL_LIGHTING_BIT);
    drawPaving({0, -.012f, (kPlazaFront - d) / 2}, {2 * w, d + kPlazaFront}, lawn);
    for (float x : {-24.f, 0.f, 24.f})
        drawPaving({x, -.005f, x == 0 ? -28.f : -8.f}, {2.4f, x == 0 ? 40.f : 80.f}, {.45f, .48f, .41f});
    for (float z : {-33.f, -18.f, 0.f, 27.f})
        drawPaving({0, 0, z}, {67, 2.4f}, {.45f, .48f, .41f});
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, f.panels);
    const float spacing = distant ? 4.f : 1.25f;
    pavement(-21, 21, -9, 5, spacing);
    pavement(-6, 6, 5, kPlazaFront, spacing);
    pavement(-19, -6, 5, 26, spacing);
    pavement(6, aircraft.x - 10.1f, 5, 28, spacing);
    pavement(aircraft.x - 10.1f, 21, 5, 10, spacing);
    glDisable(GL_TEXTURE_2D);
    material(satin);
    for (float side : {-1.f, 1.f}) {
        drawPaving({side * 4.67f, .028f, 20.5f}, {.72f, 31}, basalt);
        drawPaving({side * 4.26f, .03f, 20.5f}, {.075f, 31}, bronze);
    }
    material(matte);
    for (unsigned i = 0; i < std::size(trees); ++i) {
        const ModelMatrix frame;
        glTranslatef(trees[i].x, .01f, trees[i].y);
        glRotatef(i * 137.f, 0, 1, 0);
        tree(.8f + .12f * (i % 4), distant);
    }
    material(satin);
    for (unsigned i = 0; i < std::size(benches); ++i) {
        const ModelMatrix frame;
        glTranslatef(benches[i].x, .024f, benches[i].z);
        glRotatef(benchYaw[i], 0, 1, 0);
        bench();
    }
    glPopAttrib();
}

void drawPromenade(const Motion& m, float night) {
    glPushAttrib(GL_CURRENT_BIT | GL_LIGHTING_BIT);
    for (int i = 0; i < 4; ++i) banner(i, m.sway[i], night);
    for (float x : {-4.65f, 4.65f}) {
        material(matte, kAmber * night);
        drawPaving({x, .035f, 20.5f}, {.068f, 31}, bronze);
        for (float z : {7.f, 16.f, 21.f, 26.f, 34.f}) {
            const ModelMatrix lamp;
            glTranslatef(x, .03f, z);
            glRotatef(z * 15, 0, 1, 0);
            bollard(night);
        }
    }
    glPopAttrib();
}
}  // namespace team07
