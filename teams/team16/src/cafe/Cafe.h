#pragma once

namespace team16 {

class Cafe {
public:
    Cafe(float x, float z);
    void draw() const;

private:
    float x_;
    float z_;

    void drawBuilding() const;
    void drawInterior() const;
    void drawEntranceSign() const;
};

} // namespace team16
