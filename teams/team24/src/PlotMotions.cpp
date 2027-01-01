#include "PlotMotions.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>

#include "AdminBuilding.h"
#include "Gatehouse.h"
#include "Watchtower.h"

namespace team24 {

using namespace citylab;

// ================================================================== RadarMotion ===================
//
// Transform tree (each line is the matrix that is multiplied on the right of its parent):
//   plot
//    +- Cellblock root      T(cellblock.x, 0, cellblock.z) * R_y(cellblock.yaw)
//        +- radar deck      T(kLocalX, kDeckY, kLocalZ)
//            +- turntable   R_y(theta1(t))                      <- joint 1, theta1 = 60 deg/s * t
//                +- dish    T(0, kPivot, 0) * R_x(theta2(t))     <- joint 2, theta2 from the keyframe file
//                    +- feed horn   T(0, 0.12, 0.62)

void RadarMotion::init(Context& ctx) {
    keys_.clear();
    std::ifstream file(ctx.assetPath("assets/radar_nod.txt"));
    std::string line;
    while (std::getline(file, line)) {
        const size_t hash = line.find('#');
        if (hash != std::string::npos) line.erase(hash);
        std::istringstream in(line);
        Key k{};
        if (in >> k.t_s >> k.pitch_deg) keys_.push_back(k);
    }
    std::sort(keys_.begin(), keys_.end(), [](const Key& a, const Key& b) { return a.t_s < b.t_s; });
    if (keys_.size() < 2 || keys_.front().t_s != 0.0f) {
        ctx.log("assets/radar_nod.txt missing or invalid: using the built-in nod keyframes");
        keys_ = {{0.0f, 6.0f}, {2.0f, 42.0f}, {4.0f, 26.0f}, {6.0f, 48.0f}, {8.0f, 6.0f}};
    } else {
        ctx.log("radar nod: " + std::to_string(keys_.size()) + " keyframes read from assets/radar_nod.txt");
    }
    reset();
}

void RadarMotion::reset() {
    turntable_deg_ = 0.0f;
    dish_pitch_deg_ = keys_.empty() ? 26.0f : keys_.front().pitch_deg;
}

void RadarMotion::update(double time) {
    turntable_deg_ = std::fmod(radar::kTurnRate_degPerS * static_cast<float>(time), 360.0f);

    if (keys_.size() < 2) return;
    const float period = keys_.back().t_s;
    const float t = std::fmod(static_cast<float>(time), period);
    size_t i = 0;
    while (i + 2 < keys_.size() && t >= keys_[i + 1].t_s) ++i;
    const Key& a = keys_[i];
    const Key& b = keys_[i + 1];
    const float u = (b.t_s > a.t_s) ? (t - a.t_s) / (b.t_s - a.t_s) : 1.0f;
    dish_pitch_deg_ = motion::lerp(a.pitch_deg, b.pitch_deg, motion::smoothstep(u));   // eased between keys
}

void RadarMotion::draw(const CellblockSpec& cb) const {
    glPushMatrix();
    // level 1: Cellblock root, then the radar deck on its roof
    glTranslatef(cb.x, 0.0f, cb.z);
    glRotatef(cb.yawDeg, 0.0f, 1.0f, 0.0f);
    glTranslatef(radar::kLocalX_m, radar::kDeckY_m, radar::kLocalZ_m);

    // level 2: turntable, turning about the mast axis (the vertical line through the deck centre)
    glPushMatrix();
    glRotatef(turntable_deg_, 0.0f, 1.0f, 0.0f);
    glColor3fv(palette::kConcreteDark);
    glPushMatrix();
    glTranslatef(0.0f, radar::kPivotAboveDeck_m - 0.30f, 0.0f);
    shapes::cylinder(0.50f, 0.14f, 12, true);
    glPopMatrix();
    // two yoke posts that carry the dish axle
    glColor3fv(palette::kSteelDark);
    for (const float sx : {-1.0f, 1.0f}) {
        glPushMatrix();
        glTranslatef(sx * 1.16f, radar::kPivotAboveDeck_m - 0.10f, 0.0f);
        glScalef(0.10f, 0.78f, 0.12f);
        shapes::box(1.0f, 1.0f, 1.0f);
        glPopMatrix();
    }
    glPushMatrix();
    glTranslatef(0.0f, radar::kPivotAboveDeck_m - 0.30f, 0.0f);
    glScalef(2.30f, 0.06f, 0.12f);
    shapes::box(1.0f, 1.0f, 1.0f);
    glPopMatrix();

    // level 3: the dish, nodding about the horizontal axle: T(pivot) * R_x(theta2) about the axle line
    glPushMatrix();
    glTranslatef(0.0f, radar::kPivotAboveDeck_m, 0.0f);
    glRotatef(dish_pitch_deg_, 1.0f, 0.0f, 0.0f);
    glColor3fv(palette::kBarrierWhite);
    glPushMatrix();
    glScalef(2.20f, 0.42f, 0.28f);
    shapes::box(1.0f, 1.0f, 1.0f);
    glPopMatrix();
    // level 4: feed horn on the front of the dish; it moves with the dish
    glColor3fv(palette::kSafetyRed);
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 0.42f);
    glScalef(0.10f, 0.10f, 0.52f);
    shapes::box(1.0f, 1.0f, 1.0f);
    glPopMatrix();
    glPopMatrix();

    glPopMatrix();
    glPopMatrix();
}

// ================================================================== SearchlightMotion =============

// Distance along the ray to the first building box it enters (slab test), or maxDist if none.
float SearchlightMotion::firstHit(const glm::vec3& o, const glm::vec3& d, float maxDist) {
    struct Box { glm::vec3 lo, hi; };
    static const Box kBuildings[] = {
        {{-19.0f, 0.0f, -35.5f}, {19.0f, 19.5f, -22.5f}},     // Cellblock
        {{-27.5f, 0.0f, 8.0f}, {-16.5f, 9.0f, 24.0f}},        // Administration building
        {{7.6f, 0.0f, 32.9f}, {12.8f, 4.8f, 38.1f}},          // east gatehouse
        {{-12.8f, 0.0f, 32.9f}, {-7.6f, 4.8f, 38.1f}},        // west gatehouse
    };
    float best = maxDist;
    for (const Box& b : kBuildings) {
        float t0 = 0.0f, t1 = best;
        bool hit = true;
        for (int a = 0; a < 3 && hit; ++a) {
            if (std::fabs(d[a]) < 1e-6f) {
                hit = o[a] >= b.lo[a] && o[a] <= b.hi[a];
            } else {
                float ta = (b.lo[a] - o[a]) / d[a], tb = (b.hi[a] - o[a]) / d[a];
                if (ta > tb) std::swap(ta, tb);
                t0 = std::max(t0, ta);
                t1 = std::min(t1, tb);
                hit = t0 <= t1;
            }
        }
        if (hit) best = std::min(best, t0);
    }
    return best;
}

void SearchlightMotion::reset(const std::array<WatchtowerSpec, 4>&) {
    for (Lamp& l : lamps_) l = Lamp{};
    int i = 0;
    for (Lamp& l : lamps_) {
        const float side = (i++ % 2 == 0) ? -1.0f : 1.0f;
        l.yaw_deg = -side * 18.0f;   // the phase 1 pose
        l.pitch_deg = 28.0f;
    }
    night_ = 0.0f;
}

void SearchlightMotion::update(float dt, const std::array<WatchtowerSpec, 4>& towers, const glm::vec3& target,
                               float daylight) {
    night_ = std::min(1.0f, std::max(0.0f, 1.0f - daylight));
    for (size_t t = 0; t < towers.size(); ++t) {
        const WatchtowerSpec& tw = towers[t];
        const float rad = tw.yawDeg * motion::kDegToRad;
        const float c = std::cos(rad), s = std::sin(rad);
        for (int k = 0; k < 2; ++k) {
            const float side = (k == 0) ? -1.0f : 1.0f;
            // target in the tower frame (inverse of  T(tower) * R_y(yaw)),  minus the lamp mount
            const glm::vec3 d = target - glm::vec3{tw.x, 0.0f, tw.z};
            const glm::vec3 local{c * d.x - s * d.z - side * searchlight::kMount_m.x, d.y - searchlight::kMount_m.y,
                                  s * d.x + c * d.z - searchlight::kMount_m.z};
            const float horizontal = std::sqrt(local.x * local.x + local.z * local.z);
            const float wantYaw = std::atan2(local.x, local.z) * motion::kRadToDeg;
            // positive pitch tilts the lamp DOWN (R_x(+) takes +z to -y)
            float wantPitch = std::atan2(-local.y, horizontal) * motion::kRadToDeg;
            wantPitch = std::max(-80.0f, std::min(80.0f, wantPitch));

            Lamp& lamp = lamps_[t * 2 + static_cast<size_t>(k)];
            lamp.yaw_deg = motion::approachDegrees(lamp.yaw_deg, wantYaw, dt, searchlight::kTrackLag_s);
            lamp.pitch_deg = motion::approachDegrees(lamp.pitch_deg, wantPitch, dt, searchlight::kTrackLag_s);
            lamp.beamLength_m = std::max(3.0f, glm::length(local));

            // The beam must stop at a wall instead of passing through it: cast the lamp's CURRENT
            // pointing ray (in plot coordinates) against the big buildings and cut the beam there.
            const float ya = lamp.yaw_deg * motion::kDegToRad, pa = lamp.pitch_deg * motion::kDegToRad;
            const glm::vec3 dirT{std::sin(ya) * std::cos(pa), -std::sin(pa), std::cos(ya) * std::cos(pa)};
            const glm::vec3 mount{side * searchlight::kMount_m.x, searchlight::kMount_m.y + 0.28f,
                                  searchlight::kMount_m.z};
            const glm::vec3 org{tw.x + c * mount.x + s * mount.z, mount.y, tw.z - s * mount.x + c * mount.z};
            const glm::vec3 dir{c * dirT.x + s * dirT.z, dirT.y, -s * dirT.x + c * dirT.z};
            lamp.beamLength_m = std::min(lamp.beamLength_m, std::max(1.0f, firstHit(org, dir, lamp.beamLength_m)));
        }
    }
}

void SearchlightMotion::drawLamps(const std::array<WatchtowerSpec, 4>& towers) const {
    for (size_t t = 0; t < towers.size(); ++t) {
        for (int k = 0; k < 2; ++k) {
            const float side = (k == 0) ? -1.0f : 1.0f;
            const Lamp& lamp = lamps_[t * 2 + static_cast<size_t>(k)];
            glPushMatrix();
            glTranslatef(towers[t].x, 0.0f, towers[t].z);
            glRotatef(towers[t].yawDeg, 0.0f, 1.0f, 0.0f);
            glTranslatef(side * searchlight::kMount_m.x, searchlight::kMount_m.y, searchlight::kMount_m.z);
            drawSearchlight(lamp.pitch_deg, lamp.yaw_deg);   // yaw joint, then pitch joint (phase 1 hierarchy)
            glPopMatrix();
        }
    }
}

void SearchlightMotion::drawBeams(const std::array<WatchtowerSpec, 4>& towers) const {
    if (night_ < 0.03f) return;   // by day the beams are invisible: draw nothing
    glPushAttrib(GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT | GL_CURRENT_BIT | GL_COLOR_BUFFER_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);   // additive: light adds up
    glDepthMask(GL_FALSE);
    constexpr int kSides = 8;
    for (size_t t = 0; t < towers.size(); ++t) {
        for (int k = 0; k < 2; ++k) {
            const float side = (k == 0) ? -1.0f : 1.0f;
            const Lamp& lamp = lamps_[t * 2 + static_cast<size_t>(k)];
            glPushMatrix();
            glTranslatef(towers[t].x, 0.0f, towers[t].z);
            glRotatef(towers[t].yawDeg, 0.0f, 1.0f, 0.0f);
            glTranslatef(side * searchlight::kMount_m.x, searchlight::kMount_m.y, searchlight::kMount_m.z);
            glRotatef(lamp.yaw_deg, 0.0f, 1.0f, 0.0f);
            glTranslatef(0.0f, 0.28f, 0.0f);
            glRotatef(lamp.pitch_deg, 1.0f, 0.0f, 0.0f);
            glTranslatef(0.0f, 0.0f, 0.23f);   // the lens
            glBegin(GL_TRIANGLES);
            for (int i = 0; i < kSides; ++i) {
                const float a0 = 2.0f * kPi * static_cast<float>(i) / kSides;
                const float a1 = 2.0f * kPi * static_cast<float>(i + 1) / kSides;
                glColor4f(1.0f, 0.95f, 0.70f, searchlight::kBeamAlphaAtNight * night_);
                glVertex3f(0.0f, 0.0f, 0.0f);
                glColor4f(1.0f, 0.95f, 0.70f, 0.0f);
                glVertex3f(searchlight::kBeamRadius_m * std::cos(a0), searchlight::kBeamRadius_m * std::sin(a0),
                           lamp.beamLength_m);
                glVertex3f(searchlight::kBeamRadius_m * std::cos(a1), searchlight::kBeamRadius_m * std::sin(a1),
                           lamp.beamLength_m);
            }
            glEnd();
            glPopMatrix();
        }
    }
    glPopAttrib();
}

// ================================================================== BoomBarrierMotion =============

BoomBarrierMotion::BoomBarrierMotion()
    : angle_(barrier::kLowered_deg, barrier::kMoveDuration_s, motion::EasedValue::Curve::Anticipated) {}

void BoomBarrierMotion::reset() { angle_.reset(); }

void BoomBarrierMotion::update(double time) {
    // a repeating 30 s duty cycle: raised from 10 s to 17 s, lowered the rest of the time
    const float phase = std::fmod(static_cast<float>(time), barrier::kCyclePeriod_s);
    const bool raised = phase >= barrier::kRaiseAt_s && phase < barrier::kLowerAt_s;
    angle_.moveTo(raised ? barrier::kRaised_deg : barrier::kLowered_deg, time);
    angle_.update(time);
}

void BoomBarrierMotion::draw(const std::array<GatehouseSpec, 2>& gatehouses) const {
    for (const GatehouseSpec& g : gatehouses) drawGatehouseBarrier(g, angle_.value());
}

// ================================================================== EntryDoorMotion ===============

EntryDoorMotion::EntryDoorMotion()
    : angle_(entrydoor::kOpen_deg, entrydoor::kMoveDuration_s, motion::EasedValue::Curve::Smoothstep) {}

void EntryDoorMotion::reset() {
    angle_.reset();
    open_ = true;
}

void EntryDoorMotion::toggle(double time) {
    open_ = !open_;
    angle_.update(time);   // bring the value up to date, so the new move starts exactly where the door is
    angle_.moveTo(open_ ? entrydoor::kOpen_deg : entrydoor::kClosed_deg, time);
}

void EntryDoorMotion::update(double time) { angle_.update(time); }

void EntryDoorMotion::draw(const AdminBuildingSpec& admin) const { drawAdminEntryDoor(admin, angle_.value()); }

// ================================================================== CctvMotion ====================

void CctvMotion::init(Context& ctx) {
    for (int i = 0; i < cctv::kCount; ++i) {
        const float x = cctv::kPoleX_m[i], z = cctv::kPoleZ_m[i];
        ctx.addCollider({x - 0.15f, 0.0f, z - 0.15f}, {x + 0.15f, cctv::kPoleHeight_m, z + 0.15f});
    }
    reset();
}

void CctvMotion::reset() { update(0.0); }

void CctvMotion::update(double time) {
    for (int i = 0; i < cctv::kCount; ++i) {
        // periodic motion  x(t) = c + A sin(2 pi t / T + phi)
        pan_deg_[static_cast<size_t>(i)] =
            cctv::kPan_centre_deg +
            cctv::kPan_amplitude_deg *
                std::sin(2.0f * kPi * static_cast<float>(time) / cctv::kPan_period_s + cctv::kPhase_rad[i]);
    }
}

void CctvMotion::draw() const {
    for (int i = 0; i < cctv::kCount; ++i) {
        glPushMatrix();
        glTranslatef(cctv::kPoleX_m[i], 0.0f, cctv::kPoleZ_m[i]);
        // the pole and its base
        glColor3fv(palette::kConcreteDark);
        shapes::cylinder(0.26f, 0.18f, 10, true);
        glColor3fv(palette::kSteelDark);
        shapes::cylinder(0.07f, cctv::kPoleHeight_m, 8, true);
        // pan joint at the top, then the tilted camera housing
        glTranslatef(0.0f, cctv::kPoleHeight_m, 0.0f);
        glRotatef(pan_deg_[static_cast<size_t>(i)] + (cctv::kPoleX_m[i] < 0.0f ? 90.0f : -90.0f), 0.0f, 1.0f, 0.0f);
        glColor3fv(palette::kBarrierWhite);
        glPushMatrix();
        glTranslatef(0.0f, 0.12f, 0.0f);
        glRotatef(cctv::kTilt_deg, 1.0f, 0.0f, 0.0f);
        glPushMatrix();
        glScalef(0.26f, 0.24f, 0.62f);
        shapes::box(1.0f, 1.0f, 1.0f);
        glPopMatrix();
        glColor3fv(palette::kTowerGlass);
        glTranslatef(0.0f, 0.0f, 0.33f);
        glScalef(0.18f, 0.18f, 0.05f);
        shapes::box(1.0f, 1.0f, 1.0f);
        glPopMatrix();
        glPopMatrix();
    }
}

}  // namespace team24
