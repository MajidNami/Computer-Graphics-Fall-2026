#include <cmath>
#include "Textures.h"
#include "Materials.h"
#include <citylab/CityLab.h>
#include "AnimatedFacilities.h"
#include "AnimatedFlags.h"
#include "Architecture.h"
#include "BroadcastCamera.h"
#include "Facilities.h"
#include "Geometry.h"
#include "Interior.h"
#include "Landscape.h"
#include "Lighting.h"
#include "MatchAnimation.h"
#include "Particles.h"
#include "Pitch.h"
#include "Roof.h"
#include "Seating.h"
#include "SecurityBooth.h"
#include "Shadows.h"
#include "Spidercam.h"

namespace team12 {
class StadiumZone final : public citylab::Zone {
public:
    void init(citylab::Context& ctx) override {
        layout_ = makeStadiumLayout(ctx.plot());
        textures_ = makeStadiumTextures(ctx);
        pitch_ = makePitch(layout_);
        shell_ = makeStadiumShell(layout_, ctx, textures_.concrete, textures_.adverts);
        roof_ = makeStadiumRoof(layout_, ctx, textures_.membrane);
        interior_ = makeStadiumInterior(layout_, textures_.adverts);
        bowl_ = makeSeatingBowl(layout_, ctx, textures_.adverts);
        registerSpectatorCirculation(layout_, ctx);
        grounds_ = makeGrounds(layout_, ctx);
        facilities_ = makeFacilities(layout_, ctx);
        animatedFacilities_.init(ctx, layout_);
        booth_.init(ctx, layout_);
        flags_.init(layout_);
        match_.init(layout_, pitch_);
        const auto ball = pitchPointInStadium(layout_, match_.ballPosition());
        crane_.init(layout_, ball);
        spidercam_.init(layout_, ball);
        fountain_.init(layout_, ctx, textures_.stone);

        GLint stencilBits = 0;
        glGetIntegerv(GL_STENCIL_BITS, &stencilBits);
        hasStencil_ = stencilBits > 0;
        pavementList_.compile([&] { drawPavement(); });
        groundsList_.compile([&] { drawGrounds(); });
        brakeLenses_.compile([&] { drawParkingLenses(layout_.parking, true, true); });
        parkedLenses_.compile([&] {
            drawParkingLenses(layout_.parking, false, false);
            drawParkingLenses(layout_.parking, true, false);
        });
        headLenses_.compile([&] { drawParkingLenses(layout_.parking, false, true); });
        facadeLists_.compile(shell_);
        roofList_.compile([&] { drawStadiumRoof(roof_); });
        roofSignLists_.compile(roof_);
        bowlList_.compile([&] { drawSeatingBowl(bowl_, false); });
        coarseBowlList_.compile([&] { drawSeatingBowl(bowl_, true); });
        concourseList_.compile([&] { drawSpectatorCirculation(layout_, textures_.paving); });
        spectatorSignsList_.compile([&] { drawSpectatorSigns(layout_, facilities_.wayfinding); });
        treadLightsList_.compile([&] { drawTreadLights(bowl_); });
        interiorList_.compile([&] { drawInterior(); });
        crowdList_.compile([&] { drawSpectators(bowl_,false); });
        coarseCrowdList_.compile([&] { drawSpectators(bowl_,true); });
        pitchList_.compile([&] { drawPitch(layout_, pitch_, textures_.turf, textures_.cushions); });
        reset();
    }

    void update(const citylab::Frame& frame) override {
        animatedFacilities_.update(frame, commands_.shutter, commands_.admit, commands_.vehicle);
        flags_.update(frame.time);
        if (commands_.hood) tunnelHood_.toggle(1.0f);
        tunnelHood_.update(frame.dt);
        animationPhase_ = static_cast<float>(std::fmod(frame.time, 120.0));
        const int seconds = static_cast<int>(std::fmod(frame.time, 121.0));
        if (seconds != clockSeconds_) {
            clockSeconds_ = seconds;
            updateScoreClock(roof_, seconds);
        }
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
        showNormals_ = false;
        coarseStrips_ = false;
        tunnelHood_ = {};
        animationPhase_ = 0;
        clockSeconds_ = 0;
        updateScoreClock(roof_, 0);
        spotlightStudy_ = 0;
        showShadows_ = true;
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
            case 'y': commands_.hood = !commands_.hood; break;
            case 't': commands_.shutter = !commands_.shutter; break;
            case 'u': showShadows_ = !showShadows_; break;
            case 'i': spotlightStudy_ = (spotlightStudy_ + 1) % 4; break;
            case 'o': coarseStrips_ = !coarseStrips_; break;
            case 'h': showNormals_ = !showNormals_; break;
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
        const float nightLight = stadiumNightStrength(ctx.frame().daylight);
        const float strength = celebration_.strength();
        applyStadiumLights(layout_, nightLight, spidercam_.lensFrame(), strength,
                          celebration_.pulse(), spotlightStudy_);
        const ScopedMaterial base{matte};
        setShowingNormals(showNormals_);
        pavementList_.draw([&] { drawPavement(); });
        if (showShadows_) {
            drawStadiumShadows(layout_, grounds_, ctx.frame(), animatedFacilities_.parkingCar(),
                               animatedFacilities_.entryArm(layout_), glm::vec3(crane_.lensFrame()[3]),
                               nightLight, hasStencil_);
        }
        groundsList_.draw([&] { drawGrounds(); });
        animatedFacilities_.draw(layout_, nightLight);
        booth_.draw(nightLight, animationPhase_, animatedFacilities_.entryGreen());
        flags_.draw();
        fountain_.draw();
        drawFacilityLights(layout_, nightLight);
        drawLandscapeLights(layout_, grounds_, nightLight);
        {
            const ScopedMaterial lamps{emissive, glm::vec3{.26f,.20f,.10f} * nightLight};
            headLenses_.draw([&] { drawParkingLenses(layout_.parking, false, true); });
        }
        {
            const ScopedMaterial lamps{emissive, glm::vec3{.24f,.018f,.012f} * nightLight};
            brakeLenses_.draw([&] { drawParkingLenses(layout_.parking, true, true); });
        }

        parkedLenses_.draw([&] {
            drawParkingLenses(layout_.parking, false, false);
            drawParkingLenses(layout_.parking, true, false);
        });
        drawStadium(nightLight, strength);
        fountain_.drawWater(ctx.frame().time, nightLight);
        fountain_.drawSpray(ctx.frame().cameraPosition);
        drawFacilityGlass(layout_, ctx.frame().cameraPosition);
        booth_.drawGlass(ctx.frame().cameraPosition);
        setShowingNormals(false);
    }

private:
    struct Commands {
        bool shutter = false;
        bool hood = false;
        bool curve = false;
        bool cruise = false;
        bool admit = false;
        Shot shot = Shot::None;
        bool vehicle = false;
    };

    void drawPavement() const {
        drawLandscapeGround(layout_, grounds_, textures_.paving, textures_.lawn, textures_.concrete);
        drawFacilitiesGround(layout_, facilities_, textures_.asphalt, textures_.concrete);
    }

    void drawGrounds() const {
        drawLandscape(layout_, grounds_, textures_.wood, textures_.stone);
        drawFacilities(layout_, facilities_, textures_);
    }

    void drawStadium(float nightLight, float strength) const {
        const ScopedMatrix stadiumFrame;
        const auto& center = layout_.stadiumCenter;
        glTranslatef(center.x, center.y, center.z);
        glRotatef(layout_.stadiumYawDegrees, 0.0f, 1.0f, 0.0f);
        facadeLists_.draw(shell_, nightLight, celebration_.facadeWave());
        roofList_.draw([&] { drawStadiumRoof(roof_); });
        roofSignLists_.draw(roof_, nightLight);
        drawScoreboardContent(roof_, score_, announcement_, celebration_.active());
        const auto& seats = coarseStrips_ ? coarseBowlList_ : bowlList_;
        seats.draw([&] { drawSeatingBowl(bowl_, coarseStrips_); });
        concourseList_.draw([&] { drawSpectatorCirculation(layout_, textures_.paving); });
        {
            const ScopedMaterial glow{emissive,glm::vec3{.24f,.21f,.17f}*nightLight};
            spectatorSignsList_.draw([&] { drawSpectatorSigns(layout_, facilities_.wayfinding); });
        }
        {
            const ScopedMaterial glow{emissive,glm::vec3{.51f,.35f,.17f}*nightLight};
            treadLightsList_.draw([&] { drawTreadLights(bowl_); });
        }
        interiorList_.draw([&] { drawInterior(); });
        drawInteriorLeds(interior_, celebration_, animationPhase_*1.25f);
        {
            const ScopedMatrix crowd;
            glTranslatef(0, .06f*strength*(1.f+std::sin(animationPhase_*9.f)), 0);
            const auto& stripsCrowd = coarseStrips_ ? coarseCrowdList_ : crowdList_;
            stripsCrowd.draw([&] { drawSpectators(bowl_,coarseStrips_); });
        }
        drawTunnelHood(layout_, tunnelHood_.value());
        drawTunnelLights(layout_, nightLight);
        crane_.draw(nightLight);
        pitchList_.draw([&] { drawPitch(layout_, pitch_, textures_.turf, textures_.cushions); });
        if (showShadows_) drawPitchShadows(layout_, pitch_, glm::vec3(crane_.lensFrame()[3]), nightLight, hasStencil_);
        flags_.drawPitchCorners(layout_);
        match_.draw(layout_, pitch_);
        spidercam_.draw(showCurve_, nightLight);
    }

    void drawInterior() const {
        drawStadiumInterior(interior_);
        drawPlayerTunnel(layout_, textures_.concrete);
    }

    StadiumLayout layout_{};
    StadiumTextures textures_;
    PitchScene pitch_;
    StadiumShell shell_;
    StadiumRoof roof_;
    StadiumInterior interior_;
    SeatingBowl bowl_;
    StadiumGrounds grounds_;
    StadiumFacilities facilities_{};
    AnimatedFacilities animatedFacilities_;
    SecurityBooth booth_;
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
    bool showNormals_ = false;
    bool coarseStrips_ = false;
    int spotlightStudy_ = 0;
    bool showShadows_ = true;
    bool hasStencil_ = false;
    DisplayList pavementList_;
    DisplayList groundsList_;
    DisplayList brakeLenses_, headLenses_, parkedLenses_;
    ArchitectureLists facadeLists_;
    DisplayList roofList_;
    RoofSignLists roofSignLists_;
    DisplayList bowlList_;
    DisplayList concourseList_;
    DisplayList spectatorSignsList_;
    DisplayList treadLightsList_;
    DisplayList coarseBowlList_;
    DisplayList interiorList_;
    DisplayList crowdList_;
    DisplayList coarseCrowdList_;
    EasedAngle tunnelHood_;
    float animationPhase_ = 0.0f;
    int clockSeconds_ = 0;
    DisplayList pitchList_;
};

}  // namespace team12

CITYLAB_REGISTER_ZONE(team12::StadiumZone);
