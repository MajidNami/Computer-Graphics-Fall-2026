#pragma once
// Keyframes for the gantry crane, read from a text file in the team folder.
// Editing the file changes the motion without compiling again.
#include <string>
#include <vector>

namespace team15 {

struct CraneKey {
    float timeSeconds;
    float trolley;      // 0 = above the wagon, 1 = above the ground pad
    float hoistMeters;  // cable paid out, 0 = spreader fully raised
    bool grip;          // true: the spreader holds the container from this key on
};

struct CranePose {
    float trolley = 0.5f;
    float hoistMeters = 0.0f;
    bool grip = false;
};

class CraneKeyframes {
public:
    CraneKeyframes() { useDefaults(); }

    // Returns false (and keeps the defaults) when the file is missing or invalid.
    bool loadFile(const std::string& path);
    void useDefaults();

    float durationSeconds() const { return keys_.back().timeSeconds; }
    float gripStartSeconds() const;  // first time the container is held
    float gripEndSeconds() const;    // time it is let go again
    int keyCount() const { return static_cast<int>(keys_.size()); }

    // Values at a time, eased between the two neighbouring keys.
    CranePose at(float timeSeconds) const;

private:
    std::vector<CraneKey> keys_;
};

}  // namespace team15
