#pragma once

#include <vector>

#include <citylab/CityLab.h>

namespace team09 {

class CatmullRomPath {
public:
    struct Segment {
        glm::vec3 p[4];
    };

    void build(const std::vector<glm::vec3>& waypoints);

    float length() const { return table_.back(); }
    glm::vec3 point(float s) const;
    glm::vec3 direction(float s) const;
    int segmentCount() const { return static_cast<int>(segments_.size()); }
    const Segment& segment(int i) const { return segments_[i]; }
    float continuityError() const;

    static glm::vec3 deCasteljau(const Segment& s, float t, glm::vec3* derivative = nullptr);

private:
    void locate(float s, int* segment, float* t) const;

    std::vector<Segment> segments_;
    std::vector<float> table_;
};

}  // namespace team09
