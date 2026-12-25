#include "Animation.h"

#include <algorithm>
#include <cmath>

#include <citylab/OpenGL.h>

namespace team08::anim {

// ---- Easing ------------------------------------------------------------------

float easeInOut(float u) {
    u = std::clamp(u, 0.0f, 1.0f);
    return u * u * (3.0f - 2.0f * u);
}

float easeInOutSlope(float u) {
    u = std::clamp(u, 0.0f, 1.0f);
    return 6.0f * u * (1.0f - u);
}

float easeInOutBend(float u) {
    if (u <= 0.0f || u >= 1.0f) return 0.0f;
    return 6.0f - 12.0f * u;
}

void EasedValue::retarget(float to) {
    from_ = value();  // start from where the part is now: no jump
    to_ = to;
    elapsed_ = 0.0f;
}

void EasedValue::update(float dt) { elapsed_ = std::min(elapsed_ + dt, duration_); }

void EasedValue::reset(float start) {
    from_ = to_ = start;
    elapsed_ = duration_;
}

float EasedValue::value() const {
    // Linear interpolation between the two states, with the eased fraction.
    return from_ + (to_ - from_) * easeInOut(elapsed_ / duration_);
}

// ---- Cubic Bezier --------------------------------------------------------------

glm::vec3 CubicBezier::point(float t) const {
    const float s = 1.0f - t;
    return s * s * s * p0 + 3.0f * s * s * t * p1 + 3.0f * s * t * t * p2 + t * t * t * p3;
}

glm::vec3 CubicBezier::deCasteljau(float t) const {
    auto lerp = [t](const glm::vec3& a, const glm::vec3& b) { return a + t * (b - a); };
    const glm::vec3 a = lerp(p0, p1), b = lerp(p1, p2), c = lerp(p2, p3);  // round 1
    const glm::vec3 d = lerp(a, b), e = lerp(b, c);                         // round 2
    return lerp(d, e);                                                      // round 3
}

glm::vec3 CubicBezier::derivative(float t) const {
    const float s = 1.0f - t;
    return 3.0f * (s * s * (p1 - p0) + 2.0f * s * t * (p2 - p1) + t * t * (p3 - p2));
}

glm::vec3 CubicBezier::secondDerivative(float t) const {
    return 6.0f * ((1.0f - t) * (p2 - 2.0f * p1 + p0) + t * (p3 - 2.0f * p2 + p1));
}

// ---- Bezier path ---------------------------------------------------------------

void BezierPath::build(const std::vector<Knot>& knots, bool closed) {
    closed_ = closed;
    segments_.clear();
    const int n = static_cast<int>(knots.size());
    const int count = closed ? n : n - 1;
    for (int i = 0; i < count; ++i) {
        const Knot& a = knots[i];
        const Knot& b = knots[(i + 1) % n];
        segments_.push_back({a.at, a.at + a.tangent / 3.0f, b.at - b.tangent / 3.0f, b.at});
    }

    // Arc-length table: the length of the polyline through closely spaced samples.
    table_.assign(1, 0.0f);
    glm::vec3 previous = point(0.0f);
    const int samples = segments() * kSamplesPerSegment;
    for (int k = 1; k <= samples; ++k) {
        const glm::vec3 p = segments_[(k - 1) / kSamplesPerSegment].point(
            static_cast<float>((k - 1) % kSamplesPerSegment + 1) / kSamplesPerSegment);
        table_.push_back(table_.back() + glm::length(p - previous));
        previous = p;
    }
}

float BezierPath::wrap(float u) const {
    const float n = static_cast<float>(segments());
    if (!closed_) return std::clamp(u, 0.0f, n);
    u = std::fmod(u, n);
    return u < 0.0f ? u + n : u;
}

int BezierPath::locate(float u, float& t) const {
    u = wrap(u);
    int i = static_cast<int>(std::floor(u));
    if (i >= segments()) i = segments() - 1;  // u == n on an open path
    t = u - static_cast<float>(i);
    return i;
}

glm::vec3 BezierPath::point(float u) const {
    float t;
    const int i = locate(u, t);
    return segments_[i].point(t);
}

glm::vec3 BezierPath::derivative(float u) const {
    float t;
    const int i = locate(u, t);
    return segments_[i].derivative(t);
}

glm::vec3 BezierPath::secondDerivative(float u) const {
    float t;
    const int i = locate(u, t);
    return segments_[i].secondDerivative(t);
}

float BezierPath::groundCurvature(float u) const {
    const glm::vec3 d = derivative(u), dd = secondDerivative(u);
    const float speed = std::sqrt(d.x * d.x + d.z * d.z);
    if (speed < 1e-4f) return 0.0f;
    // Left of a direction (x, z) is (z, -x) (a +90 degree turn about +y).
    return (dd.x * d.z - dd.z * d.x) / (speed * speed * speed);
}

float BezierPath::distanceAt(float u) const {
    const float k = wrap(u) * kSamplesPerSegment;
    const int i = std::min(static_cast<int>(k), static_cast<int>(table_.size()) - 2);
    const float f = k - static_cast<float>(i);
    return table_[i] + f * (table_[i + 1] - table_[i]);
}

float BezierPath::paramAtDistance(float s) const {
    const float total = length();
    if (closed_) {
        s = std::fmod(s, total);
        if (s < 0.0f) s += total;
    } else {
        s = std::clamp(s, 0.0f, total);
    }
    // Binary search for the table entry, then linear interpolation inside it.
    const auto it = std::upper_bound(table_.begin(), table_.end(), s);
    const int i = std::clamp(static_cast<int>(it - table_.begin()) - 1, 0, static_cast<int>(table_.size()) - 2);
    const float span = table_[i + 1] - table_[i];
    const float f = span > 0.0f ? (s - table_[i]) / span : 0.0f;
    return (static_cast<float>(i) + f) / kSamplesPerSegment;
}

float BezierPath::largestJointMismatch() const {
    float worst = 0.0f;
    const int joints = closed_ ? segments() : segments() - 1;
    for (int i = 0; i < joints; ++i) {
        const CubicBezier& a = segments_[i];
        const CubicBezier& b = segments_[(i + 1) % segments()];
        worst = std::max(worst, glm::length(a.p3 - b.p0));                // C0
        worst = std::max(worst, glm::length((a.p3 - a.p2) - (b.p1 - b.p0)));  // C1
    }
    return worst;
}

void BezierPath::drawDebug(float lift) const {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LINE_BIT | GL_POINT_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glPushMatrix();
    glTranslatef(0.0f, lift, 0.0f);

    glLineWidth(3.0f);  // the curve
    glColor3f(1.0f, 0.85f, 0.1f);
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i < segments(); ++i) {
        for (int k = 0; k <= 24; ++k) {
            const glm::vec3 p = segments_[i].point(static_cast<float>(k) / 24.0f);
            glVertex3f(p.x, p.y, p.z);
        }
    }
    glEnd();

    glLineWidth(1.5f);  // the control polygon of each segment
    glColor3f(0.1f, 0.8f, 1.0f);
    glBegin(GL_LINES);
    for (const CubicBezier& c : segments_) {
        const glm::vec3 pts[4] = {c.p0, c.p1, c.p2, c.p3};
        for (int k = 0; k < 3; ++k) {
            glVertex3f(pts[k].x, pts[k].y, pts[k].z);
            glVertex3f(pts[k + 1].x, pts[k + 1].y, pts[k + 1].z);
        }
    }
    glEnd();

    glPointSize(9.0f);  // knots (red) and inner control points (blue)
    glBegin(GL_POINTS);
    for (const CubicBezier& c : segments_) {
        glColor3f(1.0f, 0.2f, 0.2f);
        glVertex3f(c.p0.x, c.p0.y, c.p0.z);
        glVertex3f(c.p3.x, c.p3.y, c.p3.z);
        glColor3f(0.1f, 0.4f, 1.0f);
        glVertex3f(c.p1.x, c.p1.y, c.p1.z);
        glVertex3f(c.p2.x, c.p2.y, c.p2.z);
    }
    glEnd();

    glPopMatrix();
    glPopAttrib();
}

}  // namespace team08::anim
