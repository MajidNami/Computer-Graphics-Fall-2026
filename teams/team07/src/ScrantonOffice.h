#pragma once

#include "Geometry.h"

namespace team07 {
inline constexpr int kScrantonLevel = 1;

struct Finishes;
struct Interactions;
void drawOfficeActions(const Finishes& f, const Interactions& actions, float hour);
void drawScrantonOffice(const Finishes& f, bool close);
void addScrantonColliders(citylab::Context& ctx, const glm::vec3& levelOrigin);

}  // namespace team07
