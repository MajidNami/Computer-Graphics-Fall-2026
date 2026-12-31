#pragma once

#include <algorithm>
#include <cmath>
#include "MatchAnimation.h"

namespace team12 {

struct FacadeWave {
    float turns = 0.f;
    float strength = 0.f;
};

class StadiumCelebration {
public:
    void update(float dt, GoalEvent goal) {
        // Preserve the phase and envelope when a second goal arrives during a wave.
        const float afterGoal = goal.scorer == Scorer::None ? 0.f : std::clamp(goal.age,0.f,dt);
        advanceFacade(dt-afterGoal,age_);
        age_ = std::min(age_+dt,end);
        if (goal.scorer == Scorer::None) return;
        scorer_ = goal.scorer;
        age_ = goal.age;
        advanceFacade(afterGoal,0.f);
        if (scorer_ == Scorer::Bayern) ++bayern_;
        else ++barcelona_;
    }

    bool active() const { return age_ < recoveryStart; }
    float strength() const {
        const float rise = .22f+.78f*glm::smoothstep(0.0f,.45f,age_);
        return rise*(1-glm::smoothstep(recoveryStart,end,age_));
    }
    float pulse(float phase = 0) const {
        return .5f + .5f*std::cos(age_*2.8f+phase);
    }
    FacadeWave facadeWave() const {
        return {facadeTurns_,glm::smoothstep(0.f,1.f,facadeFade_)};
    }
    Scorer scorer() const { return scorer_; }
    unsigned bayern() const { return bayern_; }
    unsigned barcelona() const { return barcelona_; }

private:
    static constexpr float recoveryStart = 5;
    static constexpr float end = matchTiming::goalCelebrationSeconds;

    void advanceFacade(float seconds, float age) {
        constexpr float riseSeconds = .95f;
        constexpr float lapSeconds = 6.4f;
        const float lit = std::clamp(recoveryStart-age,0.f,seconds);
        const float before = facadeFade_;
        facadeFade_ = glm::clamp(std::min(1.f,facadeFade_+lit/riseSeconds)
                                 -(seconds-lit)/(end-recoveryStart),0.f,1.f);
        if (before > 0.f || facadeFade_ > 0.f) {
            facadeTurns_ = std::fmod(facadeTurns_+seconds/lapSeconds,1.f);
        }
        if (facadeFade_ == 0.f) facadeTurns_ = 0.f;
    }

    float facadeTurns_ = 0.f;
    float facadeFade_ = 0.f;
    float age_ = end;
    Scorer scorer_ = Scorer::None;
    unsigned bayern_ = 8;
    unsigned barcelona_ = 2;
};

}  // namespace team12
