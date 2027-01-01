#pragma once

#include <glm/glm.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <random>
#include <string>
#include <vector>

namespace team28 {

constexpr float Pi = 3.14159265358979323846f;
constexpr float TrackSpeed = 5.0f; // metres per second
constexpr float WheelRadius = 0.36f;
constexpr float VehicleScale = 0.60f;
constexpr float TrackHeight = 0.15f; // mathematical centerline, above the road surface
constexpr float TrackSurface = 0.045f;
constexpr float DoorHingeX = 0.85f;
constexpr float DoorHingeZ = 1.04f;
constexpr float DoorHingeY = 0.45f;
constexpr float DoorHalfLength = 0.85f;
constexpr float DoorHalfHeight = 0.29f;
constexpr float DoorHalfThickness = 0.05f;
constexpr float DoorSeconds = 1.6f;
constexpr float DoorClosed = 5.0f;
constexpr float DoorOpen = 72.0f;
constexpr float LiftPeriod = 6.0f;
constexpr float ArmPeriod = 8.0f;
constexpr float ElbowCenter = -50.0f;
constexpr float ElbowAmplitude = 26.0f;
constexpr float SparkMinLife = 0.35f;
constexpr float SparkMaxLife = 0.50f;
constexpr float SparkMinSpeed = 3.5f;
constexpr float SparkMaxSpeed = 5.0f;
constexpr glm::vec3 WeldOrigin{-10.5f, 1.65f, -3.0f};
constexpr glm::vec3 SparkAcceleration{0.8f, -9.81f, 0.35f};

inline float ease(float u) {
    u = std::clamp(u, 0.0f, 1.0f);
    return u * u * (3.0f - 2.0f * u);
}

inline float interpolate(float a, float b, float u) { return a + (b - a) * ease(u); }

// Reversing a transition starts from its current value, never an old endpoint.
struct DoorMotion {
    float angle = DoorClosed;
    float from = DoorClosed;
    float target = DoorClosed;
    float elapsed = DoorSeconds;

    void toggle() {
        from = angle;
        target = target == DoorOpen ? DoorClosed : DoorOpen;
        elapsed = 0.0f;
    }

    void update(float dt) {
        elapsed = std::min(DoorSeconds, elapsed + dt);
        angle = interpolate(from, target, elapsed / DoorSeconds);
    }
};

struct Cubic {
    glm::vec3 p0, p1, p2, p3;

    glm::vec3 point(float t) const {
        const float u = 1.0f - t;
        return u*u*u*p0 + 3.0f*u*u*t*p1 + 3.0f*u*t*t*p2 + t*t*t*p3;
    }

    glm::vec3 tangent(float t) const {
        const float u = 1.0f - t;
        return 3.0f*u*u*(p1-p0) + 6.0f*u*t*(p2-p1) + 3.0f*t*t*(p3-p2);
    }
};

// The closed inspection track is authored with eight Catmull–Rom waypoints.
// Convert once to cubic Bezier segments; render the curve and sample its length.
class InspectionTrack {
public:
    static constexpr int Count = 8;
    static constexpr int Samples = 128;
    std::array<Cubic, Count> segments{};

    void build() {
        constexpr std::array<glm::vec3, Count> points{{
            {23,TrackHeight,26}, {31,TrackHeight,26}, {36,TrackHeight,31}, {36,TrackHeight,39},
            {31,TrackHeight,44}, {23,TrackHeight,44}, {19,TrackHeight,39}, {19,TrackHeight,31}
        }};
        for (int i = 0; i < Count; ++i) {
            const auto& a = points[(i + Count - 1) % Count];
            const auto& b = points[i];
            const auto& c = points[(i + 1) % Count];
            const auto& d = points[(i + 2) % Count];
            segments[i] = {b, b + (c-a)/6.0f, c - (d-b)/6.0f, c};
        }
        lengths_[0] = 0.0f;
        auto previous = segments[0].p0;
        for (int i = 1; i <= Count * Samples; ++i) {
            const auto current = pointAt(static_cast<float>(i) / Samples);
            lengths_[i] = lengths_[i-1] + glm::length(current - previous);
            previous = current;
        }
    }

    float length() const { return lengths_.back(); }
    float barrierDistance() const { return lengths_[Samples]; }

    float parameterAt(float distance) const {
        distance = std::fmod(distance, length());
        if (distance < 0.0f) distance += length();
        const auto it = std::upper_bound(lengths_.begin(), lengths_.end(), distance);
        const int hi = static_cast<int>(it - lengths_.begin());
        const float fraction = (distance - lengths_[hi-1]) / (lengths_[hi] - lengths_[hi-1]);
        return (hi - 1 + fraction) / Samples;
    }

    glm::vec3 pointAt(float parameter) const {
        const int i = std::min(static_cast<int>(parameter), Count - 1);
        return segments[i].point(parameter - i);
    }

    glm::vec3 tangentAt(float parameter) const {
        const int i = std::min(static_cast<int>(parameter), Count - 1);
        return segments[i].tangent(parameter - i);
    }

private:
    std::array<float, Count * Samples + 1> lengths_{};
};

struct ArmKey { float seconds, shoulder; };

class ArmCycle {
public:
    bool load(const std::string& path) {
        std::ifstream input(path);
        std::vector<ArmKey> candidate;
        ArmKey key{};
        while (input >> key.seconds) {
            if (!(input >> key.shoulder)) return false;
            if (!std::isfinite(key.seconds) || !std::isfinite(key.shoulder) ||
                key.shoulder < -60.0f || key.shoulder > -12.0f ||
                (!candidate.empty() && key.seconds <= candidate.back().seconds)) return false;
            candidate.push_back(key);
        }
        if (!input.eof() || candidate.size() < 4 || candidate.front().seconds != 0.0f ||
            candidate.back().seconds != ArmPeriod || candidate.front().shoulder != candidate.back().shoulder) return false;
        keys_ = candidate;
        return true;
    }

    float shoulderAt(float seconds) const {
        const float t = std::fmod(seconds, ArmPeriod);
        for (std::size_t i = 1; i < keys_.size(); ++i) {
            if (t <= keys_[i].seconds) {
                const auto& a = keys_[i-1];
                const auto& b = keys_[i];
                return interpolate(a.shoulder, b.shoulder, (t-a.seconds)/(b.seconds-a.seconds));
            }
        }
        return keys_.front().shoulder;
    }

private:
    std::vector<ArmKey> keys_{{0,-18},{2,-55},{4,-28},{6,-46},{8,-18}};
};

struct Spark {
    glm::vec3 position{}, velocity{};
    float age = 0.0f, life = 1.0f;

    void step(float dt) {
        position += velocity * dt; // explicit Euler: use the old velocity
        velocity += SparkAcceleration * dt;
        age += dt;
    }
};

class WeldingSparks {
public:
    static constexpr int Count = 160;
    std::array<Spark, Count> particles{};

    void reset() {
        random_.seed(2802);
        for (auto& spark : particles) {
            emit(spark);
            // Stagger births so the emitter is already continuous at time zero.
            float age = sample(0.0f, spark.life * 0.98f);
            while (age > 0.0f) {
                const float dt = std::min(age, 0.02f);
                spark.step(dt);
                age -= dt;
            }
        }
    }

    void update(float dt) {
        for (auto& spark : particles) {
            float remaining = dt;
            while (remaining > 0.0f) {
                const float untilDeath = spark.life - spark.age;
                const float step = std::min(remaining, untilDeath);
                spark.step(step);
                remaining -= step;
                if (step >= untilDeath || spark.age >= spark.life) emit(spark);
            }
        }
    }

private:
    std::mt19937 random_{2802};

    float sample(float lo, float hi) { return std::uniform_real_distribution<float>(lo, hi)(random_); }

    void emit(Spark& spark) {
        // The seam faces +Z; send sparks away from the torch behind it.
        const float phi = sample(0.0f, Pi);
        const float elevation = sample(55.0f, 75.0f) * Pi / 180.0f;
        const float speed = sample(SparkMinSpeed, SparkMaxSpeed);
        spark = {WeldOrigin, speed * glm::vec3{std::cos(phi)*std::cos(elevation),
                   std::sin(elevation), std::sin(phi)*std::cos(elevation)}, 0.0f, sample(SparkMinLife, SparkMaxLife)};
    }
};

inline float shutterOpening(float time) {
    constexpr float StrokeSeconds = 2.5f;
    constexpr float CycleSeconds = 10.0f;
    const float t = std::fmod(time, CycleSeconds);
    if (t < StrokeSeconds) return ease(t / StrokeSeconds);
    if (t < 5.0f) return 1.0f;
    if (t < 5.0f + StrokeSeconds) return 1.0f - ease((t-5.0f)/StrokeSeconds);
    return 0.0f;
}

inline float liftHeight(float time, int lift) {
    return 0.75f + 0.55f * std::sin(2.0f * Pi * time / LiftPeriod + lift * Pi/2.0f);
}

inline float barrierAngle(const InspectionTrack& track, float distance) {
    // Signed metres relative to the crossing, wrapped around the closed loop.
    const float length = track.length();
    const float offset = std::fmod(distance - track.barrierDistance() + 1.5f*length, length) - 0.5f*length;
    // Begin opening 9 m before arrival; stay upright while the car passes.
    return 90.0f * ease((offset+9.0f)/5.0f) * ease((8.0f-offset)/5.0f);
}

} // namespace team28
