#include "Flight.h"
#include "Geometry.h"
#include "Motion.h"

#include <algorithm>
#include <cmath>

namespace team21 {
namespace {
constexpr int subdivisions = 64;
constexpr float speed = 7.5f;  // metres per second
constexpr float tau = 6.28318531f;

// The local +z axis points from tail to beak.
void pigeonBody() {
    constexpr Color slate{0.19f, 0.24f, 0.30f};
    constexpr Color silver{0.69f, 0.74f, 0.76f};
    const auto oval = [](float y, float z, glm::vec3 scale, Color finish) {
        glPushMatrix();
        glTranslatef(0, y, z);
        glScalef(scale.x, scale.y, scale.z);
        color(finish);
        citylab::shapes::sphere(1, 6, 4);
        glPopMatrix();
    };
    oval(0, 0, {0.092f, 0.091f, 0.205f}, silver);
    oval(0.076f, 0.155f, {0.066f, 0.076f, 0.078f}, slate);
    color({0.83f, 0.54f, 0.20f});
    glBegin(GL_TRIANGLES);
    glNormal3f(0, 1, 0);
    glVertex3f(-0.03f, 0.08f, 0.21f);
    glVertex3f(0.03f, 0.08f, 0.21f);
    glVertex3f(0, 0.069f, 0.281f);
    glEnd();
    color(slate);
    glBegin(GL_QUADS);
    glVertex3f(-0.046f, 0, -0.11f);
    glVertex3f(0.046f, 0, -0.11f);
    glVertex3f(0.105f, 0.019f, -0.32f);
    glVertex3f(-0.105f, 0.019f, -0.32f);
    glEnd();
}

void wing(float side, float shoulder, float wrist) {
    glPushMatrix();
    glTranslatef(side * 0.055f, 0.035f, 0);
    glRotatef(side * shoulder, 0, 0, 1);
    color({0.57f, 0.64f, 0.71f});
    glNormal3f(0, 1, 0);
    glBegin(GL_QUADS);
    glVertex3f(0, 0, 0.107f);
    glVertex3f(side * 0.185f, 0, 0.12f);
    glVertex3f(side * 0.185f, 0, -0.09f);
    glVertex3f(0, 0, -0.13f);
    glEnd();

    // Wrist and feathers inherit the shoulder's rotation.
    glTranslatef(side * 0.185f, 0, 0);
    glRotatef(side * wrist, 0, 0, 1);
    glBegin(GL_QUADS);
    for (int i = 0; i < 5; ++i) {
        const float z = 0.12f - 0.042f * i;
        const float tip = side * (0.23f - 0.024f * i);
        color(i < 2 ? Color{0.33f, 0.39f, 0.46f} : Color{0.22f, 0.26f, 0.32f});
        glVertex3f(0, 0, z);
        glVertex3f(tip, 0, z - 0.11f);
        glVertex3f(tip - side * 0.01f, 0, z - 0.15f);
        glVertex3f(0, 0, z - 0.042f);
    }
    glEnd();
    glPopMatrix();
}
}  // namespace

glm::vec3 Flight::Segment::point(float u) const {
    const float v = 1 - u;
    return v*v*v*a + 3*v*v*u*b + 3*v*u*u*c + u*u*u*d;
}

glm::vec3 Flight::Segment::tangent(float u) const {
    const float v = 1 - u;
    return 3*v*v*(b-a) + 6*v*u*(c-b) + 3*u*u*(d-c);
}

void Flight::init() {
    constexpr glm::vec3 knots[] = {
        {0, 5, 37}, {-10, 11, 32}, {-16, 12, 19}, {-11.5f, 7, 11},
        {-6, 15, 3}, {0, 21, -2}, {12, 16, 4}, {18, 12, 17}, {11, 11, 32}
    };
    constexpr int count = std::size(knots);
    samples.push_back({0, knots[0]});
    for (int i = 0; i < count; ++i) {
        const auto& a = knots[i];
        const auto& d = knots[(i + 1) % count];
        // Uniform Catmull-Rom tangents become cubic Bezier handles.
        const auto b = a + (d - knots[(i + count - 1) % count]) / 6.0f;
        const auto c = d - (knots[(i + 2) % count] - a) / 6.0f;
        route.push_back({a, b, c, d});
        for (int j = 1; j <= subdivisions; ++j) {
            const auto p = route.back().point(static_cast<float>(j) / subdivisions);
            const auto& last = samples.back();
            samples.push_back({last.distance + glm::length(p - last.point), p});
        }
    }
    reset();
}

void Flight::reset() {
    time = distance = 0;
    guide = false;
    update(0);
}

void Flight::update(float dt) {
    constexpr float wingBeatsHz = 3.6f, birdOffsetRad = 1.9f, wristLagRad = 1.1f;
    constexpr float shoulderSwingDeg = 36, wristSwingDeg = 25, restDeg = 8;
    constexpr float bankCenterDeg = 17, bankSwingDeg = 9;
    const float length = samples.back().distance;
    time += dt;
    distance = std::fmod(distance + speed * dt, length);
    for (int i = 0; i < static_cast<int>(flock.size()); ++i) {
        const float travel = std::fmod(distance + length - i * 2.4f, length);
        const auto next = std::upper_bound(samples.begin(), samples.end(), travel,
            [](float s, const Sample& sample) { return s < sample.distance; });
        const auto prev = next - 1;
        const int index = static_cast<int>(prev - samples.begin());
        const float fraction = (travel - prev->distance) / (next->distance - prev->distance);
        const float u = (index % subdivisions + fraction) / subdivisions;
        const auto& segment = route[index / subdivisions];
        const auto forward = glm::normalize(segment.tangent(u));
        auto& bird = flock[i];
        bird.position = segment.point(u);
        bird.yaw = glm::degrees(std::atan2(forward.x, forward.z));
        bird.pitch = -glm::degrees(std::asin(forward.y));
        const float cycle = tau * travel / length;
        bird.bank = bankCenterDeg + bankSwingDeg * std::cos(3 * cycle);
        const float beat = tau * wingBeatsHz * time + i * birdOffsetRad;
        const float flap = ease(std::clamp((std::sin(2 * cycle + i) + 0.65f) / 0.8f, 0.0f, 1.0f));
        bird.shoulder = restDeg + flap * shoulderSwingDeg * std::sin(beat);
        bird.wrist = -restDeg + flap * wristSwingDeg * std::sin(beat - wristLagRad);
    }
}

void Flight::drawGuide() const {
    glPushAttrib(GL_ENABLE_BIT | GL_POINT_BIT | GL_CURRENT_BIT);
    glDisable(GL_LIGHTING);
    color({0.05f, 0.95f, 1});
    glBegin(GL_LINE_STRIP);
    for (const auto& sample : samples) glVertex3fv(&sample.point.x);
    glEnd();
    color({1, 0.56f, 0.09f});
    glPointSize(7);
    for (GLenum mode : {GL_LINE_STRIP, GL_POINTS}) {
        glBegin(mode);
        for (const auto& segment : route) {
            glVertex3fv(&segment.a.x);
            glVertex3fv(&segment.b.x);
            glVertex3fv(&segment.c.x);
        }
        glVertex3fv(&route.front().a.x);
        glEnd();
    }
    const auto midpoint = route.front().point(0.5f);
    glPushMatrix();
    glTranslatef(midpoint.x, midpoint.y, midpoint.z);
    color({1, 0.1f, 0.2f});
    citylab::shapes::sphere(0.19f, 8, 5);
    glPopMatrix();
    glPopAttrib();
}

void Flight::draw() const {
    if (guide) drawGuide();
    for (const auto& bird : flock) {
        glPushMatrix();
        glTranslatef(bird.position.x, bird.position.y, bird.position.z);
        glRotatef(bird.yaw, 0, 1, 0);
        glRotatef(bird.pitch, 1, 0, 0);
        glRotatef(bird.bank, 0, 0, 1);
        pigeonBody();
        wing(-1, bird.shoulder, bird.wrist);
        wing(1, bird.shoulder, bird.wrist);
        glPopMatrix();
    }
}

}  // namespace team21
