// Cubic Bezier curves and closed C1 loops (Bernstein form).

#include "Bezier.h"

namespace team02 {

glm::vec3 CubicBezier::point(float t) const {
    const float s = 1.0f - t;
    const float b0 = s * s * s;
    const float b1 = 3.0f * s * s * t;
    const float b2 = 3.0f * s * t * t;
    const float b3 = t * t * t;
    return b0 * p0 + b1 * p1 + b2 * p2 + b3 * p3;
}

glm::vec3 CubicBezier::derivative(float t) const {
    const float s = 1.0f - t;
    return 3.0f * s * s * (p1 - p0) + 6.0f * s * t * (p2 - p1) + 3.0f * t * t * (p3 - p2);
}

void BezierLoop::build(const std::vector<glm::vec3>& anchors) {
    const int n = static_cast<int>(anchors.size());
    segments_.clear();
    for (int i = 0; i < n; ++i) {
        const glm::vec3& a  = anchors[i];
        const glm::vec3& b  = anchors[(i + 1) % n];
        // Handle vector T at an anchor: (next - previous) / 6, indices wrap round.
        const glm::vec3 ta = (anchors[(i + 1) % n] - anchors[(i + n - 1) % n]) / 6.0f;
        const glm::vec3 tb = (anchors[(i + 2) % n] - anchors[i]) / 6.0f;
        segments_.push_back({a, a + ta, b - tb, b});
    }
}

void BezierLoop::locate(float u, int& index, float& t) const {
    const float n = static_cast<float>(segments_.size());
    u = std::fmod(u, n);
    if (u < 0.0f) u += n;
    index = std::min(static_cast<int>(u), static_cast<int>(segments_.size()) - 1);
    t = u - static_cast<float>(index);
}

glm::vec3 BezierLoop::point(float u) const {
    int i; float t;
    locate(u, i, t);
    return segments_[i].point(t);
}

glm::vec3 BezierLoop::derivative(float u) const {
    int i; float t;
    locate(u, i, t);
    return segments_[i].derivative(t);
}

float BezierLoop::length(int samplesPerSegment) const {
    float len = 0.0f;
    for (const CubicBezier& s : segments_) {
        glm::vec3 prev = s.point(0.0f);
        for (int k = 1; k <= samplesPerSegment; ++k) {
            const glm::vec3 cur = s.point(static_cast<float>(k) / samplesPerSegment);
            len += glm::length(cur - prev);
            prev = cur;
        }
    }
    return len;
}

float BezierLoop::worstJoinError() const {
    float worst = 0.0f;
    const int n = segmentCount();
    for (int i = 0; i < n; ++i) {
        const glm::vec3 pos = segments_[i].point(1.0f) - segments_[(i + 1) % n].point(0.0f);
        const glm::vec3 vel = segments_[i].derivative(1.0f) - segments_[(i + 1) % n].derivative(0.0f);
        worst = std::max(worst, std::max(glm::length(pos), glm::length(vel)));
    }
    return worst;
}

}  // namespace team02
