#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

#include <citylab/CityLab.h>

namespace team25::shadow {

// A convex shape that casts a shadow: matching corners of its bottom and top,
// both counterclockwise seen from above.
struct Solid {
    std::vector<glm::vec3> bottom, top;
};

inline Solid box(const glm::mat4& model, glm::vec3 center, glm::vec3 size) {
    Solid solid;
    constexpr glm::vec2 outline[]{{-0.5f, 0.5f}, {0.5f, 0.5f}, {0.5f, -0.5f}, {-0.5f, -0.5f}};
    for (auto p : outline) {
        const glm::vec3 low = center + size * glm::vec3(p.x, -0.5f, p.y);
        solid.bottom.emplace_back(model * glm::vec4(low, 1.0f));
        solid.top.emplace_back(model * glm::vec4(low + glm::vec3(0.0f, size.y, 0.0f), 1.0f));
    }
    return solid;
}

// A box standing on the ground at base.
inline Solid standing(glm::vec3 base, glm::vec3 size) {
    return box(glm::mat4(1.0f), base + glm::vec3(0.0f, size.y / 2.0f, 0.0f), size);
}

// Eight sides are enough for tanks and tree crowns.
inline Solid round(glm::vec3 base, float radius, float height) {
    Solid solid;
    for (int i = 0; i < 8; ++i) {
        const float angle = glm::radians(45.0f * i);
        const auto p = base + radius * glm::vec3(std::cos(angle), 0.0f, -std::sin(angle));
        solid.bottom.push_back(p);
        solid.top.push_back(p + glm::vec3(0.0f, height, 0.0f));
    }
    return solid;
}

// Keep the part of a polygon where sign * p[axis] <= limit.
// This is one step of Sutherland-Hodgman clipping.
inline std::vector<glm::vec3> clip(const std::vector<glm::vec3>& polygon, int axis, float sign, float limit) {
    std::vector<glm::vec3> kept;
    for (std::size_t i = 0; i < polygon.size(); ++i) {
        const auto a = polygon[i], b = polygon[(i + 1) % polygon.size()];
        const float insideA = limit - sign * a[axis], insideB = limit - sign * b[axis];
        if (insideA >= 0.0f) kept.push_back(a);
        if ((insideA >= 0.0f) != (insideB >= 0.0f))
            kept.push_back(glm::mix(a, b, insideA / (insideA - insideB)));
    }
    return kept;
}

// Planar shadows on the ground. The light is written like GL_POSITION:
// (direction to the sun, 0) gives parallel rays, (lamp position, 1) diverging ones.
class Painter {
public:
    Painter(glm::vec4 light, float darkness, glm::vec2 halfPlot)
        : light_(light), darkness_(darkness), halfPlot_(halfPlot) {}

    // Overlapping shadows must not darken the ground twice. Neighbours in the list
    // go to different layers, drawn from the highest to the lowest. Where two
    // layers overlap, the depth test rejects the lower one.
    void paint(const std::vector<Solid>& solids) {
        glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_COLOR_BUFFER_BIT);
        glDisable(GL_LIGHTING);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glBegin(GL_TRIANGLES);
        for (std::size_t layer = 0; layer < kLayers; ++layer) {
            plane_ = kHighestPlane - kLayerStep * layer;
            for (std::size_t i = layer; i < solids.size(); i += kLayers) cast(solids[i]);
        }
        glEnd();
        glPopAttrib();
    }

private:
    static constexpr std::size_t kLayers = 16;
    static constexpr float kLayerStep = 0.002f;
    static constexpr float kHighestPlane = 0.13f;  // the lowest is still above the paving
    static constexpr float kLampReach = 12.0f;

    void cast(const Solid& solid) {
        const std::size_t sides = solid.top.size();
        bottom_ = solid.bottom;
        top_ = solid.top;
        if (light_.w > 0.0f) {
            // A lamp only matters nearby, and only for the parts below it.
            const float highest = light_.y - 0.25f;
            if (glm::distance(bottom_[0], glm::vec3(light_)) > kLampReach || bottom_[0].y > highest) return;
            for (auto& p : top_) p.y = std::min(p.y, highest);
        }
        polygon_ = top_;
        face();
        polygon_.assign(bottom_.rbegin(), bottom_.rend());
        face();
        for (std::size_t i = 0; i < sides; ++i) {
            const std::size_t next = (i + 1) % sides;
            polygon_ = {bottom_[i], bottom_[next], top_[next], top_[i]};
            face();
        }
    }

    // From the light through v. For the sun this is -L, for a lamp it is v - L.
    glm::vec3 ray(glm::vec3 v) const { return light_.w * v - glm::vec3(light_); }

    // Q = v + t * ray with t chosen so that Q lies on the shadow plane.
    glm::vec3 project(glm::vec3 v) const {
        const auto direction = ray(v);
        const float t = std::max(0.0f, (plane_ - v.y) / direction.y);
        const auto q = v + t * direction;
        return {q.x, plane_, q.z};
    }

    // The faces that see the light cover the whole shadow exactly once.
    void face() {
        const auto normal = glm::cross(polygon_[1] - polygon_[0], polygon_[2] - polygon_[0]);
        if (glm::dot(normal, ray(polygon_[0])) >= 0.0f) return;
        bool outside = false;
        for (auto& p : polygon_) {
            p = project(p);
            outside = outside || std::abs(p.x) > halfPlot_.x || std::abs(p.z) > halfPlot_.y;
        }
        if (outside) {
            for (float sign : {-1.0f, 1.0f}) {
                polygon_ = clip(polygon_, 0, sign, halfPlot_.x);
                polygon_ = clip(polygon_, 2, sign, halfPlot_.y);
            }
        }
        for (std::size_t i = 2; i < polygon_.size(); ++i)
            for (auto p : {polygon_[0], polygon_[i - 1], polygon_[i]}) vertex(p);
    }

    // A lamp's shadow fades out with its light.
    void vertex(glm::vec3 p) const {
        const float far = light_.w * glm::distance(p, glm::vec3(light_)) / kLampReach;
        glColor4f(0.02f, 0.03f, 0.06f, darkness_ * std::max(0.0f, 1.0f - far));
        glVertex3fv(glm::value_ptr(p));
    }

    glm::vec4 light_;
    float darkness_;
    glm::vec2 halfPlot_;
    float plane_ = kHighestPlane;
    std::vector<glm::vec3> bottom_, top_, polygon_;  // reused by every solid
};

}  // namespace team25::shadow
