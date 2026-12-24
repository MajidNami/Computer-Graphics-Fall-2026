#include "Fountain.h"
#include "Geometry.h"

#include <algorithm>
#include <cmath>

namespace team21 {
namespace {
constexpr float tau = 6.28318531f;
constexpr float gravity = 9.81f;
constexpr float drag = 0.12f;
constexpr float rippleLife = 0.64f;
}

float Fountain::launchSpeed(int jet, float launchTime) const {
    constexpr float period = 4;  // seconds
    constexpr float centerSpeed = 8.25f, centerPulse = 0.32f;  // m/s
    constexpr float outerSpeed = 4.9f, outerPulse = 1.1f;      // m/s
    const float pulse = std::sin(tau * launchTime / period + pattern * jet * tau / 8);
    return jet == 0 ? centerSpeed + centerPulse * pulse : outerSpeed + outerPulse * pulse;
}

// A continuous core connects each nozzle to its spray. Older sections
// retain the launch speed from earlier in the four-second pump cycle.
void Fountain::shapeStreams(glm::vec3 acceleration) {
    for (int jet = 0; jet < static_cast<int>(streams.size()); ++jet) {
        const float angle = (jet - 1) * tau / 8;
        const glm::vec3 radial{std::cos(angle), 0, std::sin(angle)};
        const auto start = jet == 0 ? glm::vec3{0, nozzleHeight, 0} :
                                      2.58f * radial + glm::vec3{0, waterLevel + 0.052f, 0};
        auto& stream = streams[jet];
        for (int j = 0; j < static_cast<int>(stream.size()); ++j) {
            const float age = j * (jet == 0 ? 0.70f : 1.25f) / (stream.size() - 1);
            const float speed = launchSpeed(jet, time - age);
            glm::vec3 velocity = jet == 0 ? glm::vec3{0} : -1.24f * radial;
            velocity.y = speed;
            // Closed form of dv/dt = acceleration - drag * v.
            const float travel = (1 - std::exp(-drag * age)) / drag;
            stream[j] = start + travel * velocity + ((age - travel) / drag) * acceleration;
            if (stream[j].y < waterLevel) {
                const auto& prev = stream[j - 1];
                const float t = (prev.y - waterLevel) / (prev.y - stream[j].y);
                stream[j] = prev + t * (stream[j] - prev);
                std::fill(stream.begin() + j + 1, stream.end(), stream[j]);
                break;
            }
        }
    }
}

void Fountain::emit(Drop& drop, int jet) {
    auto random = [&](float low, float high) {
        return std::uniform_real_distribution<float>(low, high)(generator);
    };
    const bool central = jet == 0;
    const float angle = central ? random(0, tau) : (jet - 1) * tau / 8;
    const glm::vec3 radial{std::cos(angle), 0, std::sin(angle)};
    const float vertical = launchSpeed(jet, time);
    drop.position = central ? glm::vec3{0, nozzleHeight, 0} : radial * 2.58f;
    if (!central) drop.position.y = waterLevel + 0.052f;
    drop.velocity = radial * (central ? random(0.82f, 1.22f) : random(-1.32f, -1.16f));
    drop.velocity += glm::vec3{random(-0.09f, 0.09f), vertical + random(-0.16f, 0.16f),
                               random(-0.09f, 0.09f)};
    drop.age = 0;
    drop.lifetime = central ? random(1.55f, 2.05f) : random(1.08f, 1.48f);
}

void Fountain::reset() {
    generator.seed(21);
    alternating = false;
    pattern = 0;
    nextRipple = 0;
    ripples.fill(Ripple{});
    time = -2;
    // Stagger the emitters so all nine streams are established on the first frame.
    for (int i = 0; i < static_cast<int>(drops.size()); ++i) {
        drops[i] = {};
        drops[i].age = i < 96 ? -1.65f * i / 96 : -1.02f * (i - 96) / 192;
    }
    update(2, 1);
}

void Fountain::update(float dt, float wind) {
    constexpr float maxStep = 1.0f / 120;
    const glm::vec3 acceleration{0.23f * wind, -gravity, 0.07f * wind};
    while (dt > 0) {
        const float step = std::min(dt, maxStep);
        dt -= step;
        time += step;
        pattern = std::clamp(pattern + (alternating ? step : -step), 0.0f, 1.0f);
        for (auto& ring : ripples) ring.age += step;
        for (int i = 0; i < static_cast<int>(drops.size()); ++i) {
            auto& drop = drops[i];
            drop.age += step;
            if (drop.age < 0) continue;
            // Semi-implicit Euler, velocity first as in Lecture 17.
            drop.velocity += (acceleration - drag * drop.velocity) * step;
            drop.position += drop.velocity * step;
            const bool landed = drop.position.y <= waterLevel;
            if (landed && drop.lifetime > 0 && i % 9 == 0) {
                auto& ring = ripples[nextRipple++ % ripples.size()];
                ring.center = drop.position;
                ring.center.y = waterLevel + 0.014f;
                ring.age = 0;
            }
            if (landed || drop.age >= drop.lifetime) {
                emit(drop, i < 96 ? 0 : 1 + i % 8);
            }
        }
    }
    shapeStreams(acceleration);
}

void Fountain::draw(bool night, bool distant) const {
    glPushMatrix();
    glTranslatef(fountainX, 0, fountainZ);
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
    glDisable(GL_LIGHTING);
    const float brightness = night ? 0.85f : 1;
    glBegin(GL_QUADS);
    for (std::size_t jet = 0; jet < streams.size(); ++jet) {
        const auto& stream = streams[jet];
        for (std::size_t j = 1; j < stream.size(); ++j) {
            const auto& a = stream[j - 1];
            const auto& b = stream[j];
            if (a == b) break;
            const float width = jet == 0 ? 0.084f : 0.027f;
            for (const auto& edge : {glm::vec3{width, 0, 0}, glm::vec3{0, 0, width}}) {
                glColor3f(0.22f * brightness, 0.69f * brightness, 0.86f * brightness);
                glVertex3f(a.x - edge.x, a.y, a.z - edge.z);
                glVertex3f(b.x - edge.x, b.y, b.z - edge.z);
                glColor3f(0.81f * brightness, 0.98f * brightness, brightness);
                glVertex3f(b.x + edge.x, b.y, b.z + edge.z);
                glVertex3f(a.x + edge.x, a.y, a.z + edge.z);
            }
        }
    }
    glEnd();
    // At a distance the droplets are subpixel. Batch them as short streaks.
    glBegin(distant ? GL_LINES : GL_TRIANGLES);
    for (const auto& drop : drops) {
        const float age = drop.age / drop.lifetime;
        const auto& p = drop.position;
        const glm::vec3 tail = p - 0.031f * drop.velocity;
        const float radius = 0.034f - 0.017f * age;
        glColor3f(brightness * (0.46f + 0.39f * age), brightness * 0.88f, brightness);
        if (distant) {
            glVertex3fv(&p.x);
            glVertex3fv(&tail.x);
            continue;
        }
        for (const auto& axis : {glm::vec3{radius, 0, 0}, glm::vec3{0, 0, radius}}) {
            const auto left = p - axis;
            const auto right = p + axis;
            glVertex3fv(&left.x);
            glVertex3fv(&right.x);
            glVertex3fv(&tail.x);
        }
    }
    glEnd();
    for (const auto& ring : ripples) {
        if (distant || ring.age >= rippleLife) continue;
        const float u = ring.age / rippleLife;
        const float radius = 0.04f + 0.21f * u;
        glColor3f(0.75f - 0.4f * u, 0.93f - 0.36f * u, 1 - 0.4f * u);
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < 12; ++i) {
            const float angle = tau * i / 12;
            glVertex3f(ring.center.x + radius * std::cos(angle), ring.center.y,
                       ring.center.z + radius * std::sin(angle));
        }
        glEnd();
    }
    glPopAttrib();
    glPopMatrix();
}

}  // namespace team21
