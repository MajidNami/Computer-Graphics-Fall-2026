// team14 - Swimming Pool (plot SP-6): the team14 Aquatic Centre.
//
//     python3 tools/citylab.py run team14
//     python3 tools/citylab.py check team14

#include <algorithm>
#include <cmath>
#include <vector>

#include <citylab/CityLab.h>

#include "AnimatedProps.h"
#include "Animation.h"
#include "BezierPath.h"
#include "Layout.h"
#include "Palette.h"
#include "ParticleSystem.h"
#include "Scene.h"
#include "Structures.h"

namespace team14 {

using namespace citylab;

namespace {

// The kiosk awning's front-right lower corner, worked out by hand in the
// report (README, "Math in code"): M * (2.5, 0, 0.8, 1) in plot coordinates.
constexpr glm::vec3 kHandComputedVertex{15.151f, 1.903f, 3.147f};
constexpr float kMarkerRadius = 0.08f;
constexpr float kRadToDeg = 57.2957795131f;
constexpr float kTwoPi = 6.28318530718f;
constexpr float kDroneSpeedMps = 6.0f;
constexpr float kDroneLoopSec = 28.0f;

const std::vector<glm::vec3>& patrolWaypoints() {
    static const std::vector<glm::vec3> pts = {
        {0.0f, 12.0f, 36.0f},    // Q0: above plaza fountain
        {-24.0f, 10.0f, 24.0f},  // Q1: above leisure pool
        {-24.0f, 12.0f, -6.0f},  // Q2: west promenade
        {0.0f, 16.0f, -12.0f},   // Q3: in front of hall
        {24.0f, 18.0f, -6.0f},   // Q4: above kiosk/slide approach
        {24.0f, 16.0f, 24.0f},   // Q5: above diving pool
    };
    return pts;
}

}  // namespace

class PoolZone : public Zone {
public:
    void init(Context& ctx) override {
        site_ = buildLayout(ctx.plot());

        staticScene_ = glGenLists(1);
        glNewList(staticScene_, GL_COMPILE);
        drawStaticScene(site_);
        glEndList();

        addSiteColliders(ctx, site_);

        EmitterConfig fountainCfg;
        fountainCfg.poolSize = 160;
        fountainCfg.origin = site_.fountain.position + glm::vec3{0.0f, 2.2f, 0.0f};
        fountainCfg.direction = glm::vec3{0.0f, 1.0f, 0.0f};
        fountainCfg.coneHalfAngleRad = 0.42f;
        fountainCfg.minSpeed = 4.2f;
        fountainCfg.maxSpeed = 6.2f;
        fountainCfg.minLife = 1.0f;
        fountainCfg.maxLife = 1.5f;
        fountainCfg.startSize = 0.11f;
        fountainCfg.endSize = 0.04f;
        fountainCfg.floorY = 0.50f;
        fountainCfg.continuous = true;
        fountainCfg.seed = 1401u;
        fountainParticles_.init(fountainCfg);

        EmitterConfig splashCfg;
        splashCfg.poolSize = 60;
        splashCfg.origin = glm::vec3{34.4f, 4.4f, 9.0f};
        splashCfg.direction = glm::normalize(glm::vec3{-0.55f, -0.84f, 0.0f});
        splashCfg.coneHalfAngleRad = 0.55f;
        splashCfg.minSpeed = 2.0f;
        splashCfg.maxSpeed = 4.2f;
        splashCfg.minLife = 0.7f;
        splashCfg.maxLife = 1.2f;
        splashCfg.startSize = 0.14f;
        splashCfg.endSize = 0.05f;
        splashCfg.floorY = -0.25f;
        splashCfg.continuous = false;
        splashCfg.seed = 1402u;
        splashParticles_.init(splashCfg);

        patrolPath_.build(patrolWaypoints(), true);
        diveTrack_.loadFromFile(ctx.assetPath("assets/springboard_dive.txt"));
        dive_ = diveTrack_.evaluate(0.0);
        lockerDoorDeg_.reset(-70.0f);
        hallDoorOffset_.reset(0.0f);
        bucketAngleDeg_.reset(0.0f);
        updateDrone(0.0f);
        updateCrane(0.0f);

        ctx.log("aquatic centre ready on plot " + ctx.plot().id);
    }

    void update(const Frame& frame) override {
        const float dt = std::min(frame.dt, 0.05f);
        animTime_ = static_cast<float>(frame.time);

        lockerDoorDeg_.update(dt);
        updateHallDoors(dt);
        updateBucket(dt);
        dive_ = diveTrack_.evaluate(frame.time);

        fountainParticles_.update(dt, true);
        if (bucketAngleDeg_.current > 45.0f) {
            splashParticles_.emitBurst(4);
        }
        splashParticles_.update(dt, false);
        updateCrane(animTime_);
        updateDrone(dt);
    }

    void draw(const Context&) const override {
        if (useDisplayList_)
            glCallList(staticScene_);
        else
            drawStaticScene(site_);

        drawKioskAwning(site_, swapOrder_);
        drawLockerDoor(site_, lockerDoorDeg_.current);
        drawDivingFlag(site_, animTime_);
        drawDiveCamCrane(crane_);
        drawPatrolDrone(drone_);
        drawTippingBucket(bucketAngleDeg_.current);
        drawHallSlidingDoors(site_, hallDoorOffset_.current);
        drawFloatingBuoys(site_, animTime_);
        drawSpringboardDive(site_, dive_);
        patrolPath_.drawDebug(showPath_);
        fountainParticles_.draw();
        splashParticles_.draw();
        if (showMarker_) {
            glPushMatrix();
            glTranslatef(kHandComputedVertex.x, kHandComputedVertex.y, kHandComputedVertex.z);
            setColor(palette::kMarker);
            shapes::sphere(kMarkerRadius, 10, 6);
            glPopMatrix();
        }
    }

    void reset() override {
        showMarker_ = false;
        swapOrder_ = false;
        useDisplayList_ = true;
        showPath_ = false;
        constantSpeed_ = true;
        animTime_ = 0.0f;
        droneDistance_ = 0.0f;
        droneUniformU_ = 0.0f;
        drone_.rotorAngleDeg = 0.0f;
        lockerOpen_ = true;
        lockerDoorDeg_.reset(-70.0f);
        hallDoorPhase_ = 0;
        hallDoorTimer_ = 0.0f;
        hallDoorOffset_.reset(0.0f);
        bucketPhase_ = 0;
        bucketTimer_ = 0.0f;
        bucketAngleDeg_.reset(0.0f);
        dive_ = diveTrack_.evaluate(0.0);
        fountainParticles_.reset();
        splashParticles_.reset();
        updateCrane(0.0f);
        updateDrone(0.0f);
    }

    void onKey(int key) override {
        // Phase 1: m (marker), o (order swap), l (display list)
        // Phase 2: g (locker door), p (Bezier path), c (constant speed), t (tipping bucket)
        if (key == 'm') showMarker_ = !showMarker_;          // the hand-computed vertex marker
        if (key == 'o') swapOrder_ = !swapOrder_;            // the transform-order experiment
        if (key == 'l') useDisplayList_ = !useDisplayList_;  // display list on/off, for F3 timing
        if (key == 'p') showPath_ = !showPath_;              // Bezier path + control polygon + B(0.5)
        if (key == 'c') constantSpeed_ = !constantSpeed_;    // constant-speed LUT vs uniform-t
        if (key == 'g') {
            lockerOpen_ = !lockerOpen_;
            lockerDoorDeg_.setTarget(lockerOpen_ ? -85.0f : 0.0f, 1.4f);
        }
        if (key == 't') {
            if (bucketPhase_ == 0) {
                bucketPhase_ = 1;
                bucketTimer_ = 0.0f;
                bucketAngleDeg_.setTarget(-8.0f, 0.45f);
            }
        }
    }

private:
    void updateHallDoors(float dt) {
        hallDoorOffset_.update(dt);
        hallDoorTimer_ += dt;
        if (hallDoorPhase_ == 0 && hallDoorTimer_ >= 2.0f) {
            hallDoorPhase_ = 1;
            hallDoorTimer_ = 0.0f;
            hallDoorOffset_.setTarget(1.6f, 1.5f);
        } else if (hallDoorPhase_ == 1 && !hallDoorOffset_.moving) {
            hallDoorPhase_ = 2;
            hallDoorTimer_ = 0.0f;
        } else if (hallDoorPhase_ == 2 && hallDoorTimer_ >= 1.5f) {
            hallDoorPhase_ = 3;
            hallDoorTimer_ = 0.0f;
            hallDoorOffset_.setTarget(0.0f, 1.5f);
        } else if (hallDoorPhase_ == 3 && !hallDoorOffset_.moving) {
            hallDoorPhase_ = 0;
            hallDoorTimer_ = 0.0f;
        }
    }

    void updateBucket(float dt) {
        bucketAngleDeg_.update(dt);
        bucketTimer_ += dt;
        if (bucketPhase_ == 0 && bucketTimer_ >= 3.0f) {
            bucketPhase_ = 1;
            bucketTimer_ = 0.0f;
            bucketAngleDeg_.setTarget(-8.0f, 0.45f);  // anticipation tilt back
        } else if (bucketPhase_ == 1 && !bucketAngleDeg_.moving) {
            bucketPhase_ = 2;
            bucketTimer_ = 0.0f;
            bucketAngleDeg_.setTarget(115.0f, 1.2f);  // dump inward over splash pool
        } else if (bucketPhase_ == 2 && !bucketAngleDeg_.moving) {
            bucketPhase_ = 3;
            bucketTimer_ = 0.0f;
        } else if (bucketPhase_ == 3 && bucketTimer_ >= 0.5f) {
            bucketPhase_ = 4;
            bucketTimer_ = 0.0f;
            bucketAngleDeg_.setTarget(0.0f, 1.8f);    // return upright
        } else if (bucketPhase_ == 4 && !bucketAngleDeg_.moving) {
            bucketPhase_ = 0;
            bucketTimer_ = 0.0f;
        }
    }
    void updateCrane(float t) {
        crane_.panDeg = 50.0f * std::sin(kTwoPi * t / 10.0f);
        crane_.boomPitchDeg = -10.0f + 25.0f * std::sin(kTwoPi * t / 7.0f) - dive_.diverY * 2.0f;
        crane_.headPitchDeg = -crane_.boomPitchDeg * 0.85f + 12.0f * std::sin(kTwoPi * t / 5.0f - 0.5f);
    }

    void updateDrone(float dt) {
        const glm::vec3 prevPos = drone_.position;
        if (constantSpeed_) {
            droneDistance_ += kDroneSpeedMps * dt;
        } else {
            droneUniformU_ += dt / kDroneLoopSec;
        }
        const PathSample sample = constantSpeed_ ? patrolPath_.sampleByDistance(droneDistance_)
                                                 : patrolPath_.sampleUniform(droneUniformU_);
        drone_.position = sample.position;
        drone_.yawDeg = std::atan2(sample.tangent.x, sample.tangent.z) * kRadToDeg;
        drone_.pitchDeg = -sample.tangent.y * 14.0f;
        drone_.rollDeg = 0.0f;

        const float instSpeed = (dt > 1e-5f) ? glm::length(drone_.position - prevPos) / dt : kDroneSpeedMps;
        const float rotorDegPerSec = 720.0f + 90.0f * std::min(instSpeed, 15.0f);
        drone_.rotorAngleDeg = std::fmod(drone_.rotorAngleDeg + rotorDegPerSec * dt, 360.0f);
    }

    SiteLayout site_;
    GLuint staticScene_ = 0;
    bool showMarker_ = false;
    bool swapOrder_ = false;
    bool useDisplayList_ = true;
    bool showPath_ = false;
    bool constantSpeed_ = true;
    float animTime_ = 0.0f;
    float droneDistance_ = 0.0f;
    float droneUniformU_ = 0.0f;
    bool lockerOpen_ = true;
    EasedValue lockerDoorDeg_;
    int hallDoorPhase_ = 0;
    float hallDoorTimer_ = 0.0f;
    EasedValue hallDoorOffset_;
    int bucketPhase_ = 0;
    float bucketTimer_ = 0.0f;
    EasedValue bucketAngleDeg_;
    KeyframeTrack diveTrack_;
    DiveKeyframe dive_;
    BezierPath patrolPath_;
    CraneState crane_;
    DroneState drone_;
    ParticleSystem fountainParticles_;
    ParticleSystem splashParticles_;
};

}  // namespace team14

CITYLAB_REGISTER_ZONE(team14::PoolZone);
