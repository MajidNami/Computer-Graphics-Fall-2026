// team11 - Auto Show (car exhibition), plot CO-5.  Phase 1: build the plot.
//
// What is where:
//   Layout.*        the plan of the plot as DATA (poses, rectangles, spots)
//   Ground.*        lawn, plaza, paths, test-drive circuit, red carpet, hedges,
//                   and the scenery placed from the plan (trees, lamps, flags...)
//   Hall.*          the showroom hall: a 3-level tree of coordinate systems
//   ServiceCenter.* workshop with the hand-made saw-tooth roof
//   PitTower.*      two-floor tower with a dome (surface of revolution)
//   Landmark.*      the giant wheel sculpture, seen from the street
//   Displays.*      hill-climb ramp (rotation about a hinge) and outdoor turntable
//   Car.*           our own car model, drawn 13 times
//   Props.*         our own tree, recursive tree, lamp, flag, column, board...
//   CustomShapes.*  shapes modelled vertex by vertex with glBegin/glEnd
//
// draw() only draws. Everything that needs to be computed once (the plan, the
// colliders, the display lists) is done in init().

#include <citylab/CityLab.h>

#include "Displays.h"
#include "Animation.h"
#include "Ground.h"
#include "Hall.h"
#include "Landmark.h"
#include "Layout.h"
#include "PitTower.h"
#include "ServiceCenter.h"

namespace team11 {

using namespace citylab;

namespace {

// Bonus 1: keep all static geometry in display lists. Set to false to draw the
// same geometry in immediate mode (to compare the draw time, F3).
constexpr bool kUseDisplayLists = true;

// Report: a red ball at the plot-space position of one vertex that was worked
// out by hand (see README.md, "Hand calculation of one vertex").
constexpr bool kShowVerificationMarker = false;
constexpr glm::vec3 kVerificationVertex{-21.5341f, 4.5056f, -8.2395f};

}  // namespace

class AutoShowZone : public Zone {
public:
    void init(Context& ctx) override {
        plan_ = makeSitePlan(ctx.plot());
        animation_.setPlotBounds(ctx.plot().width, ctx.plot().depth, ctx.plot().height);
        animation_.reset();

        hall::addColliders(ctx, plan_.hall);
        service::addColliders(ctx, plan_.serviceCenter);
        pit::addColliders(ctx, plan_.pitTower);
        landmark::addColliders(ctx, plan_.landmark);
        displays::addColliders(ctx, plan_.hillClimb, plan_.outdoorTurntable);
        addSceneryColliders(ctx, plan_);

        if (kUseDisplayLists) {
            solidList_ = glGenLists(2);
            glassList_ = solidList_ + 1;
            glNewList(solidList_, GL_COMPILE);
            drawSolid();
            glEndList();
            glNewList(glassList_, GL_COMPILE);
            drawGlass();
            glEndList();
        }
        // Cache the two moving cars' local geometry so moving their transforms
        // costs a single list call per frame instead of rebuilding every part.
        animationLists_ = glGenLists(2);
        glNewList(animationLists_, GL_COMPILE);
        {
            CarSpec demoCar;
            demoCar.style = CarStyle::Sport;
            demoCar.paint = {0.08f, 0.62f, 0.78f};
            drawCar(demoCar);
        }
        glEndList();
        glNewList(animationLists_ + 1, GL_COMPILE);
        {
            CarSpec coupe;
            coupe.style = CarStyle::Sport;
            coupe.paint = palette::kYellow;
            coupe.doorAjarDegrees = 45.0f;
            drawCar(coupe);
        }
        glEndList();
    }

    void update(const Frame& frame) override {
        animation_.update(frame.dt, frame.time);
    }

    void reset() override { animation_.reset(); }

    void onKey(int key) override { animation_.onKey(static_cast<char>(key)); }

    void draw(const Context& /*ctx*/) const override {
        if (kUseDisplayLists) {
            glCallList(solidList_);
            glCallList(glassList_);
        } else {
            drawSolid();
            drawGlass();
        }
        // Animated geometry is deliberately excluded from the static display lists.
        displays::drawOutdoorTurntableCar(plan_.outdoorTurntable, animation_.turntableYawDegrees(), animationLists_ + 1);
        drawAnimations(animation_, plan_.circuit, animationLists_);
    }

private:
    // Everything solid, in the order: ground, scenery, structures.
    void drawSolid() const {
        drawGround(plan_);
        drawScenery(plan_);
        hall::draw(plan_.hall, Pass::Opaque);
        service::draw(plan_.serviceCenter, Pass::Opaque);
        pit::draw(plan_.pitTower, Pass::Opaque);
        landmark::draw(plan_.landmark);
        displays::drawHillClimb(plan_.hillClimb);
        displays::drawOutdoorTurntableBase(plan_.outdoorTurntable);
        if (kShowVerificationMarker) {
            glPushMatrix();
            glTranslatef(kVerificationVertex.x, kVerificationVertex.y, kVerificationVertex.z);
            setColor({1.0f, 0.0f, 1.0f});
            shapes::sphere(0.2f, 10, 6);
            glPopMatrix();
        }
    }

    // The glass of every structure, last, blended, without writing depth.
    void drawGlass() const {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        hall::draw(plan_.hall, Pass::Glass);
        service::draw(plan_.serviceCenter, Pass::Glass);
        pit::draw(plan_.pitTower, Pass::Glass);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }

    SitePlan plan_;
    AnimationState animation_;
    GLuint solidList_ = 0;
    GLuint glassList_ = 0;
    GLuint animationLists_ = 0;
};

}  // namespace team11

CITYLAB_REGISTER_ZONE(team11::AutoShowZone);
