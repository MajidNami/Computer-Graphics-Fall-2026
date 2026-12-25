#pragma once
// Physics department: a one-storey hall across the front of the museum, its flat
// walkable roof and the roof door in the glass wall. ("Wing" in the code.)

#include "Config.h"
#include "Layout.h"

namespace team02 {

// Wing: foundation, walls, front doorway, windows, hall floor, roof and parapet.
// Drawn in the museum frame, so it moves with the museum.
void drawPhysicsWing();

// Frame of the door in the upper floor's glass wall that leads onto the wing roof
// (museum frame). The two door leaves are drawn by drawRoofDoor (Doors.h).
void drawRoofDoorFrame();

// Walls, roof slab and parapet of the wing, so the visitor can walk in and on the roof.
void addPhysicsWingColliders(Context& ctx, const Layout& layout);

}  // namespace team02
