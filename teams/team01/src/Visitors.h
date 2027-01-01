#pragma once

#include "Plot.h"

#include <vector>

namespace team01 {

class Visitors {
public:
    void init(const PlotLayout& layout);
    void update(float dt) { elapsed_ += dt; }
    void reset() { elapsed_ = 0.0; }
    void draw(const PlotLayout& layout, const glm::vec3& eye) const;

private:
    enum class Activity { Browse, LookUp, Telescope, BuyTicket };
    enum class Area { Outside, Observatory, Roof, Planetarium };

    struct Stop {
        glm::vec3 feet;
        Area area = Area::Outside;
        float pause = 0;
        float facing = 0;
        Activity activity = Activity::Browse;
    };

    struct Route {
        std::vector<Stop> stops;
        std::vector<float> arrival;
        std::vector<float> strides;
        float duration;
    };

    struct Person {
        std::size_t route;
        float offset;
        float size;
    };

    std::vector<Route> routes_;
    std::vector<Person> people_;
    double elapsed_ = 0;
};

}  // namespace team01
