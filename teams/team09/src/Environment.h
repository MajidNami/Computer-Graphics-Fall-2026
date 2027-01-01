#pragma once
#include <vector>
#include <citylab/CityLab.h>
#include "HotelLayout.h"

namespace team09::env {

struct Patch {
    Rect rect;
    float y;
    Color color;
};

struct Spot {
    float x, z;
    float yawDeg;
    float scale;
};

struct LoungerSpot {
    float x, z;
    float yawDeg;
    float backrestDeg;
};

struct Hedge {
    float x, z;
    float yawDeg;
    float length;
};

class Environment {
public:
    void init(citylab::Context& ctx);
    void draw(const citylab::Context& ctx) const;

    // Where the water leaves the fountain: the tip of its top cone (plot frame).
    glm::vec3 fountainTop() const { return {0.0f, kFountainTipY, plazaZ_}; }
    float plazaZ() const { return plazaZ_; }
    const std::vector<Spot>& flagPoles() const { return flagPoles_; }
    const Spot& barrierSpot() const { return barrier_; }

    static constexpr float kFountainTipY = 6.8f;

private:
    void planGround();
    void planGarden();
    void planPoolSide();
    void planPlaza();
    void planColliders(citylab::Context& ctx) const;

    void drawGround() const;
    void drawPlaza() const;
    void drawLampPosts() const;
    void drawLampBulbs(float glow) const;
    void drawPoolSide() const;
    void drawGarden() const;

    float halfWidth_ = 40.0f;
    float halfDepth_ = 50.0f;
    float plazaZ_ = 22.0f;

    std::vector<Patch> patches_;
    std::vector<Spot> lamps_;
    std::vector<Spot> planters_;
    std::vector<Spot> flagPoles_;
    std::vector<LoungerSpot> loungers_;
    std::vector<Spot> parasols_;
    std::vector<Hedge> hedges_;
    std::vector<Spot> flowerBeds_;
    std::vector<Spot> benches_;
    Spot barrier_{0.0f, 0.0f, 180.0f, 1.0f};
    GLuint staticList_ = 0;  // everything that does not move or glow
};

}
