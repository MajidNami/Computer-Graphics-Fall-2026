#pragma once
// Door geometry and the proximity doors of the planetarium and museum.

#include "Config.h"
#include "Layout.h"
#include "Motion.h"

namespace team02 {

// ---- Proximity sensor and timing shared by the automatic doors --------------
// open() runs from 0 (closed) to 1 (open) with ease in and out.
class DoorMotion {
public:
    DoorMotion() { reset(); }

    void place(float x, float y, float z) {      // bottom centre of the doorway
        x_ = x;
        y_ = y;
        z_ = z;
    }

    void reset() {
        amount_.set(0.0f);
        wantOpen_ = false;
    }

    void update(float dt, const glm::vec3& eye) {
        const float dist = std::hypot(eye.x - x_, eye.z - z_);
        // Two distances, so the door does not flutter at the boundary.
        const float limit = wantOpen_ ? kDoorCloseDist : kDoorOpenDist;
        const bool near = dist < limit && eye.y < y_ + kDoorSensorHeight;
        if (near != wantOpen_) {
            wantOpen_ = near;
            // Starts from the current position and speed: no jump on reversal.
            amount_.moveTo(near ? 1.0f : 0.0f, kDoorMoveSec);
        }
        amount_.update(dt);
    }

    float open() const { return std::clamp(amount_.value(), 0.0f, 1.0f); }

private:
    EasedValue amount_;
    bool  wantOpen_ = false;
    float x_ = 0.0f, y_ = 0.0f, z_ = 0.0f;
};

// Two glass door leaves, each modelled closed and swung open outwards (+z)
void drawDoorLeaves(float doorWidth, float doorHeight, float openDeg);

// Hinged pair: each leaf swings outwards about its outer edge, using
void drawPlanetariumDoors(const Layout& layout, const DoorMotion& door);

// Hinged pair in the upper floor's glass wall, opening outwards onto the wing roof.
void drawRoofDoor(const Layout& layout, const DoorMotion& door);

// Sliding pair: each leaf translates sideways, away from the centre.
void drawMuseumDoors(const Layout& layout, const DoorMotion& door);

}  // namespace team02
