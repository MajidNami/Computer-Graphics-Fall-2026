#include "BezierPath.h"

#include <algorithm>
#include <cmath>

namespace team15 {
namespace {
using V = glm::vec3;
constexpr int guideStepsPerSegment = 32;
constexpr float guideMarkerSize = 0.35f;
constexpr float catmullRomDivisor = 6.0f;  // uniform Catmull-Rom as a cubic Bezier

V lerp(const V& a, const V& b, float t) { return a + (b - a) * t; }
V safeNormalize(const V& v, const V& fallback) {
    const float l2 = glm::dot(v, v);
    return l2 > 1e-12f ? v / std::sqrt(l2) : fallback;
}
}  // namespace

V deCasteljau(const CubicSegment& s, float t) {
    const V a = lerp(s.p0, s.p1, t), b = lerp(s.p1, s.p2, t), c = lerp(s.p2, s.p3, t);
    const V d = lerp(a, b, t), e = lerp(b, c, t);
    return lerp(d, e, t);
}

V cubicDerivative(const CubicSegment& s, float t) {
    const float m = 1.0f - t;
    return 3.0f * (m * m * (s.p1 - s.p0) + 2.0f * m * t * (s.p2 - s.p1) + t * t * (s.p3 - s.p2));
}

BezierPath BezierPath::fromCatmullRom(const std::vector<V>& points, bool closed) {
    BezierPath path(closed);
    const int n = static_cast<int>(points.size());
    const int count = closed ? n : n - 1;
    const auto at = [&](int i) {
        return closed ? points[static_cast<size_t>((i % n + n) % n)] : points[static_cast<size_t>(std::clamp(i, 0, n - 1))];
    };
    for (int i = 0; i < count; ++i) {
        const V pPrev = at(i - 1), p0 = at(i), p1 = at(i + 1), pNext = at(i + 2);
        // Handles are the neighbouring chord / 6, so joints are automatically C1.
        path.add({p0, p0 + (p1 - pPrev) / catmullRomDivisor, p1 - (pNext - p0) / catmullRomDivisor, p1});
    }
    return path;
}

void BezierPath::buildLengthTable(int stepsPerSegment) {
    steps_ = std::max(1, stepsPerSegment);
    cumulative_.assign(1, 0.0f);
    for (const CubicSegment& s : segments_) {
        V previous = deCasteljau(s, 0.0f);
        for (int j = 1; j <= steps_; ++j) {
            const V now = deCasteljau(s, static_cast<float>(j) / static_cast<float>(steps_));
            cumulative_.push_back(cumulative_.back() + glm::length(now - previous));
            previous = now;
        }
    }
    length_ = cumulative_.back();
}

PathSample BezierPath::atParameter(float u) const {
    const int count = static_cast<int>(segments_.size());
    const int index = std::clamp(static_cast<int>(std::floor(u)), 0, count - 1);
    const float t = std::clamp(u - static_cast<float>(index), 0.0f, 1.0f);
    const CubicSegment& s = segments_[static_cast<size_t>(index)];
    PathSample out;
    out.position = deCasteljau(s, t);
    out.tangent = safeNormalize(cubicDerivative(s, t), V(1, 0, 0));
    return out;
}

PathSample BezierPath::atDistance(float meters) const {
    if (cumulative_.size() < 2 || length_ <= 0.0f) return atParameter(0.0f);
    float s = closed_ ? std::fmod(meters, length_) : std::clamp(meters, 0.0f, length_);
    if (s < 0.0f) s += length_;
    // Find the table interval holding s, then interpolate inside it.
    const auto it = std::upper_bound(cumulative_.begin(), cumulative_.end(), s);
    const size_t hi = std::clamp<size_t>(static_cast<size_t>(it - cumulative_.begin()), 1, cumulative_.size() - 1);
    const size_t lo = hi - 1;
    const float span = cumulative_[hi] - cumulative_[lo];
    const float frac = span > 1e-9f ? (s - cumulative_[lo]) / span : 0.0f;
    return atParameter((static_cast<float>(lo) + frac) / static_cast<float>(steps_));
}

bool BezierPath::isC1(float tolerance) const {
    const size_t n = segments_.size();
    if (n < 2) return true;
    const size_t joints = closed_ ? n : n - 1;
    for (size_t i = 0; i < joints; ++i) {
        const CubicSegment& p = segments_[i];
        const CubicSegment& q = segments_[(i + 1) % n];
        if (glm::length(p.p3 - q.p0) > tolerance) return false;
        if (glm::length((p.p3 - p.p2) - (q.p1 - q.p0)) > tolerance) return false;
    }
    return true;
}

PathPose poseOnPath(const BezierPath& path, float distanceMeters, float speedMetersPerSecond) {
    constexpr float sampleMeters = 1.5f;
    constexpr float maxBankDeg = 25.0f;
    constexpr float gravity = 9.81f;
    constexpr float degPerRad = 57.29578f;
    const PathSample now = path.atDistance(distanceMeters);
    const PathSample ahead = path.atDistance(distanceMeters + sampleMeters);
    // Rotation about y by a sends +x to (cos a, 0, -sin a), so a = atan2(-t_z, t_x).
    const float yaw = std::atan2(-now.tangent.z, now.tangent.x) * degPerRad;
    float turn = std::atan2(-ahead.tangent.z, ahead.tangent.x) * degPerRad - yaw;
    if (turn > 180.0f) turn -= 360.0f;
    if (turn < -180.0f) turn += 360.0f;
    const float curvature = (turn / degPerRad) / sampleMeters;
    PathPose out;
    out.yawDeg = yaw;
    out.pitchDeg = std::asin(std::clamp(now.tangent.y, -1.0f, 1.0f)) * degPerRad;
    out.bankDeg = std::clamp(std::atan(speedMetersPerSecond * speedMetersPerSecond * curvature / gravity) * degPerRad,
                             -maxBankDeg, maxBankDeg);
    return out;
}

void drawPathGuide(const BezierPath& path, Color curve, Color polygon) {
    glDisable(GL_LIGHTING);
    glLineWidth(3.0f);
    color(curve);
    for (const CubicSegment& s : path.segments()) {
        glBegin(GL_LINE_STRIP);
        for (int j = 0; j <= guideStepsPerSegment; ++j) {
            const V p = deCasteljau(s, static_cast<float>(j) / static_cast<float>(guideStepsPerSegment));
            glVertex3f(p.x, p.y, p.z);
        }
        glEnd();
    }
    glLineWidth(1.5f);
    color(polygon);
    for (const CubicSegment& s : path.segments()) {
        glBegin(GL_LINE_STRIP);
        for (const V& p : {s.p0, s.p1, s.p2, s.p3}) glVertex3f(p.x, p.y, p.z);
        glEnd();
    }
    glLineWidth(1.0f);
    glEnable(GL_LIGHTING);
    // Square markers on the anchor points (the ends of every segment).
    for (const CubicSegment& s : path.segments())
        box(s.p0.x, s.p0.y, s.p0.z, guideMarkerSize, guideMarkerSize, guideMarkerSize, polygon);
}

}  // namespace team15
