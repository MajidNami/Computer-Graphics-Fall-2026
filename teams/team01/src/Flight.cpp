#include "Flight.h"
#include <algorithm>
#include <cmath>
#include <fstream>

namespace team01 {
namespace {
constexpr float showSeconds = 24.f;
constexpr float ventOpenDegrees = 58.f;
constexpr float openingSeconds = 6.f;
constexpr float carrierMetresPerSecond = 2.4f;
constexpr float railHeight = 8.0f;
}  // namespace
float eased(float u) {
    u = std::clamp(u, 0.0f, 1.0f);
    return u * u * (3 - 2 * u);
}
glm::vec3 Cubic::point(float t) const {
    auto ab = glm::mix(a, b, t), bc = glm::mix(b, c, t), cd = glm::mix(c, d, t);
    return glm::mix(glm::mix(ab, bc, t), glm::mix(bc, cd, t), t);
}
glm::vec3 Cubic::tangent(float t) const {
    return 3.f * ((1 - t) * (1 - t) * (b - a) + 2 * t * (1 - t) * (c - b) + t * t * (d - c));
}
void Flight::init(citylab::Context& ctx, const PlotLayout& p) {
    // Suspended service track along the rear boundary, behind both domes.
    const float z = -p.halfDepth + 4.0f;
    const std::array<glm::vec3, 6> stations{
        {{-23, railHeight, z}, {-14, railHeight, z - 1}, {14, railHeight, z - 1}, {23, railHeight, z}, {14, railHeight, z + 1}, {-14, railHeight, z + 1}}};
    lengths = {0};
    for (int i = 0; i < 6; ++i) {
        auto a = stations[i], d = stations[(i + 1) % 6];
        curves[i] = {a, a + (d - stations[(i + 5) % 6]) / 6.f, d - (stations[(i + 2) % 6] - a) / 6.f, d};
        auto last = a;
        for (int j = 1; j <= 64; ++j) {
            auto next = curves[i].point(j / 64.f);
            lengths.push_back(lengths.back() + glm::length(next - last));
            last = next;
        }
    }
    std::ifstream file(ctx.assetPath("assets/projector-tilt.txt"));
    keys.clear();
    float t, v;
    while (file >> t >> v) {
        if (!keys.empty() && t <= keys.back().x) break;
        keys.push_back({t, v});
    }
    if (keys.size() < 4 || keys.front().x != 0 || keys.back().x != 24) keys = {{0, 12}, {4, 44}, {15, 44}, {24, 12}};
    reset();
}
Dust Flight::spawn() {
    std::uniform_real_distribution<float> unit(0, 1);
    float az = 6.283185f * unit(rng), speed = .34f + .38f * unit(rng);
    return {{0, 0, 0}, {speed, .18f + .3f * unit(rng), .11f * std::cos(az)}, 0, .55f + .65f * unit(rng)};
}
static void advance(Dust& p, float dt) {
    const glm::vec3 acceleration{.16f, -.58f, 0};  // air jet and gravity
    p.position += p.velocity * dt;
    p.velocity += acceleration * dt;
    p.age += dt;
}
void Flight::reset() {
    time = shutter = from = elapsed = distance = 0;
    target = ventOpenDegrees;  // Begin the first observing pass on arrival.
    guides = false;
    rng.seed(1701);
    for (size_t i = 0; i < dust.size(); ++i) {
        dust[i] = spawn();
        advance(dust[i], dust[i].life * i / dust.size());
    }
}
void Flight::toggle() {
    from = shutter;
    target = target == 0 ? ventOpenDegrees : 0.f;
    elapsed = 0;
}
void Flight::update(float dt) {
    time = std::fmod(time + dt, showSeconds);
    elapsed += dt;
    shutter = glm::mix(from, target, eased(elapsed / openingSeconds));
    distance = std::fmod(distance + carrierMetresPerSecond * dt, lengths.back());
    for (auto& p : dust) {
        float left = dt;
        while (left >= p.life - p.age) {
            left -= p.life - p.age;
            p = spawn();
        }
        advance(p, left);
    }
}
float Flight::parameter() const {
    auto it = std::upper_bound(lengths.begin(), lengths.end(), distance);
    auto i = static_cast<size_t>(it - lengths.begin() - 1);
    return (i + (distance - lengths[i]) / (lengths[i + 1] - lengths[i])) / 64.f;
}
float Flight::tilt() const {
    for (size_t i = 1; i < keys.size(); ++i) {
        auto a = keys[i - 1], b = keys[i];
        if (time <= b.x) return glm::mix(a.y, b.y, eased((time - a.x) / (b.x - a.x)));
    }
    return keys.back().y;
}
}  // namespace team01
