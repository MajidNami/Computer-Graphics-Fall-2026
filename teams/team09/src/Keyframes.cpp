#include "Keyframes.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iterator>
#include <sstream>

#include "Motion.h"

namespace team09 {
namespace {

constexpr float kDefaultTimes[] = {0.0f, 5.0f, 10.0f, 15.0f, 20.0f};
constexpr float kDefaultValues[] = {1.0f, 1.1f, 0.8f, 1.05f, 1.0f};

}  // namespace

void Keyframes::useDefaults() {
    keys_.clear();
    for (size_t i = 0; i < std::size(kDefaultTimes); ++i) keys_.push_back({kDefaultTimes[i], kDefaultValues[i]});
}

void Keyframes::load(const std::string& path) {
    keys_.clear();
    std::ifstream file(path);
    std::string line;
    while (std::getline(file, line)) {
        const size_t hash = line.find('#');
        if (hash != std::string::npos) line.erase(hash);
        std::istringstream in(line);
        float time, value;
        if (in >> time >> value) keys_.push_back({time, value});
    }
    std::sort(keys_.begin(), keys_.end(), [](const Key& a, const Key& b) { return a.time < b.time; });
    if (keys_.size() < 2 || keys_.back().time <= keys_.front().time) useDefaults();
}

float Keyframes::valueAt(float time) const {
    if (keys_.size() < 2) return 1.0f;
    const float start = keys_.front().time;
    const float length = keys_.back().time - start;
    const float t = start + time - length * std::floor(time / length);
    size_t i = 1;
    while (i + 1 < keys_.size() && keys_[i].time <= t) ++i;
    const Key& a = keys_[i - 1];
    const Key& b = keys_[i];
    const float u = (t - a.time) / std::max(b.time - a.time, 1e-4f);
    return a.value + (b.value - a.value) * smoothstep(u);
}

}  // namespace team09
