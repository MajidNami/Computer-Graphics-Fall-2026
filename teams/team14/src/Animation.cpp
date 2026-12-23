#include "Animation.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>

namespace team14 {

float smoothstep(float u) {
    const float t = std::clamp(u, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

float smoothstepDeriv(float u) {
    const float t = std::clamp(u, 0.0f, 1.0f);
    return 6.0f * t * (1.0f - t);
}

float lerp(float a, float b, float t) {
    return a + (b - a) * t;
}

void EasedValue::reset(float value) {
    start = value;
    target = value;
    current = value;
    elapsed = 0.0f;
    duration = 1.0f;
    moving = false;
}

void EasedValue::setTarget(float newTarget, float durationSec) {
    if (std::abs(newTarget - target) < 1e-4f && moving) return;
    start = current;
    target = newTarget;
    elapsed = 0.0f;
    duration = std::max(durationSec, 0.05f);
    moving = std::abs(target - start) > 1e-4f;
    if (!moving) current = target;
}

void EasedValue::update(float dt) {
    if (!moving) return;
    elapsed += dt;
    const float u = std::clamp(elapsed / duration, 0.0f, 1.0f);
    current = lerp(start, target, smoothstep(u));
    if (u >= 1.0f) {
        current = target;
        moving = false;
    }
}

void KeyframeTrack::loadDefaults() {
    keys_ = {
        {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f},
        {0.8f, 16.0f, -0.18f, 0.10f, 12.0f, 0.80f, 1.12f},
        {1.2f, -6.0f, 0.85f, 0.55f, -15.0f, 1.18f, 0.91f},
        {1.8f, 2.0f, 1.85f, 1.35f, 25.0f, 1.04f, 0.98f},
        {2.5f, 0.0f, 0.15f, 2.20f, 145.0f, 1.16f, 0.92f},
        {3.2f, 0.0f, -3.40f, 2.65f, 175.0f, 1.24f, 0.88f},
        {4.5f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f},
    };
}

bool KeyframeTrack::loadFromFile(const std::string& path) {
    std::ifstream in(path);
    if (!in.is_open()) {
        loadDefaults();
        return false;
    }

    std::vector<DiveKeyframe> loaded;
    std::string line;
    while (std::getline(in, line)) {
        const auto first = line.find_first_not_of(" \t\r\n");
        if (first == std::string::npos || line[first] == '#') continue;
        std::istringstream iss(line);
        DiveKeyframe kf;
        if (iss >> kf.time >> kf.bendDeg >> kf.diverY >> kf.diverZ >> kf.diverPitchDeg >> kf.scaleY >> kf.scaleXZ) {
            loaded.push_back(kf);
        }
    }

    if (loaded.size() < 4) {
        loadDefaults();
        return false;
    }

    std::sort(loaded.begin(), loaded.end(), [](const DiveKeyframe& a, const DiveKeyframe& b) {
        return a.time < b.time;
    });
    keys_ = std::move(loaded);
    return true;
}

float KeyframeTrack::cycleDuration() const {
    if (keys_.size() < 2) return 1.0f;
    return std::max(keys_.back().time - keys_.front().time, 0.1f);
}

DiveKeyframe KeyframeTrack::evaluate(double timeSec) const {
    if (keys_.empty()) return {};
    if (keys_.size() == 1) return keys_.front();

    const float t0 = keys_.front().time;
    const float span = cycleDuration();
    const float t = t0 + static_cast<float>(std::fmod(std::max(0.0, timeSec), static_cast<double>(span)));

    for (size_t i = 0; i + 1 < keys_.size(); ++i) {
        const DiveKeyframe& a = keys_[i];
        const DiveKeyframe& b = keys_[i + 1];
        if (t <= b.time || i + 2 == keys_.size()) {
            const float dt = std::max(b.time - a.time, 1e-4f);
            const float s = smoothstep((t - a.time) / dt);
            return {
                t,
                lerp(a.bendDeg, b.bendDeg, s),
                lerp(a.diverY, b.diverY, s),
                lerp(a.diverZ, b.diverZ, s),
                lerp(a.diverPitchDeg, b.diverPitchDeg, s),
                lerp(a.scaleY, b.scaleY, s),
                lerp(a.scaleXZ, b.scaleXZ, s),
            };
        }
    }
    return keys_.back();
}

}  // namespace team14
