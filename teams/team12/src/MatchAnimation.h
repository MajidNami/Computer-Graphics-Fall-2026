#pragma once

#include <random>
#include <glm/gtc/quaternion.hpp>

#include "Pitch.h"
#include "MatchChoreography.h"

namespace team12 {

enum class Shot { None, Bayern, Barcelona, Post, Crossbar, Wide };
enum class Scorer { None, Bayern, Barcelona };
enum class MatchPhase { Initial, Preparation, FirstPass, SecondPass, Flight, Result, Recovery };

struct GoalEvent {
    Scorer scorer = Scorer::None;
    float age = 0.0f;
};

class MatchAnimation {
public:
    void init(const StadiumLayout& layout, const PitchScene& pitch, GLuint numberFont = 0);
    void reset();
    GoalEvent update(float dt, Shot request);
    void draw(const StadiumLayout& layout, const PitchScene& pitch, bool contactShadows = true) const;
    MatchPhase phase() const;
    float sequenceSeconds() const { return shotSeconds_; }
    const OutfieldPlayers::Poses& playerPoses() const { return outfield_.poses(); }
    float netDeflection() const { return netDeflection_; }
    glm::vec3 ballPosition() const { return ballPosition_; }

private:
    void beginShot(Shot request);
    glm::vec3 flightPosition(float u) const;
    float flightTimeAt(float x) const;
    glm::quat rollFrom(glm::quat orientation, glm::vec3 displacement) const;
    void sampleShot();
    void drawBall() const;
    void drawContactShadows() const;
    void drawKeepers() const;

    OutfieldPlayers outfield_;
    MatchChoreography choreography_;
    DisplayList ballList_;
    std::array<DisplayList,2> keeperBodies_, keeperLimbs_;
    Mesh keeperLimb_;
    Mesh whitePanels_;
    Mesh darkPanels_;
    glm::vec3 ballPosition_{};
    glm::vec3 firstPassEnd_{};
    glm::vec3 secondPassEnd_{};
    glm::quat orientation_{1, 0, 0, 0};
    glm::quat kickoffOrientation_{1, 0, 0, 0};
    glm::quat firstPassOrientation_{1, 0, 0, 0};
    glm::quat secondPassOrientation_{1, 0, 0, 0};
    std::mt19937 random_;
    float scale_ = 1.0f;
    float radius_ = 0.14f;
    float meshScale_ = 1.0f;
    float impactX_ = 0.0f;
    float netX_ = 0.0f;
    float goalLine_ = 0.0f;
    float goalWidth_ = 0.0f;
    float goalHeight_ = 0.0f;
    float goalSeconds_ = 0.0f;
    float targetY_ = 0.0f;
    float targetZ_ = 0.0f;
    float side_ = 1.0f;
    Shot shot_ = Shot::Bayern;
    Shot queuedShot_ = Shot::None;
    Shot nextAutomaticShot_ = Shot::Bayern;
    Scorer shotScorer_ = Scorer::None;
    float impactY_ = 0.0f;
    float waitSeconds_ = 0.0f;
    float shotSeconds_ = 0.0f;
    float netDeflection_ = 0.0f;
    bool inPlay_ = false;
};

}  // namespace team12
