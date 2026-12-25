// Fountain spray. Each drop follows
//   a = g + k (w - v)          gravity plus drag towards the wind velocity w
//   p += v dt,  v += a dt      forward Euler, dt = frame.dt
// A drop dies in a bowl, on the ground or of old age, and is then reused,
// so the count never grows.
#include "Particles.h"

#include <algorithm>
#include <cmath>

#include "Motion.h"

namespace team09 {
namespace {

constexpr float kGravity = 9.81f;          // m/s^2, downwards
constexpr float kDrag = 0.5f;              // 1/s: how fast a drop takes on the wind's velocity
constexpr float kSpeedMin = 4.0f;          // m/s at the nozzle
constexpr float kSpeedMax = 5.2f;
constexpr float kConeMinDeg = 5.0f;        // angle from the vertical
constexpr float kConeMaxDeg = 22.0f;
constexpr float kLifeMin = 2.0f;           // s (most drops reach a bowl first)
constexpr float kLifeMax = 2.8f;
constexpr float kMeanLife = 1.5f;          // s, a typical flight, used for the emission rate
constexpr float kRate = Particles::kCount / kMeanLife;  // drops per second
constexpr float kMaxStep = 1.0f / 30.0f;   // longer frames are split into steps
constexpr float kWarmUpS = 2.5f;           // reset() runs the spray this long, so it starts full
constexpr unsigned kSeed = 9;

constexpr float kSizeYoung = 0.24f, kSizeOld = 0.10f;  // m: drops shrink as they age

// Bowls of the fountain (radius and water height, around the fountain axis).
struct Bowl { float radius, waterY; };
constexpr Bowl kBowls[] = {{1.05f, 4.42f}, {1.8f, 2.92f}, {3.5f, 0.92f}};

}  // namespace

void Particles::init(citylab::Context& ctx) {
    (void)ctx;
    reset();
}

void Particles::reset() {
    rng_.seed(kSeed);
    for (Drop& d : drops_) d = Drop{};
    toEmit_ = 0.0f;
    for (float t = 0.0f; t < kWarmUpS; t += kMaxStep) step(kMaxStep);
}

void Particles::update(const citylab::Frame& frame) {
    float left = frame.dt;
    while (left > 0.0f) {  // split long frames so Euler stays stable
        const float dt = std::min(left, kMaxStep);
        step(dt);
        left -= dt;
    }
}

void Particles::step(float dt) {
    const glm::vec3 g{0.0f, -kGravity, 0.0f};
    const glm::vec3 w = wind_ ? wind_->velocity() : glm::vec3(0.0f);
    for (Drop& d : drops_) {
        if (!d.alive) continue;
        const glm::vec3 a = g + kDrag * (w - d.v);
        d.p += d.v * dt;   // position first, with the old velocity (forward Euler)
        d.v += a * dt;
        d.age += dt;
        if (d.age >= d.life || landed(d)) d.alive = false;
    }
    toEmit_ += kRate * dt;
    for (Drop& d : drops_) {
        if (toEmit_ < 1.0f) break;
        if (d.alive) continue;
        emit(d);
        toEmit_ -= 1.0f;
    }
    toEmit_ = std::min(toEmit_, 1.0f);  // no backlog when every drop is busy
}

void Particles::emit(Drop& d) {
    std::uniform_real_distribution<float> speed(kSpeedMin, kSpeedMax);
    std::uniform_real_distribution<float> cone(glm::radians(kConeMinDeg), glm::radians(kConeMaxDeg));
    std::uniform_real_distribution<float> around(0.0f, kTwoPi);
    std::uniform_real_distribution<float> life(kLifeMin, kLifeMax);
    const float s = speed(rng_) * pressure_, tilt = cone(rng_), yaw = around(rng_);
    d.p = nozzle_;
    d.v = s * glm::vec3(std::sin(tilt) * std::cos(yaw), std::cos(tilt), std::sin(tilt) * std::sin(yaw));
    d.age = 0.0f;
    d.life = life(rng_);
    d.alive = true;
}

bool Particles::landed(const Drop& d) const {
    if (d.v.y > 0.0f) return false;  // still rising
    if (d.p.y < 0.0f) return true;   // missed the basin
    const float r = std::hypot(d.p.x - nozzle_.x, d.p.z - nozzle_.z);
    for (const Bowl& b : kBowls)
        if (r < b.radius && d.p.y < b.waterY) return true;
    return false;
}

int Particles::alive() const {
    return static_cast<int>(std::count_if(drops_.begin(), drops_.end(), [](const Drop& d) { return d.alive; }));
}

void Particles::draw(const citylab::Context& ctx) const {
    (void)ctx;
    // Each drop is a small square facing the camera (right and up axes taken
    // from the modelview matrix).
    GLfloat m[16];
    glGetFloatv(GL_MODELVIEW_MATRIX, m);
    const glm::vec3 right{m[0], m[4], m[8]}, up{m[1], m[5], m[9]};

    glPushAttrib(GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT | GL_CURRENT_BIT);
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glBegin(GL_QUADS);
    for (const Drop& d : drops_) {
        if (!d.alive) continue;
        const float u = std::clamp(d.age / d.life, 0.0f, 1.0f);   // 0 young .. 1 old
        const float half = 0.5f * (kSizeYoung + (kSizeOld - kSizeYoung) * u);
        glColor4f(0.92f - 0.45f * u, 0.97f - 0.22f * u, 1.0f, 0.95f - 0.45f * u);  // white-blue fading to clear blue
        const glm::vec3 r = right * half, t = up * half;
        const glm::vec3 c[4] = {d.p - r - t, d.p + r - t, d.p + r + t, d.p - r + t};
        for (const glm::vec3& v : c) glVertex3f(v.x, v.y, v.z);
    }
    glEnd();
    glPopAttrib();
}

void Particles::onKey(int key) { (void)key; }

}  // namespace team09
