#pragma once
#include "Motion.h"
#include <array>
#include <istream>
#include <glm/glm.hpp>

namespace team22 {
class ShutterTrack {
public:
    bool load(std::istream& input) {
        auto candidate = defaults();
        for (auto& key : candidate) {
            if (!(input >> key.x >> key.y) || !std::isfinite(key.x) ||
                !std::isfinite(key.y) || key.y < 0 || key.y > 1)
                return false;
        }
        input >> std::ws;
        if (!input.eof() || candidate.front().x != 0 ||
            candidate.front().y != candidate.back().y)
            return false;
        for (std::size_t i = 1; i < candidate.size(); ++i)
            if (candidate[i].x - candidate[i-1].x < 1.f) return false;
        keys_ = candidate;
        return true;
    }
    float position(double seconds) const {
        const float cycle = float(std::fmod(std::max(0.0, seconds), keys_.back().x));
        const auto next = std::upper_bound(keys_.begin(), keys_.end(), cycle,
            [](float t, glm::vec2 key) { return t < key.x; });
        if (next == keys_.begin() || next == keys_.end()) return keys_.front().y;
        const auto a = *(next-1), b = *next;
        return glm::mix(a.y,b.y,eased((cycle-a.x)/(b.x-a.x)));
    }
private:
    static constexpr std::array<glm::vec2, 5> defaults() {
        return {{{0,0},{2.5f,1},{8,1},{10.5f,0},{12,0}}};
    }
    std::array<glm::vec2, 5> keys_ = defaults();
};
}
