// team02 - Science Museum
//
// Coordinates are plot-local metres: x across the frontage, z from the back
// (-) to the gate on the street (+), y up from the ground.
//
// Nothing here assumes the plot is 80 x 100 m. The plot size is read from
// ctx.plot() once in init(); buildings and paths are placed as
// fractions of the plot half-width / half-depth, so the same code works on a
// single or a double plot.
//
//     python3 tools/citylab.py run team02      build and walk straight to your plot
//     python3 tools/citylab.py check team02    the same checks the graders run
//
// The code is split into modules (all in this folder):
//   Config.h        every constant and data table
//   Layout.*        plot layout, paths, bench placement
//   Helpers.*       small drawing helpers (boxAt, flatAt, ...)
//   HandMade.*      vertex-by-vertex shapes (wedge, dome, crystal, tread, leaf, vault)
//   Motion.h        EasedValue (eased, retargetable motion)
//   Grounds.*       ground with mown stripes, paths, kerbs, plazas, benches
//   BigTree.*       the big tree in the cafe garden
//   TreeSeeds.*     helicopter seeds that fall from the big tree
//   Atom.*          atom sculpture and its electrons
//   Quadcopter.*    drone, landing pad and joystick console
//   Planetarium.*   planetarium building
//   Cafe.*          cafe, counter items, aquarium
//   Museum.*        museum shell, ground-floor exhibits, stair
//   Wing.*          physics department (front of the museum), its roof and the roof door
//   PhysicsHall.*   Tesla coil, ball tracks, Newton's cradle, prism bay
//   Fossils.*       fossil hall
//   Botanical.*     botanical hall on the upper floor
//   Doors.*         door leaves and the proximity doors
//   ParticleSystem.*  emitter, particle pool and Euler integrator
//   Fountain.*      the botanical fountain's water (particles, upper floor)
//   Sprinklers.*    rotary lawn sprinklers (particles, front lawns)
//   Bezier.*        cubic Bezier segments and closed C1 loops
//   Butterflies.*   five butterflies flying on Bezier loops (key b shows the paths)
//   MyZone.cpp      this file: owns the state and calls the modules

#include <citylab/CityLab.h>

#include "Atom.h"
#include "BigTree.h"
#include "Botanical.h"
#include "Butterflies.h"
#include "Cafe.h"
#include "Config.h"
#include "Doors.h"
#include "Fountain.h"
#include "Grounds.h"
#include "Layout.h"
#include "Museum.h"
#include "PhysicsHall.h"
#include "Planetarium.h"
#include "Quadcopter.h"
#include "Sprinklers.h"
#include "TreeSeeds.h"
#include "Wing.h"

namespace team02 {

using namespace citylab;

class MyZone : public Zone {
public:
    void init(Context& ctx) override {
        // Read the plot size once; everything below is derived from it.
        layout_ = makeLayout(ctx.plot());

        // Pictures for the cafe walls (loaded once, only allowed in init).
        TextureOptions art;
        art.repeat = false;
        for (int i = 0; i < kPaintingCount; ++i) {
            paintings_[i] = ctx.loadTexture(kPaintings[i].file, art);
        }

        // Pictures for the botanical signs (same folder, same loader). A missing
        // file gives texture 0 and the sign shows a plain placeholder panel.
        for (int i = 0; i < kSignImageCount; ++i) {
            signTextures_[i] = ctx.loadTexture(kSignImages[i], art);
        }

        benches_ = makeBenches(layout_);
        drone_.init(layout_);
        physics_.init();
        fountain_.init();
        butterflies_.init(ctx);
        sprinklers_.init(layout_);
        seeds_.init(layout_, {{layout_.treeX, layout_.treeZ, 1.0f}});
        planDoor_.place(layout_.planX, kFloorY, layout_.planZ + kWallRadius);   // entrance faces the gate
        museumDoor_.place(layout_.museumX, kMuseumBase * kMuseumScale, layout_.museumZ + kSlideZ * kMuseumScale);
        physicsDoor_.place(layout_.museumX, kMuseumBase * kMuseumScale,
                           layout_.museumZ + (kSlideZ + kWingL) * kMuseumScale);
        roofDoor_.place(layout_.roofDoorX, layout_.roofY, layout_.roofDoorZ);

        // Everything that never moves goes into a display list, built once.
        scenery_ = glGenLists(1);
        glNewList(scenery_, GL_COMPILE);
        drawScenery();
        glEndList();

        // What the visitor cannot walk through.
        addAtomCollider(ctx, layout_);
        addConsoleCollider(ctx, drone_);
        addBigTreeCollider(ctx, layout_);
        addGardenTableColliders(ctx, layout_);
        addBenchColliders(ctx, benches_);
        addPlanetariumColliders(ctx, layout_);
        addCafeColliders(ctx, layout_);
        addAquariumCollider(ctx, layout_);
        addMuseumColliders(ctx, layout_);
        addPhysicsWingColliders(ctx, layout_);
        addStairColliders(ctx, layout_);
        addPhysicsHallColliders(ctx, layout_);
        addBotanicalColliders(ctx, layout_);
        addSprinklerColliders(ctx, sprinklers_);

        ctx.log("hello from " + ctx.teamId() + " on plot " + ctx.plot().id);
    }

    void update(const Frame& frame) override {
        animTime_ = static_cast<float>(frame.time);
        electrons_.update(frame.dt);
        drone_.update(frame.dt);
        planDoor_.update(frame.dt, frame.cameraPosition);
        museumDoor_.update(frame.dt, frame.cameraPosition);
        physicsDoor_.update(frame.dt, frame.cameraPosition);
        roofDoor_.update(frame.dt, frame.cameraPosition);
        fountain_.update(frame.dt);
        butterflies_.update(frame.dt);
        sprinklers_.update(frame.dt);
        seeds_.update(frame.dt);
    }

    void reset() override {
        animTime_ = 0.0f;
        electrons_.reset();
        drone_.reset();
        planDoor_.reset();
        museumDoor_.reset();
        physicsDoor_.reset();
        roofDoor_.reset();
        fountain_.reset();
        butterflies_.reset();
        sprinklers_.reset();
        seeds_.reset();
    }

    void onKey(int key) override {
        drone_.press(key);
        butterflies_.press(key);
    }

    void draw(const Context&) const override {
        glCallList(scenery_);
        drawCafeAnimations(layout_, animTime_);
        physics_.draw(layout_, animTime_);
        electrons_.draw(layout_.atomX, layout_.atomZ);
        drone_.draw();
        sprinklers_.draw();
        seeds_.draw();
        drawUpperFloorLife();
        drawPlanetariumDoors(layout_, planDoor_);
        drawRoofDoor(layout_, roofDoor_);
        drawMuseumDoors(layout_, museumDoor_);   // glass, so drawn last
        glPushMatrix();
        glTranslatef(0.0f, 0.0f, kWingL * kMuseumScale);   // same doors on the front of physics
        drawMuseumDoors(layout_, physicsDoor_);
        glPopMatrix();
    }

private:
    // Fountain water and butterflies live in the upper-floor frame of the museum:
    // move the museum and they follow.
    void drawUpperFloorLife() const {
        glPushMatrix();
        glTranslatef(layout_.museumX, kMuseumFloor2 * kMuseumScale, layout_.museumZ);
        glScalef(kMuseumScale, kMuseumScale, kMuseumScale);
        fountain_.draw();
        butterflies_.draw();
        glPopMatrix();
    }

    // Everything that never moves; recorded once into a display list.
    void drawScenery() const {
        // Some boxes are scaled non-uniformly; keep normals unit length.
        glEnable(GL_NORMALIZE);

        drawGround(layout_);
        drawBigTree(layout_);
        drawGardenTables(layout_);
        drawBenches(benches_);
        drawAtomLandmark(layout_);
        drone_.drawStatic();
        drawPlanetarium(layout_);
        drawCafe(layout_, paintings_);
        drawMuseum(layout_, signTextures_);
        physics_.drawStatic(layout_);
        sprinklers_.drawStatic();
    }

    Layout layout_;
    GLuint scenery_ = 0;
    float animTime_ = 0.0f;   // seconds; changed only in update() and reset()
    GLuint paintings_[kPaintingCount] = {};
    GLuint signTextures_[kSignImageCount] = {};
    std::vector<BenchSpec> benches_;
    Electrons electrons_;
    DoorMotion planDoor_;
    DoorMotion museumDoor_;
    DoorMotion physicsDoor_;
    DoorMotion roofDoor_;
    Quadcopter drone_;
    PhysicsHall physics_;
    FountainWater fountain_;
    Butterflies butterflies_;
    Sprinklers sprinklers_;
    TreeSeeds seeds_;
};

}  // namespace team02

CITYLAB_REGISTER_ZONE(team02::MyZone);
