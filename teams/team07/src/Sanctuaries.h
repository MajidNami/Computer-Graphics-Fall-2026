#pragma once

#include "Interiors.h"

namespace team07 {
void drawSanctuary(const Finishes& f, int level, glm::vec3 eye, float time, const Interactions& actions);
void addSanctuaryColliders(citylab::Context& ctx, int level, const glm::vec3& origin);
}  // namespace team07
