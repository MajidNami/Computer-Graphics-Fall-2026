#pragma once

#include "common/Types.h"

namespace citylab {
class Context;
}

namespace team03 {

struct SceneLayout;

class Orrery {
public:
    ~Orrery();
    void init(const SceneLayout& layout, citylab::Context& context);
    void update(double seconds);
    void drawStatic() const;
    void drawDynamic() const;

private:
    Vec3 center_{};
    unsigned int sphereList_ = 0;
    float earthDegrees_ = 0.0f;
    float moonDegrees_ = 0.0f;
};

}  // namespace team03
