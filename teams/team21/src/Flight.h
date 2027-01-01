#pragma once

#include <citylab/CityLab.h>
#include <array>
#include <vector>

namespace team21 {

class Flight {
public:
    void init();
    void reset();
    void update(float dt);
    void toggleGuide() { guide = !guide; }
    void draw() const;

private:
    struct Segment {
        glm::vec3 a, b, c, d;
        glm::vec3 point(float u) const;
        glm::vec3 tangent(float u) const;
    };
    struct Sample {
        float distance;
        glm::vec3 point;
    };
    struct Bird {
        glm::vec3 position;
        float yaw, pitch, bank, shoulder, wrist;
    };
    void drawGuide() const;
    std::vector<Segment> route;
    std::vector<Sample> samples;
    std::array<Bird, 3> flock{};
    float distance = 0;
    float time = 0;
    bool guide = false;
};

}  // namespace team21
