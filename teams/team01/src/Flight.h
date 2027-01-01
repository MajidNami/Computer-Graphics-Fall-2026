#pragma once
#include <array>
#include <random>
#include <vector>
#include "Plot.h"

namespace team01 {
float eased(float u);
struct Cubic {
    glm::vec3 a, b, c, d;
    glm::vec3 point(float t) const;
    glm::vec3 tangent(float t) const;
};
struct Dust {
    glm::vec3 position, velocity;
    float age, life;
};
struct Flight {
    std::array<Cubic, 6> curves{};
    std::vector<float> lengths;
    std::vector<glm::vec2> keys;
    std::array<Dust, 128> dust{};
    std::mt19937 rng{1701};
    float time = 0, shutter = 0, from = 0, target = 0, elapsed = 0, distance = 0;
    bool guides = false;
    void init(citylab::Context&, const PlotLayout&);
    void reset();
    void update(float dt);
    void toggle();
    float tilt() const;
    float parameter() const;

private:
    Dust spawn();
};
void drawRail(const Flight&);
void drawFlight(const Flight&);
void drawCourtInstrument(const PlotLayout&);
void drawDust(const Flight&);
constexpr int trackingPartCount = 5;
void drawTrackingPart(int part);
void drawTracking(float time, float shutter, GLuint cache);
void drawTheaterShow(const Flight&, GLuint head);
}  // namespace team01
