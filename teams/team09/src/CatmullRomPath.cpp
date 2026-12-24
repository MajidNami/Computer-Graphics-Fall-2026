#include "CatmullRomPath.h"

#include <algorithm>
#include <cmath>

namespace team09 {
namespace {

constexpr int kSamples = 48;

glm::vec3 lerp(const glm::vec3& a, const glm::vec3& b, float t) {
    return a + (b - a) * t;
}

}  // namespace

glm::vec3 CatmullRomPath::deCasteljau(const Segment& s, float t, glm::vec3* derivative) {
    const glm::vec3 a = lerp(s.p[0], s.p[1], t), b = lerp(s.p[1], s.p[2], t), c = lerp(s.p[2], s.p[3], t);
    const glm::vec3 d = lerp(a, b, t), e = lerp(b, c, t);
    if (derivative) *derivative = 3.0f * (e - d);
    return lerp(d, e, t);
}

void CatmullRomPath::build(const std::vector<glm::vec3>& w) {
    const int n = static_cast<int>(w.size());
    segments_.clear();
    for (int i = 0; i < n; ++i) {
        const glm::vec3& before = w[(i + n - 1) % n];
        const glm::vec3& a = w[i];
        const glm::vec3& b = w[(i + 1) % n];
        const glm::vec3& after = w[(i + 2) % n];
        segments_.push_back({{a, a + (b - before) / 6.0f, b - (after - a) / 6.0f, b}});
    }
    table_.assign(1, 0.0f);
    glm::vec3 previous = segments_[0].p[0];
    for (const Segment& s : segments_)
        for (int k = 1; k <= kSamples; ++k) {
            const glm::vec3 q = deCasteljau(s, static_cast<float>(k) / kSamples);
            table_.push_back(table_.back() + glm::length(q - previous));
            previous = q;
        }
}

void CatmullRomPath::locate(float s, int* segment, float* t) const {
    s = std::fmod(s, length());
    if (s < 0.0f) s += length();
    const auto it = std::upper_bound(table_.begin(), table_.end(), s);
    const int i = std::clamp(static_cast<int>(it - table_.begin()) - 1, 0, static_cast<int>(table_.size()) - 2);
    const float f = (s - table_[i]) / std::max(table_[i + 1] - table_[i], 1e-6f);
    *segment = i / kSamples;
    *t = (static_cast<float>(i % kSamples) + f) / kSamples;
}

glm::vec3 CatmullRomPath::point(float s) const {
    int segment;
    float t;
    locate(s, &segment, &t);
    return deCasteljau(segments_[segment], t);
}

glm::vec3 CatmullRomPath::direction(float s) const {
    int segment;
    float t;
    locate(s, &segment, &t);
    glm::vec3 d;
    deCasteljau(segments_[segment], t, &d);
    return glm::normalize(d);
}

float CatmullRomPath::continuityError() const {
    const int n = segmentCount();
    float worst = 0.0f;
    for (int i = 0; i < n; ++i) {
        const Segment& a = segments_[i];
        const Segment& b = segments_[(i + 1) % n];
        worst = std::max(worst, glm::length(a.p[3] - b.p[0]));
        worst = std::max(worst, glm::length((a.p[3] - a.p[2]) - (b.p[1] - b.p[0])));
    }
    return worst;
}

}  // namespace team09
