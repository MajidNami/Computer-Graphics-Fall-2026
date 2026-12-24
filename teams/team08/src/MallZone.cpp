// team08 - Shopping Mall (plot CO-2)
//
// A three-storey glass mall crowned by a glass dome, a food court with a
// vaulted roof and a terrace, and a parking garage, around a boulevard and a
// fountain plaza that lead in from the street gate.
//
//     python3 tools/citylab.py run team08      build and walk straight to the plot
//     python3 tools/citylab.py check team08    the same checks the graders run
//
// Phase 2 brings it to life: a Ferris wheel turns on the roof, a kiddie
// train runs round the fountain on a Bezier loop, the fountain throws real
// jets of water (particles), the entrance doors open, a car drives out to the
// pick-up point and back through the garage boom, and sale banners sway.
//
// Keys at the plot:  G  open / close the mall's entrance doors (eased)
//                    P  show the train's Bezier path and control polygons
//                    O  swap two transforms of the garage barrier (order experiment)
//                    V  show the hand-computed awning vertex (report)
//                    F8 (the city) puts every motion back to its start

#include <memory>
#include <sstream>

#include <citylab/CityLab.h>
#include <glm/gtc/matrix_transform.hpp>

#include "Banners.h"
#include "Buildings.h"
#include "CustomShapes.h"
#include "EntranceDoors.h"
#include "FerrisWheel.h"
#include "FountainJets.h"
#include "GarageTraffic.h"
#include "KiddieTrain.h"
#include "Layout.h"
#include "Site.h"

namespace team08 {

using namespace citylab;

namespace {
// The front-left bottom corner of the food-court awning (vertex A of the
// unit wedge), worked out by hand in the report:
//     M = T(fc) . T(anchor) . T(p) . Rx(15) . T(-p) . S(21, 0.3, 2.2)
constexpr float kAwningVertexX = 16.500f;
constexpr float kAwningVertexY = 2.841f;
constexpr float kAwningVertexZ = 15.047f;

// The same matrix product, computed by glm, to check the hand calculation.
glm::vec3 awningVertexByMatrix(const SiteLayout& layout) {
    const float d = kAwningDepth, t = kAwningThickness;
    glm::mat4 M(1.0f);
    M = glm::translate(M, glm::vec3(layout.foodCourt.x, layout.foodCourt.y, layout.foodCourt.z));
    M = glm::translate(M, glm::vec3(0.0f, kAwningY, kFoodCourtDepth * 0.5f + d * 0.5f));
    M = glm::translate(M, glm::vec3(0.0f, t, -d * 0.5f));
    M = glm::rotate(M, glm::radians(kAwningTiltDegrees), glm::vec3(1.0f, 0.0f, 0.0f));
    M = glm::translate(M, glm::vec3(0.0f, -t, d * 0.5f));
    M = glm::scale(M, glm::vec3(kAwningWidth, t, d));
    return glm::vec3(M * glm::vec4(-0.5f, 0.0f, 0.5f, 1.0f));
}
}  // namespace

class MallZone : public Zone {
public:
    void init(Context& ctx) override {
        layout_ = std::make_unique<SiteLayout>(ctx.plot());
        dome_.build(kDomeRadius, kDomeHeight, 32, 12);  // Ry-revolved profile, computed once

        // Everything that never moves is compiled once into a display list.
        scenery_ = glGenLists(1);
        glNewList(scenery_, GL_COMPILE);
        drawSite(*layout_, dome_);
        drawMall(*layout_, dome_);
        drawFoodCourt(*layout_);
        drawGarage(*layout_);
        glEndList();

        addSiteColliders(ctx, *layout_);
        addBuildingColliders(ctx, *layout_);

        const glm::vec3 v = awningVertexByMatrix(*layout_);
        std::ostringstream msg;
        msg << "awning vertex by glm: (" << v.x << ", " << v.y << ", " << v.z << "), by hand: ("
            << kAwningVertexX << ", " << kAwningVertexY << ", " << kAwningVertexZ << ")";
        ctx.log(msg.str());

        // ---- Phase 2: the motions ----------------------------------------------
        ferris_.init();
        train_.init(*layout_);
        traffic_.init(*layout_);
        jets_.init();
        logPhase2(ctx);
    }

    // Every motion advances here, with frame.dt only; draw() just reads the state.
    void update(const Frame& frame) override {
        const float dt = frame.dt;
        ferris_.update(dt);
        doors_.update(dt);
        train_.update(dt);
        traffic_.update(dt);
        jets_.update(dt);
        banners_.update(dt);
    }

    void draw(const Context& ctx) const override {
        glCallList(scenery_);
        drawMallDoors(*layout_, doors_.degrees());
        drawBarrier(*layout_, traffic_.boomDegrees(), swappedOrder_);
        ferris_.draw(*layout_);
        banners_.draw(*layout_);
        train_.draw();
        traffic_.drawCar();
        if (showPath_) train_.drawPath();

        if (showVertex_) {  // a small sphere on the hand-computed vertex
            glPushMatrix();
            glTranslatef(kAwningVertexX, kAwningVertexY, kAwningVertexZ);
            glColor3f(1.0f, 0.1f, 0.6f);
            shapes::sphere(0.15f, 12, 8);
            glPopMatrix();
        }

        // The translucent droplets last, over everything that is opaque.
        glPushMatrix();
        glTranslatef(layout_->fountain.x, layout_->fountain.y, layout_->fountain.z);  // the fountain frame
        const Frame& now = ctx.frame();
        const glm::vec3 fountain(layout_->fountain.x, layout_->fountain.y, layout_->fountain.z);
        jets_.draw(now.cameraPosition - fountain, 0.35f + 0.65f * now.daylight);
        glPopMatrix();
    }

    // F8: every motion back to its starting state.
    void reset() override {
        swappedOrder_ = false;
        showVertex_ = false;
        showPath_ = false;
        ferris_.reset();
        doors_.reset();
        train_.reset();
        traffic_.reset();
        jets_.reset();
        banners_.reset();
    }

    void onKey(int key) override {
        if (key == 'o') swappedOrder_ = !swappedOrder_;
        if (key == 'v') showVertex_ = !showVertex_;
        if (key == 'g') doors_.toggle();
        if (key == 'p') showPath_ = !showPath_;
    }

private:
    // Numbers for the report, printed once in the city's terminal.
    void logPhase2(const Context& ctx) const {
        const anim::BezierPath& path = train_.path();
        const anim::CubicBezier& s0 = path.segment(0);
        const glm::vec3 bern = s0.point(0.5f), cast = s0.deCasteljau(0.5f);
        std::ostringstream msg;
        msg << "train path: " << path.segments() << " cubic segments, " << path.length()
            << " m, largest C1 mismatch at a joint " << path.largestJointMismatch() << " m, du/dt "
            << train_.parametersPerSecond() << " /s";
        ctx.log(msg.str());
        msg.str("");
        msg << "segment 0: P0 (" << s0.p0.x << ", " << s0.p0.z << ") P1 (" << s0.p1.x << ", " << s0.p1.z << ") P2 ("
            << s0.p2.x << ", " << s0.p2.z << ") P3 (" << s0.p3.x << ", " << s0.p3.z << "); B(0.5) Bernstein ("
            << bern.x << ", " << bern.z << "), de Casteljau (" << cast.x << ", " << cast.z << ")";
        ctx.log(msg.str());
        msg.str("");
        msg << "car cycle " << traffic_.cycleSeconds() << " s; legs ";
        for (int i = 0; i < 3; ++i) msg << traffic_.legLength(i) << " m in " << traffic_.legSeconds(i) << " s; ";
        msg << jets_.count() << " fountain particles";
        ctx.log(msg.str());
    }

    std::unique_ptr<SiteLayout> layout_;
    RevolvedDome dome_;
    GLuint scenery_ = 0;
    bool swappedOrder_ = false;
    bool showVertex_ = false;
    bool showPath_ = false;

    // Phase 2: one object per motion.
    FerrisWheel ferris_;
    EntranceDoors doors_;
    KiddieTrain train_;
    GarageTraffic traffic_;
    FountainJets jets_;
    SwayingBanners banners_;
};

}  // namespace team08

CITYLAB_REGISTER_ZONE(team08::MallZone);
