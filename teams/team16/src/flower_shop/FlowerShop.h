#pragma once

namespace citylab { class Context; }
namespace team16 {

class FlowerShop {
public:
    void draw() const;
    void addColliders(citylab::Context& ctx) const;
};

} // namespace team16
