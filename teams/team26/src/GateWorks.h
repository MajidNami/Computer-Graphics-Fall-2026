#pragma once

// Gate booth, boom, and the generator cabinet. B affects only the nearer one.

#include <cmath>

#include <citylab/CityLab.h>

#include "Furniture.h"
#include "Motion.h"
#include "Structures.h"

namespace team26 {

struct GateWorks {
    float depth = 50.0f;
    glm::vec3 booth{7.6f, 0.0f, 42.0f};
    glm::vec3 hinge{4.6f, 0.95f, 43.5f};
    glm::vec3 cabinet{0.0f, 0.0f, 0.0f};
    Sweep boom;
    Sweep door;
    bool raised = true;
    bool cabinetOpen = false;

    void init(float halfDepth, const glm::vec3& substation) {
        depth = halfDepth;
        booth = {9.4f, 0.0f, halfDepth - 3.4f};
        hinge = {5.2f, 1.05f, halfDepth - 4.6f};
        cabinet = substation + glm::vec3(0.0f, 0.0f, 4.3f);
        boom.setHome(0.0f);
        boom.duration = 1.4f;
        raised = false;
        door.setHome(0.0f);
        door.duration = 1.1f;
        cabinetOpen = false;
    }

    void reset() { init(depth, cabinet - glm::vec3(0.0f, 0.0f, 4.3f)); }

    void advance(float dt) {
        boom.advance(dt);
        door.advance(dt);
    }

    void press(const glm::vec3& camera) {
        const glm::vec3 lever{booth.x - 0.35f, 1.15f, booth.z + 0.15f};
        const float toBooth = glm::length(camera - lever);
        const float toCabinet = glm::length(camera - glm::vec3(cabinet.x, 1.1f, cabinet.z));
        if (toBooth <= toCabinet && toBooth < 2.6f) {
            if (boom.moving) return;
            raised = !raised;
            boom.start(raised ? -86.0f : 0.0f);
            return;
        }
        if (toCabinet < 2.6f) {
            if (door.moving) return;
            cabinetOpen = !cabinetOpen;
            door.start(cabinetOpen ? -110.0f : 0.0f);
        }
    }
};

inline void drawBoothGlass(float x, float y, float z, float width, float height, float yaw) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glRotatef(yaw, 0.0f, 1.0f, 0.0f);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.7f, 0.84f, 0.9f, 0.28f);
    glNormal3f(0.0f, 0.0f, 1.0f);
    glBegin(GL_QUADS);
    glVertex3f(-width * 0.5f, -height * 0.5f, 0.0f);
    glVertex3f(width * 0.5f, -height * 0.5f, 0.0f);
    glVertex3f(width * 0.5f, height * 0.5f, 0.0f);
    glVertex3f(-width * 0.5f, height * 0.5f, 0.0f);
    glEnd();
    glDisable(GL_BLEND);
    glColor3f(1.0f, 1.0f, 1.0f);
    glPopMatrix();
}

inline void drawBoothWindow(float x, float y, float z, float yaw, float width, float height) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glRotatef(yaw, 0.0f, 1.0f, 0.0f);
    structureBox({0.0f, height * 0.5f, 0.0f}, {width, 0.06f, 0.07f}, {0.22f, 0.28f, 0.32f});
    structureBox({0.0f, -height * 0.5f, 0.0f}, {width, 0.06f, 0.07f}, {0.22f, 0.28f, 0.32f});
    structureBox({-width * 0.5f, 0.0f, 0.0f}, {0.06f, height, 0.07f}, {0.22f, 0.28f, 0.32f});
    structureBox({width * 0.5f, 0.0f, 0.0f}, {0.06f, height, 0.07f}, {0.22f, 0.28f, 0.32f});
    glPopMatrix();
    drawBoothGlass(x, y, z, width - 0.12f, height - 0.12f, yaw);
}

// Compact cabin: solid walls, glass openings, and one open doorway on the yard side.
inline void drawBooth(const glm::vec3& booth) {
    const glm::vec3 wall{0.84f, 0.85f, 0.80f};
    constexpr float kHalfX = 1.15f;
    constexpr float kHalfZ = 1.05f;
    constexpr float kWallT = 0.10f;
    // Walls run into the roof slab so the cabin has no open strip under the eaves.
    constexpr float kWallTop = 2.36f;
    constexpr float kHeadBottom = 1.96f;
    constexpr float kHeadHeight = kWallTop - kHeadBottom;
    constexpr float kHeadCentre = (kHeadBottom + kWallTop) * 0.5f;
    constexpr float kWindowY = 1.38f;
    constexpr float kWindowH = 1.22f;
    structureBox({booth.x, 0.08f, booth.z}, {2.3f, 0.16f, 2.1f}, {0.55f, 0.56f, 0.52f});
    structureBox({booth.x, 2.28f, booth.z}, {2.56f, 0.16f, 2.36f}, {0.22f, 0.32f, 0.36f});

    // Front wall faces the gate. Sill, head, and piers leave a wide window.
    structureBox({booth.x, 0.48f, booth.z + kHalfZ}, {2.3f, 0.64f, kWallT}, wall);
    structureBox({booth.x, kHeadCentre, booth.z + kHalfZ}, {2.3f, kHeadHeight, kWallT}, wall);
    structureBox({booth.x - 1.02f, kWindowY, booth.z + kHalfZ}, {0.26f, 1.16f, kWallT}, wall);
    structureBox({booth.x + 1.02f, kWindowY, booth.z + kHalfZ}, {0.26f, 1.16f, kWallT}, wall);
    drawBoothWindow(booth.x, kWindowY, booth.z + kHalfZ + 0.02f, 0.0f, 1.72f, kWindowH);

    // Left wall faces the entrance road.
    structureBox({booth.x - kHalfX, 0.48f, booth.z}, {kWallT, 0.64f, 2.1f}, wall);
    structureBox({booth.x - kHalfX, kHeadCentre, booth.z}, {kWallT, kHeadHeight, 2.1f}, wall);
    structureBox({booth.x - kHalfX, kWindowY, booth.z - 0.88f}, {kWallT, 1.16f, 0.34f}, wall);
    structureBox({booth.x - kHalfX, kWindowY, booth.z + 0.88f}, {kWallT, 1.16f, 0.34f}, wall);
    drawBoothWindow(booth.x - kHalfX - 0.02f, kWindowY, booth.z, -90.0f, 1.36f, kWindowH);

    // Right wall, with a smaller side window.
    structureBox({booth.x + kHalfX, 0.48f, booth.z}, {kWallT, 0.64f, 2.1f}, wall);
    structureBox({booth.x + kHalfX, kHeadCentre, booth.z}, {kWallT, kHeadHeight, 2.1f}, wall);
    structureBox({booth.x + kHalfX, kWindowY, booth.z - 0.82f}, {kWallT, 1.16f, 0.46f}, wall);
    structureBox({booth.x + kHalfX, kWindowY, booth.z + 0.82f}, {kWallT, 1.16f, 0.46f}, wall);
    drawBoothWindow(booth.x + kHalfX + 0.02f, kWindowY, booth.z, 90.0f, 1.12f, kWindowH);

    // Back wall has an open doorway and no door leaf. Both piers reach the roof.
    constexpr float kBackBottom = 0.16f;
    constexpr float kBackHeight = kWallTop - kBackBottom;
    constexpr float kBackCentre = (kBackBottom + kWallTop) * 0.5f;
    structureBox({booth.x - 0.82f, kBackCentre, booth.z - kHalfZ}, {0.66f, kBackHeight, kWallT}, wall);
    structureBox({booth.x + 0.82f, kBackCentre, booth.z - kHalfZ}, {0.66f, kBackHeight, kWallT}, wall);
    structureBox({booth.x, kHeadCentre, booth.z - kHalfZ}, {0.98f, kHeadHeight, kWallT}, wall);

    structureBox({booth.x - 0.15f, 0.78f, booth.z + 0.15f}, {0.7f, 0.08f, 0.45f}, {0.46f, 0.32f, 0.18f});
    structureBox({booth.x - 0.15f, 0.48f, booth.z - 0.05f}, {0.4f, 0.55f, 0.4f}, {0.2f, 0.22f, 0.26f});
    structureBox({booth.x + 0.15f, 0.95f, booth.z + 0.25f}, {0.32f, 0.24f, 0.06f}, {0.12f, 0.16f, 0.2f});
    structureBox({booth.x - 0.55f, 1.05f, booth.z + 0.2f}, {0.1f, 0.08f, 0.1f}, {0.8f, 0.16f, 0.12f});
}

inline void drawBoom(const GateWorks& gate) {
    furnitureBox({gate.hinge.x, 0.55f, gate.hinge.z}, {0.28f, 1.1f, 0.28f}, kMetal);
    glPushMatrix();
    glTranslatef(gate.hinge.x, gate.hinge.y, gate.hinge.z);     // T(p)
    glRotatef(gate.boom.value, 0.0f, 0.0f, 1.0f);               // R
    glTranslatef(-3.3f, 0.0f, 0.0f);                            // T(-p)
    furnitureBox({0.0f, 0.0f, 0.0f}, {6.6f, 0.12f, 0.12f}, {0.90f, 0.78f, 0.15f});
    for (float x : {-1.6f, -0.4f, 0.8f, 2.0f}) {
        furnitureBox({x, 0.0f, 0.0f}, {0.35f, 0.16f, 0.16f}, {0.15f, 0.15f, 0.15f});
    }
    glPopMatrix();
}

inline void drawCabinet(const GateWorks& gate) {
    const glm::vec3 c = gate.cabinet;
    structureBox({c.x, 0.85f, c.z - 0.35f}, {1.7f, 1.5f, 0.7f}, {0.78f, 0.80f, 0.76f});
    if (gate.door.value < -8.0f) {
        structureBox({c.x - 0.35f, 1.05f, c.z + 0.05f}, {0.18f, 0.18f, 0.08f}, {0.15f, 0.55f, 0.25f});
        structureBox({c.x, 1.15f, c.z + 0.05f}, {0.22f, 0.12f, 0.08f}, {0.7f, 0.15f, 0.12f});
        structureBox({c.x + 0.35f, 0.9f, c.z + 0.04f}, {0.08f, 0.55f, 0.06f}, {0.2f, 0.22f, 0.24f});
        structureBox({c.x - 0.1f, 0.7f, c.z + 0.05f}, {0.35f, 0.08f, 0.06f}, {0.15f, 0.16f, 0.18f});
    }
    glPushMatrix();
    glTranslatef(c.x - 0.8f, 0.85f, c.z + 0.02f);               // T(p)
    glRotatef(gate.door.value, 0.0f, 1.0f, 0.0f);               // R
    glTranslatef(0.8f, 0.0f, 0.0f);                             // T(-p)
    furnitureBox({0.0f, 0.0f, 0.0f}, {1.6f, 1.35f, 0.06f}, {0.18f, 0.28f, 0.34f});
    furnitureBox({0.55f, 0.0f, 0.05f}, {0.08f, 0.16f, 0.06f}, {0.72f, 0.74f, 0.76f});
    glPopMatrix();
}

inline void drawGateWorks(const GateWorks& gate) {
    drawBoom(gate);
    drawCabinet(gate);
}

}  // namespace team26
