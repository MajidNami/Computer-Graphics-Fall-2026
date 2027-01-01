#pragma once

// Solar rack reused from the EN-1 solar plant (team25). The panel shell,
// cell grid, tilt and support posts are the same geometry and colours.

#include <array>
#include <cmath>

#include <citylab/CityLab.h>

namespace team26 {
namespace en1 {

struct Color {
    float r, g, b;
};

constexpr Color kSteel{0.29f, 0.39f, 0.41f};
constexpr Color kInk{0.08f, 0.16f, 0.21f};
constexpr Color kGlass{0.22f, 0.48f, 0.55f};
constexpr Color kPanelBlue{0.11f, 0.27f, 0.45f};
constexpr Color kPanelLight{0.18f, 0.37f, 0.57f};

constexpr float kPanelThickness = 0.14f;
constexpr float kPanelHalfDepth = 1.5f;
constexpr float kTilt = 30.0f;
constexpr float kSquareEdge = 2.0f;
constexpr int kPanelColumns = 6;
constexpr int kPanelRows = 4;
constexpr float kPanelHeight = 1.55f;

inline void color(Color c) { glColor3f(c.r, c.g, c.b); }

inline void box(Color c, glm::vec3 center, glm::vec3 size) {
    glPushMatrix();
    glTranslatef(center.x, center.y, center.z);
    glScalef(size.x, size.y, size.z);
    color(c);
    citylab::shapes::box(1.0f, 1.0f, 1.0f);
    glPopMatrix();
}

inline void ground(Color c, float x, float z, float width, float depth, float height) {
    glPushMatrix();
    glTranslatef(x, height, z);
    color(c);
    citylab::shapes::plane(width, depth);
    glPopMatrix();
}

// Closed eight-sided panel shell: eight rim faces, top and bottom.
inline void panelShell() {
    constexpr std::array<glm::vec2, 8> outline{{
        {-kSquareEdge, -kPanelHalfDepth}, {kSquareEdge, -kPanelHalfDepth},
        {2.2f, -1.3f}, {2.2f, 1.3f},
        {kSquareEdge, kPanelHalfDepth}, {-kSquareEdge, kPanelHalfDepth},
        {-2.2f, 1.3f}, {-2.2f, -1.3f},
    }};
    color(kInk);
    glNormal3f(0.0f, 1.0f, 0.0f);
    glBegin(GL_TRIANGLE_FAN);
    for (auto corner = outline.rbegin(); corner != outline.rend(); ++corner) {
        glVertex3f(corner->x, kPanelThickness, corner->y);
    }
    glEnd();

    glBegin(GL_TRIANGLE_FAN);
    for (const auto& corner : outline) {
        glVertex3f(corner.x, 0.0f, corner.y);
    }
    glEnd();

    color(kSteel);
    glBegin(GL_QUADS);
    for (std::size_t i = 0; i < outline.size(); ++i) {
        const auto a = outline[i];
        const auto b = outline[(i + 1) % outline.size()];
        glVertex3f(a.x, 0.0f, a.y);
        glVertex3f(a.x, kPanelThickness, a.y);
        glVertex3f(b.x, kPanelThickness, b.y);
        glVertex3f(b.x, 0.0f, b.y);
    }
    glEnd();
}

inline void solarModule() {
    panelShell();
    constexpr float gap = 0.045f;
    constexpr float cellWidth = 0.64f;
    constexpr float cellDepth = 0.64f;
    constexpr float height = kPanelThickness + 0.005f;
    glNormal3f(0.0f, 1.0f, 0.0f);
    glBegin(GL_QUADS);
    for (int row = 0; row < kPanelRows; ++row) {
        for (int column = 0; column < kPanelColumns; ++column) {
            const float x = (column - (kPanelColumns - 1) / 2.0f) * (cellWidth + gap);
            const float z = (row - (kPanelRows - 1) / 2.0f) * (cellDepth + gap);
            const float x0 = x - cellWidth / 2.0f;
            const float x1 = x + cellWidth / 2.0f;
            const float z0 = z - cellDepth / 2.0f;
            const float z1 = z + cellDepth / 2.0f;
            color((row + column) % 3 == 0 ? kPanelLight : kPanelBlue);
            glVertex3f(x0, height, z0);
            glVertex3f(x0, height, z1);
            glVertex3f(x1, height, z1);
            glVertex3f(x1, height, z0);
        }
    }
    glEnd();
    ground(kGlass, 0.0f, 0.0f, 3.97f, 0.014f, kPanelThickness + 0.009f);
}

inline void tiltPanel() {
    glTranslatef(0.0f, 0.0f, kPanelHalfDepth);  // T(p): lower edge
    glRotatef(kTilt, 1.0f, 0.0f, 0.0f);         // R
    glTranslatef(0.0f, 0.0f, -kPanelHalfDepth); // T(-p)
}

inline void drawPanelRack(glm::vec3 origin, float yaw, float widthScale) {
    glPushMatrix();
    glTranslatef(origin.x, origin.y, origin.z);
    glRotatef(yaw, 0.0f, 1.0f, 0.0f);
    for (int side : {-1, 1}) {
        const float x = side * 1.56f;
        box(kSteel, {x, -1.43f, 0.0f}, {0.40f, 0.24f, 2.32f});
        box(kInk, {x, -0.55f, 1.02f}, {0.16f, 1.83f, 0.17f});
        box(kInk, {x, -0.02f, -0.82f}, {0.16f, 2.68f, 0.17f});
    }
    tiltPanel();
    for (float z : {-1.18f, 0.95f}) {
        box(kSteel, {0.0f, -0.082f, z}, {3.62f, 0.17f, 0.24f});
    }
    glScalef(widthScale, 1.0f, 1.0f);
    solarModule();
    glPopMatrix();
}

}  // namespace en1
}  // namespace team26
