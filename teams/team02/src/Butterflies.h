#pragma once
// Butterflies of the botanical hall. Each one follows its own closed path of
// cubic Bezier segments, turned to face the way it flies.

#include "Bezier.h"
#include "Config.h"

namespace team02 {

// update() changes the state, draw() only reads it, reset() (F8) restores it.
// All positions are in the upper-floor frame of the museum: draw with the origin
// on the upper floor, at the centre of the museum.
class Butterflies {
public:
    // Builds the paths once; reports their length and joins in the log.
    void init(Context& ctx);
    void reset();
    // Only remembers the key; the state itself changes in update().
    void press(int key) { keys_.push_back(key); }
    void update(float dt);
    void draw() const;

private:
    void refresh(int i);                    // position and direction from the path position
    void drawOne(int i) const;
    void drawPaths() const;

    BezierLoop paths_[kButterflyCount];
    float segmentPos_[kButterflyCount];     // position on the path: segment + t
    float flapRad_[kButterflyCount];        // wing-beat phase
    glm::vec3 position_[kButterflyCount];
    glm::vec3 heading_[kButterflyCount];    // derivative of the path (direction of travel)
    bool showPaths_ = false;                // key 'b'
    std::vector<int> keys_;
};

}  // namespace team02
