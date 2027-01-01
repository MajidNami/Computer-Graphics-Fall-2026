// Butterflies of the botanical hall, flying on closed C1 Bezier loops.
//
// Frame of one butterfly (the hierarchy):
//   level 1  body    T(position) * Ry(yaw) * Rz(pitch)      nose along +x
//   level 2  wing    Rx(-side * flap angle)                 hinge on the body axis
// yaw and pitch come from the derivative of the path, so it always flies nose first.

#include "Butterflies.h"
#include "HandMade.h"
#include "Helpers.h"

namespace team02 {

namespace {

// Anchors of loop i. The loop is a wobbly ellipse round (cx, cy, cz); its
// height rises and falls twice per lap.
std::vector<glm::vec3> loopAnchors(int index) {
    const ButterflySpec& s = kButterflies[index];
    std::vector<glm::vec3> anchors;
    for (int k = 0; k < kButterflyAnchors; ++k) {
        const float a = 2.0f * kPi * static_cast<float>(k) / kButterflyAnchors;
        const float w = kLoopWobble[(k + s.wobbleShift) % kButterflyAnchors];
        anchors.push_back({s.cx + s.rx * w * std::cos(a),
                           s.cy + s.climbM * std::sin(2.0f * a + static_cast<float>(index)),
                           s.cz + s.rz * w * std::sin(a)});
    }
    return anchors;
}

void drawBody(const Rgb& tint) {
    glColor3f(0.14f, 0.10f, 0.08f);
    boxAt(0.0f, 0.0f, 0.0f, 0.22f, 0.035f, 0.035f);                 // body
    boxAt(0.14f, 0.005f, 0.0f, 0.05f, 0.045f, 0.045f);              // head
    for (int side = -1; side <= 1; side += 2) {                      // two antennae
        glPushMatrix();
        glTranslatef(0.19f, 0.03f, side * 0.015f);
        glRotatef(side * 25.0f, 0.0f, 1.0f, 0.0f);                   // splay outwards
        glRotatef(35.0f, 0.0f, 0.0f, 1.0f);                          // and upwards
        glColor3f(tint.r * 0.5f, tint.g * 0.5f, tint.b * 0.5f);
        boxAt(0.04f, 0.0f, 0.0f, 0.08f, 0.008f, 0.008f);
        glPopMatrix();
    }
}

}  // namespace

void Butterflies::init(Context& ctx) {
    for (int i = 0; i < kButterflyCount; ++i) {
        paths_[i].build(loopAnchors(i));
        ctx.log("butterfly " + std::to_string(i) + ": loop of " +
                std::to_string(paths_[i].length()) + " m, worst C1 join error " +
                std::to_string(paths_[i].worstJoinError()));
    }
    reset();
}

void Butterflies::reset() {
    for (int i = 0; i < kButterflyCount; ++i) {
        segmentPos_[i] = kButterflies[i].startSeg;
        flapRad_[i] = kButterflies[i].flapPhaseRad;
        refresh(i);
    }
    showPaths_ = false;
    keys_.clear();
}

void Butterflies::refresh(int i) {
    position_[i] = paths_[i].point(segmentPos_[i]);
    heading_[i]  = paths_[i].derivative(segmentPos_[i]);
}

void Butterflies::update(float dt) {
    for (int key : keys_) {
        if (key == kKeyButterflyPaths) showPaths_ = !showPaths_;
    }
    keys_.clear();

    const float segments = static_cast<float>(kButterflyAnchors);
    for (int i = 0; i < kButterflyCount; ++i) {
        // Equal steps in t: one segment every kButterflySegmentSec seconds.
        segmentPos_[i] = std::fmod(segmentPos_[i] + dt / kButterflySegmentSec, segments);
        flapRad_[i] = std::fmod(flapRad_[i] + 2.0f * kPi * kButterflyFlapHz * dt, 2.0f * kPi);
        refresh(i);
    }
}

void Butterflies::drawOne(int i) const {
    const ButterflySpec& spec = kButterflies[i];
    const glm::vec3& d = heading_[i];

    // Nose along +x. Yaw about y turns +x towards the horizontal direction of
    // travel; Ry(a) maps +x to (cos a, 0, -sin a), hence the minus sign.
    const float yawDeg = std::atan2(-d.z, d.x) / kDegToRad;
    const float pitchDeg = std::atan2(d.y, std::hypot(d.x, d.z)) / kDegToRad;

    const float beat = std::sin(flapRad_[i]);
    const float flapDeg = kButterflyFlapMidDeg + kButterflyFlapAmpDeg * beat;

    glPushMatrix();
    glTranslatef(position_[i].x, position_[i].y + kButterflyBobM * beat, position_[i].z);
    glRotatef(yawDeg, 0.0f, 1.0f, 0.0f);
    glRotatef(pitchDeg, 0.0f, 0.0f, 1.0f);

    drawBody(spec.wing);
    for (int side = -1; side <= 1; side += 2) {
        glPushMatrix();
        // Right wing (+z) is lifted by a negative turn about x, left wing by a positive one.
        glRotatef(-side * flapDeg, 1.0f, 0.0f, 0.0f);
        drawButterflyWing(kButterflyWingLen, static_cast<float>(side), spec.wing, spec.spot);
        glPopMatrix();
    }
    glPopMatrix();
}

// Key 'b': each curve, its control polygons and its control points.
void Butterflies::drawPaths() const {
    glDisable(GL_LIGHTING);
    for (int i = 0; i < kButterflyCount; ++i) {
        const Rgb& c = kButterflies[i].wing;
        for (int s = 0; s < paths_[i].segmentCount(); ++s) {
            const CubicBezier& seg = paths_[i].segment(s);

            glColor3f(c.r, c.g, c.b);                              // the curve
            glBegin(GL_LINE_STRIP);
            for (int k = 0; k <= kPathSamplesPerSegment; ++k) {
                const glm::vec3 p = seg.point(static_cast<float>(k) / kPathSamplesPerSegment);
                glVertex3f(p.x, p.y, p.z);
            }
            glEnd();

            glColor3f(0.85f, 0.85f, 0.85f);                        // the control polygon
            glBegin(GL_LINE_STRIP);
            glVertex3f(seg.p0.x, seg.p0.y, seg.p0.z);
            glVertex3f(seg.p1.x, seg.p1.y, seg.p1.z);
            glVertex3f(seg.p2.x, seg.p2.y, seg.p2.z);
            glVertex3f(seg.p3.x, seg.p3.y, seg.p3.z);
            glEnd();

            glPointSize(kPathPointSize);                           // the control points
            glBegin(GL_POINTS);
            glColor3f(1.0f, 1.0f, 1.0f);
            glVertex3f(seg.p1.x, seg.p1.y, seg.p1.z);
            glVertex3f(seg.p2.x, seg.p2.y, seg.p2.z);
            glColor3f(1.0f, 0.30f, 0.30f);
            glVertex3f(seg.p0.x, seg.p0.y, seg.p0.z);              // anchor = start of the segment
            glEnd();
        }
    }
    glPointSize(1.0f);
    glEnable(GL_LIGHTING);
}

void Butterflies::draw() const {
    for (int i = 0; i < kButterflyCount; ++i) drawOne(i);
    if (showPaths_) drawPaths();
}

}  // namespace team02
