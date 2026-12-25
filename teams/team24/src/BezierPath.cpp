#include "BezierPath.h"

#include <algorithm>
#include <cmath>

#include <citylab/CityLab.h>

namespace team24 {

glm::vec3 BezierPath::evaluate(const BezierSegment& s, float t) {
    const float u = 1.0f - t;
    const float b0 = u * u * u;
    const float b1 = 3.0f * u * u * t;
    const float b2 = 3.0f * u * t * t;
    const float b3 = t * t * t;
    return b0 * s.p[0] + b1 * s.p[1] + b2 * s.p[2] + b3 * s.p[3];
}

glm::vec3 BezierPath::deCasteljau(const BezierSegment& s, float t, std::vector<glm::vec3>* levels) {
    auto lerp3 = [t](const glm::vec3& a, const glm::vec3& b) { return a + (b - a) * t; };
    const glm::vec3 a0 = lerp3(s.p[0], s.p[1]), a1 = lerp3(s.p[1], s.p[2]), a2 = lerp3(s.p[2], s.p[3]);  // 3 lerps
    const glm::vec3 b0 = lerp3(a0, a1), b1 = lerp3(a1, a2);                                              // 2 lerps
    const glm::vec3 c = lerp3(b0, b1);                                                                    // 1 lerp
    if (levels) *levels = {a0, a1, a2, b0, b1, c};
    return c;
}

glm::vec3 BezierPath::derivative(const BezierSegment& s, float t) {
    const float u = 1.0f - t;
    return 3.0f * (u * u * (s.p[1] - s.p[0]) + 2.0f * u * t * (s.p[2] - s.p[1]) + t * t * (s.p[3] - s.p[2]));
}

BezierPath BezierPath::closedCatmullRom(const std::vector<glm::vec3>& pts) {
    BezierPath path;
    const int n = static_cast<int>(pts.size());
    auto at = [&](int i) { return pts[static_cast<size_t>(((i % n) + n) % n)]; };
    for (int i = 0; i < n; ++i) {
        BezierSegment seg;
        seg.p[0] = at(i);
        seg.p[1] = at(i) + (at(i + 1) - at(i - 1)) / 6.0f;
        seg.p[2] = at(i + 1) - (at(i + 2) - at(i)) / 6.0f;
        seg.p[3] = at(i + 1);
        path.segments_.push_back(seg);
    }
    path.buildArcLengthTable();
    return path;
}

void BezierPath::buildArcLengthTable() {
    cumulative_.clear();
    totalLength_ = 0.0f;
    for (const BezierSegment& seg : segments_) {
        glm::vec3 prev = seg.p[0];
        cumulative_.push_back(totalLength_);
        for (int k = 1; k <= kSamplesPerSegment; ++k) {
            const glm::vec3 pt = evaluate(seg, static_cast<float>(k) / kSamplesPerSegment);
            totalLength_ += glm::length(pt - prev);
            cumulative_.push_back(totalLength_);
            prev = pt;
        }
    }
}

glm::vec3 BezierPath::positionAtT(float globalT) const {
    const int n = segmentCount();
    float g = std::fmod(globalT, static_cast<float>(n));
    if (g < 0.0f) g += static_cast<float>(n);
    const int i = std::min(n - 1, static_cast<int>(g));
    return evaluate(segments_[static_cast<size_t>(i)], g - static_cast<float>(i));
}

glm::vec3 BezierPath::tangentAtT(float globalT) const {
    const int n = segmentCount();
    float g = std::fmod(globalT, static_cast<float>(n));
    if (g < 0.0f) g += static_cast<float>(n);
    const int i = std::min(n - 1, static_cast<int>(g));
    return derivative(segments_[static_cast<size_t>(i)], g - static_cast<float>(i));
}

float BezierPath::tAtDistance(float metres) const {
    float d = std::fmod(metres, totalLength_);
    if (d < 0.0f) d += totalLength_;
    // binary search in the cumulative table, then a linear step inside the found sample interval
    const auto it = std::upper_bound(cumulative_.begin(), cumulative_.end(), d);
    size_t idx = (it == cumulative_.begin()) ? 0 : static_cast<size_t>(it - cumulative_.begin()) - 1;
    const size_t stride = static_cast<size_t>(kSamplesPerSegment) + 1;
    const size_t segIndex = std::min(idx / stride, segments_.size() - 1);
    size_t k = idx - segIndex * stride;
    if (k >= static_cast<size_t>(kSamplesPerSegment)) k = static_cast<size_t>(kSamplesPerSegment) - 1;
    const size_t lo = segIndex * stride + k;
    const float len = cumulative_[lo + 1] - cumulative_[lo];
    const float frac = len > 1e-6f ? (d - cumulative_[lo]) / len : 0.0f;
    return static_cast<float>(segIndex) + (static_cast<float>(k) + std::min(1.0f, std::max(0.0f, frac))) / kSamplesPerSegment;
}

void BezierPath::joinErrors(float& positionGap, float& tangentGap) const {
    positionGap = 0.0f;
    tangentGap = 0.0f;
    const int n = segmentCount();
    for (int i = 0; i < n; ++i) {
        const BezierSegment& a = segments_[static_cast<size_t>(i)];
        const BezierSegment& b = segments_[static_cast<size_t>((i + 1) % n)];
        positionGap = std::max(positionGap, glm::length(a.p[3] - b.p[0]));
        tangentGap = std::max(tangentGap, glm::length((a.p[3] - a.p[2]) - (b.p[1] - b.p[0])));
    }
}

void BezierPath::drawOverlay() const {
    glLineWidth(2.5f);
    // the curve itself (yellow)
    glColor3f(1.0f, 0.85f, 0.15f);
    constexpr int kDrawSteps = 36;
    glBegin(GL_LINE_STRIP);
    for (const BezierSegment& seg : segments_) {
        for (int k = 0; k <= kDrawSteps; ++k) {
            const glm::vec3 pt = evaluate(seg, static_cast<float>(k) / kDrawSteps);
            glVertex3f(pt.x, pt.y, pt.z);
        }
    }
    glEnd();
    // the control polygon of every segment (cyan, thin)
    glLineWidth(1.0f);
    glColor3f(0.3f, 0.9f, 1.0f);
    glBegin(GL_LINE_STRIP);
    for (const BezierSegment& seg : segments_)
        for (const glm::vec3& c : seg.p) glVertex3f(c.x, c.y, c.z);
    glEnd();
    // control points as small markers: joints (P0) orange, handles (P1, P2) white
    constexpr float kMark = 0.45f;
    glBegin(GL_LINES);
    for (const BezierSegment& seg : segments_) {
        for (int k = 0; k < 3; ++k) {
            if (k == 0) glColor3f(1.0f, 0.45f, 0.1f); else glColor3f(1.0f, 1.0f, 1.0f);
            const glm::vec3& c = seg.p[static_cast<size_t>(k)];
            glVertex3f(c.x - kMark, c.y, c.z); glVertex3f(c.x + kMark, c.y, c.z);
            glVertex3f(c.x, c.y - kMark, c.z); glVertex3f(c.x, c.y + kMark, c.z);
            glVertex3f(c.x, c.y, c.z - kMark); glVertex3f(c.x, c.y, c.z + kMark);
        }
    }
    glEnd();
}

}  // namespace team24
