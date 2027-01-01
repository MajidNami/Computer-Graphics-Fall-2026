#pragma once

namespace team16 {

class SouvenirShop {
public:
    SouvenirShop(float x, float z);
    void update(float dt);
    void reset();
    void drawBuilding() const;
    void drawDisplay() const;

private:
    float x_;
    float z_;
    float angle_ = 0.0f;
};

} // namespace team16
