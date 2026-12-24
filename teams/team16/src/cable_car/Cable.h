#pragma once

namespace team16 {

class Cable {
public:
    Cable();

    void draw() const;

private:
    void drawCableLine(float x) const;
    void drawSpan(
        float x,
        float z1,
        float y1,
        float z2,
        float y2,
        float sag
    ) const;
};

}