#pragma once

#include <array>
#include <cmath>
#include <citylab/CityLab.h>

#include "CustomGeometry.h"
#include "Sv5Vehicles.h"

namespace team26 {

inline const glm::vec3 kStructureIvory{0.88f, 0.88f, 0.80f};
inline const glm::vec3 kStructureTeal{0.10f, 0.42f, 0.43f};
inline const glm::vec3 kStructureNavy{0.12f, 0.20f, 0.27f};
inline const glm::vec3 kStructureGlass{0.28f, 0.61f, 0.70f};
inline const glm::vec3 kStructureConcrete{0.67f, 0.70f, 0.68f};
inline const glm::vec3 kStructureMetal{0.46f, 0.53f, 0.56f};
inline constexpr float kStructurePadHeight = 0.18f;
inline constexpr int kStructureCylinderSides = 8;

// Non-uniform scale belongs to this leaf, never to a building parent.
inline void structureBox(const glm::vec3& position, const glm::vec3& size,
                         const glm::vec3& color) {
    glPushMatrix();
    glTranslatef(position.x, position.y, position.z);
    glScalef(size.x, size.y, size.z);
    glColor3f(color.r, color.g, color.b);
    citylab::shapes::box(1.0f, 1.0f, 1.0f);
    glPopMatrix();
}

inline void structureCylinder(const glm::vec3& base, float radius, float height,
                              const glm::vec3& color) {
    glPushMatrix();
    glTranslatef(base.x, base.y, base.z);
    glColor3f(color.r, color.g, color.b);
    citylab::shapes::cylinder(radius, height, kStructureCylinderSides);
    glPopMatrix();
}

// Three components; front is +z and the origin is the window centre.
inline void structureWindow(float width, float height, bool glass = true) {
    constexpr float kFrameBorder = 0.12f;
    structureBox({0.0f, 0.0f, 0.0f}, {width, height, 0.12f}, kStructureNavy);
    if (glass) {
        structureBox({0.0f, 0.0f, 0.085f},
                     {width - 2.0f * kFrameBorder, height - 2.0f * kFrameBorder, 0.05f},
                     kStructureGlass);
    }
    structureBox({0.0f, 0.0f, 0.13f}, {0.06f, height - kFrameBorder, 0.04f},
                 kStructureIvory);
}

inline void structurePlacedWindow(const glm::vec3& position, float yaw,
                                  float width, float height, bool glass = true) {
    glPushMatrix();
    glTranslatef(position.x, position.y, position.z);
    glRotatef(yaw, 0.0f, 1.0f, 0.0f);
    structureWindow(width, height, glass);
    glPopMatrix();
}

// Three components, with a 2.2 m glass door and a visible handle.
inline void structureDoor(float frontZ) {
    constexpr float kDoorHeight = 2.2f;
    constexpr float kDoorCentreY = kStructurePadHeight + kDoorHeight * 0.5f;
    structureBox({0.0f, kDoorCentreY, frontZ}, {1.7f, 2.3f, 0.12f}, kStructureNavy);
    structureBox({0.0f, kDoorCentreY, frontZ + 0.085f},
                 {1.45f, kDoorHeight, 0.05f}, kStructureGlass);
    structureBox({0.49f, kDoorCentreY, frontZ + 0.15f},
                 {0.05f, 0.38f, 0.08f}, kStructureIvory);
}

inline void structureRoof(const glm::vec3& base, const glm::vec3& size) {
    glPushMatrix();
    glTranslatef(base.x, base.y, base.z);
    glScalef(size.x, size.y, size.z);
    glColor3f(kStructureNavy.r, kStructureNavy.g, kStructureNavy.b);
    drawShedRoof();
    glPopMatrix();
}

inline void drawGlassPane(float x, float y, float z, float width, float height);
inline void drawBlinds(float x, float y, float z, float width, float height, bool openView);
inline void drawFrontWall(float x0, float x1, float z, float y0, float y1,
                          std::array<float, 4> windows, float halfWindow, bool chief,
                          float doorHalf = 0.0f);
inline void drawDoorFrame(float frontZ, const glm::vec3& frame);
inline void drawSpiralStair();
inline void drawSlabWithOpening(float y, float thickness, const glm::vec3& color);

// Staff room on the ground floor of the two-storey block. y = 0 is that floor.
inline void drawStaffRoom() {
    const glm::vec3 tile{0.62f, 0.64f, 0.62f};
    const glm::vec3 wood{0.48f, 0.34f, 0.20f};
    structureBox({0.0f, 0.04f, -0.6f}, {12.0f, 0.08f, 8.2f}, tile);
    structureBox({0.0f, 1.94f, -4.75f}, {12.0f, 3.68f, 0.22f}, kStructureIvory);
    structureBox({-6.05f, 1.94f, -0.55f}, {0.22f, 3.68f, 8.40f}, kStructureIvory);
    structureBox({6.05f, 1.94f, -0.55f}, {0.22f, 3.68f, 8.40f}, kStructureIvory);
    drawSlabWithOpening(3.42f, 0.28f, {0.90f, 0.90f, 0.88f});

    structureBox({-3.6f, 0.35f, 1.7f}, {2.1f, 0.1f, 0.95f}, {0.45f, 0.48f, 0.50f});
    structureBox({-3.6f, 0.48f, 1.7f}, {1.95f, 0.12f, 0.85f}, {0.55f, 0.62f, 0.72f});
    structureBox({-4.4f, 0.58f, 1.7f}, {0.28f, 0.1f, 0.22f}, {0.9f, 0.9f, 0.88f});
    structureBox({-3.6f, 1.25f, 1.7f}, {2.1f, 0.08f, 0.95f}, {0.45f, 0.48f, 0.50f});
    structureBox({-3.6f, 1.36f, 1.7f}, {1.95f, 0.1f, 0.85f}, {0.72f, 0.74f, 0.7f});
    structureBox({-4.35f, 1.46f, 1.7f}, {0.26f, 0.08f, 0.2f}, {0.9f, 0.9f, 0.88f});
    for (float x : {-4.55f, -2.65f}) {
        structureBox({x, 0.7f, 1.25f}, {0.06f, 1.4f, 0.06f}, kStructureMetal);
    }

    structureBox({-4.6f, 1.05f, -4.4f}, {0.55f, 1.8f, 0.4f}, {0.55f, 0.58f, 0.6f});
    for (float y : {0.7f, 1.25f, 1.8f}) {
        structureBox({-4.6f, y, -4.15f}, {2.2f, 0.04f, 0.06f}, {0.55f, 0.58f, 0.60f});
    }
    structureBox({0.2f, 0.42f, 0.4f}, {2.4f, 0.08f, 1.0f}, wood);
    for (float x : {-0.8f, 0.8f}) {
        for (float z : {0.05f, 0.75f}) {
            structureBox({x, 0.22f, z}, {0.12f, 0.44f, 0.12f}, kStructureMetal);
        }
    }
    structureBox({4.8f, 0.48f, -2.2f}, {1.6f, 0.96f, 0.55f}, {0.72f, 0.73f, 0.70f});
    structureCylinder({4.8f, 0.96f, -2.2f}, 0.12f, 0.16f, {0.75f, 0.78f, 0.80f});
    structureBox({-5.2f, 1.35f, 2.4f}, {0.55f, 0.85f, 0.08f}, {0.20f, 0.28f, 0.42f});
    structureBox({5.2f, 1.35f, 2.4f}, {0.55f, 0.85f, 0.08f}, {0.42f, 0.22f, 0.18f});
    structureCylinder({-5.2f, 0.0f, 2.35f}, 0.04f, 1.7f, kStructureMetal);
    structureCylinder({5.2f, 0.0f, 2.35f}, 0.04f, 1.7f, kStructureMetal);
    structureBox({-5.2f, 0.9f, 1.5f}, {0.7f, 1.6f, 0.7f}, {0.82f, 0.84f, 0.86f});
    structureBox({-4.6f, 1.55f, -1.5f}, {0.9f, 0.55f, 0.06f}, {0.85f, 0.82f, 0.70f});
    structureBox({5.4f, 0.22f, 2.4f}, {0.35f, 0.4f, 0.35f}, {0.25f, 0.28f, 0.26f});
    drawFrontWall(-6.05f, 6.05f, 3.55f, 0.15f, 3.78f,
                  {{-4.85f, -2.95f, 2.95f, 4.85f}}, 0.8f, false, 0.82f);
    drawDoorFrame(3.55f, kStructureNavy);
    drawSpiralStair();
}

// Spare parts on the upper floor of the same block. y = 0 is that floor.
inline void drawStorageRoom() {
    const glm::vec3 crate{0.62f, 0.48f, 0.30f};
    drawSlabWithOpening(0.06f, 0.08f, {0.55f, 0.56f, 0.54f});
    // Rails sit on the rim of the stair opening. The landing itself stays empty.
    structureBox({3.55f, 0.55f, -1.4f}, {0.06f, 0.9f, 2.2f}, kStructureMetal);
    structureBox({5.85f, 0.55f, -2.35f}, {0.06f, 0.9f, 0.4f}, kStructureMetal);
    structureBox({0.0f, 1.70f, -4.75f}, {12.0f, 3.76f, 0.22f}, kStructureIvory);
    structureBox({-6.05f, 1.70f, -0.55f}, {0.22f, 3.76f, 8.40f}, kStructureIvory);
    structureBox({6.05f, 1.70f, -0.55f}, {0.22f, 3.76f, 8.40f}, kStructureIvory);
    structureBox({0.0f, 3.44f, -0.58f}, {12.32f, 0.28f, 8.46f}, {0.90f, 0.90f, 0.88f});

    for (float x : {-4.2f, -1.4f, 1.4f}) {
        structureBox({x, 1.15f, -3.6f}, {2.2f, 2.3f, 0.55f}, {0.38f, 0.40f, 0.42f});
        for (float y : {0.55f, 1.15f, 1.75f}) {
            structureBox({x, y, -3.28f}, {2.0f, 0.05f, 0.08f}, {0.62f, 0.64f, 0.66f});
            structureBox({x, y + 0.22f, -3.28f}, {0.7f, 0.32f, 0.45f}, crate);
        }
    }
    structureBox({-4.8f, 0.35f, -1.6f}, {1.3f, 0.7f, 1.1f}, crate);
    structureBox({-4.6f, 1.05f, -1.5f}, {1.0f, 0.55f, 0.9f}, {0.45f, 0.50f, 0.40f});
    structureCylinder({-5.1f, 0.0f, 1.7f}, 0.55f, 0.28f, {0.72f, 0.58f, 0.28f});
    structureCylinder({-4.0f, 0.0f, 1.6f}, 0.55f, 0.28f, {0.72f, 0.58f, 0.28f});
    structureCylinder({-4.55f, 0.28f, 1.65f}, 0.12f, 1.1f, kStructureMetal);
    structureBox({-4.8f, 0.45f, 0.4f}, {0.7f, 0.9f, 0.45f}, {0.30f, 0.55f, 0.28f});
    structureBox({1.6f, 0.42f, -3.9f}, {0.45f, 0.84f, 0.45f}, {0.22f, 0.24f, 0.28f});
    structureBox({-2.0f, 0.85f, 2.2f}, {0.4f, 0.08f, 0.55f}, {0.90f, 0.90f, 0.86f});
    drawFrontWall(-6.05f, 6.05f, 3.55f, -0.18f, 3.58f,
                  {{-4.85f, -2.95f, 2.95f, 4.85f}}, 0.8f, false);
}

inline void drawSlabWithOpening(float y, float thickness, const glm::vec3& color) {
    constexpr float kX0 = -6.16f, kX1 = 6.16f, kZ0 = -4.86f, kZ1 = 3.64f;
    constexpr float kH0 = 3.55f, kH1 = 5.85f, kV0 = -2.55f, kV1 = -0.25f;
    structureBox({(kX0 + kH0) * 0.5f, y, (kZ0 + kZ1) * 0.5f}, {kH0 - kX0, thickness, kZ1 - kZ0}, color);
    structureBox({(kH1 + kX1) * 0.5f, y, (kZ0 + kZ1) * 0.5f}, {kX1 - kH1, thickness, kZ1 - kZ0}, color);
    structureBox({(kH0 + kH1) * 0.5f, y, (kV1 + kZ1) * 0.5f}, {kH1 - kH0, thickness, kZ1 - kV1}, color);
    structureBox({(kH0 + kH1) * 0.5f, y, (kZ0 + kV0) * 0.5f}, {kH1 - kH0, thickness, kV0 - kZ0}, color);
}

inline void drawSpiralStair() {
    const glm::vec3 column{4.7f, 0.0f, -1.4f};
    structureCylinder(column, 0.1f, 3.55f, kStructureMetal);
    constexpr int kSteps = 16;
    for (int i = 0; i < kSteps; ++i) {
        const float angle = i * 22.5f;
        const float a = glm::radians(angle);
        const float y = 0.22f + i * (3.35f / kSteps);
        glPushMatrix();
        glTranslatef(column.x + std::cos(a) * 0.78f, y, column.z + std::sin(a) * 0.78f);
        glRotatef(angle, 0.0f, 1.0f, 0.0f);
        structureBox({0.0f, 0.0f, 0.0f}, {0.62f, 0.07f, 0.26f}, {0.55f, 0.57f, 0.58f});
        glPopMatrix();
    }
}

// Chief's office in the single-storey building. Coordinates are that building's.
inline void drawChiefOffice() {
    const glm::vec3 carpet{0.36f, 0.40f, 0.36f};
    const glm::vec3 wood{0.50f, 0.34f, 0.18f};
    structureBox({0.0f, 0.12f, -0.7f}, {11.6f, 0.08f, 6.6f}, carpet);
    structureBox({0.0f, 1.66f, -4.05f}, {11.6f, 2.92f, 0.20f}, kStructureIvory);
    structureBox({-5.85f, 1.66f, -0.67f}, {0.20f, 2.92f, 6.96f}, kStructureIvory);
    structureBox({5.85f, 1.66f, -0.67f}, {0.20f, 2.92f, 6.96f}, kStructureIvory);
    structureBox({0.0f, 3.00f, -0.66f}, {11.92f, 0.20f, 6.96f}, {0.90f, 0.90f, 0.88f});

    structureBox({0.4f, 0.52f, 0.15f}, {1.7f, 0.74f, 0.85f}, wood);
    structureBox({0.4f, 0.92f, 0.15f}, {1.85f, 0.06f, 0.95f}, {0.58f, 0.40f, 0.24f});
    structureCylinder({0.95f, 0.95f, 0.42f}, 0.11f, 0.035f, {0.78f, 0.79f, 0.80f});
    structureBox({0.95f, 0.99f, 0.42f}, {0.15f, 0.025f, 0.025f}, {0.94f, 0.94f, 0.91f});
    structureBox({1.04f, 0.99f, 0.42f}, {0.035f, 0.025f, 0.025f}, {0.86f, 0.32f, 0.10f});

    structureCylinder({-5.15f, 0.16f, -3.35f}, 0.26f, 0.30f, {0.95f, 0.95f, 0.93f});
    structureCylinder({-5.15f, 0.44f, -3.35f}, 0.32f, 0.07f, {0.95f, 0.95f, 0.93f});
    glPushMatrix();
    glTranslatef(-5.15f, 0.85f, -3.35f);
    glColor3f(0.25f, 0.48f, 0.28f);
    citylab::shapes::sphere(0.38f, 8, 6);
    glPopMatrix();

    structureCylinder({-4.6f, 0.16f, 2.05f}, 0.06f, 1.45f, {0.36f, 0.24f, 0.14f});
    structureBox({-4.6f, 1.58f, 2.05f}, {0.55f, 0.05f, 0.05f}, {0.36f, 0.24f, 0.14f});
    structureBox({-4.42f, 1.15f, 2.07f}, {0.28f, 0.55f, 0.06f}, {0.15f, 0.18f, 0.28f});

    for (float lx : {-0.18f, 0.18f}) {
        for (float lz : {-1.05f, -0.65f}) {
            structureBox({0.4f + lx, 0.28f, lz}, {0.05f, 0.42f, 0.05f}, {0.15f, 0.15f, 0.16f});
        }
    }
    structureBox({0.4f, 0.52f, -0.85f}, {0.48f, 0.07f, 0.48f}, {0.18f, 0.20f, 0.24f});
    structureBox({0.4f, 0.85f, -1.05f}, {0.46f, 0.5f, 0.06f}, {0.18f, 0.20f, 0.24f});

    structureBox({0.4f, 1.15f, -3.55f}, {2.1f, 1.9f, 0.28f}, {0.40f, 0.28f, 0.16f});
    for (float y : {0.55f, 1.05f, 1.55f}) {
        structureBox({0.4f, y, -3.4f}, {1.9f, 0.04f, 0.22f}, {0.55f, 0.40f, 0.24f});
        structureBox({-0.25f, y + 0.16f, -3.4f}, {0.4f, 0.24f, 0.1f}, {0.18f, 0.32f, 0.52f});
        structureBox({0.25f, y + 0.18f, -3.4f}, {0.28f, 0.2f, 0.08f}, {0.55f, 0.2f, 0.16f});
        structureBox({0.7f, y + 0.14f, -3.4f}, {0.22f, 0.16f, 0.12f}, {0.72f, 0.7f, 0.6f});
    }
    structureBox({0.15f, 0.98f, 0.35f}, {0.12f, 0.10f, 0.12f}, {0.15f, 0.35f, 0.62f});
    structureBox({0.28f, 0.98f, 0.35f}, {0.12f, 0.10f, 0.12f}, {0.70f, 0.15f, 0.12f});
    structureBox({0.55f, 1.0f, -0.05f}, {0.32f, 0.06f, 0.24f}, {0.85f, 0.84f, 0.78f});
    structureBox({0.55f, 1.08f, -0.05f}, {0.30f, 0.05f, 0.22f}, {0.90f, 0.90f, 0.86f});

    drawFrontWall(-5.9f, 5.9f, 2.72f, 0.2f, 3.12f,
                  {{-4.2f, -2.1f, 2.1f, 4.2f}}, 0.75f, true, 0.82f);
    drawDoorFrame(2.72f, kStructureTeal);
}

inline void drawGlassPane(float x, float y, float z, float width, float height) {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.62f, 0.78f, 0.84f, 0.22f);
    glNormal3f(0.0f, 0.0f, 1.0f);
    glBegin(GL_QUADS);
    glVertex3f(x - width * 0.5f, y - height * 0.5f, z);
    glVertex3f(x + width * 0.5f, y - height * 0.5f, z);
    glVertex3f(x + width * 0.5f, y + height * 0.5f, z);
    glVertex3f(x - width * 0.5f, y + height * 0.5f, z);
    glEnd();
    glDisable(GL_BLEND);
    glColor3f(1.0f, 1.0f, 1.0f);
}

inline void drawBlinds(float x, float y, float z, float width, float height, bool openView) {
    const int slats = openView ? 4 : 7;
    const float step = height / static_cast<float>(slats + 1);
    for (int i = 0; i < slats; ++i) {
        structureBox({x, y - height * 0.5f + step * (i + 1), z},
                     {width, 0.03f, 0.03f}, {0.86f, 0.86f, 0.82f});
    }
}

// Wall with real window openings: solid sill, solid head, and piers between.
// doorHalf > 0 cuts a doorway in the middle so the entrance is a real opening.
inline void drawFrontWall(float x0, float x1, float z, float y0, float y1,
                          std::array<float, 4> windows, float halfWindow, bool chief,
                          float doorHalf) {
    const float sillTop = y0 + 0.85f;
    const float headBottom = y1 - 0.55f;
    const float winH = headBottom - sillTop;
    const float winY = (sillTop + headBottom) * 0.5f;
    const float doorTop = y0 + 2.20f;
    if (doorHalf > 0.0f) {
        const float leftW = -doorHalf - x0;
        const float rightW = x1 - doorHalf;
        structureBox({(x0 - doorHalf) * 0.5f, (y0 + sillTop) * 0.5f, z},
                     {leftW, sillTop - y0, 0.18f}, kStructureIvory);
        structureBox({(doorHalf + x1) * 0.5f, (y0 + sillTop) * 0.5f, z},
                     {rightW, sillTop - y0, 0.18f}, kStructureIvory);
        if (headBottom > doorTop + 0.02f) {
            structureBox({0.0f, (doorTop + headBottom) * 0.5f, z},
                         {doorHalf * 2.0f, headBottom - doorTop, 0.18f}, kStructureIvory);
        }
    } else {
        structureBox({(x0 + x1) * 0.5f, (y0 + sillTop) * 0.5f, z},
                     {x1 - x0, sillTop - y0, 0.18f}, kStructureIvory);
    }
    structureBox({(x0 + x1) * 0.5f, (headBottom + y1) * 0.5f, z},
                 {x1 - x0, y1 - headBottom, 0.18f}, kStructureIvory);
    float cursor = x0;
    for (float wx : windows) {
        const float left = wx - halfWindow;
        const float right = wx + halfWindow;
        if (doorHalf > 0.0f && cursor < -doorHalf && left > -doorHalf) {
            if (-doorHalf > cursor + 0.04f) {
                structureBox({(cursor - doorHalf) * 0.5f, winY, z},
                             {-doorHalf - cursor, winH, 0.18f}, kStructureIvory);
            }
            cursor = doorHalf;
        }
        if (left > cursor + 0.04f) {
            structureBox({(cursor + left) * 0.5f, winY, z}, {left - cursor, winH, 0.18f}, kStructureIvory);
        }
        structureBox({wx, winY, z + 0.02f}, {halfWindow * 2.0f, winH, 0.06f}, {0.22f, 0.24f, 0.26f});
        const bool openSide = chief && wx < 0.0f;
        if (!openSide) drawGlassPane(wx, winY, z + 0.05f, halfWindow * 2.0f - 0.16f, winH - 0.12f);
        drawBlinds(wx, winY, z - 0.06f, halfWindow * 1.7f, winH - 0.2f, openSide);
        cursor = right;
    }
    if (doorHalf > 0.0f && cursor < doorHalf) cursor = doorHalf;
    if (x1 > cursor + 0.04f) {
        structureBox({(cursor + x1) * 0.5f, winY, z}, {x1 - cursor, winH, 0.18f}, kStructureIvory);
    }
}

inline void drawDoorFrame(float frontZ, const glm::vec3& frame) {
    constexpr float kHalf = 0.82f;
    constexpr float kHeight = 2.15f;
    const float y = kStructurePadHeight + kHeight * 0.5f;
    structureBox({-kHalf - 0.06f, y, frontZ}, {0.10f, kHeight + 0.08f, 0.16f}, frame);
    structureBox({kHalf + 0.06f, y, frontZ}, {0.10f, kHeight + 0.08f, 0.16f}, frame);
    structureBox({0.0f, kStructurePadHeight + kHeight + 0.05f, frontZ},
                 {kHalf * 2.0f + 0.22f, 0.10f, 0.16f}, frame);
    structureBox({0.0f, kStructurePadHeight + 0.03f, frontZ},
                 {kHalf * 2.0f + 0.12f, 0.06f, 0.18f}, kStructureConcrete);
}

inline constexpr glm::vec3 kOfficeFanLocal{0.4f, 1.08f, -0.05f};
inline constexpr glm::vec3 kOfficeSmokeLocal{1.02f, 1.02f, 0.42f};

inline void drawOfficeFan(float angleDegrees) {
    glPushMatrix();
    glTranslatef(0.3f, 2.72f, 0.1f);
    structureCylinder({0.0f, 0.0f, 0.0f}, 0.06f, 0.18f, kStructureMetal);
    glTranslatef(0.0f, -0.12f, 0.0f);
    glRotatef(angleDegrees, 0.0f, 1.0f, 0.0f);
    for (int blade = 0; blade < 3; ++blade) {
        glPushMatrix();
        glRotatef(120.0f * blade, 0.0f, 1.0f, 0.0f);
        structureBox({0.55f, 0.0f, 0.0f}, {0.9f, 0.03f, 0.16f}, {0.78f, 0.80f, 0.82f});
        glPopMatrix();
    }
    glPopMatrix();
}

inline void drawCigaretteSmoke(double time) {
    constexpr float kCycle = 2.8f;
    for (int puff = 0; puff < 5; ++puff) {
        float age = std::fmod(static_cast<float>(time) + puff * (kCycle / 5.0f), kCycle) / kCycle;
        const float y = age * 1.3f;
        const float drift = 0.08f * std::sin(age * 9.0f + puff);
        const float scale = 0.04f + age * 0.07f;
        glPushMatrix();
        glTranslatef(kOfficeSmokeLocal.x + drift, kOfficeSmokeLocal.y + y, kOfficeSmokeLocal.z);
        glColor3f(0.75f, 0.75f, 0.73f);
        citylab::shapes::sphere(scale, 6, 4);
        glPopMatrix();
    }
}

// 62 components, two storeys. Bounds: x +/-7, z +/-6, y 0..7.4 m.
inline void drawControlBuilding() {
    constexpr float kStoreyHeight = 3.5f;
    constexpr float kFrontZ = 3.7f;
    constexpr std::array<float, 2> kFloorBases{{0.18f, 3.68f}};
    constexpr std::array<float, 4> kWindowXs{{-4.85f, -2.95f, 2.95f, 4.85f}};
    constexpr std::array<float, 2> kSideWindowZs{{-2.6f, 0.7f}};

    structureBox({0.0f, 0.09f, 0.0f}, {14.0f, kStructurePadHeight, 12.0f},
                 kStructureConcrete);
    for (float floorBase : kFloorBases) {
        const bool ground = floorBase < 1.0f;
        glPushMatrix();
        glTranslatef(0.0f, floorBase, 0.0f);
        if (ground) drawStaffRoom();
        else drawStorageRoom();
        structureBox({0.0f, kStoreyHeight - 0.18f, kFrontZ + 0.055f},
                     {12.4f, 0.22f, 0.11f}, kStructureTeal);
        for (float x : kWindowXs) {
            structurePlacedWindow({x, 1.75f, kFrontZ + 0.06f}, 0.0f, 1.6f, 1.5f, false);
        }
        for (float z : kSideWindowZs) {
            structurePlacedWindow({-6.26f, 1.75f, z}, -90.0f, 1.7f, 1.5f);
            structurePlacedWindow({6.26f, 1.75f, z}, 90.0f, 1.7f, 1.5f);
        }
        glPopMatrix();
    }
    structureBox({0.0f, 3.68f, -0.55f}, {12.36f, 0.42f, 8.62f}, kStructureIvory);
    structureBox({0.0f, 7.29f, -0.6f}, {13.2f, 0.22f, 9.4f}, kStructureNavy);
    for (float x : {-6.05f, 6.05f}) {
        structureBox({x, 3.68f, kFrontZ + 0.15f}, {0.22f, 7.0f, 0.30f},
                     kStructureTeal);
    }
        structureBox({0.0f, 2.65f, 4.7f}, {4.2f, 0.20f, 2.2f}, kStructureTeal);
    for (float x : {-1.75f, 1.75f}) {
        structureBox({x, 1.365f, 5.3f}, {0.16f, 2.37f, 0.16f}, kStructureNavy);
    }
}

// Ten components per door: casing, shutter, six ribs, and two guide rails.
inline void structureGarageDoor() {
    // The header reaches the ceiling so the bay has no open strip under the roof.
    structureBox({0.0f, 3.98f, 0.0f}, {5.9f, 0.52f, 0.22f}, kStructureNavy);
    for (float x : {-2.9f, 2.9f}) {
        structureBox({x, 2.0f, 0.08f}, {0.1f, 3.6f, 0.12f}, kStructureTeal);
    }
}

inline void drawServiceVehicle(int colour) {
    sv5::drawCar(sv5::palette::cars[colour % sv5::palette::kCarColours]);
}

// 31 components. Bounds: x +/-8, z +/-6, y 0..5.38 m.
inline void drawMaintenanceGarage() {
    constexpr float kFrontZ = 4.0f;
    structureBox({0.0f, 0.09f, 0.0f}, {16.0f, kStructurePadHeight, 12.0f},
                 kStructureConcrete);
    structureBox({0.0f, 2.36f, -4.55f}, {13.6f, 4.32f, 0.28f}, kStructureIvory);
    structureBox({-6.85f, 2.36f, -0.34f}, {0.28f, 4.32f, 8.70f}, kStructureIvory);
    structureBox({6.85f, 2.36f, -0.34f}, {0.28f, 4.32f, 8.70f}, kStructureIvory);
    structureBox({-6.2f, 2.36f, 3.9f}, {1.4f, 4.32f, 0.22f}, kStructureIvory);
    structureBox({0.0f, 2.36f, 3.9f}, {1.5f, 4.32f, 0.22f}, kStructureIvory);
    structureBox({6.2f, 2.36f, 3.9f}, {1.4f, 4.32f, 0.22f}, kStructureIvory);
    structureBox({0.0f, 4.32f, -0.34f}, {13.98f, 0.32f, 8.70f}, {0.9f, 0.9f, 0.88f});
    structureRoof({0.0f, 4.48f, -0.5f}, {14.6f, 1.2f, 9.8f});
    for (float x : {-3.6f, 3.6f}) {
        glPushMatrix();
        glTranslatef(x, 0.0f, kFrontZ + 0.07f);
        structureGarageDoor();
        glPopMatrix();
        structureBox({x, 4.05f, kFrontZ + 0.09f}, {0.7f, 0.14f, 0.18f},
                     {0.97f, 0.85f, 0.50f});
    }
    structurePlacedWindow({-7.06f, 2.5f, -1.0f}, -90.0f, 2.0f, 1.3f);
    structurePlacedWindow({7.06f, 2.5f, -1.0f}, 90.0f, 2.0f, 1.3f);
    glPushMatrix();
    glTranslatef(-3.6f, kStructurePadHeight, 0.6f);
    glRotatef(180.0f, 0.0f, 1.0f, 0.0f);
    drawServiceVehicle(2);
    glPopMatrix();
    glPushMatrix();
    glTranslatef(3.6f, kStructurePadHeight, 0.6f);
    glRotatef(180.0f, 0.0f, 1.0f, 0.0f);
    drawServiceVehicle(3);
    glPopMatrix();
    structureBox({-6.4f, 0.9f, -3.6f}, {0.7f, 1.6f, 2.2f}, {0.32f, 0.36f, 0.40f});
    structureBox({6.3f, 0.55f, -3.2f}, {1.4f, 0.9f, 0.7f}, {0.45f, 0.32f, 0.18f});
    structureCylinder({5.6f, 0.0f, 2.6f}, 0.42f, 0.22f, {0.15f, 0.15f, 0.15f});
    structureBox({0.0f, 0.7f, -4.2f}, {2.4f, 1.2f, 0.5f}, {0.55f, 0.57f, 0.58f});
    structureBox({-6.2f, 0.35f, 0.5f}, {0.4f, 0.55f, 0.4f}, {0.20f, 0.45f, 0.22f});
}

// 29 components. Bounds: x +/-7, z +/-5, y 0..4.1675 m.
inline void drawVisitorCenter() {
    constexpr float kFrontZ = 2.8f;
    constexpr std::array<float, 4> kWindowXs{{-4.2f, -2.1f, 2.1f, 4.2f}};
    structureBox({0.0f, 0.09f, 0.0f}, {14.0f, kStructurePadHeight, 10.0f},
                 kStructureConcrete);
    drawChiefOffice();
    structureRoof({0.0f, 3.08f, -0.7f}, {12.6f, 1.45f, 7.6f});
    for (float x : kWindowXs) {
        structurePlacedWindow({x, 1.6f, kFrontZ + 0.06f}, 0.0f, 1.6f, 1.8f, false);
    }
    structurePlacedWindow({-6.06f, 1.6f, -0.7f}, -90.0f, 2.0f, 1.8f);
    structurePlacedWindow({6.06f, 1.6f, -0.7f}, 90.0f, 2.0f, 1.8f);
    structureBox({0.0f, 2.7f, 3.8f}, {4.8f, 0.2f, 2.0f}, kStructureTeal);
    for (float x : {-2.1f, 2.1f}) {
        structureBox({x, 1.39f, 4.5f}, {0.14f, 2.42f, 0.14f}, kStructureNavy);
    }
    for (float x : {-5.7f, 5.7f}) {
        structureBox({x, 1.6f, kFrontZ + 0.11f}, {0.14f, 2.84f, 0.16f},
                     kStructureTeal);
    }
}

// 24 components. The origin is the transformer centre on its concrete pad.
inline void structureTransformer() {
    constexpr std::array<float, 6> kFinXs{{-1.05f, -0.63f, -0.21f, 0.21f, 0.63f, 1.05f}};
    constexpr std::array<float, 3> kTerminalXs{{-0.8f, 0.0f, 0.8f}};
    structureBox({0.0f, 0.35f, 0.0f}, {3.2f, 0.30f, 3.8f}, kStructureNavy);
    structureBox({0.0f, 1.45f, 0.0f}, {2.8f, 2.5f, 3.4f}, kStructureTeal);
    structureBox({0.0f, 2.75f, 0.0f}, {3.1f, 0.10f, 3.65f}, kStructureMetal);
    for (float x : kFinXs) {
        for (float z : {-1.86f, 1.86f}) {
            structureBox({x, 1.45f, z}, {0.10f, 1.8f, 0.32f}, kStructureMetal);
        }
    }
    for (float x : kTerminalXs) {
        structureCylinder({x, 2.8f, 0.0f}, 0.14f, 0.5f, kStructureNavy);
        structureCylinder({x, 2.91f, 0.0f}, 0.22f, 0.24f, kStructureIvory);
        structureCylinder({x, 3.3f, 0.0f}, 0.10f, 0.16f, kStructureMetal);
    }
}

// 76 components. Bounds: x +/-7, z +/-6, y 0..5.3 m.
inline void drawSubstation() {
    constexpr std::array<float, 6> kTerminalXs{{-4.0f, -2.4f, -0.8f, 0.8f, 2.4f, 4.0f}};
    constexpr std::array<glm::vec2, 6> kRailPosts{{
        {-6.2f, -5.5f}, {0.0f, -5.5f}, {6.2f, -5.5f},
        {-6.2f, 0.0f}, {-6.2f, 5.0f}, {6.2f, 5.0f}
    }};
    structureBox({0.0f, 0.10f, 0.0f}, {14.0f, 0.20f, 12.0f}, kStructureConcrete);
    for (float x : {-3.2f, 3.2f}) {
        glPushMatrix();
        glTranslatef(x, 0.0f, -0.8f);
        glScalef(1.35f, 1.35f, 1.35f);
        structureTransformer();
        glPopMatrix();
    }
    for (float x : {-5.6f, 5.6f}) {
        structureBox({x, 2.4f, -3.6f}, {0.28f, 4.4f, 0.28f}, kStructureNavy);
    }
    structureBox({0.0f, 4.7f, -3.6f}, {11.6f, 0.20f, 0.28f}, kStructureNavy);
    for (float x : kTerminalXs) {
        structureCylinder({x, 4.8f, -3.6f}, 0.12f, 0.5f, kStructureMetal);
        structureCylinder({x, 4.9f, -3.6f}, 0.24f, 0.25f, kStructureIvory);
    }
    structureBox({0.0f, 1.0f, -5.5f}, {12.4f, 0.08f, 0.08f}, kStructureMetal);
    for (float x : {-6.2f, 6.2f}) {
        structureBox({x, 1.0f, -0.25f}, {0.08f, 0.08f, 10.5f}, kStructureMetal);
    }
    for (const auto& post : kRailPosts) {
        structureBox({post.x, 0.7f, post.y}, {0.10f, 1.0f, 0.10f}, kStructureMetal);
    }
}

}  // namespace team26
