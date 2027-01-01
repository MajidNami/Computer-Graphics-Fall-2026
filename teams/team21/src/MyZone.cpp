#include "Geometry.h"
#include "Fountain.h"
#include "Motion.h"
#include "Flight.h"
#include "CivicBuildings.h"
#include "Palace.h"
#include "SquareGarden.h"

#include <chrono>
#include <cmath>
#include <ctime>

namespace team21 {
namespace {

constexpr Color lawn{0.34f, 0.43f, 0.26f};
constexpr Color paving{0.65f, 0.61f, 0.54f};
constexpr Color edge{0.48f, 0.46f, 0.41f};
constexpr float nightDaylightThreshold = 0.22f;

void drawSidePaths(float side, float halfWidth, float halfDepth, float plotDepth) {
    constexpr float crossing = 0.10f;

    rectangle(side * 4.3f, crossing, halfDepth / 2 + 13.5f, 0.4f, halfDepth - 27, edge);
    rectangle(side * (halfWidth - 4), 0.15f, 0, 3.2f, plotDepth - 14, paving);
    rectangle(side * (halfWidth - 14), crossing, -23, 18, 3.2f, paving);
    rectangle(side * (halfWidth - 15), crossing, 14, 23, 3.2f, paving);
    rectangle(side * 15, crossing, -36, 3.2f, 24, paving);
    rectangle(side * 25, crossing, 32.7f, 6, 5.3f, paving);
}

void drawSquare(const citylab::PlotInfo& plot) {
    const float halfWidth = plot.width / 2.0f;
    const float halfDepth = plot.depth / 2.0f;
    constexpr float path = 0.05f;
    constexpr float crossing = 0.10f;
    rectangle(0, 0, 0, plot.width, plot.depth, lawn);
    rectangle(0, crossing, halfDepth / 2, 8, halfDepth, paving);
    rectangle(0, path, 14, 53, 26, paving);
    rectangle(0, path, -0.6f, 8, 3.2f, paving);
    rectangle(0, path, 37, plot.width - 8, 5.5f, paving);
    rectangle(0, path, -23, plot.width - 30, 7, paving);
    for (float side : {-1.0f, 1.0f}) {
        drawSidePaths(side, halfWidth, halfDepth, plot.depth);
    }
    rectangle(0, path, -44, plot.width - 8, 3.2f, paving);
}

constexpr GLsizei listCount = 4;

double localClockSeconds() {
    using namespace std::chrono;
    const auto now = system_clock::now();
    const auto whole = time_point_cast<seconds>(now);
    const auto stamp = system_clock::to_time_t(whole);
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &stamp);
#else
    localtime_r(&stamp, &local);
#endif
    return (local.tm_hour % 12) * 3600 + local.tm_min * 60 + local.tm_sec
           + duration<double>(now - whole).count();
}

}  // namespace

class CivicSquareZone : public citylab::Zone {
public:
    ~CivicSquareZone() override {
        if (scenery_ != 0) glDeleteLists(scenery_, listCount);
    }

    void init(citylab::Context& ctx) override {
        flight_.init();
        exhibit_.init(ctx);
        reset();
        addPalaceColliders(ctx);
        addCivicColliders(ctx);
        addGardenColliders(ctx);
        garden_.init();

        scenery_ = glGenLists(listCount);
        if (scenery_ == 0) return;

        // Record static day and night scenery so each draw replays a flat list.
        for (GLuint i = 0; i < listCount; ++i) {
            glNewList(scenery_ + i, GL_COMPILE);
            drawScenery(ctx.plot(), {bool(i & 1), bool(i & 2)});
            glEndList();
        }
    }

    void reset() override {
        flight_.reset();
        exhibit_.reset();
        doors_ = {};
        fountain_.reset();
        time_ = 0;
        wind_ = 1;
        distant_ = false;
        cityMode_ = false;
        pending_ = {};
        localSeconds_ = localClockSeconds();
        seconds_ = static_cast<float>(localSeconds_);
    }

    void onKey(int key) override {
        if (key == 'p') pending_.guide = !pending_.guide;
        if (key == 'm') pending_.exhibit = true;
        if (key == 'o') pending_.doors = !pending_.doors;
        if (key == 'f') pending_.pattern = !pending_.pattern;
        if (key == 't') pending_.clock = !pending_.clock;
    }

    void update(const citylab::Frame& frame) override {
        if (pending_.guide) flight_.toggleGuide();
        if (pending_.exhibit) exhibit_.activate();
        if (pending_.doors) doors_.reverse();
        if (pending_.pattern) fountain_.togglePattern();
        if (pending_.clock) cityMode_ = !cityMode_;
        pending_ = {};

        time_ = static_cast<float>(frame.time);
        wind_ = 1 + 0.28f * std::sin(0.81f * time_) + 0.14f * std::sin(1.73f * time_);
        flight_.update(frame.dt);
        exhibit_.update(frame.dt);
        doors_.update(frame.dt);
        fountain_.update(frame.dt, wind_);
        // CityLab smooths long frames. Correct drift after stalls or a clock change.
        constexpr double dialPeriod = 12 * 3600;
        localSeconds_ = std::fmod(localSeconds_ + frame.dt, dialPeriod);
        const double wall = localClockSeconds();
        if (std::abs(wall - localSeconds_) > 0.10) localSeconds_ = wall;
        seconds_ = static_cast<float>(cityMode_ ? std::fmod(frame.timeOfDay * 3600.0, dialPeriod)
                                               : localSeconds_);
        // Hysteresis prevents repeated detail changes near the viewing threshold.
        const float distance = glm::length(frame.cameraPosition);
        distant_ = distance > (distant_ ? 74.0f : 82.0f);
        night_ = frame.daylight < nightDaylightThreshold;
    }

    void draw(const citylab::Context& ctx) const override {
        const Appearance appearance{night_, distant_};
        if (night_) enableNightLights();
        if (scenery_ != 0) {
            glCallList(scenery_ + (distant_ ? 2 : 0) + (night_ ? 1 : 0));
        } else {
            drawScenery(ctx.plot(), appearance);
        }
        flight_.draw();
        exhibit_.draw();
        drawPalaceDoors(doors_.angle);
        fountain_.draw(night_, distant_);
        drawClockHands(seconds_);
        drawFlag(time_, wind_);
        garden_.draw(time_, wind_, appearance);
    }

private:
    static void drawScenery(const citylab::PlotInfo& plot, const Appearance& appearance) {
        drawSquare(plot);
        drawPalace(appearance);
        drawCivicBuildings(appearance);
        drawSquareGarden(appearance);
    }

    Flight flight_;
    Exhibit exhibit_;
    PalaceDoors doors_;
    Fountain fountain_;
    GardenMotion garden_;
    GLuint scenery_ = 0;
    bool distant_ = false;
    bool night_ = false;
    bool cityMode_ = false;
    struct Commands {
        bool guide = false, exhibit = false, doors = false, pattern = false, clock = false;
    } pending_;
    double localSeconds_ = 0;
    float seconds_ = 0;
    float time_ = 0;
    float wind_ = 1;
};

}  // namespace team21

CITYLAB_REGISTER_ZONE(team21::CivicSquareZone);
