#pragma once

// Phase 2 - the motions of the Central Prison plot, one small class each.
// update() changes state, draw() only reads it. Every constant carries its unit in its name.
//
//   RadarMotion       hierarchy: Cellblock root -> radar deck -> turntable (yaw) -> dish (pitch)
//   SearchlightMotion 8 searchlights on the watchtowers; they aim at the patrol drone
//   BoomBarrierMotion twin gate barriers; they lift on a timer (eased, with anticipation)
//   EntryDoorMotion   the Administration door; swings on a key press (eased, re-targetable)
//   CctvMotion        4 pan-tilt cameras that sweep sinusoidally with different phases

#include <array>
#include <vector>

#include <citylab/CityLab.h>

#include "MotionMath.h"
#include "PrisonTypes.h"

namespace team24 {

// ---------------------------------------------------------------- radar (hierarchy) ---------------
namespace radar {
// The spire stands on the Cellblock roof, in the Cellblock's own frame.
constexpr float kLocalX_m = -10.50f, kLocalZ_m = -0.80f;
constexpr float kDeckY_m = 18.0f + 0.28f + 10.6f;      // roof top + lattice height = 28.88 m
constexpr float kPivotAboveDeck_m = 1.55f;             // dish pivot above the deck
constexpr float kTurnRate_degPerS = 60.0f;             // joint 1: 10 turns per minute
constexpr float kNodPeriod_s = 8.0f;                   // joint 2: one nod cycle (keyframe file length)
}  // namespace radar

class RadarMotion {
public:
    void init(citylab::Context& ctx);   // reads assets/radar_nod.txt (keyframes), else uses defaults
    void update(double time);
    void reset();
    void draw(const CellblockSpec& cellblock) const;

    float turntableDeg() const { return turntable_deg_; }
    float dishPitchDeg() const { return dish_pitch_deg_; }

private:
    struct Key { float t_s; float pitch_deg; };
    std::vector<Key> keys_;
    float turntable_deg_ = 0.0f;
    float dish_pitch_deg_ = 0.0f;
};

// ---------------------------------------------------------------- searchlights --------------------
namespace searchlight {
constexpr glm::vec3 kMount_m{2.02f, 9.65f, 2.02f};     // +-x mirrored; in the tower frame
constexpr float kTrackLag_s = 0.40f;                   // how slowly a lamp follows its target
constexpr float kBeamRadius_m = 0.9f;                  // beam radius at its far end
constexpr float kBeamAlphaAtNight = 0.30f;
}  // namespace searchlight

class SearchlightMotion {
public:
    void update(float dt, const std::array<WatchtowerSpec, 4>& towers, const glm::vec3& target, float daylight);
    void reset(const std::array<WatchtowerSpec, 4>& towers);
    void drawLamps(const std::array<WatchtowerSpec, 4>& towers) const;   // opaque
    void drawBeams(const std::array<WatchtowerSpec, 4>& towers) const;   // blended (night only)

private:
    static float firstHit(const glm::vec3& origin, const glm::vec3& dir, float maxDist);
    struct Lamp {
        float yaw_deg = 0.0f;
        float pitch_deg = 28.0f;
        float beamLength_m = 10.0f;
    };
    std::array<Lamp, 8> lamps_{};
    float night_ = 0.0f;
};

// ---------------------------------------------------------------- boom barriers -------------------
namespace barrier {
constexpr float kLowered_deg = -42.0f;       // the phase 1 pose (arm 42 degrees up)
constexpr float kRaised_deg = -90.0f;        // straight up: 48 degrees of travel about the hinge
constexpr float kMoveDuration_s = 1.8f;
constexpr float kCyclePeriod_s = 30.0f;
constexpr float kRaiseAt_s = 10.0f, kLowerAt_s = 17.0f;   // inside every cycle
}  // namespace barrier

class BoomBarrierMotion {
public:
    BoomBarrierMotion();
    void update(double time);
    void reset();
    float angleDeg() const { return angle_.value(); }
    void draw(const std::array<GatehouseSpec, 2>& gatehouses) const;
private:
    motion::EasedValue angle_;
};

// ---------------------------------------------------------------- Administration door -------------
namespace entrydoor {
constexpr float kOpen_deg = 82.0f;       // the phase 1 pose
constexpr float kClosed_deg = 0.0f;
constexpr float kMoveDuration_s = 1.6f;
}  // namespace entrydoor

class EntryDoorMotion {
public:
    EntryDoorMotion();
    void toggle(double time);          // key press: start (or reverse) the move from where the door is now
    void update(double time);
    void reset();
    float angleDeg() const { return angle_.value(); }
    void draw(const AdminBuildingSpec& admin) const;
private:
    motion::EasedValue angle_;
    bool open_ = true;
};

// ---------------------------------------------------------------- CCTV (periodic motion) ----------
namespace cctv {
constexpr int kCount = 4;
constexpr float kPoleHeight_m = 5.2f;
constexpr float kPan_centre_deg = 0.0f;       // c
constexpr float kPan_amplitude_deg = 55.0f;   // A
constexpr float kPan_period_s = 12.0f;        // T
constexpr float kTilt_deg = 22.0f;
// pole positions (x, z) around the central plaza, plot-local metres
constexpr float kPoleX_m[kCount] = {-6.5f, 6.5f, -6.5f, 6.5f};
constexpr float kPoleZ_m[kCount] = {14.0f, 14.0f, -10.0f, -10.0f};
constexpr float kPhase_rad[kCount] = {0.0f, 1.5707963f, 3.1415927f, 4.7123890f};   // phi = 0, 90, 180, 270 deg
}  // namespace cctv

class CctvMotion {
public:
    void init(citylab::Context& ctx);   // registers the pole colliders
    void update(double time);
    void reset();
    void draw() const;
    float panDeg(int i) const { return pan_deg_[static_cast<size_t>(i)]; }
private:
    std::array<float, cctv::kCount> pan_deg_{};   // x(t) = c + A sin(2 pi t / T + phi)
};

}  // namespace team24
