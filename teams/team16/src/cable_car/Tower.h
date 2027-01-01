
#pragma once

namespace team16 {

class Tower {
public:
    Tower(float x, float z);

    void draw() const;

private:
    float x_;
    float z_;

    void drawLegs() const;
    void drawBracing() const;
    void drawCrossMembers() const;
    void drawTopStructure() const;

    void drawBeam(float x1, float y1, float z1,
                  float x2, float y2, float z2,
                  float width, float depth) const;
};

} // namespace team16
