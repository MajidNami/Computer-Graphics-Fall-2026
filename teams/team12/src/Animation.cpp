#include "Animation.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>

namespace team12 {

float smoothUnit(float progress) {
    const float u = std::clamp(progress, 0.0f, 1.0f);
    return u * u * (3.0f - 2.0f * u);
}

void EasedAngle::toggle(float openAngle) {
    start_ = value_;
    target_ = target_ == 0.0f ? openAngle : 0.0f;
    progress_ = 0.0f;
}

void EasedAngle::update(float dt) {
    constexpr float transitionSeconds = 2.0f;
    progress_ = std::min(progress_ + dt / transitionSeconds, 1.0f);
    value_ = start_ + (target_ - start_) * smoothUnit(progress_);
}

bool AngleKeyframes::load(const std::string& path) {
    std::ifstream file(path);
    std::vector<Point> parsed;
    std::string line;
    while (std::getline(file, line)) {
        const auto comment = line.find('#');
        std::istringstream row(line.substr(0, comment));
        row >> std::ws;
        if (row.eof()) continue;
        Point point{};
        if (!(row >> point.time >> point.angle) || !std::isfinite(point.time) || !std::isfinite(point.angle) ||
            point.time > 120.0f || std::abs(point.angle) > 3600.0f || parsed.size() == 128) {
            return false;
        }
        row >> std::ws;
        if (!row.eof() || (parsed.empty() ? point.time != 0.0f : point.time <= parsed.back().time)) {
            return false;
        }
        parsed.push_back(point);
    }
    if (!file.eof() || file.bad() || parsed.size() < 2) return false;
    points_.swap(parsed);
    return true;
}

float AngleKeyframes::sample(float time) const {
    const auto next = std::upper_bound(points_.begin(), points_.end(), time,
                                      [](float value, const Point& point) { return value < point.time; });
    if (next == points_.begin()) return next->angle;
    if (next == points_.end()) return points_.back().angle;
    const auto& previous = *(next - 1);
    const float u = (time - previous.time) / (next->time - previous.time);
    return previous.angle + (next->angle - previous.angle) * smoothUnit(u);
}

}  // namespace team12
