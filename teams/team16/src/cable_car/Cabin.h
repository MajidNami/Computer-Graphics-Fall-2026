
#pragma once

namespace team16 {

class Cabin {
public:
    Cabin(float x, float z, float cableHeight, float yawDegrees = 0.0f,
          float doorOpen = 0.0f, bool occupied = false);

    void draw() const;

private:
    float x_;
    float z_;
    float cableHeight_;
    float yawDegrees_;
    float doorOpen_;
    bool occupied_;
};

}
