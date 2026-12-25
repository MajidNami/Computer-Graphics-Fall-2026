#pragma once

#include <array>
#include <cstddef>
#include <glm/glm.hpp>

namespace team03 {

// Curve coordinates are (x, z) in metres relative to the delivery court.
struct BookRouteSegment {
    std::array<glm::vec2, 4> control;

    glm::vec2 point(float u) const;
    glm::vec2 derivative(float u) const;
};

struct BookRoutePose {
    glm::vec2 point;
    glm::vec2 tangent;
};

class BookRoute {
public:
    static constexpr std::size_t SegmentCount = 6;
    void init();
    float length() const { return distances_.back(); }
    const std::array<BookRouteSegment, SegmentCount>& segments() const { return segments_; }
    BookRoutePose sampleAtDistance(double metres) const;

private:
    static constexpr std::size_t SamplesPerSegment = 96;
    std::array<BookRouteSegment, SegmentCount> segments_{};
    std::array<float, SegmentCount * SamplesPerSegment + 1> distances_{};
};

}  // namespace team03
