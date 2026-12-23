#include <citylab/CityLab.h>

#include "animation/BookDelivery.h"
#include "animation/Fountain.h"
#include "animation/LibraryDisplays.h"
#include "animation/LibraryMechanisms.h"
#include "animation/Orrery.h"

#include "scene/Ground.h"
#include "scene/LandscapeDetails.h"
#include "scene/Landscaping.h"
#include "scene/Layout.h"

#include "buildings/MainExterior.h"
#include "buildings/MainInterior.h"
#include "buildings/MainLibrary.h"

#include "buildings/ChildrenExterior.h"
#include "buildings/ChildrenLibrary.h"
#include "buildings/LibraryRoof.h"
#include "buildings/ReadingPavilion.h"

#include "objects/BonusGeometry.h"
#include "objects/HingedParts.h"
#include "objects/Landmark.h"

#include <stdexcept>
#include <vector>

namespace team03 {

using namespace citylab;

class MyZone : public Zone {
public:
    ~MyZone() override {
        if (staticList_ != 0) {
            glDeleteLists(staticList_, 1);
        }
    }

    void init(Context& ctx) override {
        layout_ = createLayout(ctx.plot());
        ground_ = createGroundPlan(layout_);
        gardens_ = createLandscaping(layout_, ground_);

        mainLibrary_ = createMainLibrary(layout_.mainLibrary);
        readingPavilion_ = createReadingPavilion(layout_.readingPavilion);
        childrenLibrary_ = createChildrenLibrary(layout_.childrenLibrary);
        libraryRoof_ = createLibraryRoof(mainLibrary_);
        mainDoor_ = createMainDoor(mainLibrary_.placement);
        childrenWindow_ = createChildrenWindow(childrenLibrary_.placement);
        bonusGeometry_ = createBonusGeometry(layout_);

        registerLandscapeDetailColliders(ctx, layout_);
        registerMainLibraryColliders(ctx, mainLibrary_);
        registerMainExteriorColliders(ctx, mainLibrary_.placement);
        registerReadingPavilionColliders(ctx, readingPavilion_);
        buildingParts::registerColliders(ctx, childrenLibrary_);
        registerChildrenExteriorColliders(ctx, childrenLibrary_.placement);
        registerLandmarkColliders(ctx, layout_.landmark);
        registerHingedCollider(ctx, mainLibrary_.placement, mainDoor_);
        registerHingedCollider(ctx, childrenWindow_.isDoor ? mainLibrary_.placement : childrenLibrary_.placement,
                               childrenWindow_);
        registerBonusColliders(ctx, bonusGeometry_);

        mechanisms_.init(layout_, ctx);
        orrery_.init(layout_, ctx);
        delivery_.init(layout_, ctx, gardens_);
        fountain_.init(layout_, ctx, gardens_);
        displays_.init(layout_, ctx);

        // The delivery court and fountain reposition garden beds before compilation.
        compileStaticScene();

        ctx.log("Public library initialized");

        ctx.log("Static geometry compiled into display list");
    }

    void draw(const Context&) const override {
        glCallList(staticList_);
        drawDynamicScene();
    }

    void update(const Frame& frame) override {
        mechanisms_.update(frame);
        orrery_.update(frame.time);
        delivery_.update(frame.time);
        fountain_.update(frame.dt);
        displays_.update(frame.time);
    }

    void onKey(int key) override {
        if (key == 'h') {
            mechanisms_.queueHatchToggle();
        } else if (key == 'b') {
            delivery_.queueOverlayToggle();
        }
    }

    void reset() override {
        mechanisms_.reset();
        orrery_.update(0.0);
        delivery_.reset();
        fountain_.reset();
        displays_.update(0.0);
    }

private:
    SceneLayout layout_{};

    GroundPlan ground_;

    std::vector<GardenBed> gardens_;

    MainLibraryModel mainLibrary_{};

    SecondaryBuildingModel readingPavilion_{};

    SecondaryBuildingModel childrenLibrary_{};

    LibraryRoofModel libraryRoof_{};

    HingedPart mainDoor_{};

    HingedPart childrenWindow_{};

    BonusGeometryModel bonusGeometry_{};

    LibraryMechanisms mechanisms_{};
    Orrery orrery_{};
    BookDelivery delivery_{};
    Fountain fountain_{};
    LibraryDisplays displays_{};

    GLuint staticList_ = 0;

    void compileStaticScene() {
        staticList_ = glGenLists(1);

        if (staticList_ == 0) {
            throw std::runtime_error("Failed to create scene display list");
        }

        glNewList(staticList_, GL_COMPILE);
        drawStaticScene();
        glEndList();
    }

    void drawDynamicScene() const {
        mechanisms_.drawDynamic();
        orrery_.drawDynamic();
        delivery_.drawDynamic();
        fountain_.drawDynamic();
        displays_.drawDynamic();
        delivery_.drawOverlay();
    }

    void drawStaticScene() const {
        drawGround(layout_, ground_);
        drawLandscaping(gardens_);
        drawLandscapeDetails(layout_, ground_, gardens_);

        drawMainLibrary(mainLibrary_);
        drawMainExterior(mainLibrary_.placement);
        drawMainInteriorDetails(mainLibrary_);
        drawReadingPavilion(readingPavilion_);
        buildingParts::draw(childrenLibrary_);
        drawChildrenExterior(childrenLibrary_.placement);
        drawLibraryRoof(libraryRoof_, mainLibrary_.placement);

        drawLandmark(layout_.landmark);
        drawHingedPart(mainLibrary_.placement, mainDoor_);
        drawHingedPart(childrenLibrary_.placement, childrenWindow_);
        drawBonusGeometry(bonusGeometry_);

        mechanisms_.drawStatic();
        orrery_.drawStatic();
        delivery_.drawStatic();
        fountain_.drawStatic();
        displays_.drawStatic();
    }
};

}  // namespace team03

CITYLAB_REGISTER_ZONE(team03::MyZone);
