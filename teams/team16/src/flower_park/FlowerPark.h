#pragma once

#include <citylab/OpenGL.h>

namespace citylab { class Context; }

namespace team16 {

// Ornamental flower beds beside the cable route.
class FlowerPark {
public:
    void draw(GLuint cobblestone) const;
    void addColliders(citylab::Context& ctx) const;
};

class PathFlowerBeds {
public:
    void draw() const;
    void addColliders(citylab::Context& ctx) const;
};

} // namespace team16
