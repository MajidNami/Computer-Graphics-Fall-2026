#include "RideMotion.h"

#include "CoasterPath.h"

#include <fstream>
#include <sstream>

namespace team13 {

bool BoardingBoom::load(const std::string& path) {
    std::ifstream input(path);
    if (!input) return false;

    decltype(keyframes_) read{};
    std::size_t count = 0;
    std::string line;
    while (std::getline(input, line)) {
        const auto first = line.find_first_not_of(" \t\r");
        if (first == std::string::npos || line[first] == '#') continue;
        if (count == read.size()) return false;
        auto& key = read[count];
        std::istringstream row(line);
        std::string extra;
        if (!(row >> key.seconds >> key.degrees) || row >> extra ||
            !std::isfinite(key.seconds) || !std::isfinite(key.degrees) ||
            key.degrees < 15 || key.degrees > 85 ||
            (count > 0 && key.seconds - read[count - 1].seconds < 1.0f))
            return false;
        ++count;
    }

    if (count != read.size() || read.front().seconds != 0 ||
        read.back().seconds != kCoasterDwellSeconds || read.front().degrees != read.back().degrees)
        return false;
    keyframes_ = read;
    return true;
}

float BoardingBoom::angle(float seconds) const {
    for (std::size_t i = 1; i < keyframes_.size(); ++i) {
        const auto& end = keyframes_[i];
        if (seconds < end.seconds) {
            const auto& start = keyframes_[i - 1];
            const float u = std::clamp((seconds - start.seconds) / (end.seconds - start.seconds), 0.0f, 1.0f);
            return interpolate(start.degrees, end.degrees, smoothstep(u));
        }
    }
    return keyframes_.back().degrees;
}

} // namespace team13
