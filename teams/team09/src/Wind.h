#pragma once

#include <glm/glm.hpp>

namespace team09 {

// Shared wind state used by the flags and fountain particles.
// Its time-dependent behavior will be implemented in the animation stage.
struct Wind {
    glm::vec3 velocity{0.0f};
};

}  // namespace team09
