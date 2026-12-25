// Exhibits of the physics department.
//
// Hierarchy:  museum frame -> wing frame -> exhibit frame (floor, centre) -> parts.

#include "PhysicsHall.h"
#include "Bezier.h"
#include "Helpers.h"
#include "Museum.h"

namespace team02 {

namespace {

const float kGravityLocal = kGravity / kMuseumScale;   // museum units / s^2

// Enters the wing frame, at floor level. The caller pushes and pops.
void enterHall(const Layout& layout) {
    glTranslatef(layout.museumX, 0.0f, layout.museumZ);
    glScalef(kMuseumScale, kMuseumScale, kMuseumScale);
    glTranslatef(kWingCx, kMuseumBase, kWingCz);
}

float smooth(float u) {
    u = std::min(std::max(u, 0.0f), 1.0f);
    return u * u * (3.0f - 2.0f * u);
}

// ---------------------------------------------------------------- Tesla coil
void drawTeslaStatic() {
    glColor3f(0.22f, 0.24f, 0.30f);
    shapes::cylinder(1.25f, kTeslaPlinthH, 14, false);          // plinth
    glPushMatrix();
    glTranslatef(0.0f, kTeslaPlinthH, 0.0f);
    shapes::disk(1.25f, 14);
    glPopMatrix();
    glColor3f(0.35f, 0.20f, 0.12f);
    boxAt(0.0f, kTeslaPlinthH + 0.12f, 0.0f, 0.9f, 0.24f, 0.9f);  // transformer box

    glColor3f(0.86f, 0.82f, 0.72f);
    glPushMatrix();
    glTranslatef(0.0f, kTeslaPlinthH, 0.0f);
    shapes::cylinder(kTeslaCoilR, kTeslaCoilTop - kTeslaPlinthH, 8, false);
    glPopMatrix();

    glColor3f(0.80f, 0.45f, 0.18f);                              // copper windings
    const float first = kTeslaPlinthH + 0.35f;
    const float step = (kTeslaCoilTop - 0.1f - first) / (kTeslaTurns - 1);
    for (int i = 0; i < kTeslaTurns; ++i) {
        glPushMatrix();
        glTranslatef(0.0f, first + i * step, 0.0f);
        shapes::cylinder(kTeslaCoilR + 0.02f, step * 0.5f, 8, false);
        glPopMatrix();
    }

    glColor3f(0.80f, 0.82f, 0.88f);                              // top load
    glPushMatrix();
    glTranslatef(0.0f, kTeslaTorusY, 0.0f);
    shapes::torus(kTeslaTorusR, kTeslaTubeR, 12, 6);
    glScalef(1.0f, 0.35f, 1.0f);
    shapes::sphere(kTeslaTorusR - 0.1f, 8, 4);
    glPopMatrix();

    glColor3f(0.75f, 0.60f, 0.25f);                              // brass collar of the sphere
    glPushMatrix();
    glTranslatef(0.0f, kTeslaPlinthH + 0.03f, 0.0f);
    shapes::torus(1.05f, 0.06f, 16, 4);
    glPopMatrix();
}

// Arcs from the torus to the glass. Everything is a smooth function of time,
// so the arcs crawl and crackle without ever jumping.
void drawBolts(float time) {
    glDisable(GL_LIGHTING);
    glLineWidth(2.0f);
    for (int i = 0; i < kBoltCount; ++i) {
        const float dir = (i % 2 == 0) ? 1.0f : -1.0f;
        const float az = (i * 360.0f / kBoltCount + dir * kBoltSweepDegPerSec * time) * kDegToRad;
        const float el = (22.0f + 32.0f * std::sin(0.9f * time + 2.1f * i)) * kDegToRad;
        const float reach = kTeslaSphereR - 0.04f;
        const glm::vec3 from((kTeslaTorusR + kTeslaTubeR) * std::cos(az), kTeslaTorusY,
                             (kTeslaTorusR + kTeslaTubeR) * std::sin(az));
        const glm::vec3 to(reach * std::cos(el) * std::cos(az),
                           kTeslaSphereY + reach * std::sin(el),
                           reach * std::cos(el) * std::sin(az));
        const glm::vec3 side(-std::sin(az), 0.0f, std::cos(az));

        glColor3f(0.75f, 0.60f, 1.0f);
        glBegin(GL_LINE_STRIP);
        for (int k = 0; k <= kBoltSegments; ++k) {
            const float u = static_cast<float>(k) / kBoltSegments;
            const float env = kBoltJitter * std::sin(kPi * u);   // fixed at both ends
            const float a = env * std::sin(kBoltFlicker * time + 4.3f * k + i);
            const float b = env * std::cos(1.3f * kBoltFlicker * time + 2.7f * k + 2.0f * i);
            const glm::vec3 p = from + (to - from) * u + side * a + glm::vec3(0.0f, b, 0.0f);
            glVertex3f(p.x, p.y, p.z);
        }
        glEnd();
    }
    glLineWidth(1.0f);
    glEnable(GL_LIGHTING);
}

void drawTeslaGlass() {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glColor4f(0.60f, 0.80f, 1.0f, 0.16f);
    glPushMatrix();
    glTranslatef(0.0f, kTeslaSphereY, 0.0f);
    shapes::sphere(kTeslaSphereR, 14, 9);
    glPopMatrix();
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

// --------------------------------------------------------------- ball tracks
float laneZ(int lane) { return (lane - 1) * kTrackLaneGap; }

// Unit normal of the track (on the side the ball rolls) at sample i.
glm::vec2 normalAt(const glm::vec2& a, const glm::vec2& b) {
    const glm::vec2 d = glm::normalize(b - a);
    return {-d.y, d.x};
}

// HAND-MADE SHAPE: a curved rail of rectangular section (top, bottom, two sides
// and two end caps), built from the sampled curve. Counter-clockwise from outside.
template <typename SampleT>
void drawRail(const SampleT* p) {
    const float w = kTrackRailW * 0.5f;
    // Cross-section corners as (z, depth below the running surface).
    const float zs[5] = { w, -w, -w,  w,  w};
    const float ds[5] = {0.0f, 0.0f, kTrackRailT, kTrackRailT, 0.0f};
    for (int face = 0; face < 4; ++face) {
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= kTrackSamples; i += kTrackRailStep) {
            const int a = std::max(i - 1, 0), b = std::min(i + 1, kTrackSamples);
            const glm::vec2 n = normalAt({p[a].x, p[a].y}, {p[b].x, p[b].y});
            if (face == 0) glNormal3f(n.x, n.y, 0.0f);
            if (face == 1) glNormal3f(0.0f, 0.0f, -1.0f);
            if (face == 2) glNormal3f(-n.x, -n.y, 0.0f);
            if (face == 3) glNormal3f(0.0f, 0.0f, 1.0f);
            for (int c = face; c <= face + 1; ++c) {
                glVertex3f(p[i].x - n.x * ds[c], p[i].y - n.y * ds[c], zs[c]);
            }
        }
        glEnd();
    }
}

}  // namespace

// The three curves run from (0, drop) to (length, 0). A ball's speed follows
// from the height lost: v^2 = 2 (5/7) g (drop - y). Arrival times are added up
// piece by piece with the average speed of each piece.
void PhysicsHall::init() {
    // Cycloid: x = r (th - sin th), y = drop - r (1 - cos th). Find the end angle.
    float lo = kPi, hi = 1.9f * kPi;
    for (int i = 0; i < 40; ++i) {
        const float mid = 0.5f * (lo + hi);
        const float ratio = (mid - std::sin(mid)) / (1.0f - std::cos(mid));
        (ratio < kTrackLen / kTrackDrop ? lo : hi) = mid;
    }
    const float thEnd = lo;
    const float r = kTrackDrop / (1.0f - std::cos(thEnd));

    // Bezier: steep first, then a long flat run.
    const CubicBezier bez{{0.0f, kTrackDrop, 0.0f}, {0.3f, -0.15f, 0.0f},
                          {1.6f, 0.0f, 0.0f}, {kTrackLen, 0.0f, 0.0f}};

    slowestStop_ = 0.0f;
    for (int lane = 0; lane < kTrackCount; ++lane) {
        Track& tr = tracks_[lane];
        float speed = 0.0f;
        for (int i = 0; i <= kTrackSamples; ++i) {
            const float u = static_cast<float>(i) / kTrackSamples;
            Sample& q = tr.p[i];
            if (lane == 0) {                 // straight line
                q.x = kTrackLen * u;
                q.y = kTrackDrop * (1.0f - u);
            } else if (lane == 1) {          // Bezier
                const glm::vec3 b = bez.point(u);
                q.x = b.x;
                q.y = b.y;
            } else {                         // cycloid (brachistochrone)
                const float th = thEnd * u;
                q.x = r * (th - std::sin(th));
                q.y = kTrackDrop - r * (1.0f - std::cos(th));
            }
            if (i == 0) {
                q.s = 0.0f;
                q.t = 0.0f;
                continue;
            }
            const Sample& prev = tr.p[i - 1];
            const float ds = std::hypot(q.x - prev.x, q.y - prev.y);
            const float drop = std::max(kTrackDrop - q.y, 0.0f);
            const float next = std::sqrt(2.0f * kRollFactor * kGravityLocal * drop);
            q.s = prev.s + ds;
            q.t = prev.t + 2.0f * ds / (speed + next);
            speed = next;
        }
        tr.endSpeed = speed;
        tr.stopTime = tr.p[kTrackSamples].t + 2.0f * kTrackRunOut / speed;
        slowestStop_ = std::max(slowestStop_, tr.stopTime);
    }
}

// Distance covered `tau` seconds after release: the curve, then an even braking.
float PhysicsHall::rolledDistance(const Track& tr, float tau) const {
    const Sample& end = tr.p[kTrackSamples];
    if (tau <= 0.0f) return 0.0f;
    if (tau >= tr.stopTime) return end.s + kTrackRunOut;
    if (tau > end.t) {
        const float dt = tau - end.t;
        const float decel = tr.endSpeed * tr.endSpeed / (2.0f * kTrackRunOut);
        return end.s + tr.endSpeed * dt - 0.5f * decel * dt * dt;
    }
    int i = 1;
    while (i < kTrackSamples && tr.p[i].t < tau) ++i;
    const Sample& a = tr.p[i - 1];
    const Sample& b = tr.p[i];
    // Constant acceleration inside a piece.
    const float h = b.t - a.t;
    const float dt = tau - a.t;
    const float va = std::sqrt(2.0f * kRollFactor * kGravityLocal * std::max(kTrackDrop - a.y, 0.0f));
    const float vb = 2.0f * (b.s - a.s) / h - va;
    return a.s + va * dt + 0.5f * (vb - va) / h * dt * dt;
}

float PhysicsHall::cycleSeconds() const {
    return kTrackHoldSec + slowestStop_ + kTrackRestSec + kTrackReturnSec;
}

// hold -> roll and brake -> rest -> eased ride back to the start.
float PhysicsHall::ballDistance(const Track& tr, float c) const {
    const float back = kTrackHoldSec + slowestStop_ + kTrackRestSec;
    if (c < back) return rolledDistance(tr, c - kTrackHoldSec);
    const float full = tr.p[kTrackSamples].s + kTrackRunOut;
    return full * (1.0f - smooth((c - back) / kTrackReturnSec));
}

void PhysicsHall::drawBalls(float time) const {
    const float c = std::fmod(time, cycleSeconds());
    for (int lane = 0; lane < kTrackCount; ++lane) {
        const Track& tr = tracks_[lane];
        const float s = ballDistance(tr, c);

        // Centre = point on the curve + radius * normal, interpolated between samples.
        const Sample& end = tr.p[kTrackSamples];
        glm::vec2 at;
        glm::vec2 n(0.0f, 1.0f);
        if (s >= end.s) {
            at = {end.x + (s - end.s), end.y};
        } else {
            int i = 1;
            while (i < kTrackSamples && tr.p[i].s < s) ++i;
            const Sample& a = tr.p[i - 1];
            const Sample& b = tr.p[i];
            const float u = (s - a.s) / (b.s - a.s);
            at = {a.x + (b.x - a.x) * u, a.y + (b.y - a.y) * u};
            n = normalAt({a.x, a.y}, {b.x, b.y});
        }
        at += n * kTrackBallR;

        glPushMatrix();
        glTranslatef(at.x, at.y, laneZ(lane));
        glRotatef(-s / kTrackBallR / kDegToRad, 0.0f, 0.0f, 1.0f);   // rolls without slipping
        glColor3f(0.88f, 0.89f, 0.93f);
        shapes::sphere(kTrackBallR, 8, 5);
        const Rgb& col = kTrackColors[lane];
        glColor3f(col.r, col.g, col.b);
        boxAt(0.0f, 0.0f, 0.0f, 2.04f * kTrackBallR, 0.05f, 0.05f);  // shows the spin
        glPopMatrix();
    }

    // Start gate: swings up about its hinge behind the start, then closes again.
    const float closeAt = cycleSeconds() - kTrackGateSec;
    const float open = smooth((c - (kTrackHoldSec - kTrackGateSec)) / kTrackGateSec)
                     - smooth((c - closeAt) / kTrackGateSec);
    const float hingeX = -0.25f;
    const float barY = kTrackDrop + kTrackBallR;
    const float span = 2.0f * kTrackLaneGap + 0.4f;
    glPushMatrix();
    rotateAboutPoint(kTrackGateDeg * open, 0.0f, 0.0f, 1.0f,
                     hingeX, barY + 0.3f, 0.0f);          // T(p) * R * T(-p)
    glColor3f(0.95f, 0.75f, 0.15f);
    boxAt(2.0f * kTrackBallR + 0.03f, barY, 0.0f, 0.05f, 0.14f, span);
    for (int side = -1; side <= 1; side += 2) {          // arms down to the bar
        glPushMatrix();
        glTranslatef(hingeX, barY + 0.3f, side * span * 0.5f);
        glRotatef(std::atan2(-0.3f, 2.0f * kTrackBallR + 0.03f - hingeX) / kDegToRad,
                  0.0f, 0.0f, 1.0f);
        boxAt(0.32f, 0.0f, 0.0f, 0.66f, 0.05f, 0.05f);
        glPopMatrix();
    }
    glPopMatrix();
}

void PhysicsHall::drawStatic(const Layout& layout) const {
    glPushMatrix();
    enterHall(layout);

    glPushMatrix();
    glTranslatef(kTeslaX, 0.0f, kExhibitZ);
    drawTeslaStatic();
    glPopMatrix();

    // Ball tracks: frame at the start gate, y = 0 at the end height.
    glPushMatrix();
    glTranslatef(kTrackStartX, kTrackEndY, kExhibitZ);
    for (int lane = 0; lane < kTrackCount; ++lane) {
        const Track& tr = tracks_[lane];
        const Rgb& col = kTrackColors[lane];
        glPushMatrix();
        glTranslatef(0.0f, 0.0f, laneZ(lane));
        glColor3f(col.r, col.g, col.b);
        drawRail(tr.p);
        boxAt(kTrackLen + 0.5f * (kTrackRunOut + kTrackBallR), -0.5f * kTrackRailT, 0.0f,
              kTrackRunOut + kTrackBallR, kTrackRailT, kTrackRailW);           // run-out
        boxAt(kTrackLen + kTrackRunOut + kTrackBallR + 0.04f, 0.1f, 0.0f,
              0.08f, 0.26f, kTrackRailW);                                      // end stop
        glColor3f(0.45f, 0.48f, 0.53f);
        for (int i : {0, kTrackSamples / 2, kTrackSamples}) {                  // posts
            const float h = kTrackEndY + tr.p[i].y - kTrackRailT;
            boxAt(tr.p[i].x, 0.5f * h - kTrackEndY, 0.0f, 0.07f, h, 0.07f);
        }
        glPopMatrix();
    }
    glColor3f(0.45f, 0.48f, 0.53f);                  // the two posts that carry the gate hinge
    const float hingeH = kTrackEndY + kTrackDrop + kTrackBallR + 0.3f;
    for (int side = -1; side <= 1; side += 2) {
        boxAt(-0.25f, 0.5f * hingeH - kTrackEndY, side * (kTrackLaneGap + 0.2f), 0.07f, hingeH, 0.07f);
    }
    glPopMatrix();

    // Newton's cradle frame.
    glPushMatrix();
    glTranslatef(kBigCradleX, 0.0f, kExhibitZ);
    glColor3f(0.20f, 0.14f, 0.10f);
    boxAt(0.0f, 0.5f * kCradlePlinthH, 0.0f,
          2.0f * kCradleHalfW + 0.3f, kCradlePlinthH, 2.0f * kCradleHalfD + 0.3f);
    glColor3f(0.75f, 0.77f, 0.82f);
    for (int z = -1; z <= 1; z += 2) {
        boxAt(0.0f, kCradleBarY, z * kCradleHalfD, 2.0f * kCradleHalfW, 0.12f, 0.12f);
        for (int x = -1; x <= 1; x += 2) {
            boxAt(x * kCradleHalfW, 0.5f * kCradleBarY, z * kCradleHalfD, 0.12f, kCradleBarY, 0.12f);
        }
    }
    glPopMatrix();

    // The reserved bay: only its outline on the floor.
    glColor3f(0.95f, 0.75f, 0.15f);
    for (int side = -1; side <= 1; side += 2) {
        flatAt(kPrismBayX + side * 0.5f * kPrismBayW, 0.03f, kExhibitZ, 0.08f, kPrismBayD);
        flatAt(kPrismBayX, 0.03f, kExhibitZ + side * 0.5f * kPrismBayD, kPrismBayW, 0.08f);
    }
    glPopMatrix();
}

// One eased value goes from the left apex to the right apex and back; only the
// end ball on that side leaves the row. Half a pendulum period: pi sqrt(L / g).
static void drawCradle(float time) {
    const float halfPeriod = kPi * std::sqrt(kCradleStringLen / kGravityLocal);
    const float phase = std::fmod(time / halfPeriod, 2.0f);
    const float u = (phase < 1.0f) ? phase : 2.0f - phase;
    const float swing = kCradleSwingDeg * (2.0f * easeInOutSine(u) - 1.0f);

    for (int i = 0; i < kCradleBalls; ++i) {
        float angle = 0.0f;
        if (i == 0)                angle = std::min(swing, 0.0f);
        if (i == kCradleBalls - 1) angle = std::max(swing, 0.0f);

        glPushMatrix();
        glTranslatef((i - (kCradleBalls - 1) * 0.5f) * 2.0f * kCradleBallR, kCradleBarY, 0.0f);
        glRotatef(angle, 0.0f, 0.0f, 1.0f);              // swing about the pivot

        glDisable(GL_LIGHTING);
        glColor3f(0.15f, 0.15f, 0.17f);
        glBegin(GL_LINES);                               // V-shaped strings
        for (int z = -1; z <= 1; z += 2) {
            glVertex3f(0.0f, 0.0f, z * kCradleHalfD);
            glVertex3f(0.0f, -kCradleStringLen, 0.0f);
        }
        glEnd();
        glEnable(GL_LIGHTING);

        glColor3f(0.82f, 0.84f, 0.90f);
        glTranslatef(0.0f, -kCradleStringLen, 0.0f);
        shapes::sphere(kCradleBallR, 10, 6);
        glPopMatrix();
    }
}

void PhysicsHall::draw(const Layout& layout, float time) const {
    glPushMatrix();
    enterHall(layout);

    glPushMatrix();
    glTranslatef(kTrackStartX, kTrackEndY, kExhibitZ);
    drawBalls(time);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(kBigCradleX, 0.0f, kExhibitZ);
    drawCradle(time);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(kTeslaX, 0.0f, kExhibitZ);
    drawBolts(time);
    drawTeslaGlass();          // see-through, so after the arcs
    glPopMatrix();

    glPopMatrix();
}

void addPhysicsHallColliders(Context& ctx, const Layout& layout) {
    const float z = kWingCz + kExhibitZ;
    const float base = kMuseumBase;
    addMuseumBox(ctx, layout, kWingCx + kTeslaX, z, kTeslaSphereR, kTeslaSphereR, 0.0f,
                 base + kTeslaSphereY + kTeslaSphereR, base);
    const float trackLen = kTrackLen + kTrackRunOut + 0.6f;
    addMuseumBox(ctx, layout, kWingCx + kTrackStartX - 0.3f + 0.5f * trackLen, z,
                 0.5f * trackLen, kTrackLaneGap + 0.25f, 0.0f, base + kTrackEndY + kTrackDrop, base);
    addMuseumBox(ctx, layout, kWingCx + kBigCradleX, z, kCradleHalfW + 0.15f, kCradleHalfD + 0.15f,
                 0.0f, base + kCradleBarY, base);
}

}  // namespace team02
