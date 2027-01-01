#include "Motion.h"

#include <algorithm>
#include <cmath>

namespace team07 {
namespace {
using V = glm::vec3;
constexpr float tau = 6.283185307f, speed = 7.f, strokeSeconds = 4, turnSeconds = 16;
constexpr float shutterSeconds = 1.65f, openDegrees = 76, bannerPeriod = 4.8f;
constexpr float bodySweep = 47, shoulderSweep = 34, wristSweep = 23, lagRadians = .8f;
constexpr float bannerSweep = 9, phaseRadians = .94f;
constexpr V acceleration{.46f, -9.81f, 0};  // Wind and gravity in m/s².
constexpr double step = 1.0 / 120;
constexpr V knots[] = {{0, 10, 31}, {-18, 13, 28}, {-24, 12, 9}, {-6, 10, 5}, {15, 12, 9}, {24, 14, 24}};

float smooth(float u) {
    u = std::clamp(u, 0.f, 1.f);
    return u * u * (3 - 2 * u);
}
}  // namespace

V Cubic::point(float u) const {
    const float s = 1 - u;
    return s * s * s * a + 3 * s * s * u * b + 3 * s * u * u * c + u * u * u * d;
}

V Cubic::tangent(float u) const {
    const float s = 1 - u;
    return 3.f * (s * s * (b - a) + 2 * s * u * (c - b) + u * u * (d - c));
}

bool Motion::init(std::istream& input) {
    const auto knot = [](int i) { return knots[(i + segments) % segments]; };
    for (int i = 0; i < segments; ++i) {
        // Uniform Catmull-Rom tangents are half the chord between neighbours.
        route[i] = {knot(i), knot(i) + (knot(i + 1) - knot(i - 1)) / 6.f,
                    knot(i + 1) - (knot(i + 2) - knot(i)) / 6.f, knot(i + 1)};
        V previous = route[i].a;
        for (int j = 1; j <= samples; ++j) {
            const V p = route[i].point(float(j) / samples);
            const int index = i * samples + j;
            distance[index] = distance[index - 1] + glm::length(p - previous);
            previous = p;
        }
    }
    bool valid = true;
    float last = -1;
    for (auto& key : stops) {
        if (!(input >> key.x >> key.y) || !std::isfinite(key.x) || !std::isfinite(key.y) || key.x - last < 1 ||
            key.y < 8 || key.y > 29)
            valid = false;
        last = key.x;
    }
    if (!valid || stops.front().x != 0 || stops.front().y != stops.back().y) {
        stops = {{{0, 8}, {1, 8}, {2, 8}, {3, 8}, {4, 8}}};
        return false;
    }
    return true;
}

void Motion::fly(double seconds) {
    const float d = float(std::fmod(seconds * speed, distance.back()));
    const int k = int(std::lower_bound(distance.begin() + 1, distance.end(), d) - distance.begin()) - 1;
    const float u = (k % samples + (d - distance[k]) / (distance[k + 1] - distance[k])) / samples;
    const Cubic& arc = route[k / samples];
    courier = arc.point(u);
    direction = glm::normalize(arc.tangent(u));
}

void Motion::emit(Drop& drop) {
    const auto uniform = [&](float a, float b) { return std::uniform_real_distribution<float>(a, b)(random); };
    const float angle = std::uniform_int_distribution<int>(0, 7)(random) * tau / 8;
    const float tilt = uniform(.12f, .17f), azimuth = angle + uniform(-.09f, .09f);
    const V radial{std::cos(angle), 0, std::sin(angle)};
    const V velocity{std::sin(tilt) * std::cos(azimuth), std::cos(tilt), std::sin(tilt) * std::sin(azimuth)};
    drop = {radial * 1.22f + V{0, .64f, 0}, uniform(6.1f, 7.2f) * velocity, 0, uniform(1.38f, 1.5f)};
}

void Motion::spray(float dt) {
    remainder += dt;
    while (remainder >= step) {
        remainder -= step;
        for (Drop& d : drops) {
            d.p += d.velocity * float(step);
            d.velocity += acceleration * float(step);
            d.age += float(step);
            if (d.age >= d.life || d.p.y < .55f) emit(d);
        }
    }
}

void Motion::reset() {
    random.seed(7);
    remainder = 0;
    for (Drop& d : drops) {
        emit(d);
        d.age = std::uniform_real_distribution<float>(0, d.life)(random);
    }
    spray(2);
    opening = open = true;
    shutter = from = openDegrees;
    elapsed = 0;
    update({});
}

void Motion::update(const citylab::Frame& frame) {
    fly(frame.time);
    spray(frame.dt);
    const float stroke = tau * float(std::fmod(frame.time, strokeSeconds)) / strokeSeconds;
    yaw = 12 + bodySweep * std::sin(tau * std::fmod(frame.time, turnSeconds) / turnSeconds);
    wing = 18 + shoulderSweep * std::sin(stroke);
    tip = 8 + wristSweep * std::sin(stroke - lagRadians);
    for (int i = 0; i < 4; ++i)
        sway[i] = bannerSweep * std::sin(tau * std::fmod(frame.time, bannerPeriod) / bannerPeriod + i * phaseRadians);

    if (opening != open) {
        opening = open;
        from = shutter;
        elapsed = 0;
    }
    elapsed += frame.dt;
    shutter = glm::mix(from, opening ? openDegrees : 0.f, smooth(elapsed / shutterSeconds));
    const float t = float(std::fmod(frame.time, stops.back().x));
    for (unsigned i = 1; i < stops.size(); ++i) {
        if (t > stops[i].x) continue;
        const auto a = stops[i - 1], b = stops[i];
        lift = glm::mix(a.y, b.y, smooth((t - a.x) / (b.x - a.x)));
        break;
    }
}

void Motion::drawRoute() const {
    glPushAttrib(GL_ENABLE_BIT | GL_LINE_BIT | GL_POINT_BIT | GL_CURRENT_BIT);
    glDisable(GL_LIGHTING);
    glLineWidth(2);
    glColor3f(.08f, 1, .91f);
    glBegin(GL_LINE_STRIP);
    for (const Cubic& arc : route)
        for (int i = 0; i <= samples; ++i) {
            const V p = arc.point(float(i) / samples);
            glVertex3fv(&p.x);
        }
    glEnd();
    glColor3f(1, .39f, .08f);
    glPointSize(8);
    for (auto mode : {GL_LINE_STRIP, GL_POINTS}) {
        glBegin(mode);
        for (const Cubic& arc : route)
            for (const V& p : {arc.a, arc.b, arc.c, arc.d}) glVertex3fv(&p.x);
        glEnd();
    }
    marker(route.front().point(.5f), .36f);
    glPopAttrib();
}
}  // namespace team07
