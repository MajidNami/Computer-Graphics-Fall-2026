#pragma once

#include <vector>

#include "StadiumLayout.h"

namespace team12 {

glm::vec2 parkingStallCenter(const Footprint& parking, int row, int stall);

struct EntryGateState {
    float degrees = 0;
    bool green = false;
};

struct ParkingCarPose {
    glm::vec2 center{};
    glm::vec2 forward{1,0};
    float wheelDistance = 0;
    float speed = 0;
    float scale = 1;
    bool reversing = false;
};

struct ParkingTripSample {
    ParkingCarPose car;
    EntryGateState gate;
};

class ParkingTrip {
public:
    void init(const StadiumLayout& layout);
    ParkingTripSample sample(double elapsed) const;
    double duration() const;

private:
    struct Leg {
        struct Point {
            glm::vec2 position;
            glm::vec2 tangent;
            float distance;
        };

        std::vector<Point> points;
        float speed = 0;
        bool reverse = false;

        void append(glm::vec2 position, glm::vec2 tangent);
        void line(glm::vec2 start, glm::vec2 end);
        void arc(glm::vec2 center, float radius, float start, float end);
        void shift(glm::vec2 start, glm::vec2 end);
        float length() const;
        double duration() const;
        ParkingCarPose sample(double elapsed, float scale, float previousDistance) const;
    };

    Leg approach_, intoStall_, fromStall_, exit_, turnaround_;
    float scale_ = 1;
};

}  // namespace team12
