#pragma once

// Hinged entrance doors for the staff building and the chief's office.
// Each leaf turns about its own hinge. B opens or closes the nearer door.

#include <cmath>

#include <citylab/CityLab.h>

#include "Furniture.h"
#include "Motion.h"
#include "Structures.h"

namespace team26 {

inline constexpr float kDoorOpenAngle = 92.0f;
inline constexpr float kDoorSeconds = 1.2f;
inline constexpr float kDoorReach = 2.6f;
inline constexpr float kDoorHalfWidth = 0.76f;
inline constexpr float kDoorHeight = 2.15f;
inline constexpr float kStaffDoorZ = 3.55f;
inline constexpr float kChiefDoorZ = 2.72f;

struct BuildingDoors {
    glm::vec3 staffRoot{0.0f};
    glm::vec3 chiefRoot{0.0f};
    Sweep staffLeaf;
    Sweep chiefLeaf;
    bool staffOpen = false;
    bool chiefOpen = false;

    void init(const glm::vec3& staff, const glm::vec3& chief) {
        staffRoot = staff;
        chiefRoot = chief;
        staffLeaf.setHome(0.0f);
        staffLeaf.duration = kDoorSeconds;
        chiefLeaf.setHome(0.0f);
        chiefLeaf.duration = kDoorSeconds;
        staffOpen = false;
        chiefOpen = false;
    }

    void reset() { init(staffRoot, chiefRoot); }

    void advance(float dt) {
        staffLeaf.advance(dt);
        chiefLeaf.advance(dt);
    }

    glm::vec3 staffHandle() const {
        return staffRoot + glm::vec3(0.0f, 1.15f, kStaffDoorZ + 0.4f);
    }

    glm::vec3 chiefHandle() const {
        return chiefRoot + glm::vec3(0.0f, 1.15f, kChiefDoorZ + 0.4f);
    }

    // Returns true when this press belonged to a building door.
    bool press(const glm::vec3& camera, float nearestOther) {
        const float toStaff = glm::length(camera - staffHandle());
        const float toChief = glm::length(camera - chiefHandle());
        if (toStaff <= toChief && toStaff < kDoorReach && toStaff <= nearestOther) {
            if (staffLeaf.moving) return true;
            staffOpen = !staffOpen;
            staffLeaf.start(staffOpen ? kDoorOpenAngle : 0.0f);
            return true;
        }
        if (toChief < kDoorReach && toChief <= nearestOther) {
            if (chiefLeaf.moving) return true;
            chiefOpen = !chiefOpen;
            chiefLeaf.start(chiefOpen ? kDoorOpenAngle : 0.0f);
            return true;
        }
        return false;
    }
};

inline void drawDoorLeaf(float angleDegrees, const glm::vec3& leaf, const glm::vec3& frame) {
    const float hingeX = -kDoorHalfWidth;
    glPushMatrix();
    glTranslatef(hingeX, kStructurePadHeight + kDoorHeight * 0.5f, 0.0f);  // T(p)
    glRotatef(angleDegrees, 0.0f, 1.0f, 0.0f);                             // R
    glTranslatef(kDoorHalfWidth, 0.0f, 0.0f);                              // T(-p)
    structureBox({0.0f, 0.0f, 0.0f}, {kDoorHalfWidth * 2.0f - 0.06f, kDoorHeight - 0.06f, 0.06f}, leaf);
    structureBox({0.0f, 0.15f, 0.04f}, {kDoorHalfWidth * 1.35f, 0.85f, 0.02f}, frame);
    structureBox({kDoorHalfWidth - 0.16f, 0.0f, 0.05f}, {0.05f, 0.28f, 0.05f}, kStructureIvory);
    for (float y : {-0.7f, 0.0f, 0.7f}) {
        structureBox({-kDoorHalfWidth + 0.04f, y, 0.0f}, {0.06f, 0.12f, 0.08f}, kStructureMetal);
    }
    glPopMatrix();
}

inline void drawBuildingDoors(const BuildingDoors& doors) {
    glPushMatrix();
    glTranslatef(doors.staffRoot.x, doors.staffRoot.y, doors.staffRoot.z);
    glTranslatef(0.0f, 0.0f, kStaffDoorZ);
    drawDoorLeaf(doors.staffLeaf.value, {0.42f, 0.28f, 0.16f}, kStructureNavy);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(doors.chiefRoot.x, doors.chiefRoot.y, doors.chiefRoot.z);
    glTranslatef(0.0f, 0.0f, kChiefDoorZ);
    drawDoorLeaf(doors.chiefLeaf.value, {0.18f, 0.28f, 0.34f}, kStructureTeal);
    glPopMatrix();
}

}  // namespace team26
