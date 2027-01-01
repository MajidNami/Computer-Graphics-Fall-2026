#include <array>
#include <cmath>
#include <fstream>

#include <citylab/CityLab.h>

#include "Aircraft.h"
#include "Geometry.h"
#include "Plaza.h"

namespace team07 {
namespace {

void paving(float left, float right, float back, float front, float height, const glm::vec3& tone) {
    drawPaving({(left + right) / 2.0f, height, (back + front) / 2.0f}, {right - left, front - back}, tone);
}

void drawApron(const glm::vec3& aircraft) {
    constexpr glm::vec3 curb{.78f, .74f, .62f};
    constexpr glm::vec3 asphalt{.22f, .25f, .26f};
    constexpr float apronHalfWidth = 10.1f;
    constexpr float apronHalfLength = 11.18f;
    constexpr float stepsOffset = 2.615f;
    paving(aircraft.x - apronHalfWidth, aircraft.x + apronHalfWidth, aircraft.z - apronHalfLength,
           aircraft.z + apronHalfLength, 0.020f, asphalt);
    for (float offset : {-9.58f, 9.58f}) {
        const float x = aircraft.x + offset;
        paving(x - 0.05f, x + 0.05f, aircraft.z - 10.72f, aircraft.z + 10.72f, 0.027f, curb);
    }
    for (float z : {-9.70f, -8.75f, 8.75f, 9.70f}) {
        paving(aircraft.x - 0.96f, aircraft.x + 0.96f, aircraft.z + z - 0.08f, aircraft.z + z + 0.08f, 0.028f, curb);
    }
    paving(aircraft.x - apronHalfWidth, aircraft.x - 4.65f, aircraft.z + stepsOffset - 0.12f,
           aircraft.z + stepsOffset + 0.12f, 0.029f, curb);
}

}  // namespace

class OfficePlot final : public citylab::Zone {
public:
    ~OfficePlot() override {
        if (lists_) glDeleteLists(lists_, 3 + kSouthLists);
    }

    void init(citylab::Context& ctx) override {
        const auto& plot = ctx.plot();
        towers_ = {{
            {{-0.156f * plot.width, kPodium, -0.17f * plot.depth}, true},
            {{0.156f * plot.width, kPodium, -0.06f * plot.depth}, false},
        }};
        finishes_.init(ctx);
        addPodiumColliders(ctx);
        aircraft_ = {0.273f * plot.width, kPodium, 0.234f * plot.depth};
        for (const Tower& tower : towers_) {
            addTowerColliders(ctx, tower);
        }
        addAircraftColliders(ctx, aircraft_);
        flightSkyline_ = ctx.loadTexture("assets/skyline.png");
        addGardenColliders(ctx);
        std::ifstream keys(ctx.assetPath("assets/lift.txt"));
        if (!motion_.init(keys)) ctx.log("Invalid lift.txt, parking the maintenance lift.");
        lists_ = glGenLists(3 + kSouthLists);
        if (lists_) {
            for (int detail = 0; detail < 2; ++detail) {
                glNewList(lists_ + detail, GL_COMPILE);
                drawGarden(plot, finishes_, aircraft_, detail == 1);
                drawApron(aircraft_);
                glEndList();
            }
            glNewList(lists_ + 2, GL_COMPILE);
            drawAircraft(aircraft_, finishes_.signs, flightSkyline_, -1, false);
            glEndList();
            towers_[1].lists = lists_ + 3;
            compileSouthLists(towers_[1].lists, finishes_);
        }
        reset();
    }

    void reset() override {
        motion_.reset();
        towers_[1].actions = {};
        views_ = {};
        aboard_ = false;
        ride_ = -1;
    }

    void onKey(int key) override {
        if (key == 'f') towers_[1].actions.use();
        if (key == 'b') views_.path = !views_.path;
        if (key == 'n') views_.normals = !views_.normals;
        if (key == 'l') motion_.open = !motion_.open;
        if (key == '1') views_.markers = !views_.markers;
        if (key == '2') views_.swapped = !views_.swapped;
        if (key == '3') views_.flat = !views_.flat;
        if (key == '4') views_.noMips = !views_.noMips;
        if (key == '5') views_.noAmbient = !views_.noAmbient;
        if (key == '6') views_.spot = (views_.spot + 1) % 4;
        if (key == 'p' && aboard_) ride_ = ride_ < 0 ? 0.f : -1.f;
    }

    void update(const citylab::Frame& frame) override {
        motion_.update(frame);
        towers_[1].actions.update(frame.cameraPosition - towers_[1].position, frame.dt);
        const auto local = frame.cameraPosition - aircraft_;
        aboard_ =
            std::abs(local.x) < 1.01f && local.z > -5.02f && local.z < 4.96f && local.y > 1.44f && local.y < 3.69f;
        if (ride_ >= 0) {
            ride_ += frame.dt;
            if (!aboard_ || ride_ >= kRideDuration) ride_ = -1;
        }
    }

    void draw(const citylab::Context& ctx) const override {
        if (ride_ >= 0) {
            drawAircraft(aircraft_, finishes_.signs, flightSkyline_, ride_);
            return;
        }
        const auto eye = ctx.frame().cameraPosition;
        const float night = 1 - ctx.frame().daylight;
        for (const Tower& tower : towers_) {
            const auto local = eye - tower.position;
            // Floors above the glazed storey are enclosed, including the apartment panorama.
            const float edge = tower.north ? 7.8f : kTowerHalfWidth;
            if (local.y > 7 && local.y < 23.38f && std::abs(local.x) < edge && std::abs(local.z) < edge) {
                drawTower(tower, ctx.frame(), finishes_, motion_, views_, night);
                return;
            }
        }
        drawPodium(ctx, finishes_);
        // Past the first bend the maze has no view of the plaza.
        if (eye.y < kPodium && eye.z < kPlazaFront - 10.f && std::abs(eye.x) < ctx.plot().width * .5f &&
            eye.z > -ctx.plot().depth * .5f)
            return;
        {
            const ModelMatrix plaza;
            glTranslatef(0, kPodium, 0);
            illuminate(motion_, views_, towers_, night);
            if (views_.noMips) {
                glBindTexture(GL_TEXTURE_2D, finishes_.panels);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            }
            const bool distant = glm::length(eye) > 70.f;
            if (lists_) glCallList(lists_ + distant);
            else {
                drawGarden(ctx.plot(), finishes_, aircraft_, distant);
                drawApron(aircraft_);
            }
            if (views_.noMips) {
                glBindTexture(GL_TEXTURE_2D, finishes_.panels);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
                glBindTexture(GL_TEXTURE_2D, 0);
            }
            drawShadows(ctx, towers_, aircraft_, motion_, views_, night);
            drawPromenade(motion_, night);
            if (night > 0) {
                glPushAttrib(GL_LIGHTING_BIT | GL_CURRENT_BIT);
                material(matte, kAqua * night);
                for (float x : {-9.58f, 9.58f})
                    for (int j = -4; j <= 4; ++j)
                        drawPaving({aircraft_.x + x, .05f, aircraft_.z + j * 2.5f}, {.23f, .4f}, kAqua);
                glPopAttrib();
            }
            drawFountain(motion_, views_, night);
            drawCourier(motion_, views_, night);
            if (views_.path) motion_.drawRoute();
        }
        if (lists_ && glm::length(eye - aircraft_) > 19) glCallList(lists_ + 2);
        else drawAircraft(aircraft_, finishes_.signs, flightSkyline_, ride_);
        if (views_.normals) drawAircraftNormals(aircraft_);
        if (views_.markers) marker(aircraft_ + glm::vec3{8.07f, 2.35f, -2.99f}, .17f);
        for (const Tower& tower : towers_) drawTower(tower, ctx.frame(), finishes_, motion_, views_, night);
    }

private:
    Motion motion_{};
    Views views_{};
    GLuint lists_{};
    std::array<Tower, 2> towers_{};
    glm::vec3 aircraft_{0.0f};
    Finishes finishes_;
    GLuint flightSkyline_{};
    bool aboard_{};
    float ride_{-1.f};
};

}  // namespace team07

CITYLAB_REGISTER_ZONE(team07::OfficePlot);
