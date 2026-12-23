#include <citylab/CityLab.h>
#include "AnimatedFacilities.h"
#include "AnimatedFlags.h"
#include "Architecture.h"
#include "BroadcastCamera.h"
#include "Facilities.h"
#include "Geometry.h"
#include "Interior.h"
#include "Landscape.h"
#include "MatchAnimation.h"
#include "Particles.h"
#include "Pitch.h"
#include "Roof.h"
#include "Seating.h"
#include "Spidercam.h"

namespace team12 {
namespace {

void enablePitchSpotlight(glm::vec3 position, float nightLight, float celebration, float pulse) {
    const GLfloat location[] = {position.x, position.y, position.z, 1.0f};
    const auto aim = glm::normalize(-position);
    const GLfloat direction[] = {aim.x, aim.y, aim.z};
    const GLfloat color[] = {1.55f*nightLight + .82f*celebration,
                             1.55f*nightLight + (.11f+.56f*pulse)*celebration,
                             1.48f*nightLight + (.18f+.53f*pulse)*celebration, 1};
    const GLfloat ambient[] = {0.09f * nightLight, 0.09f * nightLight, 0.09f * nightLight, 1.0f};
    glLightfv(GL_LIGHT1, GL_POSITION, location);
    glLightfv(GL_LIGHT1, GL_SPOT_DIRECTION, direction);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, color);
    glLightfv(GL_LIGHT1, GL_AMBIENT, ambient);
    glLightf(GL_LIGHT1, GL_SPOT_CUTOFF, 70.0f);
    glLightf(GL_LIGHT1, GL_SPOT_EXPONENT, 0.65f);
    glEnable(GL_LIGHT1);
}

}  // namespace

class StadiumZone final : public citylab::Zone {
public:
    void init(citylab::Context& ctx) override {
        layout_ = makeStadiumLayout(ctx.plot());
        pitch_ = makePitch(layout_);
        shell_ = makeStadiumShell(layout_, ctx);
        roof_ = makeStadiumRoof(layout_, ctx);
        interior_ = makeStadiumInterior(layout_);
        bowl_ = makeSeatingBowl(layout_, ctx);
        grounds_ = makeGrounds(layout_, ctx);
        facilities_ = makeFacilities(layout_, ctx);
        animatedFacilities_.init(ctx, layout_);
        flags_.init(layout_);
        match_.init(layout_, pitch_);
        const auto ball = pitchPointInStadium(layout_, match_.ballPosition());
        crane_.init(layout_, ball);
        spidercam_.init(layout_, ball);
        fountain_.init(layout_, ctx);
        floodlight_ = {0.0f, layout_.roofHeight - 3.0f, layout_.innerSize.y * 0.45f};

        groundsList_.compile([&] { drawGrounds(); });
        facadeLists_.compile(shell_);
        roofList_.compile([&] { drawStadiumRoof(roof_); });
        roofSignLists_.compile(roof_);
        bowlList_.compile([&] { drawSeatingBowl(bowl_); });
        interiorList_.compile([&] { drawInterior(); });
        ledList_.compile([&] { drawInteriorLeds(interior_, StadiumCelebration{}); });
        pitchList_.compile([&] { drawPitch(layout_, pitch_); });
        reset();
    }

    void update(const citylab::Frame& frame) override {
        animatedFacilities_.update(frame, commands_.shutter, commands_.admit, commands_.vehicle);
        flags_.update(frame.time);
        const auto goal = match_.update(frame.dt, commands_.shot);
        const auto ball = pitchPointInStadium(layout_, match_.ballPosition());
        crane_.update(ball);
        spidercam_.update(frame.dt, ball, commands_.cruise);
        celebration_.update(frame.dt, goal);
        const bool scored = goal.scorer != Scorer::None;
        if (scored) updateScoreboard(roof_, celebration_, score_, announcement_);
        fountain_.update(frame.dt, scored);
        if (commands_.curve) showCurve_ = !showCurve_;
        commands_ = {};
    }

    void reset() override {
        commands_ = {};
        showCurve_ = false;
        animatedFacilities_.reset();
        flags_.reset();
        match_.reset();
        const auto ball = pitchPointInStadium(layout_, match_.ballPosition());
        crane_.update(ball);
        spidercam_.reset(ball);
        celebration_ = {};
        updateScoreboard(roof_, celebration_, score_, announcement_);
        fountain_.reset();
    }

    void onKey(int key) override {
        switch (key) {
            case 't': commands_.shutter = !commands_.shutter; break;
            case 'p': commands_.curve = !commands_.curve; break;
            case 'v': commands_.cruise = !commands_.cruise; break;
            case 'g': commands_.admit = true; break;
            case 'b': commands_.shot = Shot::Bayern; break;
            case 'n': commands_.shot = Shot::Barcelona; break;
            case 'j': commands_.shot = Shot::Post; break;
            case 'k': commands_.shot = Shot::Crossbar; break;
            case 'l': commands_.shot = Shot::Wide; break;
            case 'm': commands_.vehicle = true; break;
        }
    }

    void draw(const citylab::Context& ctx) const override {
        groundsList_.draw([&] { drawGrounds(); });
        animatedFacilities_.draw(layout_);
        flags_.draw();
        fountain_.draw(ctx.frame().cameraPosition);

        const ScopedMatrix stadiumFrame;
        const auto& center = layout_.stadiumCenter;
        glTranslatef(center.x, center.y, center.z);
        glRotatef(layout_.stadiumYawDegrees, 0.0f, 1.0f, 0.0f);
        const float nightLight = 1.0f - glm::smoothstep(0.04f, 0.26f, ctx.frame().daylight);
        const float strength = celebration_.strength();
        facadeLists_.draw(shell_, nightLight, strength, celebration_.pulse());
        roofList_.draw([&] { drawStadiumRoof(roof_); });
        roofSignLists_.draw(roof_, nightLight, celebration_);
        drawScoreboardContent(roof_, score_, announcement_, celebration_.active());
        bowlList_.draw([&] { drawSeatingBowl(bowl_); });
        interiorList_.draw([&] { drawInterior(); });
        if (strength > 0) drawInteriorLeds(interior_, celebration_);
        else ledList_.draw([&] { drawInteriorLeds(interior_, celebration_); });
        crane_.draw();
        spidercam_.draw(showCurve_);
        // The pitch and match demonstration share the field spotlight.
        glPushAttrib(GL_LIGHTING_BIT);
        if (nightLight > 0.0f || strength > 0.0f) {
            enablePitchSpotlight(floodlight_, nightLight, strength, celebration_.pulse());
        }
        pitchList_.draw([&] { drawPitch(layout_, pitch_); });
        match_.draw(layout_, pitch_);
        glPopAttrib();
    }

private:
    struct Commands {
        bool shutter = false;
        bool curve = false;
        bool cruise = false;
        bool admit = false;
        Shot shot = Shot::None;
        bool vehicle = false;
    };

    void drawGrounds() const {
        drawLandscape(layout_, grounds_);
        drawFacilities(layout_, facilities_);
    }

    void drawInterior() const {
        drawStadiumInterior(interior_);
        drawPlayerTunnel(layout_);
    }

    StadiumLayout layout_{};
    PitchScene pitch_;
    StadiumShell shell_;
    StadiumRoof roof_;
    StadiumInterior interior_;
    SeatingBowl bowl_;
    StadiumGrounds grounds_;
    StadiumFacilities facilities_{};
    AnimatedFacilities animatedFacilities_;
    BroadcastCamera crane_;
    Spidercam spidercam_;
    AnimatedFlags flags_;
    MatchAnimation match_;
    StadiumCelebration celebration_;
    ScoreText score_;
    ScoreText announcement_;
    ParticleFountain fountain_;
    Commands commands_;
    bool showCurve_ = false;
    glm::vec3 floodlight_{};
    DisplayList groundsList_;
    ArchitectureLists facadeLists_;
    DisplayList roofList_;
    RoofSignLists roofSignLists_;
    DisplayList bowlList_;
    DisplayList interiorList_;
    DisplayList ledList_;
    DisplayList pitchList_;
};

}  // namespace team12

CITYLAB_REGISTER_ZONE(team12::StadiumZone);
