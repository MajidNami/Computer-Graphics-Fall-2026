#pragma once

#include "Geometry.h"

namespace team12 {

class AnimatedFlags {
public:
    void init(const StadiumLayout& layout, GLuint atlas);
    void update(double time);
    void reset() { update(0.0); }
    void draw() const;
    void drawPitchCorners(const StadiumLayout& layout) const;

private:
    static constexpr int columns = 8;
    static constexpr int rows = 3;
    struct Column {
        float offset;
        glm::vec3 normal;
    };
    struct Flag {
        glm::vec2 origin;
        float outward;
        std::array<Column, columns + 1> wave;
        Mesh primary, secondary;
    };
    std::array<Flag, 4> flags_{};
    GLuint atlas_ = 0;
    float motion_ = 0.0f;
    float scale_ = 1.0f;
    DisplayList poleList_;
};

}  // namespace team12
