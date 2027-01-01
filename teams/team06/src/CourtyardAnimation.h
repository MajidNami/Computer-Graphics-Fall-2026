#pragma once

#include "GalleryGeometry.h"

#include <array>
#include <random>

namespace team06 {

class CourtyardSculpture {
public:
    ~CourtyardSculpture();
    void init();
    void reset();
    void update(double time);
    void toggleGuide() { showGuide_ = !showGuide_; }
    void draw() const;

private:
    static constexpr int kSegments = 4;
    static constexpr int kSamplesPerSegment = 160;
    static constexpr int kSamples = kSegments * kSamplesPerSegment;

    struct PathSample {
        Vec position;
        double distance;
    };

    void setPose(double distance);
    void drawGuide() const;

    std::array<PathSample, kSamples + 1> samples_{};
    Vec position_{};
    Vec forward_{0, 0, 1};
    float rollDegrees_ = 0.0f;
    GLuint mesh_ = 0;
    bool showGuide_ = false;
};

class CourtyardFountain {
public:
    static constexpr Vec kCenter{9.5f, 0, 40.0f};
    static constexpr float kOuterRadius = 2.8f;
    static void drawBasin();

    void reset();
    void update(float dt);
    void draw() const;

private:
    struct Drop {
        Vec position;
        Vec velocity;
        float age;
        float lifetime;
    };

    void respawn(Drop& drop);
    void step(Drop& drop);
    float random(float low, float high);

    std::array<Drop, 192> drops_{};
    std::mt19937 random_{};
    double unusedSeconds_ = 0.0;
};

}  // namespace team06
