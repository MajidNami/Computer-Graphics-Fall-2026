#include "Animation.h"

#include <algorithm>
#include <cmath>

#include "Common.h"
#include "Layout.h"

namespace team11 {

using namespace citylab;

namespace {
constexpr float kGateDurationSeconds = 1.6f;
constexpr float kGateOpenDegrees = -78.0f;
constexpr float kTurntableCycleSeconds = 6.0f;
constexpr float kTurntableSwingDegrees = 70.0f;
constexpr float kParticleGravity = -3.2f;       // m/s^2
constexpr float kParticleWindAcceleration = 0.45f; // m/s^2
constexpr float kParticleDrag = 0.18f;          // 1/s
constexpr float kParticleSize = 5.0f;           // pixels
constexpr float kPathDurationSeconds = 18.0f;
constexpr int kCurveDrawSteps = 32;
// Keep particles strictly inside the plot volume; respawn before they cross it.
constexpr float kParticleBoundaryMargin = 0.25f;

float clamp01(float x) { return std::max(0.0f, std::min(1.0f, x)); }
float smoothStep(float u) {
    u = clamp01(u);
    return u * u * (3.0f - 2.0f * u);
}

// Cubic Bezier control polygon P0..P3 in the ground plane (x, z).
using CubicBezier = std::array<glm::vec2, 4>;

glm::vec2 bezierPoint(const CubicBezier& c, float t) {
    const float u = 1.0f - t;
    return u * u * u * c[0] + 3.0f * u * u * t * c[1] + 3.0f * u * t * t * c[2] + t * t * t * c[3];
}

// Analytic first derivative B'(t) of the cubic Bezier curve.
glm::vec2 bezierTangent(const CubicBezier& c, float t) {
    const float u = 1.0f - t;
    return 3.0f * u * u * (c[1] - c[0]) + 6.0f * u * t * (c[2] - c[1]) + 3.0f * t * t * (c[3] - c[2]);
}

struct PathLocation {
    size_t segment = 0;
    float t = 0.0f;
};

// Maps a fraction of the total arc length to (segment, t) using the lookup
// tables built with the circuit, so constant-speed motion costs no allocation
// or path-length integration per frame.
PathLocation locateByArcLength(const Circuit& circuit, float phase) {
    const size_t count = circuit.segments.size();
    if (count == 0 || circuit.arcLengths.size() != count) return {};
    const float wrapped = std::fmod(std::max(0.0f, phase), 1.0f);
    float target = wrapped * circuit.pathLength;
    for (size_t s = 0; s < count; ++s) {
        const float segmentLength = circuit.segmentLengths[s];
        if (target <= segmentLength || s + 1 == count) {
            target = std::max(0.0f, std::min(target, segmentLength));
            const auto& table = circuit.arcLengths[s];
            int lo = 0, hi = Circuit::kArcSamples;
            while (lo + 1 < hi) {
                const int mid = (lo + hi) / 2;
                if (table[mid] < target) lo = mid; else hi = mid;
            }
            const int i = std::min(hi, Circuit::kArcSamples);
            const float walked = table[i - 1];
            const float step = table[i] - walked;
            const float along = step > 0.0f ? clamp01((target - walked) / step) : 0.0f;
            const float t0 = static_cast<float>(i - 1) / static_cast<float>(Circuit::kArcSamples);
            const float t1 = static_cast<float>(i) / static_cast<float>(Circuit::kArcSamples);
            return {s, t0 + (t1 - t0) * along};
        }
        target -= segmentLength;
    }
    return {count - 1, 1.0f};
}

void drawUnitBox(float x, float y, float z, float sx, float sy, float sz, const Rgb& color) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(sx, sy, sz);
    setColor(color);
    shapes::box(1.0f, 1.0f, 1.0f);
    glPopMatrix();
}

void drawGate(float angle) {
    // Entrance access barrier, placed beside (not across) the visitor's central path.
    glPushMatrix();
    glTranslatef(6.5f, 0.0f, 45.0f);
    setColor(palette::kDarkMetal);
    shapes::cylinder(0.32f, 1.65f, 12, true);
    glTranslatef(0.0f, 1.55f, 0.0f);
    setColor(palette::kAccent);
    shapes::sphere(0.24f, 10, 6);
    glRotatef(angle, 0.0f, 0.0f, 1.0f);
    glTranslatef(2.4f, 0.0f, 0.0f);
    drawUnitBox(0.0f, 0.0f, 0.0f, 4.8f, 0.16f, 0.16f, {0.88f, 0.12f, 0.10f});
    for (int i = 0; i < 8; ++i)
        drawUnitBox(-2.1f + 0.6f * static_cast<float>(i), 0.0f, 0.095f, 0.22f, 0.17f, 0.025f, palette::kWhite);
    glPopMatrix();
}

void drawArticulatedCamera(float time) {
    // Three nested coordinate frames: roof base -> shoulder/boom -> elbow/forearm -> camera.
    // Both joints rotate about their own pivots; child transforms inherit the parent.
    glPushMatrix();
    glTranslatef(30.0f, 5.65f, 39.0f); // on the service-centre roof
    drawUnitBox(0.0f, 0.18f, 0.0f, 1.8f, 0.36f, 1.8f, palette::kDarkMetal);
    setColor(palette::kSteel);
    shapes::cylinder(0.42f, 0.85f, 12, true);
    glTranslatef(0.0f, 0.85f, 0.0f);
    glRotatef(28.0f * std::sin(0.55f * time), 0.0f, 1.0f, 0.0f); // joint 1: yaw
    glRotatef(18.0f + 18.0f * std::sin(0.8f * time), 0.0f, 0.0f, 1.0f); // joint 2: shoulder
    drawUnitBox(2.0f, 0.0f, 0.0f, 4.0f, 0.32f, 0.38f, {0.78f, 0.48f, 0.10f});
    glTranslatef(4.0f, 0.0f, 0.0f); // elbow pivot at end of upper arm
    setColor(palette::kDarkMetal);
    shapes::sphere(0.38f, 10, 6);
    glRotatef(-32.0f + 18.0f * std::sin(0.63f * time + 0.7f), 0.0f, 0.0f, 1.0f);
    drawUnitBox(1.55f, 0.0f, 0.0f, 3.1f, 0.24f, 0.28f, {0.88f, 0.62f, 0.16f});
    glTranslatef(3.1f, 0.0f, 0.0f);
    glRotatef(-12.0f, 0.0f, 0.0f, 1.0f);
    drawUnitBox(0.0f, -0.30f, 0.0f, 0.85f, 0.62f, 0.78f, palette::kDarkMetal);
    setColor({0.18f, 0.75f, 0.92f});
    glTranslatef(0.0f, -0.31f, 0.0f);
    shapes::sphere(0.20f, 10, 6); // camera lens
    glPopMatrix();
}

void drawBezierPath(const Circuit& circuit, bool showControls, float time, GLuint carList) {
    // The path is the road's own centre line: the same four C1-continuous cubic
    // Bezier segments that ground the road ribbon.
    const std::vector<CubicBezier>& path = circuit.segments;
    if (path.empty()) return;

    if (showControls) {
        glLineWidth(3.0f);
        setColor({0.10f, 0.85f, 0.95f});
        glBegin(GL_LINE_STRIP);
        for (const CubicBezier& c : path)
            for (int i = 0; i <= kCurveDrawSteps; ++i) {
                const glm::vec2 p = bezierPoint(c, static_cast<float>(i) / static_cast<float>(kCurveDrawSteps));
                glVertex3f(p.x, 0.16f, p.y);
            }
        glEnd();
        setColor({0.95f, 0.55f, 0.12f});
        glBegin(GL_LINES);
        for (const CubicBezier& c : path) {
            glVertex3f(c[0].x, 0.20f, c[0].y); glVertex3f(c[1].x, 0.20f, c[1].y);
            glVertex3f(c[1].x, 0.20f, c[1].y); glVertex3f(c[2].x, 0.20f, c[2].y);
            glVertex3f(c[2].x, 0.20f, c[2].y); glVertex3f(c[3].x, 0.20f, c[3].y);
        }
        glEnd();
        for (const CubicBezier& c : path) {
            for (const glm::vec2& p : c) {
                glPushMatrix(); glTranslatef(p.x, 0.38f, p.y);
                setColor(palette::kYellow); shapes::sphere(0.35f, 10, 6); glPopMatrix();
            }
        }
        glLineWidth(1.0f);
    }

    const float phase = std::fmod(std::max(0.0f, time), kPathDurationSeconds) / kPathDurationSeconds;
    const PathLocation location = locateByArcLength(circuit, phase);
    const CubicBezier& segment = path[location.segment];
    const glm::vec2 p = bezierPoint(segment, location.t);
    const glm::vec2 d = bezierTangent(segment, location.t);
    // The car's nose points along local +x. Ry(heading) sends +x to
    // (cos(heading), 0, -sin(heading)), so atan2(-dz, dx) aligns it with B'(t).
    const float heading = toDegrees(std::atan2(-d.y, d.x));
    glPushMatrix();
    glTranslatef(p.x, 0.08f, p.y);
    glRotatef(heading, 0.0f, 1.0f, 0.0f);
    if (carList != 0) {
        glCallList(carList);
    } else {
        CarSpec demoCar; demoCar.style = CarStyle::Sport; demoCar.paint = {0.08f, 0.62f, 0.78f};
        drawCar(demoCar);
    }
    glPopMatrix();
}

void drawParticleSystem(const std::array<Particle, 144>& particles) {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glPointSize(kParticleSize);
    glBegin(GL_POINTS);
    for (const Particle& p : particles) {
        const float u = clamp01(p.age / p.lifetime);
        const float fade = 1.0f - u;
        glColor4f(1.0f, 0.30f + 0.55f * fade, 0.06f + 0.30f * fade, fade);
        glVertex3f(p.position.x, p.position.y, p.position.z);
    }
    glEnd();
    glPointSize(1.0f);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}
} // namespace

void AnimationState::setPlotBounds(float width, float depth, float height) {
    boundsMin_ = {-0.5f * width, -5.0f, -0.5f * depth};
    boundsMax_ = {0.5f * width, height, 0.5f * depth};
}

void AnimationState::reset() {
    time_ = 0.0f;
    gateAngle_ = gateStartAngle_ = gateTargetAngle_ = 0.0f;
    gateElapsed_ = 0.0f;
    gateAnimating_ = false;
    showBezier_ = false;
    random_.seed(0xC17A11u);
    for (Particle& p : particles_) { p.age = 1000.0f; p.lifetime = 1.0f; }
    for (Particle& p : particles_) respawn(p);
}

void AnimationState::respawn(Particle& p) {
    std::uniform_real_distribution<float> angle(-0.38f, 0.38f);
    std::uniform_real_distribution<float> elevation(0.82f, 1.18f);
    std::uniform_real_distribution<float> speed(3.0f, 5.2f);
    std::uniform_real_distribution<float> life(1.8f, 3.2f);
    const float azimuth = angle(random_), elevationAngle = elevation(random_), v = speed(random_);
    const float horizontal = v * std::cos(elevationAngle);
    p.position = {22.0f, 1.1f, -9.0f};
    p.velocity = {horizontal * std::sin(azimuth), v * std::sin(elevationAngle), horizontal * std::cos(azimuth)};
    p.age = 0.0f;
    p.lifetime = life(random_);
}

void AnimationState::update(float dt, double time) {
    const float safeDt = std::max(0.0f, dt);
    time_ = time;
    if (gateAnimating_) {
        gateElapsed_ += safeDt;
        const float u = smoothStep(gateElapsed_ / kGateDurationSeconds);
        gateAngle_ = gateStartAngle_ + (gateTargetAngle_ - gateStartAngle_) * u;
        if (gateElapsed_ >= kGateDurationSeconds) {
            gateAngle_ = gateTargetAngle_;
            gateAnimating_ = false;
        }
    }
    // Euler integration: v(t+dt)=v(t)+a*dt; p(t+dt)=p(t)+v(t+dt)*dt.
    for (Particle& p : particles_) {
        p.age += safeDt;
        if (p.age >= p.lifetime) { respawn(p); continue; }
        const glm::vec3 gravity(0.0f, kParticleGravity, 0.0f);
        const glm::vec3 wind(kParticleWindAcceleration, 0.0f, 0.0f);
        const glm::vec3 acceleration = gravity + wind - kParticleDrag * p.velocity;
        p.velocity += acceleration * safeDt;
        p.position += p.velocity * safeDt;
        // Recycle before the point can be drawn outside the plot volume.
        if (p.position.x < boundsMin_.x + kParticleBoundaryMargin ||
            p.position.x > boundsMax_.x - kParticleBoundaryMargin ||
            p.position.y < boundsMin_.y + kParticleBoundaryMargin ||
            p.position.y > boundsMax_.y - kParticleBoundaryMargin ||
            p.position.z < boundsMin_.z + kParticleBoundaryMargin ||
            p.position.z > boundsMax_.z - kParticleBoundaryMargin) {
            respawn(p);
        }
    }
    // The fixed pool is recycled on expiry; its size never grows.
}

void AnimationState::onKey(char key) {
    if (key == 'g') {
        gateStartAngle_ = gateAngle_;
        gateTargetAngle_ = (gateTargetAngle_ == kGateOpenDegrees) ? 0.0f : kGateOpenDegrees;
        gateElapsed_ = 0.0f;
        gateAnimating_ = true;
    } else if (key == 'p') {
        showBezier_ = !showBezier_;
    }
}

float AnimationState::turntableYawDegrees() const {
    const float phase = static_cast<float>(std::fmod(std::max(0.0, time_), static_cast<double>(kTurntableCycleSeconds)));
    const float u = phase < 0.5f * kTurntableCycleSeconds
                        ? phase / (0.5f * kTurntableCycleSeconds)
                        : 1.0f - (phase - 0.5f * kTurntableCycleSeconds) / (0.5f * kTurntableCycleSeconds);
    return kTurntableSwingDegrees * smoothStep(u);
}

void drawAnimations(const AnimationState& animation, const Circuit& circuit, GLuint demoCarList) {
    drawGate(animation.gateAngleDegrees());
    drawArticulatedCamera(static_cast<float>(animation.time()));
    drawBezierPath(circuit, animation.showBezier(), static_cast<float>(animation.time()), demoCarList);
    drawParticleSystem(animation.particles());
}

} // namespace team11
