#include "Keyframes.h"

#include <algorithm>
#include <fstream>
#include <sstream>

#include "Easing.h"

namespace team15 {
namespace {
constexpr float maxHoistMeters = 4.0f;
}

void CraneKeyframes::useDefaults() {
    // Same table as assets/crane_keyframes.txt.
    keys_ = {{0.0f, 0.5f, 0.0f, false},  {2.0f, 0.0f, 0.0f, false},  {5.0f, 0.0f, 2.4f, false},
             {6.0f, 0.0f, 2.4f, true},   {9.0f, 0.0f, 0.0f, true},   {13.0f, 1.0f, 0.0f, true},
             {16.0f, 1.0f, 2.4f, true},  {17.0f, 1.0f, 2.4f, false}, {20.0f, 1.0f, 0.0f, false},
             {24.0f, 0.5f, 0.0f, false}};
}

bool CraneKeyframes::loadFile(const std::string& path) {
    std::ifstream in(path);
    if (!in) return false;
    std::vector<CraneKey> keys;
    std::string line;
    while (std::getline(in, line)) {
        const size_t hash = line.find('#');
        if (hash != std::string::npos) line.erase(hash);
        std::istringstream row(line);
        CraneKey k{};
        int grip = 0;
        if (!(row >> k.timeSeconds >> k.trolley >> k.hoistMeters >> grip)) continue;  // blank or bad row
        k.grip = grip != 0;
        k.trolley = std::clamp(k.trolley, 0.0f, 1.0f);
        k.hoistMeters = std::clamp(k.hoistMeters, 0.0f, maxHoistMeters);
        keys.push_back(k);
    }
    if (keys.size() < 2 || keys.front().timeSeconds != 0.0f) return false;
    for (size_t i = 1; i < keys.size(); ++i)
        if (keys[i].timeSeconds <= keys[i - 1].timeSeconds) return false;
    keys_ = keys;
    return true;
}

float CraneKeyframes::gripStartSeconds() const {
    for (const CraneKey& k : keys_)
        if (k.grip) return k.timeSeconds;
    return durationSeconds();
}

float CraneKeyframes::gripEndSeconds() const {
    bool held = false;
    for (const CraneKey& k : keys_) {
        if (k.grip) held = true;
        else if (held) return k.timeSeconds;
    }
    return durationSeconds();
}

CranePose CraneKeyframes::at(float t) const {
    t = std::clamp(t, 0.0f, durationSeconds());
    size_t i = 0;
    while (i + 2 < keys_.size() && t >= keys_[i + 1].timeSeconds) ++i;
    const CraneKey& a = keys_[i];
    const CraneKey& b = keys_[i + 1];
    const float s = smoothstep((t - a.timeSeconds) / (b.timeSeconds - a.timeSeconds));
    CranePose p;
    p.trolley = a.trolley + (b.trolley - a.trolley) * s;
    p.hoistMeters = a.hoistMeters + (b.hoistMeters - a.hoistMeters) * s;
    p.grip = t >= b.timeSeconds ? b.grip : a.grip;
    return p;
}

}  // namespace team15
