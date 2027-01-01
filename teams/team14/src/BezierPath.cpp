#include "BezierPath.h"

#include <algorithm>
#include <cmath>

#include "Palette.h"

namespace team14 {

using namespace citylab;

glm::vec3 CubicBezier::evalDeCasteljau(float t) const {
    const float u = std::clamp(t, 0.0f, 1.0f);
    const glm::vec3 q0 = glm::mix(p0, p1, u);
    const glm::vec3 q1 = glm::mix(p1, p2, u);
    const glm::vec3 q2 = glm::mix(p2, p3, u);

    const glm::vec3 r0 = glm::mix(q0, q1, u);
    const glm::vec3 r1 = glm::mix(q1, q2, u);

    return glm::mix(r0, r1, u);
}

glm::vec3 CubicBezier::evalDerivative(float t) const {
    const float u = std::clamp(t, 0.0f, 1.0f);
    const float omt = 1.0f - u;
    return 3.0f * omt * omt * (p1 - p0) +
           6.0f * omt * u * (p2 - p1) +
           3.0f * u * u * (p3 - p2);
}

std::vector<CubicBezier> catmullRomToBezier(const std::vector<glm::vec3>& waypoints, bool closed) {
    std::vector<CubicBezier> out;
    const size_t n = waypoints.size();
    if (n < 2) return out;

    const size_t count = closed ? n : (n - 1);
    auto at = [&](int idx) -> glm::vec3 {
        if (closed) {
            const int m = static_cast<int>(n);
            return waypoints[((idx % m) + m) % m];
        }
        return waypoints[std::clamp(idx, 0, static_cast<int>(n) - 1)];
    };

    out.reserve(count);
    for (size_t i = 0; i < count; ++i) {
        const int idx = static_cast<int>(i);
        const glm::vec3 qm = at(idx - 1);
        const glm::vec3 q0 = at(idx);
        const glm::vec3 q1 = at(idx + 1);
        const glm::vec3 qp = at(idx + 2);

        CubicBezier seg;
        seg.p0 = q0;
        seg.p1 = q0 + (q1 - qm) / 6.0f;
        seg.p2 = q1 - (qp - q0) / 6.0f;
        seg.p3 = q1;
        out.push_back(seg);
    }
    return out;
}

void BezierPath::build(const std::vector<glm::vec3>& waypoints, bool closed) {
    closed_ = closed;
    segments_ = catmullRomToBezier(waypoints, closed);
    buildArcLengthLut();
}

void BezierPath::buildArcLengthLut() {
    lut_.clear();
    totalLength_ = 0.0f;
    if (segments_.empty()) return;

    constexpr int kSamplesPerSeg = 64;
    glm::vec3 prev = segments_[0].p0;
    lut_.push_back({0.0f, 0, 0.0f});

    for (size_t s = 0; s < segments_.size(); ++s) {
        for (int k = 1; k <= kSamplesPerSeg; ++k) {
            const float t = static_cast<float>(k) / static_cast<float>(kSamplesPerSeg);
            const glm::vec3 pt = segments_[s].evalDeCasteljau(t);
            totalLength_ += glm::length(pt - prev);
            lut_.push_back({totalLength_, s, t});
            prev = pt;
        }
    }
}

PathSample BezierPath::sampleByDistance(float distanceMeters) const {
    if (segments_.empty() || lut_.size() < 2 || totalLength_ <= 1e-5f) return {};

    float d = std::fmod(distanceMeters, totalLength_);
    if (d < 0.0f) d += totalLength_;

    auto it = std::lower_bound(lut_.begin(), lut_.end(), d, [](const LutEntry& entry, float val) {
        return entry.dist < val;
    });

    if (it == lut_.begin()) {
        const glm::vec3 deriv = segments_[0].evalDerivative(0.0f);
        const float len = glm::length(deriv);
        return {segments_[0].p0, len > 1e-5f ? (deriv / len) : glm::vec3{0.0f, 0.0f, 1.0f}};
    }
    if (it == lut_.end()) {
        it = lut_.end() - 1;
    }

    const LutEntry& b = *it;
    const LutEntry& a = *(it - 1);
    const float span = std::max(b.dist - a.dist, 1e-6f);
    const float frac = std::clamp((d - a.dist) / span, 0.0f, 1.0f);

    size_t segIdx = b.seg;
    float tA = (a.seg == segIdx) ? a.t : 0.0f;
    float localT = tA + (b.t - tA) * frac;

    const CubicBezier& seg = segments_[segIdx];
    const glm::vec3 deriv = seg.evalDerivative(localT);
    const float len = glm::length(deriv);
    return {seg.evalDeCasteljau(localT), len > 1e-5f ? (deriv / len) : glm::vec3{0.0f, 0.0f, 1.0f}};
}

PathSample BezierPath::sampleUniform(float u) const {
    if (segments_.empty()) return {};
    float wrapped = u - std::floor(u);
    if (wrapped < 0.0f) wrapped += 1.0f;

    const float scaled = wrapped * static_cast<float>(segments_.size());
    const size_t segIdx = std::min(static_cast<size_t>(scaled), segments_.size() - 1);
    const float localT = scaled - static_cast<float>(segIdx);

    const CubicBezier& seg = segments_[segIdx];
    glm::vec3 deriv = seg.evalDerivative(localT);
    const float len = glm::length(deriv);
    return {seg.evalDeCasteljau(localT), len > 1e-5f ? (deriv / len) : glm::vec3{0.0f, 0.0f, 1.0f}};
}

glm::vec3 BezierPath::segmentPoint(size_t segIndex, float t) const {
    if (segments_.empty()) return glm::vec3{0.0f};
    return segments_[std::min(segIndex, segments_.size() - 1)].evalDeCasteljau(t);
}

void BezierPath::drawDebug(bool showPath) const {
    if (!showPath || segments_.empty()) return;

    constexpr int kStepsPerSeg = 20;
    glDisable(GL_LIGHTING);

    // Sampled Bezier curve.
    setColor(palette::kAccentTeal);
    glLineWidth(2.5f);
    glBegin(closed_ ? GL_LINE_LOOP : GL_LINE_STRIP);
    for (const CubicBezier& seg : segments_) {
        for (int s = 0; s < kStepsPerSeg; ++s) {
            const float t = static_cast<float>(s) / static_cast<float>(kStepsPerSeg);
            const glm::vec3 pt = seg.evalDeCasteljau(t);
            glVertex3f(pt.x, pt.y, pt.z);
        }
    }
    if (!closed_) {
        const glm::vec3 endPt = segments_.back().p3;
        glVertex3f(endPt.x, endPt.y, endPt.z);
    }
    glEnd();

    // Control polygon connecting P0 -> P1 -> P2 -> P3 for every segment.
    setColor(palette::kCanvasYellow);
    glLineWidth(1.2f);
    glBegin(GL_LINE_STRIP);
    for (size_t i = 0; i < segments_.size(); ++i) {
        const CubicBezier& s = segments_[i];
        if (i == 0) glVertex3f(s.p0.x, s.p0.y, s.p0.z);
        glVertex3f(s.p1.x, s.p1.y, s.p1.z);
        glVertex3f(s.p2.x, s.p2.y, s.p2.z);
        glVertex3f(s.p3.x, s.p3.y, s.p3.z);
    }
    glEnd();
    glLineWidth(1.0f);
    glEnable(GL_LIGHTING);

    // Control point markers: waypoints in orange, handles in yellow.
    for (const CubicBezier& s : segments_) {
        glPushMatrix();
        glTranslatef(s.p0.x, s.p0.y, s.p0.z);
        setColor(palette::kMarker);
        shapes::box(0.32f, 0.32f, 0.32f);
        glPopMatrix();

        const glm::vec3 handles[2] = {s.p1, s.p2};
        for (const glm::vec3& h : handles) {
            glPushMatrix();
            glTranslatef(h.x, h.y, h.z);
            setColor(palette::kCanvasYellow);
            shapes::box(0.22f, 0.22f, 0.22f);
            glPopMatrix();
        }
    }

    // Highlighted B(0.5) on Segment 0 to match the manual de Casteljau calculation.
    const glm::vec3 mid = segments_[0].evalDeCasteljau(0.5f);
    glPushMatrix();
    glTranslatef(mid.x, mid.y, mid.z);
    setColor(palette::kCanvasRed);
    shapes::sphere(0.36f, 8, 6);
    glPopMatrix();
}

}  // namespace team14
