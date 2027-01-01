#include "PlazaMotion.h"
#include "Easing.h"

namespace team15 {
namespace {
constexpr float flightMetersPerSecond = 7.0f;
constexpr float flapHz = 2.4f;
constexpr float flapAmplitudeDeg = 38.0f;
constexpr float flapRestDeg = 6.0f;          // wings never lie perfectly flat
constexpr int birdsPerFlock = 2;
constexpr float spacingMeters = 4.5f;        // along the path, between birds in a flock
constexpr float wingSpanMeters = 0.8f;       // each wing
constexpr Color feather{0.80f, 0.82f, 0.85f};
constexpr Color darkFeather{0.32f, 0.36f, 0.42f};

BezierPath loop(const std::vector<glm::vec3>& points) {
    BezierPath p = BezierPath::fromCatmullRom(points, true);
    p.buildLengthTable();
    return p;
}

void bird(float flapDeg) {
    box(0, 0, 0, 0.42f, 0.1f, 0.14f, feather);          // body
    box(0.26f, 0.03f, 0, 0.12f, 0.09f, 0.1f, darkFeather);  // head
    for (const float side : {-1.0f, 1.0f}) {
        place(0, 0.04f, side * 0.07f);  // shoulder joint, flaps about the body axis
        glRotatef(-side * flapDeg, 1, 0, 0);
        box(0, 0, side * wingSpanMeters / 2.0f, 0.28f, 0.02f, wingSpanMeters, white);
        box(-0.1f, 0.005f, side * wingSpanMeters * 0.8f, 0.14f, 0.022f, wingSpanMeters * 0.35f, darkFeather);
        endPlace();
    }
}
}  // namespace

void Flocks::init(const Layout& l) {
    using V = glm::vec3;
    // Over the right garden and the tower, the left garden, and the plaza.
    paths_.push_back(loop({V(l.x(0.62f), 19.0f, l.z(0.55f)), V(l.x(0.92f), 21.0f, l.z(0.25f)), V(l.x(0.80f), 18.0f, l.z(-0.20f)),
                           V(l.x(0.58f), 20.0f, l.z(-0.10f))}));
    paths_.push_back(loop({V(l.x(-0.60f), 17.0f, l.z(-0.45f)), V(l.x(-0.92f), 19.5f, l.z(-0.10f)), V(l.x(-0.85f), 16.5f, l.z(0.30f)),
                           V(l.x(-0.62f), 18.5f, l.z(-0.05f))}));
    paths_.push_back(loop({V(l.x(-0.45f), 24.0f, l.z(0.70f)), V(0, 26.0f, l.z(0.52f)), V(l.x(0.45f), 24.0f, l.z(0.70f)),
                           V(0, 22.0f, l.z(0.90f))}));
}

void Flocks::draw() const {
    const float t = static_cast<float>(timeSeconds_);
    int index = 0;
    for (const BezierPath& path : paths_) {
        for (int i = 0; i < birdsPerFlock; ++i, ++index) {
            const float d = flightMetersPerSecond * t + path.length() * 0.0f - static_cast<float>(i) * spacingMeters;
            const PathSample s = path.atDistance(d);
            const PathPose pose = poseOnPath(path, d, flightMetersPerSecond);
            const float side = (i % 2 == 0 ? 1.0f : -1.0f) * (0.6f + 0.5f * static_cast<float>(i / 2));
            const float flap = flapRestDeg + flapAmplitudeDeg * std::sin(2.0f * kPi * flapHz * t + 1.7f * static_cast<float>(index));
            place(s.position.x, s.position.y + 0.3f * std::sin(0.8f * t + static_cast<float>(index)), s.position.z, pose.yawDeg);
            glTranslatef(0, 0, side * 1.5f);  // spread the flock sideways in its own frame
            glRotatef(pose.pitchDeg, 0, 0, 1);
            glRotatef(-pose.bankDeg, 1, 0, 0);
            bird(flap);
            endPlace();
        }
    }
}

}  // namespace team15
