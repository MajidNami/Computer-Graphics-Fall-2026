#pragma once

// Phase 2, section 3 (started by a key): the glass doors of the mall
// entrance. Key G opens all four leaves 90 degrees about their hinges, or
// closes them, with easeInOut over kDoorSeconds. Pressing G again in the
// middle of a motion turns the doors back from where they are, without a jump.

#include "Animation.h"
#include "Buildings.h"

namespace team08 {

constexpr float kDoorSeconds = 1.8f;  // one full opening or closing

class EntranceDoors {
public:
    void toggle() { angle_.retarget(angle_.target() > 0.0f ? 0.0f : kDoorOpenDegrees); }
    void update(float dt) { angle_.update(dt); }
    void reset() { angle_.reset(0.0f); }
    float degrees() const { return angle_.value(); }  // 0 = closed

private:
    anim::EasedValue angle_{0.0f, kDoorSeconds};
};

}  // namespace team08
