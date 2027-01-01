#pragma once
#include "RoutePath.h"

namespace team22 {
class ServiceRoute {
public:
    void update(double seconds) { pose_ = path_.pose(seconds); }
    void reset() { update(0); }
    void drawVehicle() const;
    const RoutePose& pose() const { return pose_; }
    void drawGuide() const;
    void drawQueueMarking() const;
private:
    RoutePath path_;
    RoutePose pose_ = path_.pose(0);
};
}
