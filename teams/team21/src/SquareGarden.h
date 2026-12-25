#pragma once

#include <citylab/CityLab.h>

namespace team21 {

struct Appearance;

class GardenMotion {
public:
    void init();
    ~GardenMotion();
    void draw(float time, float wind, const Appearance& appearance) const;

private:
    GLuint treeLists = 0;
};

void drawSquareGarden(const Appearance& appearance);
void addGardenColliders(citylab::Context& ctx);

}  // namespace team21
