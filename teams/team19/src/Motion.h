#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include <glm/glm.hpp>

namespace team19 {
using glm::vec3;

constexpr float kPi = 3.14159265f;
constexpr float kDegrees = 180.0f / kPi;

inline float ease(float u) {
    u = std::clamp(u, 0.0f, 1.0f);
    return u * u * (3 - 2 * u);
}

inline float wave(double time, float period, float phase = 0) {
    return std::sin(2 * kPi * static_cast<float>(std::fmod(time, period)) / period + phase);
}

struct Cubic {
    vec3 a, b, c, d;

    vec3 point(float u) const {
        const float v = 1 - u;
        return v*v*v*a + 3*v*v*u*b + 3*v*u*u*c + u*u*u*d;
    }

    vec3 tangent(float u) const {
        const float v = 1 - u;
        return 3.0f * (v*v*(b-a) + 2*u*v*(c-b) + u*u*(d-c));
    }
};

// Uniform, cyclic Catmull-Rom. A cubic Bezier's end derivatives are
// three times the respective handle vectors, hence the factor 1/6.
template<size_t N>
std::array<Cubic, N> flightRoute(const std::array<vec3, N>& knots) {
    std::array<Cubic, N> result{};
    for (size_t i = 0; i < N; ++i) {
        const vec3 p = knots[i], q = knots[(i+1)%N];
        result[i] = {p, p + (q - knots[(i+N-1)%N])/6.0f,
                     q - (knots[(i+2)%N] - p)/6.0f, q};
    }
    return result;
}

struct Pose {
    vec3 position;
    float yaw, pitch;
};

template<size_t N>
class Loop {
    static constexpr size_t kSamples = 128;
    std::array<float, N*kSamples+1> distances_{};

public:
    const std::array<Cubic, N> segments;

    explicit Loop(const std::array<Cubic, N>& curves) : segments(curves) {
        vec3 previous = segments.front().a;
        size_t index = 0;
        for (const auto& segment : segments) {
            for (size_t j = 1; j <= kSamples; ++j) {
                vec3 next = segment.point(float(j)/kSamples);
                distances_[index+1] = distances_[index] + glm::length(next-previous);
                ++index;
                previous = next;
            }
        }
    }

    float length() const { return distances_.back(); }

    // Invert the cumulative chord lengths, then evaluate the actual cubic.
    Pose atDistance(double metres) const {
        float s = static_cast<float>(std::fmod(metres, length()));
        if (s >= length()) s = 0;
        const auto end = std::upper_bound(distances_.begin(), distances_.end(), s);
        const size_t j = size_t(end - distances_.begin() - 1);
        const float fraction = (s-distances_[j]) / (distances_[j+1]-distances_[j]);
        const float u = (float(j % kSamples) + fraction) / kSamples;
        const Cubic& segment = segments[j / kSamples];
        const vec3 v = segment.tangent(u);
        return {segment.point(u), kDegrees * std::atan2(v.x, v.z),
                -kDegrees * std::atan2(v.y, std::hypot(v.x, v.z))};
    }
};

inline const Loop<6> kRoad({{
    {{-27.5f,0,19.5f}, {-24.5f,0,19.5f}, {-17.5f,0,19.5f}, {-14.5f,0,19.5f}},
    {{-14.5f,0,19.5f}, {-11.5f,0,19.5f}, {-9,0,22}, {-9,0,25}},
    {{-9,0,25}, {-9,0,28}, {-11.5f,0,30.5f}, {-14.5f,0,30.5f}},
    {{-14.5f,0,30.5f}, {-17.5f,0,30.5f}, {-24.5f,0,30.5f}, {-27.5f,0,30.5f}},
    {{-27.5f,0,30.5f}, {-30.5f,0,30.5f}, {-33,0,28}, {-33,0,25}},
    {{-33,0,25}, {-33,0,22}, {-30.5f,0,19.5f}, {-27.5f,0,19.5f}}
}});

inline const Loop<6> kFlight(flightRoute<6>({{
    {-24,18,8}, {-24,21,-22}, {0,23,-34}, {24,21,-22}, {24,18,8}, {0,15,20}
}}));

class DoorTrack {
    struct Key { float time, offset; };
    std::vector<Key> keys_;

public:
    bool load(const std::string& path) {
        std::ifstream input(path);
        std::vector<Key> keys;
        Key key{};
        while (input >> key.time >> key.offset) {
            if (key.offset < 0 || key.offset > 1.7f ||
                (!keys.empty() && key.time - keys.back().time < 1)) return false;
            keys.push_back(key);
        }
        if (!input.eof() || keys.size() < 4 || keys.front().time != 0 ||
            keys.front().offset != keys.back().offset) return false;
        keys_ = std::move(keys);
        return true;
    }

    float offset(double time) const {
        if (keys_.empty()) return 0;
        const float t = static_cast<float>(std::fmod(time, keys_.back().time));
        for (size_t i = 1; i < keys_.size(); ++i) {
            const Key a = keys_[i-1], b = keys_[i];
            if (t <= b.time) return a.offset + (b.offset-a.offset)*ease((t-a.time)/(b.time-a.time));
        }
        return keys_.front().offset;
    }
};

struct Barrier {
    static constexpr float kDuration = 2, kLift = 78;
    float angle = 0, start = 0, target = 0, elapsed = 0;

    void reverse() {
        start = angle;
        target = target == 0 ? kLift : 0;
        elapsed = 0;
    }

    void advance(float dt) {
        elapsed = std::min(kDuration, elapsed + dt);
        angle = start + (target-start) * ease(elapsed/kDuration);
    }
};

struct Drop {
    vec3 position{}, velocity{};
    float age = 0, life = 0;
};

class Fountain {
    static constexpr int kFrequency = 120;
    static constexpr float kStep = 1.0f/kFrequency;
    static constexpr float kDrag = 0.25f;
    static constexpr vec3 kGravity{0,-9.8f,0};
    std::mt19937 random_{19};
    double remainder_ = 0;

    float range(float lo, float hi) {
        return lo + (hi-lo) * (float(random_()) / float(random_.max()));
    }

    void emit(Drop& d) {
        const float azimuth = range(0, 2*kPi);
        const float radial = range(0.55f,1.52f);
        d = {{0,1.04f,0}, {radial*std::cos(azimuth),range(5,7.8f),radial*std::sin(azimuth)},
             0, range(1.15f,1.70f)};
    }

    void step() {
        for (Drop& d : drops) {
            // Explicit Euler: both increments use the pre-step velocity.
            const vec3 acceleration = kGravity - kDrag*d.velocity;
            d.position += kStep*d.velocity;
            d.velocity += kStep*acceleration;
            d.age += kStep;
            if (d.age >= d.life || d.position.y <= 0.5f) emit(d);
        }
    }

public:
    std::array<Drop,200> drops{};

    void reset() {
        random_.seed(19);
        remainder_ = 0;
        for (auto& d : drops) emit(d);
        // Pre-roll with staggered births to start with a full spray.
        for (size_t i = 0; i < drops.size(); ++i) {
            drops[i].age = drops[i].life * float(i)/drops.size();
        }
        for (int i = 0; i < 2*kFrequency; ++i) step();
    }

    void advance(float dt) {
        remainder_ += dt;
        while (remainder_ >= kStep) {
            step();
            remainder_ -= kStep;
        }
    }
};

struct Motion {
    static constexpr float kRoadSpeed = 5, kAirSpeed = 9, kRadius = 0.43f;
    static constexpr float kRotorRPM = 310, kTailRPM = 1550;
    static constexpr float kScanPeriod = 9, kTiltPeriod = 5, kSwingPeriod = 3.2f;
    static constexpr float kPanRange = 58, kTiltCenter = 22, kTiltRange = 19, kSignRange = 12;
    static constexpr float kTrigger = 10, kFullOpen = 3, kDoorTravel = 1.42f;
    Pose van{}, helicopter{};
    float wheel = 0, rotor = 0, tail = 0, pan = 0, tilt = 0;
    float entry = 0, emergency = 0;
    std::array<float,4> signs{};
    Barrier barrier;
    Fountain fountain;
    bool guides = false;

    void advance(double t, float dt, const DoorTrack& track) {
        const double travelled = t*kRoadSpeed;
        van = kRoad.atDistance(travelled);
        wheel = float(std::fmod(travelled/kRadius * kDegrees, 360.0));
        helicopter = kFlight.atDistance(t*kAirSpeed);
        rotor = float(std::fmod(t * 6 * kRotorRPM, 360.0));
        tail = float(std::fmod(t * 6 * kTailRPM, 360.0));
        pan = kPanRange * wave(t,kScanPeriod);
        tilt = kTiltCenter + kTiltRange * wave(t,kTiltPeriod);
        for (size_t i = 0; i < signs.size(); ++i)
            signs[i] = kSignRange * wave(t,kSwingPeriod,float(i)*kPi/2);
        entry = track.offset(t);
        // Prepare the ER doors before the vehicle reaches the crossing.
        const float distance = glm::length(van.position - vec3{-25.2f,0,19.5f});
        emergency = kDoorTravel * ease((kTrigger-distance)/(kTrigger-kFullOpen));
        barrier.advance(dt);
        fountain.advance(dt);
    }
};
}  // namespace team19
