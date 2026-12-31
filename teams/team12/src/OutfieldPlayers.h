#pragma once

#include "Geometry.h"

namespace team12 {

struct ArmPose {
    glm::vec3 shoulder{};
    float elbow = 0.f;
    glm::vec3 wrist{};
};

struct LegPose {
    glm::vec3 hip{};
    float knee = 0.f;
    glm::vec3 ankle{};
};

// Pitch-local root in metres. Joint angles are local X, Y, Z rotations in degrees.
struct PlayerPose {
    glm::vec3 position{};
    float heading = 0.f;
    glm::vec3 torso{};
    glm::vec3 head{};
    std::array<ArmPose,2> arms{};
    std::array<LegPose,2> legs{};
};

class OutfieldPlayers {
public:
    static constexpr std::size_t count = 6;
    using Poses = std::array<PlayerPose,count>;

    void init(glm::vec2 pitchSize, GLuint numberFont);
    void reset() { poses_ = kickoff_; }
    const Poses& poses() const { return poses_; }
    void setPoses(const Poses& poses) { poses_ = poses; }
    void draw() const;

private:
    enum class Part { Hips, Shirt, Stripe, Neck, Head, Hair, Arm, Forearm, Hand, Thigh, KneeSkin, Shin, Boot, Count };

    void drawPlayer(std::size_t index) const;
    void drawPart(Part part, glm::vec3 color) const;

    std::array<Mesh,static_cast<std::size_t>(Part::Count)> geometry_;
    std::array<DisplayList,static_cast<std::size_t>(Part::Count)> parts_;
    std::array<Mesh,count> numbers_;
    GLuint numberFont_ = 0;
    Poses kickoff_{};
    Poses poses_{};
};

}  // namespace team12
