#pragma once

#include "Geometry.h"

namespace team12 {

class SecurityBooth {
public:
    void init(citylab::Context& ctx, const StadiumLayout& layout);
    void draw(float night, float time, bool green) const;
    void drawGlass(glm::vec3 camera) const;

private:
    float scale_ = 1;
    DisplayList shell_;
    Mesh lettering_;
};

}  // namespace team12
