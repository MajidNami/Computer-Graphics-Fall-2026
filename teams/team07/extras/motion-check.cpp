#include <cassert>
#include <cmath>
#include <fstream>
#include <sstream>

#include "Motion.h"

int main() {
    team07::Motion m{};
    std::ifstream keys("teams/team07/assets/lift.txt");
    assert(m.init(keys));
    m.reset();
    assert(m.distance.back() > 30);
    for (int i = 0; i < m.segments; ++i) {
        const auto& a = m.route[i];
        const auto& b = m.route[(i + 1) % m.segments];
        assert(a.d == b.a && glm::length(a.tangent(1) - b.tangent(0)) < .0001f);
    }
    const auto start = m;
    for (int i = 1; i <= 400; ++i) {
        auto last = m.courier;
        m.update({.1f, i * .1});
        assert(std::abs(glm::length(m.courier - last) - .7f) < .01f);
        assert(std::abs(glm::length(m.direction) - 1) < .0001f);
        for (const auto& d : m.drops) {
            assert(d.age < d.life && d.p.y >= .55f && std::hypot(d.p.x, d.p.z) < 3.54f);
        }
    }
    m.reset();
    assert(m.courier == start.courier && m.drops[0].p == start.drops[0].p);
    m.open = false;
    m.update({.825f, .825});
    const float midway = m.shutter;
    m.open = true;
    m.update({0, .825});
    assert(midway == m.shutter && std::abs(midway - 38) < .001f);
    m.reset();
    auto fine = m;
    for (int i = 1; i <= 10; ++i) m.update({.1f, i / 10.});
    for (int i = 1; i <= 125; ++i) fine.update({.008f, i / 125.});
    assert(m.courier == fine.courier && m.drops[0].p == fine.drops[0].p);
    std::istringstream invalid("0 8 0 14 12 50");
    assert(!m.init(invalid));
    m.reset();
    m.update({.2f, 1.5});
    assert(m.lift == 8);
}
