#pragma once
// Freight yard behind the platform: a siding, a service train that shunts in
// and out, and a gantry crane that swaps a container between wagon and pad.
// The whole cycle is a function of time; F8 (time back to 0) restarts it.
#include "Easing.h"
#include "Keyframes.h"
#include "Layout.h"

namespace team15 {

// Container drawn about its own centre; the long side lies along x.
void drawContainer(Color body);

class FreightYard {
public:
    void init(const Layout& l, citylab::Context& ctx);
    void update(const citylab::Frame& frame) { state_ = evaluate(frame.time); }
    void reset() { state_ = evaluate(0.0); }
    void draw() const;

    float periodSeconds() const;
    bool keysFromFile() const { return keysFromFile_; }

private:
    enum class ContainerAt { Wagon, Pad, Hook };
    struct State {
        float trainX = 0.0f;          // wagon centre, plot space
        float rolledMeters = 0.0f;    // distance the train drove from its start (wheel spin)
        CranePose crane;              // trolley 0..1 from the wagon side to the pad side
        ContainerAt where = ContainerAt::Wagon;
        glm::vec3 containerPos{0.0f};
    };

    State evaluate(double timeSeconds) const;
    void drawTrack() const;
    void drawStacks() const;
    void drawCrane(const State& s) const;
    void drawTrain(const State& s) const;

    CraneKeyframes keys_;
    bool keysFromFile_ = false;
    State state_;
    float sidingZ_ = 0.0f, padZ_ = 0.0f, craneX_ = 0.0f;
    float xMin_ = 0.0f, xMax_ = 0.0f, xStart_ = 0.0f;
};

}  // namespace team15
