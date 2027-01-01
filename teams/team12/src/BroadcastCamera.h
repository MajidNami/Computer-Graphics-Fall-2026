#pragma once

#include "Geometry.h"

namespace team12 {

class BroadcastCamera {
public:
    void init(const StadiumLayout& layout, glm::vec3 ballPosition);
    void update(glm::vec3 ballPosition);
    void draw(float night = 0.0f) const;
    glm::mat4 lensFrame() const;

private:
    glm::mat4 lensParentFrame() const;

    glm::vec3 origin_{};
    float scale_ = 1.0f;
    glm::mat4 turret_{1.0f};
    glm::mat4 boom_{1.0f};
    glm::mat4 head_{1.0f};
    DisplayList baseList_;
    DisplayList turretList_;
    DisplayList boomList_;
    DisplayList headList_;
};

}  // namespace team12
