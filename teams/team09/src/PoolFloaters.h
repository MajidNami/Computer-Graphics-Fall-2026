#pragma once

#include <citylab/CityLab.h>

namespace team09 {

class PoolFloaters {
public:
    void init(citylab::Context& ctx);
    void update(const citylab::Frame& frame);
    void draw(const citylab::Context& ctx) const;
    void reset();
    void onKey(int key);
};

}  // namespace team09
