// The shuttle's loop: gate, east of the fountain, tower drop-off (U-turn),
// west of the fountain, back past the barrier (U-turn).
//
// Each knot has a point, a unit direction d and a handle length h. Segment i is
//   P0 = K_i,  P1 = K_i + h_i d_i,  P2 = K_(i+1) - h_(i+1) d_(i+1),  P3 = K_(i+1)
// so both neighbours have derivative 3 h d at the knot: every joint is C1,
// including the last knot back to the first.
#include "BezierPath.h"

#include <algorithm>
#include <cmath>

#include "Draw.h"

namespace team09 {
namespace {

struct Knot {
    glm::vec2 p, d;  // point and unit direction (plot x, z)
    float h;         // handle length, the same on both sides
};

// Right-hand traffic: in on the lane at x = +2, out on x = -2.
const Knot kKnots[] = {
    {{2.0f, 44.0f}, {0.0f, -1.0f}, 1.6f},     // after the U-turn at the gate
    {{2.0f, 36.0f}, {0.0f, -1.0f}, 3.0f},     // past the barrier (z = 40.8)
    {{11.5f, 22.0f}, {0.0f, -1.0f}, 6.0f},    // east side of the fountain ring
    {{2.0f, 4.0f}, {0.0f, -1.0f}, 5.0f},      // back on the road to the tower
    {{2.0f, -8.0f}, {0.0f, -1.0f}, 1.6f},     // drop-off at the tower
    {{0.0f, -10.4f}, {-1.0f, 0.0f}, 1.3f},    // U-turn in front of the canopy
    {{-2.0f, -8.0f}, {0.0f, 1.0f}, 1.6f},
    {{-2.0f, 4.0f}, {0.0f, 1.0f}, 5.0f},
    {{-11.5f, 22.0f}, {0.0f, 1.0f}, 6.0f},    // west side of the fountain ring
    {{-2.0f, 36.0f}, {0.0f, 1.0f}, 3.0f},
    {{-2.0f, 44.0f}, {0.0f, 1.0f}, 1.6f},     // past the barrier again
    {{0.0f, 46.4f}, {1.0f, 0.0f}, 1.3f},      // U-turn before the gate
};

constexpr int kSamples = 64;             // arc-length samples per segment
constexpr float kLateralAccel = 2.0f;    // m/s^2 a passenger finds comfortable in a curve
constexpr float kMaxLimit = 30.0f;       // m/s on straights (never reached)
constexpr float kShowY = 0.3f;           // the drawn path floats a little over the road
constexpr int kDrawSteps = 24;           // line pieces per segment when drawn

glm::vec2 lerp(const glm::vec2& a, const glm::vec2& b, float t) { return a + (b - a) * t; }

}  // namespace

glm::vec2 BezierPath::deCasteljau(const Segment& s, float t, glm::vec2* derivative) {
    // Level 1: three points, level 2: two points, level 3: the curve point.
    const glm::vec2 a = lerp(s.p[0], s.p[1], t), b = lerp(s.p[1], s.p[2], t), c = lerp(s.p[2], s.p[3], t);
    const glm::vec2 d = lerp(a, b, t), e = lerp(b, c, t);
    if (derivative) *derivative = 3.0f * (e - d);  // B'(t) = 3 (e - d)
    return lerp(d, e, t);
}

void BezierPath::init(citylab::Context& ctx) {
    (void)ctx;
    const int n = static_cast<int>(std::size(kKnots));
    segments_.clear();
    for (int i = 0; i < n; ++i) {
        const Knot& a = kKnots[i];
        const Knot& b = kKnots[(i + 1) % n];  // the last segment closes the loop
        segments_.push_back({{a.p, a.p + a.h * a.d, b.p - b.h * b.d, b.p}});
    }
    // Arc-length table (polyline through kSamples points per segment) and the
    // speed limit from the curvature, v = sqrt(a_lat * radius).
    table_.assign(1, 0.0f);
    limit_.clear();
    glm::vec2 prev = segments_[0].p[0];
    for (const Segment& s : segments_) {
        for (int k = 1; k <= kSamples; ++k) {
            const float t = static_cast<float>(k) / kSamples;
            const glm::vec2 q = deCasteljau(s, t);
            table_.push_back(table_.back() + glm::length(q - prev));
            prev = q;
        }
    }
    for (size_t i = 0; i + 1 < table_.size(); ++i) {
        const float s = table_[i], ds = 0.5f;
        const glm::vec2 a = direction(s), b = direction(std::fmod(s + ds, length()));
        const float turn = std::acos(std::clamp(glm::dot(a, b), -1.0f, 1.0f));  // radians per ds
        const float radius = turn > 1e-4f ? ds / turn : 1e6f;
        limit_.push_back(std::min(kMaxLimit, std::sqrt(kLateralAccel * radius)));
    }
    reset();
}

void BezierPath::locate(float s, int* seg, float* t) const {
    s = std::fmod(s, length());
    if (s < 0.0f) s += length();
    const auto it = std::upper_bound(table_.begin(), table_.end(), s);
    const int i = std::clamp(static_cast<int>(it - table_.begin()) - 1, 0, static_cast<int>(table_.size()) - 2);
    const float f = (s - table_[i]) / std::max(table_[i + 1] - table_[i], 1e-6f);  // between two samples
    *seg = i / kSamples;
    *t = (static_cast<float>(i % kSamples) + f) / kSamples;
}

glm::vec2 BezierPath::point(float s) const {
    int seg;
    float t;
    locate(s, &seg, &t);
    return deCasteljau(segments_[seg], t);
}

glm::vec2 BezierPath::direction(float s) const {
    int seg;
    float t;
    locate(s, &seg, &t);
    glm::vec2 d;
    deCasteljau(segments_[seg], t, &d);
    return glm::normalize(d);
}

float BezierPath::speedLimit(float s) const {
    s = std::fmod(s, length());
    if (s < 0.0f) s += length();
    const int i = static_cast<int>(std::upper_bound(table_.begin(), table_.end(), s) - table_.begin()) - 1;
    return limit_[std::clamp(i, 0, static_cast<int>(limit_.size()) - 1)];
}

float BezierPath::distanceTo(const glm::vec2& p) const {
    float best = 0.0f, bestD = 1e9f;
    for (float s = 0.0f; s < length(); s += 0.1f) {
        const float d = glm::length(point(s) - p);
        if (d < bestD) bestD = d, best = s;
    }
    return best;
}



glm::vec2 BezierPath::pointAtParameter(float u) const {
    const int n = segmentCount();
    u = std::fmod(u, static_cast<float>(n));
    if (u < 0.0f) u += static_cast<float>(n);
    const int seg = std::min(static_cast<int>(u), n - 1);
    return deCasteljau(segments_[seg], u - static_cast<float>(seg));
}

glm::vec2 BezierPath::directionAtParameter(float u) const {
    const int n = segmentCount();
    u = std::fmod(u, static_cast<float>(n));
    if (u < 0.0f) u += static_cast<float>(n);
    const int seg = std::min(static_cast<int>(u), n - 1);
    glm::vec2 d;
    deCasteljau(segments_[seg], u - static_cast<float>(seg), &d);
    return glm::normalize(d);
}

float BezierPath::parameterAt(float s) const {
    int seg;
    float t;
    locate(s, &seg, &t);
    return static_cast<float>(seg) + t;
}

float BezierPath::distanceAt(float u) const {
    const float scaled = u * kSamples;
    const int i = std::clamp(static_cast<int>(scaled), 0, static_cast<int>(table_.size()) - 2);
    return table_[i] + (table_[i + 1] - table_[i]) * (scaled - static_cast<float>(i));
}


void BezierPath::update(const citylab::Frame& frame) { (void)frame; }  // the path itself does not move

void BezierPath::reset() { show_ = false; }

void BezierPath::onKey(int key) {
    if (key == 'p') show_ = !show_;
}

void BezierPath::draw(const citylab::Context& ctx) const {
    (void)ctx;
    if (!show_) return;
    glPushAttrib(GL_ENABLE_BIT | GL_LINE_BIT | GL_CURRENT_BIT | GL_POINT_BIT);
    glDisable(GL_LIGHTING);
    glLineWidth(3.0f);
    glColor3f(1.0f, 0.85f, 0.1f);  // the curve, yellow
    glBegin(GL_LINE_LOOP);
    for (const Segment& s : segments_)
        for (int k = 0; k < kDrawSteps; ++k) {
            const glm::vec2 q = deCasteljau(s, static_cast<float>(k) / kDrawSteps);
            glVertex3f(q.x, kShowY, q.y);
        }
    glEnd();
    glLineWidth(1.5f);
    glColor3f(0.9f, 0.2f, 0.8f);  // the control polygon, magenta
    glBegin(GL_LINE_LOOP);
    for (const Segment& s : segments_)
        for (int k = 0; k < 3; ++k) glVertex3f(s.p[k].x, kShowY, s.p[k].y);
    glEnd();
    glPointSize(8.0f);
    glBegin(GL_POINTS);
    for (const Segment& s : segments_) {
        glColor3f(1.0f, 1.0f, 1.0f);  // knots (on the curve) white
        glVertex3f(s.p[0].x, kShowY, s.p[0].y);
        glColor3f(0.9f, 0.2f, 0.8f);  // inner control points magenta
        for (int k = 1; k < 3; ++k) glVertex3f(s.p[k].x, kShowY, s.p[k].y);
    }
    glEnd();
    glPopAttrib();
    // Sphere at B(0.5) of segment 2: the point computed by hand in the report.
    const glm::vec2 mid = deCasteljau(segments_[2], 0.5f);
    glPushMatrix();
    glTranslatef(mid.x, kShowY, mid.y);
    setColor(palette::kCoral);
    citylab::shapes::sphere(0.35f, 10, 8);
    glPopMatrix();
}

}  // namespace team09
