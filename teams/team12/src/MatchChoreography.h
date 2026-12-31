#pragma once

#include "OutfieldPlayers.h"

namespace team12 {

namespace matchTiming {
inline constexpr float preparationSeconds = 1.f;
inline constexpr float firstPassSeconds = 1.35f;
inline constexpr float secondPassSeconds = 1.65f;
inline constexpr float shotStartSeconds = firstPassSeconds+secondPassSeconds;
inline constexpr float flightSeconds = 1.2f;
inline constexpr float impactSeconds = shotStartSeconds+flightSeconds;
inline constexpr float settleSeconds = 1.1f;
inline constexpr float pauseSeconds = .9f;
inline constexpr float returnSeconds = 6.5f;
inline constexpr float returnStartSeconds = impactSeconds+settleSeconds+pauseSeconds;
inline constexpr float cycleSeconds = returnStartSeconds+returnSeconds;
inline constexpr float goalCelebrationSeconds = 7.f;
}

// Position cues reference the same release times and waypoints as the match ball.
struct AttackPlan {
    float side;
    float pitchScale;
    float ballRadius;
    glm::vec2 firstPass;
    glm::vec2 secondPass;
    glm::vec2 impact;
};

class MatchChoreography {
public:
    void plan(const OutfieldPlayers::Poses& home, const AttackPlan& attack);
    OutfieldPlayers::Poses sample(float seconds, float reactionSeconds, bool scored) const;

private:
    struct Cue {
        float seconds;
        glm::vec2 position;
        float heading;
    };
    struct Track {
        std::array<Cue,9> cues{};
        std::size_t size = 0;
        float release = -1.f;
        void add(float seconds, glm::vec2 position, float heading);
    };

    std::array<Track,OutfieldPlayers::count> tracks_{};
    OutfieldPlayers::Poses home_{};
    float radius_ = 0.f;
};

}  // namespace team12
