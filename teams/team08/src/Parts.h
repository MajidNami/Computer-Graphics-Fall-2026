#pragma once

// Reusable pieces: each function draws one object in its own local frame
// (standing on y = 0 at the origin, facing +z). The scene draws them many
// times with different transforms, from the instance data in Layout.h.

namespace team08 {

// A box of the given size, made by scaling a unit box: glScalef(w, h, d).
// Centred on the origin, like shapes::box.
void scaledBox(float width, float height, float depth);

// The car palette has this many colours (CarSlot::colour picks one).
constexpr int kCarColours = 6;
// One more paint, orange, kept for the moving car (phase 2) so it stands out.
constexpr int kShopperCarColour = kCarColours;

void drawTree();                  // about 6 m tall
void drawCar(int colour);         // 4.2 m long, nose towards +z

// The same car with moving parts (phase 2): every wheel spun by
// `wheelDegrees` about its axle, the front wheels steered by `steerDegrees`
// (positive = to the car's left) and the body pitched nose-down by
// `pitchDegrees` about the axle line (follow-through when it brakes).
void drawMovingCar(int colour, float wheelDegrees, float steerDegrees, float pitchDegrees);
void drawTableSet();              // table, four chairs and a parasol
void drawLampPost();              // 5.5 m pole, arm reaching over +z
void drawPlanter();               // a square planter with a clipped bush

// One bay of a facade: two mullions and a glass pane, `width` wide and
// `height` tall. A shop bay also gets a coloured sign band (signColour >= 0).
void drawFacadeBay(float width, float height, int signColour);

// The entrance bay of the mall: the frame, the header, the transom and the
// fixed side lights. The two door leaves move, so they are drawn on their
// own (every frame) by drawEntranceLeaves().
void drawEntranceBay(float width, float height);

// The two glass door leaves of an entrance bay, in the bay frame. Each leaf
// turns outwards by `openDegrees` about its hinge on the outer edge.
void drawEntranceLeaves(float openDegrees);

}  // namespace team08
