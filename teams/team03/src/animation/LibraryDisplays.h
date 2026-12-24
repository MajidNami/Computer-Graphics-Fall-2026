#pragma once

#include "common/Types.h"

#include <array>

namespace citylab {
class Context;
}

namespace team03 {

struct SceneLayout;

class LibraryDisplays {
public:
    ~LibraryDisplays();
    void init(const SceneLayout& layout, citylab::Context& context);
    void update(double seconds);
    void drawStatic() const;
    void drawDynamic() const;

private:
    std::array<Vec3, 4> shadeHinges_{};
    std::array<float, 4> shadeDegrees_{};
    Vec3 carousel_{};
    unsigned int carouselList_ = 0;
    float carouselDegrees_ = 0.0f;
};

}  // namespace team03
