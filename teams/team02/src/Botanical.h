#pragma once
// Botanical hall on the museum upper floor: plants, beds, fountain, signs, glass house.

#include "Config.h"
#include "Layout.h"

namespace team02 {

// Botanical museum. Level 2: the upper-floor frame; beds, fountain, rails
void drawBotanicalHall(const GLuint* signTextures);

// See-through walls and roof, blended and without writing depth.
void drawUpperGlass();

// Upper floor: slab, landing, rails, front wall over the door, beds, fountain.
void addBotanicalColliders(Context& ctx, const Layout& layout);

}  // namespace team02
