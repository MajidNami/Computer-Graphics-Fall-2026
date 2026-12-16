
#pragma once

namespace team16 {

class Cabin {
public:
    Cabin(float x, float z, float cableHeight, float yawDegrees = 0.0f);

    void draw() const;

private:
    float x_;
    float z_;
    float cableHeight_;
    float yawDegrees_;
};

}
