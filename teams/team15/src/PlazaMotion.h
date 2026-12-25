#pragma once
// Phase 2 motions on the terminal side: radar on the control tower, the
// station shuttle on its Bezier loop and the two forecourt fountains.
#include <array>
#include <vector>

#include "BezierPath.h"
#include "Layout.h"
#include "Particles.h"
#include "Wind.h"

namespace team15 {

// Survey radar on the tower roof: base -> turntable (yaw) -> panel (pitch).
class Radar {
public:
    void init(const Layout& l);
    void update(const citylab::Frame& frame);
    void reset() { yawDeg_ = pitchDeg_ = 0.0f; }
    void draw() const;

private:
    glm::vec3 base_{0.0f};
    float yawDeg_ = 0.0f;    // joint 1: turntable about y
    float pitchDeg_ = 0.0f;  // joint 2: panel nod about x
};

// Tractor with two carts that follow a closed path of cubic Bezier segments.
class Shuttle {
public:
    static constexpr int carCount = 3;
    void init(const Layout& l);
    void update(const citylab::Frame& frame);
    void reset();
    void draw() const;
    const BezierPath& path() const { return path_; }

private:
    BezierPath path_{true};
    float distanceMeters_ = 0.0f;
    double elapsed_ = 0.0;
};

// Passengers and staff. Travellers follow two real journeys: departing (gate ->
// station door -> hall -> rear exit -> platform stairs -> train door) and arriving
// (train door -> platform -> stairs -> hall -> gate). They walk alone, in pairs or
// as a family, some pulling a suitcase. Others wait on the platform, sit on the
// benches or chat by the fountain, and guards stand at the gate and the station
// door or patrol the platform. Legs and arms swing with the distance walked.
class Crowd {
public:
    void init(const Layout& l);
    void update(const citylab::Frame& frame) { timeSeconds_ = frame.time; }
    void reset() { timeSeconds_ = 0.0; }
    void draw() const;
    const std::vector<BezierPath>& paths() const { return paths_; }

private:
    enum class Bag { None, Roller, Backpack, Duffel };
    struct Look {
        Color jacket, trousers;
        float scale;
        Bag bag;
        Color bagColor;
        bool uniform;  // cap and yellow vest: a guard
    };
    struct Member {
        float side;    // metres to the right of the group's lane
        float behind;  // metres behind the group's lead
        Look look;
    };
    struct Group {
        int path;
        float phaseSeconds;
        float metersPerSecond;
        float hiddenSeconds;  // out of sight (in the train, on the street) before the next trip
        std::vector<Member> members;
    };
    struct Idle {
        glm::vec3 position;
        float yawDeg;
        Look look;
        bool seated;
        float phase;
    };
    void drawPerson(const Look& look, float swingDeg, float headYawDeg, bool seated) const;

    std::vector<BezierPath> paths_;
    std::vector<Group> groups_;
    std::vector<Idle> idles_;
    float pathLengthMeters_[2] = {0.0f, 0.0f};
    double timeSeconds_ = 0.0;
};

// Pigeons circling over the plaza and the two side gardens, wings flapping.
class Flocks {
public:
    void init(const Layout& l);
    void update(const citylab::Frame& frame) { timeSeconds_ = frame.time; }
    void reset() { timeSeconds_ = 0.0; }
    void draw() const;
    const std::vector<BezierPath>& paths() const { return paths_; }

private:
    std::vector<BezierPath> paths_;
    double timeSeconds_ = 0.0;
};

// Rotary lawn sprinklers in the two front gardens. The head turns, and its
// emitter is re-aimed every frame so the water arc turns with it.
class Sprinklers {
public:
    static constexpr int count = 4;
    void init(const Layout& l);
    void update(const citylab::Frame& frame);
    void reset() { headDeg_.fill(0.0f); lastTime_ = 0.0; }
    void draw() const;
    glm::vec3 axis(int i) const { return axisAtTime(i, lastTime_); }  // direction of the jet of sprinkler i
    glm::vec3 axisAtTime(int i, double timeSeconds) const;
    EmitterConfig emitter(int i) const;

private:
    std::array<glm::vec3, count> base_{};
    std::array<float, count> headDeg_{};
    double lastTime_ = 0.0;
};

// Static dressing of the forecourt and the front gardens: benches, flower beds,
// small trees, a kiosk, a taxi rank and the gate guard's booth.
void drawForecourt(const Layout& l);

// Leaves that come off the four garden trees and drift away in the wind.
std::array<EmitterConfig, 4> leafEmitters(const Layout& l);

// Two round basins with a nozzle each; the droplets come from the emitters.
std::array<EmitterConfig, 2> fountainEmitters(const Layout& l);
void drawFountainBasins(const Layout& l);

}  // namespace team15
