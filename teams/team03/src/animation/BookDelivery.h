#pragma once

#include "BookRoute.h"
#include "scene/Landscaping.h"

namespace team03 {

class BookDelivery {
public:
    ~BookDelivery();
    void init(const SceneLayout& layout, citylab::Context& context, std::vector<GardenBed>& gardens);
    void queueOverlayToggle();
    void update(double seconds);
    void reset();
    void drawStatic() const;
    void drawDynamic() const;
    void drawOverlay() const;

private:
    BookRoute route_{};
    Vec3 court_{};
    BookRoutePose pose_{};
    unsigned int meshes_ = 0;
    float yawDegrees_ = 0.0f;
    float wheelDegrees_ = 0.0f;
    bool overlayVisible_ = false;
    bool overlayToggleQueued_ = false;
};

}  // namespace team03
