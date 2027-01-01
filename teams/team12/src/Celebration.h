#pragma once

#include <algorithm>
#include <cmath>
#include "MatchAnimation.h"

namespace team12 {

class StadiumCelebration {
public:
    void update(float dt, GoalEvent goal) {
        age_ = std::min(age_+dt,end);
        if (goal.scorer == Scorer::None) return;
        scorer_ = goal.scorer;
        age_ = goal.age;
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
    Scorer scorer() const { return scorer_; }
    unsigned bayern() const { return bayern_; }
    unsigned barcelona() const { return barcelona_; }

private:
    static constexpr float recoveryStart = 5;
    static constexpr float end = 7;

    float age_ = end;
    Scorer scorer_ = Scorer::None;
    unsigned bayern_ = 8;
    unsigned barcelona_ = 2;
};

}  // namespace team12
