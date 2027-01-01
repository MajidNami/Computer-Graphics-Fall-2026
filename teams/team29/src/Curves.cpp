#include "Curves.h"

#include <algorithm>
#include <cmath>

#include "Palette.h"
#include "Primitives.h"

namespace team29 {

using namespace citylab;

namespace {

constexpr int kArcSamplesPerSegment = 64;
constexpr int kDrawStepsPerSegment = 24;
constexpr float kControlPointSize = 0.28f;
constexpr float kVerifySphereRadius = 0.26f;

glm::vec3 lerpVec3(const glm::vec3& a, const glm::vec3& b, float t) {
    return (1.0f - t) * a + t * b;
}

}  // namespace

glm::vec3 CubicBezier::evaluateDeCasteljau(float t) const {
    const float u = std::clamp(t, 0.0f, 1.0f);
    // Stage 1: three linear interpolations
    const glm::vec3 q0 = lerpVec3(p0, p1, u);
    const glm::vec3 q1 = lerpVec3(p1, p2, u);
    const glm::vec3 q2 = lerpVec3(p2, p3, u);
    // Stage 2: two linear interpolations
    const glm::vec3 r0 = lerpVec3(q0, q1, u);
    const glm::vec3 r1 = lerpVec3(q1, q2, u);
    // Stage 3: final point on the curve
    return lerpVec3(r0, r1, u);
}

glm::vec3 CubicBezier::derivative(float t) const {
    const float u = std::clamp(t, 0.0f, 1.0f);
    const float inv = 1.0f - u;
    return 3.0f * inv * inv * (p1 - p0) + 6.0f * inv * u * (p2 - p1) + 3.0f * u * u * (p3 - p2);
}

BezierPath BezierPath::fromClosedCatmullRom(const std::vector<glm::vec3>& waypoints) {
    BezierPath path;
    path.waypoints_ = waypoints;
    const size_t n = waypoints.size();
    if (n < 3) return path;

    path.segments_.reserve(n);
    for (size_t i = 0; i < n; ++i) {
        const glm::vec3& km1 = waypoints[(i + n - 1) % n];
        const glm::vec3& k0 = waypoints[i];
        const glm::vec3& k1 = waypoints[(i + 1) % n];
        const glm::vec3& k2 = waypoints[(i + 2) % n];

        // Standard Catmull-Rom (tau = 0.5) converted to cubic Bezier:
        //   P0 = K_i
        //   P1 = K_i   + (K_{i+1} - K_{i-1}) / 6
        //   P2 = K_{i+1} - (K_{i+2} - K_i)   / 6
        //   P3 = K_{i+1}
        // At every joint K_{i+1}: P3 - P2 == Q1 - Q0 == (K_{i+2} - K_i) / 6 -> C1 continuous.
        CubicBezier seg;
        seg.p0 = k0;
        seg.p1 = k0 + (k1 - km1) / 6.0f;
        seg.p2 = k1 - (k2 - k0) / 6.0f;
        seg.p3 = k1;
        path.segments_.push_back(seg);
    }

    path.buildArcLengthTable();
    return path;
}

void BezierPath::buildArcLengthTable() {
    arcTable_.clear();
    totalLength_ = 0.0f;
    if (segments_.empty()) return;

    arcTable_.reserve(segments_.size() * kArcSamplesPerSegment + 1);
    glm::vec3 prev = segments_[0].evaluateDeCasteljau(0.0f);
    arcTable_.push_back({0, 0.0f, 0.0f});

    for (size_t seg = 0; seg < segments_.size(); ++seg) {
        for (int step = 1; step <= kArcSamplesPerSegment; ++step) {
            const float t = static_cast<float>(step) / static_cast<float>(kArcSamplesPerSegment);
            const glm::vec3 cur = segments_[seg].evaluateDeCasteljau(t);
            totalLength_ += glm::length(cur - prev);
            arcTable_.push_back({static_cast<int>(seg), t, totalLength_});
            prev = cur;
        }
    }
}

void BezierPath::sampleByDistance(float distance, glm::vec3& position, glm::vec3& tangent) const {
    if (segments_.empty() || totalLength_ <= 1e-5f) {
        position = glm::vec3{0.0f};
        tangent = glm::vec3{0.0f, 0.0f, 1.0f};
        return;
    }

    float s = std::fmod(distance, totalLength_);
    if (s < 0.0f) s += totalLength_;

    auto it = std::lower_bound(arcTable_.begin(), arcTable_.end(), s,
                               [](const ArcSample& sample, float val) { return sample.s < val; });

    int seg = 0;
    float t = 0.0f;
    if (it == arcTable_.begin()) {
        seg = arcTable_.front().segment;
        t = arcTable_.front().t;
    } else if (it == arcTable_.end()) {
        seg = arcTable_.back().segment;
        t = arcTable_.back().t;
    } else {
        const ArcSample& hi = *it;
        const ArcSample& lo = *(it - 1);
        const float span = hi.s - lo.s;
        const float alpha = span > 1e-6f ? (s - lo.s) / span : 0.0f;
        if (lo.segment == hi.segment) {
            seg = hi.segment;
            t = lo.t + alpha * (hi.t - lo.t);
        } else {
            // Across segment boundary: lo is (seg-1, 1.0), hi is (seg, step/N)
            seg = hi.segment;
            t = alpha * hi.t;
        }
    }

    position = segments_[seg].evaluateDeCasteljau(t);
    const glm::vec3 d = segments_[seg].derivative(t);
    const float len = glm::length(d);
    tangent = len > 1e-5f ? d / len : glm::vec3{0.0f, 0.0f, 1.0f};
}

void BezierPath::sampleByUniformT(float u, glm::vec3& position, glm::vec3& tangent) const {
    if (segments_.empty()) {
        position = glm::vec3{0.0f};
        tangent = glm::vec3{0.0f, 0.0f, 1.0f};
        return;
    }

    float wrapped = std::fmod(u, 1.0f);
    if (wrapped < 0.0f) wrapped += 1.0f;

    const float scaled = wrapped * static_cast<float>(segments_.size());
    const int seg = std::min(static_cast<int>(scaled), static_cast<int>(segments_.size()) - 1);
    const float t = scaled - static_cast<float>(seg);

    position = segments_[seg].evaluateDeCasteljau(t);
    const glm::vec3 d = segments_[seg].derivative(t);
    const float len = glm::length(d);
    tangent = len > 1e-5f ? d / len : glm::vec3{0.0f, 0.0f, 1.0f};
}

void BezierPath::drawDebug(int highlightSegment, float highlightT) const {
    if (segments_.empty()) return;

    const GLboolean lightingWasOn = glIsEnabled(GL_LIGHTING);
    glDisable(GL_LIGHTING);

    // 1. Smooth Bezier curve (bright green)
    glLineWidth(3.0f);
    glColor3f(0.10f, 0.85f, 0.35f);
    glBegin(GL_LINE_STRIP);
    for (size_t seg = 0; seg < segments_.size(); ++seg) {
        for (int step = 0; step < kDrawStepsPerSegment; ++step) {
            const float t = static_cast<float>(step) / static_cast<float>(kDrawStepsPerSegment);
            const glm::vec3 pt = segments_[seg].evaluateDeCasteljau(t);
            glVertex3f(pt.x, pt.y, pt.z);
        }
    }
    const glm::vec3 closePt = segments_[0].evaluateDeCasteljau(0.0f);
    glVertex3f(closePt.x, closePt.y, closePt.z);
    glEnd();

    // 2. Control polygon (amber/yellow)
    glLineWidth(1.5f);
    glColor3f(0.98f, 0.72f, 0.12f);
    glBegin(GL_LINES);
    for (const CubicBezier& seg : segments_) {
        glVertex3f(seg.p0.x, seg.p0.y, seg.p0.z);
        glVertex3f(seg.p1.x, seg.p1.y, seg.p1.z);

        glVertex3f(seg.p1.x, seg.p1.y, seg.p1.z);
        glVertex3f(seg.p2.x, seg.p2.y, seg.p2.z);

        glVertex3f(seg.p2.x, seg.p2.y, seg.p2.z);
        glVertex3f(seg.p3.x, seg.p3.y, seg.p3.z);
    }
    glEnd();
    glLineWidth(1.0f);

    if (lightingWasOn) glEnable(GL_LIGHTING);

    // 3. Control points: waypoints (joints) in white, interior handles in orange
    for (const CubicBezier& seg : segments_) {
        paint(palette::kCabWhite);
        glPushMatrix();
        glTranslatef(seg.p0.x, seg.p0.y, seg.p0.z);
        prim::block(kControlPointSize * 1.25f, kControlPointSize * 1.25f, kControlPointSize * 1.25f);
        glPopMatrix();

        paint(palette::kSafetyYellow);
        for (const glm::vec3& h : {seg.p1, seg.p2}) {
            glPushMatrix();
            glTranslatef(h.x, h.y, h.z);
            prim::block(kControlPointSize, kControlPointSize, kControlPointSize);
            glPopMatrix();
        }
    }

    // 4. de Casteljau geometric construction at B(highlightT) on highlightSegment
    //    (three Stage-1 lerps Q0..Q2, two Stage-2 lerps R0..R1, and final red sphere B(t),
    //    matching Figure 3 of the Phase 2 specification).
    if (highlightSegment >= 0 && static_cast<size_t>(highlightSegment) < segments_.size()) {
        const CubicBezier& s = segments_[highlightSegment];
        const float u = std::clamp(highlightT, 0.0f, 1.0f);
        const glm::vec3 q0 = lerpVec3(s.p0, s.p1, u);
        const glm::vec3 q1 = lerpVec3(s.p1, s.p2, u);
        const glm::vec3 q2 = lerpVec3(s.p2, s.p3, u);
        const glm::vec3 r0 = lerpVec3(q0, q1, u);
        const glm::vec3 r1 = lerpVec3(q1, q2, u);
        const glm::vec3 b = lerpVec3(r0, r1, u);

        glDisable(GL_LIGHTING);
        glLineWidth(2.0f);
        glBegin(GL_LINES);
        // Stage 1 chords (orange)
        glColor3f(1.0f, 0.50f, 0.10f);
        glVertex3f(q0.x, q0.y, q0.z);
        glVertex3f(q1.x, q1.y, q1.z);
        glVertex3f(q1.x, q1.y, q1.z);
        glVertex3f(q2.x, q2.y, q2.z);
        // Stage 2 chord (magenta/purple)
        glColor3f(0.75f, 0.25f, 0.95f);
        glVertex3f(r0.x, r0.y, r0.z);
        glVertex3f(r1.x, r1.y, r1.z);
        glEnd();
        glLineWidth(1.0f);
        if (lightingWasOn) glEnable(GL_LIGHTING);

        paint(palette::kSafetyRed);
        glPushMatrix();
        glTranslatef(b.x, b.y, b.z);
        shapes::sphere(kVerifySphereRadius, 10, 8);
        glPopMatrix();
    }
}

}  // namespace team29
