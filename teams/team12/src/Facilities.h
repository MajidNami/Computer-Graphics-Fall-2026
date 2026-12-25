#pragma once

#include "StadiumLayout.h"

namespace team12 {

struct StadiumFacilities {
    GLuint wayfinding;
    GLuint entranceBillboardImage;
};

StadiumFacilities makeFacilities(const StadiumLayout& layout, citylab::Context& ctx);
void drawFacilities(const StadiumLayout& layout, const StadiumFacilities& facilities);
void drawPlayerTunnel(const StadiumLayout& layout);

}  // namespace team12
