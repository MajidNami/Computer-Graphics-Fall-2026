#include "Plaza.h"

#include <algorithm>
#include <cmath>

namespace team07 {
namespace {
using V = glm::vec3;
constexpr V porcelain{.93f, .90f, .76f}, bronze{.86f, .43f, .12f}, teal{.04f, .38f, .42f};
constexpr V ink{.09f, .16f, .20f}, water{.055f, .39f, .50f};
constexpr float tau = 6.283185307f;
constexpr glm::vec2 profile[] = {{3.74f, 0}, {3.82f, .12f}, {3.83f, .38f}, {3.96f, .51f},
                                 {3.92f, .64f}, {3.73f, .68f}, {3.56f, .62f}, {3.54f, .51f}};

struct Vertex {
    V p, n;
    float u, v;
};

Vertex rim(int i, int j) {
    const float u = i / 48.f;
    const float a = i == 48 ? 0 : u * tau;
    const V radial{std::cos(a), 0, -std::sin(a)};
    const auto delta = profile[j == 7 ? j : j + 1] - profile[j ? j - 1 : j];
    return {radial * profile[j].x + V{0, profile[j].y, 0}, glm::normalize(radial * delta.y - V{0, delta.x, 0}),
            u, j / 7.f};
}

// Two joined sheets. At the spine, the two inner handles mirror one another.
Vertex sheet(int i, int j) {
    constexpr float y[7][4] = {{3.47f, 3.4f, 3.72f, 3.96f}, {2.59f, 2.48f, 2.71f, 2.83f},
                               {3.78f, 3.55f, 3.85f, 4.f}, {3.78f, 3.55f, 3.85f, 4.f},
                               {3.78f, 3.55f, 3.85f, 4.f}, {2.59f, 2.48f, 2.71f, 2.83f},
                               {3.47f, 3.4f, 3.72f, 3.96f}};
    const int start = i < 12 ? 0 : 3;
    const float u = (i - 4 * start) / 12.f, v = j / 12.f;
    V p[4], du[4];
    for (int k = 0; k < 4; ++k) {
        const auto control = [&](int row) { return V{1.5f * row - 4.5f, y[row][k], k * 1.2f}; };
        const Cubic line{control(start), control(start + 1), control(start + 2), control(start + 3)};
        p[k] = line.point(u);
        du[k] = line.tangent(u);
    }
    const Cubic column{p[0], p[1], p[2], p[3]};
    const V su = Cubic{du[0], du[1], du[2], du[3]}.point(v);
    return {column.point(v), glm::normalize(glm::cross(column.tangent(v), su)), i / 6.f, 2 * v};
}

template <int width, int height, Vertex (*sample)(int, int)>
auto grid() {
    std::array<std::array<Vertex, width + 1>, height + 1> points{};
    for (int i = 0; i <= width; ++i)
        for (int j = 0; j <= height; ++j) points[j][i] = sample(i, j);
    return points;
}

const auto basinRim = grid<48, 7, rim>();
const auto roof = grid<24, 12, sheet>();

template <class Mesh>
void drawMesh(const Mesh& mesh, const Views& views, bool roof) {
    const auto triangle = [&](const Vertex& a, const Vertex& b, const Vertex& c) {
        if (views.flat) {
            const V n = glm::normalize(glm::cross(b.p - a.p, c.p - a.p));
            glNormal3fv(&n.x);
        }
        for (const Vertex* v : {&a, &b, &c}) {
            if (!views.flat) glNormal3fv(&v->n.x);
            glTexCoord2f(v->u, v->v);
            glVertex3fv(&v->p.x);
        }
    };
    glBegin(GL_TRIANGLES);
    for (unsigned j = 1; j < mesh.size(); ++j)
        for (unsigned i = 1; i < mesh[j].size(); ++i) {
            const auto &a = mesh[j - 1][i - 1], &b = mesh[j - 1][i], &c = mesh[j][i], &d = mesh[j][i - 1];
            triangle(a, roof ? d : b, c);
            triangle(a, c, roof ? b : d);
        }
    glEnd();
    if (views.normals) {
        glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
        glDisable(GL_TEXTURE_2D);
        glDisable(GL_LIGHTING);
        glColor3f(.25f, 1, .16f);
        glBegin(GL_LINES);
        for (const auto& row : mesh)
            for (const auto& v : row) normalLine(v.p, v.n);
        glEnd();
        glPopAttrib();
    }
}

// The paper is folded along the ridge AB. Each half has a separate face normal.
void fold(V a, V b, V c, V d, V color, bool normals) {
    const auto face = [&](V p, V q, V r, V opposite, V tint) {
        V n = glm::normalize(glm::cross(q - p, r - p));
        if (glm::dot(n, opposite - p) > 0) {
            std::swap(q, r);
            n = -n;
        }
        if (!normals) {
            glColor3fv(&tint.x);
            glNormal3fv(&n.x);
        }
        for (const auto& v : {p, q, r}) {
            if (normals) normalLine(v, n);
            else glVertex3fv(&v.x);
        }
    };
    face(a, b, c, d, color);
    face(a, b, d, c, color * .76f);
    face(c, d, a, b, color * .88f);
    face(c, d, b, a, color * .64f);
}

void crane(const Motion& m, bool lines, float night) {
    const ModelMatrix pivot;
    glTranslatef(0, 4.5f, 0);
    glRotatef(m.yaw, 0, 1, 0);
    const GLenum mode = lines ? GL_LINES : GL_TRIANGLES;
    material(polished, kAmber * (.32f * night));
    glBegin(mode);
    fold({0, .7f, 0}, {0, -.66f, 0}, {-.72f, 0, .91f}, {.72f, 0, .91f}, bronze, lines);
    fold({-.65f, 0, .75f}, {.65f, 0, .75f}, {0, -.61f, 0}, {0, 1.35f, -3.4f}, porcelain, lines);
    fold({-.51f, 0, .54f}, {.51f, 0, .54f}, {0, -.27f, 1.35f}, {0, 2.55f, 2.03f}, porcelain, lines);
    fold({0, 2.55f, 2.03f}, {0, 1.93f, 3.1f}, {-.25f, 2.06f, 1.84f}, {.25f, 2.06f, 1.84f}, bronze, lines);
    glEnd();
    for (float side : {-1.f, 1.f}) {
        const ModelMatrix shoulder;
        glTranslatef(.43f * side, 0, .2f);
        glRotatef(side * m.wing, 0, 0, 1);
        glBegin(mode);
        fold({0, 0, .65f}, {0, .02f, -.95f}, {2.12f * side, 0, .24f}, {2.12f * side, .24f, -1.33f},
             porcelain, lines);
        glEnd();
        const ModelMatrix wrist;
        glTranslatef(2.12f * side, 0, .24f);
        glRotatef(side * m.tip, 0, .24f, -1.57f);
        glBegin(mode);
        fold({0, 0, 0}, {0, .24f, -1.57f}, {1.04f * side, .19f, .02f}, {2.32f * side, .07f, -1.92f},
             bronze, lines);
        glEnd();
    }
}

void jetSpray(const Motion& m, float night) {
    glPushAttrib(GL_CURRENT_BIT | GL_ENABLE_BIT | GL_LINE_BIT);
    glDisable(GL_LIGHTING);
    glLineWidth(2.5f);
    glBegin(GL_LINES);
    for (const auto& drop : m.drops) {
        const float age = drop.age / drop.life;
        const V tint = glm::mix(V{.05f, .67f, .95f}, V{.91f, 1, 1}, age);
        const V tail = drop.p - (.035f * (1 - age * age * age)) * drop.velocity;
        glColor3fv(&tint.x);
        glVertex3fv(&drop.p.x);
        glColor3f(.76f - .43f * night, .96f, 1);
        glVertex3fv(&tail.x);
    }
    glEnd();
    glPopAttrib();
}

}  // namespace

void drawFountain(const Motion& m, const Views& views, float night) {
    const ModelMatrix pool;
    glTranslatef(fountain.x, 0, fountain.z);
    glPushAttrib(GL_LIGHTING_BIT | GL_ENABLE_BIT | GL_CURRENT_BIT);
    material(polished, night * .09f * kAmber);
    glColor3fv(&bronze.x);
    drawMesh(basinRim, views, false);
    {
        const ModelMatrix basin;
        glTranslatef(0, .55f, 0);
        material(satin, kAqua * (night * .29f));
        glColor3fv(&water.x);
        citylab::shapes::disk(3.59f, 48);
        material(polished);
        glColor3fv(&ink.x);
        citylab::shapes::cylinder(.21f, 3.86f, 12);
        for (int i = 0; i < 8; ++i) {
            const ModelMatrix nozzle;
            glRotatef(45.f * i, 0, 1, 0);
            glTranslatef(1.22f, 0, 0);
            glColor3fv(&bronze.x);
            citylab::shapes::cylinder(.106f, .09f, 8);
        }
    }
    crane(m, false, night);
    if (views.normals) {
        glDisable(GL_LIGHTING);
        glColor3f(.25f, 1, .16f);
        crane(m, true, night);
    }
    jetSpray(m, night);
    glPopAttrib();
}

void drawCanopy(const Finishes& finishes, const Views& views, float night) {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_TEXTURE_BIT | GL_LIGHTING_BIT | GL_LINE_BIT);
    material(satin, kAmber * (.45f * night));
    glColor3fv(&porcelain.x);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, finishes.panels);
    drawMesh(roof, views, true);
    glDisable(GL_TEXTURE_2D);
    material(polished, kAmber * night);
    glColor3fv(&bronze.x);
    glLineWidth(3);
    glBegin(GL_LINE_STRIP);
    for (const auto& v : roof.back()) glVertex3fv(&v.p.x);
    glEnd();
    material(polished);
    for (int i : {2, 22}) {
        const V p = roof[10][i].p;
        drawBlock({{p.x, p.y / 2, p.z}, {.13f, p.y, .13f}}, bronze);
    }
    if (views.markers) marker(roof[6][6].p, .14f);
    glPopAttrib();
}

void drawCourier(const Motion& m, const Views& views, float night) {
    const ModelMatrix plane;
    glTranslatef(m.courier.x, m.courier.y, m.courier.z);
    glRotatef(glm::degrees(std::atan2(m.direction.x, m.direction.z)), 0, 1, 0);
    glRotatef(-glm::degrees(std::asin(m.direction.y)), 1, 0, 0);
    glPushAttrib(GL_CURRENT_BIT | GL_ENABLE_BIT | GL_LIGHTING_BIT);
    material(satin, kAqua * (.72f * night));
    for (bool lines : {false, true}) {
        if (lines && !views.normals) break;
        if (lines) {
            glDisable(GL_LIGHTING);
            glColor3f(.25f, 1, .16f);
        }
        glBegin(lines ? GL_LINES : GL_TRIANGLES);
        for (float side : {-1.f, 1.f}) {
            const V nose{0, 0, 2.2f}, tail{side * .25f, .1f, -1};
            fold(nose, tail, {side * 1.84f, .38f, -1.66f}, {.66f * side, .25f, -.84f}, porcelain, lines);
            fold(nose, tail, {0, -.62f, -1.49f}, {side * .09f, -.15f, -1.1f}, teal, lines);
        }
        glEnd();
    }
    glPopAttrib();
}
}  // namespace team07
