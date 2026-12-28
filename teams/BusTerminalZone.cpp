// team18 - Bus Terminal (Plot TR-6)

#include <cstddef>

#include <citylab/CityLab.h>

#include "CustomShapes.h"
#include "ReusableAssets.h"
#include "TerminalAnimation.h"
#include "TerminalInterior.h"
#include "TerminalStructures.h"
#include "TerminalTypes.h"

namespace team18 {

using namespace citylab;

class BusTerminalZone final : public Zone {
public:
    void init(Context& ctx) override {
        interiorTextures_ = createInteriorTextures(ctx);
        interiorList_ = buildInteriorDisplayList(interiorTextures_);

        groundShellList_ = glGenLists(1);
        glNewList(groundShellList_, GL_COMPILE);
        drawTerminalGroundShell(interiorTextures_);
        glEndList();

        upperTerminalList_ = glGenLists(1);
        glNewList(upperTerminalList_, GL_COMPILE);
        drawTerminalUpperHierarchy(interiorTextures_);
        glEndList();

        staticExteriorList_ = glGenLists(1);
        glNewList(staticExteriorList_, GL_COMPILE);
        drawGroundAndCirculation(ctx.plot(), interiorTextures_);
        drawCoveredBoardingPlatform(interiorTextures_);
        drawTicketKiosk();
        drawWaitingPavilion();
        drawTerminalSignPylon();
        drawVehicleAccessSigns(interiorTextures_);
        drawDecorativeFountain(interiorTextures_);
        drawAllReusableAssets(false);
        glEndList();

        welcomeCanopyList_ = glGenLists(1);
        glNewList(welcomeCanopyList_, GL_COMPILE);
        drawWelcomeBezierCanopy(interiorTextures_);
        glEndList();

        normalLinesList_ = glGenLists(1);
        glNewList(normalLinesList_, GL_COMPILE);
        drawCustomNormalsOverlay();
        glEndList();

        busLists_ = buildBusDisplayLists();
        terminalDynLists_ = buildTerminalDynamicLists();
        interiorDynLists_ = buildInteriorDynamicLists();

        prewarmDisplayLists();

        resetAnimations(anim_);

        // Keep the 10 m front gate strip (x in [-5, +5], z in [+42, +50]) clear of colliders.

        // Walkable ground slabs (height <= 0.45 m acts as step/floor rather than horizontal blocker)
        ctx.addCollider({-16.6f, 0.0f, 6.4f}, {16.6f, kInteriorFloorY + kTerminalPlinthY, 23.6f});
        ctx.addCollider({-22.0f, 0.0f, kPlatformCenterZ - kPlatformDepth * 0.5f},
                        {22.0f, kPlatformDeckY, kPlatformCenterZ + kPlatformDepth * 0.5f});

        // Main 2-Story Terminal overhead story (above walking height)
        ctx.addCollider({-16.6f, 4.26f, 6.6f}, {16.6f, 9.40f, 23.4f});

        // Main Terminal ground-floor perimeter walls with open front entrance and rear exit (x in [-2.3, +2.3])
        ctx.addCollider({-15.80f, 0.06f, 7.20f}, {-15.50f, 4.26f, 22.80f});  // West wall
        ctx.addCollider({15.50f, 0.06f, 7.20f}, {15.80f, 4.26f, 22.80f});    // East wall
        ctx.addCollider({-15.80f, 0.06f, 22.50f}, {-2.30f, 4.26f, 23.08f});  // Front wall left
        ctx.addCollider({2.30f, 0.06f, 22.50f}, {15.80f, 4.26f, 23.08f});    // Front wall right
        ctx.addCollider({-2.30f, 3.01f, 22.50f}, {2.30f, 4.26f, 23.08f});    // Front portal lintel
        ctx.addCollider({-15.80f, 0.06f, 6.92f}, {-2.30f, 4.26f, 7.50f});    // Rear wall left
        ctx.addCollider({2.30f, 0.06f, 6.92f}, {15.80f, 4.26f, 7.50f});      // Rear wall right
        ctx.addCollider({-2.30f, 3.01f, 6.92f}, {2.30f, 4.26f, 7.50f});      // Rear portal lintel

        // Interior concourse furniture & staff colliders
        const float zOff = kTerminalCenterZ;
        ctx.addCollider({-13.55f, 0.07f, zOff - 4.80f}, {-12.45f, 3.40f, zOff + 1.80f});  // Ticket counters
        ctx.addCollider({kTicketClerkX - 0.26f, 0.07f, zOff + kTicketClerkZ - 0.32f},
                        {kTicketClerkX + 0.26f, 1.85f, zOff + kTicketClerkZ + 0.32f});     // Standing clerk
        ctx.addCollider({kInfoDeskX - 1.60f, 0.07f, zOff + kInfoDeskZ - 0.50f},
                        {kInfoDeskX + 1.60f, 3.10f, zOff + kInfoDeskZ + 0.50f});           // Information desk
        ctx.addCollider({kInfoClerkX - 0.35f, 0.07f, zOff + kInfoClerkZ - 0.37f},
                        {kInfoClerkX + 0.35f, 1.65f, zOff + kInfoClerkZ + 0.37f});         // Seated clerk & chair
        ctx.addCollider({kAtmX - 0.45f, 0.07f, zOff + kAtmZ - 0.50f},
                        {kAtmX + 0.40f, 2.15f, zOff + kAtmZ + 0.50f});                     // ATM
        ctx.addCollider({kVendingX - 0.46f, 0.07f, zOff + kVendingZ - 0.70f},
                        {kVendingX + 0.50f, 2.20f, zOff + kVendingZ + 0.70f});             // Vending machine
        for (const auto& bench : kInteriorBenchRows) {
            ctx.addCollider({bench.x - 1.04f, 0.07f, zOff + bench.z - 0.30f},
                            {bench.x + 1.04f, 0.96f, zOff + bench.z + 0.30f});             // Waiting seats
        }
        ctx.addCollider({-9.90f, 0.07f, zOff - 6.00f},
                        {-3.70f, 1.40f, zOff - 4.80f});                                    // Baggage conveyor & scanner

        // Ticket & Information Kiosk
        ctx.addCollider({kKioskCenterX - 3.2f, 0.0f, kKioskCenterZ - 2.7f},
                        {kKioskCenterX + 3.2f, 4.0f, kKioskCenterZ + 2.7f});

        // Passenger Waiting Pavilion back/side glass walls (front +z remains walkable)
        ctx.addCollider({kWaitPavilionX - 4.0f, 0.0f, kWaitPavilionZ - 2.3f},
                        {kWaitPavilionX + 4.0f, 3.6f, kWaitPavilionZ - 1.9f});

        // Terminal Sign Pylon Landmark
        ctx.addCollider({kLandmarkX - 1.6f, 0.0f, kLandmarkZ - 0.9f},
                        {kLandmarkX + 1.6f, 6.5f, kLandmarkZ + 0.9f});

        // East Arrival Plaza Decorative Fountain
        ctx.addCollider({kFountainX - kFountainOuterRadius, 0.0f, kFountainZ - kFountainOuterRadius},
                        {kFountainX + kFountainOuterRadius, 2.2f, kFountainZ + kFountainOuterRadius});

        // Welcome Bezier Canopy 4 slender steel piers (keeps central walkway x in [-4.95, +4.95] open)
        for (const float px : {-5.15f, 5.15f}) {
            for (const float pz : {32.2f, 35.6f}) {
                ctx.addCollider({px - 0.20f, 0.0f, pz - 0.20f},
                                {px + 0.20f, kWelcomeCanopyBaseY + 0.25f, pz + 0.20f});
            }
        }

        // East Plaza Fountain cool-cyan floodlight mast
        ctx.addCollider({kFountainLightX - 0.22f, 0.0f, kFountainLightZ - 0.22f},
                        {kFountainLightX + 0.22f, kFountainLightY + 0.20f, kFountainLightZ + 0.22f});

        // Roadside BUS ENTRY and BUS EXIT sign posts flanking the gate throat
        ctx.addCollider({kEntrySignX - 0.25f, 0.0f, kEntrySignZ - 0.25f},
                        {kEntrySignX + 0.25f, 3.0f, kEntrySignZ + 0.25f});
        ctx.addCollider({kExitSignX - 0.25f, 0.0f, kExitSignZ - 0.25f},
                        {kExitSignX + 0.25f, 3.0f, kExitSignZ + 0.25f});

        // Boarding platform columns along z = -4
        for (const auto& col : kPlatformColumns) {
            ctx.addCollider({col.x - 0.5f, 0.0f, col.z - 0.5f},
                            {col.x + 0.5f, 4.8f, col.z + 0.5f});
        }

        // Static Coach Bus parked at Bay 1 (Bus 2 travels dynamically along the Bezier loop)
        const auto& parkedBus = kStaticBuses[0];
        ctx.addCollider({parkedBus.x - 1.5f, 0.0f, parkedBus.z - 5.6f},
                        {parkedBus.x + 1.5f, 3.4f, parkedBus.z + 5.6f});

        // Stylized Trees
        for (const auto& tree : kStylizedTrees) {
            ctx.addCollider({tree.x - 1.1f, 0.0f, tree.z - 1.1f},
                            {tree.x + 1.1f, 4.5f, tree.z + 1.1f});
        }

        // Boom barrier control pedestal
        ctx.addCollider({kBarrierX - 2.6f, 0.0f, kBarrierZ - 0.6f},
                        {kBarrierX - 1.7f, 1.3f, kBarrierZ + 0.6f});

        const auto continuity = verifyRouteContinuity();
        bool allRouteC1Ok = true;
        for (const auto& r : continuity) {
            allRouteC1Ok = allRouteC1Ok && r.passed;
        }
        const auto canopyC1 = verifyWelcomeCanopyC1();
        bool allCanopyC1Ok = true;
        for (const auto& s : canopyC1) {
            allCanopyC1Ok = allCanopyC1Ok && s.passed;
        }

        ctx.log("initialized team18 Bus Terminal on plot " + ctx.plot().id + " (route len " +
                std::to_string(static_cast<int>(computeTotalRouteLength())) + " m, routeC1=" +
                (allRouteC1Ok ? "PASS" : "FAIL") + ", canopyC1=" +
                (allCanopyC1Ok ? "PASS" : "FAIL") + ")");
    }

    void update(const Frame& frame) override {
        updateAnimations(anim_, frame);
    }

    void draw(const Context& ctx) const override {
        const Frame& frame = ctx.frame();
        setupPlotLighting(frame, anim_.busPos, anim_.busYawDeg);

        glCallList(staticExteriorList_);
        glCallList(welcomeCanopyList_);
        drawFountainFloodlightPole(frame.daylight);

        // Dynamic daytime sun shadows & nighttime point-light shadows
        drawDynamicShadows(frame, anim_.busPos, anim_.busYawDeg);

        // Parked Bus 1 at Bay 1
        const BusDoorRampState& bus1 = anim_.buses[0];
        drawCoachBus(kStaticBuses[0],
                     {bus1.door.currentValue, bus1.ramp.currentValue, bus1.rampTiltDeg,
                      bus1.steeringWheelDeg, 0.0f, 0.0f},
                     &busLists_, frame.daylight);

        // Moving Bus 2 following the 12-segment C1 cubic Bezier route (carries GL_LIGHT3 spotlight)
        const BusDoorRampState& bus2 = anim_.buses[1];
        BusPlacement movingBus = kStaticBuses[1];
        movingBus.x = anim_.busPos.x;
        movingBus.y = anim_.busPos.y;
        movingBus.z = anim_.busPos.z;
        movingBus.yawDeg = anim_.busYawDeg;
        drawCoachBus(movingBus,
                     {bus2.door.currentValue, bus2.ramp.currentValue, bus2.rampTiltDeg,
                      bus2.steeringWheelDeg, anim_.busWheelSpinDeg, anim_.busFrontSteerDeg},
                     &busLists_, frame.daylight);

        drawBusLaneBoomBarrier(anim_.barrierAngleDeg, &terminalDynLists_);
        if (anim_.showBezierPath) {
            drawBezierRouteOverlay();
        }
        drawMainTerminalHierarchy(interiorTextures_, interiorList_, groundShellList_, upperTerminalList_,
                                  frame.daylight, anim_.terminalDoorSlideM, anim_.conveyorOffsetM,
                                  anim_.conveyorRollerDeg, &terminalDynLists_, &interiorDynLists_);
        drawNightEmissiveOverlays(frame.daylight);
        drawFountainParticles(anim_, frame.daylight);
        if (anim_.showNormals && normalLinesList_ != 0) {
            glCallList(normalLinesList_);
        }

        disablePlotLighting();
    }

    void reset() override {
        resetAnimations(anim_);
    }

    void onKey(int key) override {
        // Keys '1' / '2': toggle Bus 1 / Bus 2 passenger door and boarding ramp independently.
        // Key 'b': toggle cubic Bezier route, control polygon, and control point markers.
        // Key 'n': toggle vertex/face normal vectors on custom shapes and curved surfaces.
        if (key == '1') {
            requestBusDoorToggle(anim_, 0);
        } else if (key == '2') {
            requestBusDoorToggle(anim_, 1);
        } else if (key == 'b') {
            toggleBezierVisualization(anim_);
        } else if (key == 'n') {
            toggleNormalVisualization(anim_);
        }
    }

private:
    void prewarmDisplayLists() const {
        glPushAttrib(GL_ALL_ATTRIB_BITS);
        glDisable(GL_LIGHTING);
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_NEVER);
        glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
        glDepthMask(GL_FALSE);

        auto warm = [](GLuint id) {
            if (id != 0) {
                glCallList(id);
            }
        };

        warm(interiorList_);
        warm(groundShellList_);
        warm(upperTerminalList_);
        warm(staticExteriorList_);
        warm(welcomeCanopyList_);
        warm(normalLinesList_);

        warm(busLists_.staticSkirt);
        warm(busLists_.staticBody);
        warm(busLists_.staticNeutral);
        warm(busLists_.staticGlass);
        warm(busLists_.wheelAssembly);
        warm(busLists_.steeringWheel);
        warm(busLists_.doorFrame);
        warm(busLists_.doorSkirt);
        warm(busLists_.doorGlass);
        warm(busLists_.rampThreshold);
        warm(busLists_.rampLeaf);

        warm(terminalDynLists_.slidingDoorOpaque);
        warm(terminalDynLists_.slidingDoorGlass);
        warm(terminalDynLists_.barrierBase);
        warm(terminalDynLists_.barrierArm);

        warm(interiorDynLists_.conveyorRoller);
        warm(interiorDynLists_.conveyorSlat);
        for (const GLuint luggageId : interiorDynLists_.luggage) {
            warm(luggageId);
        }

        glFinish();
        glPopAttrib();
    }

    InteriorTextures interiorTextures_{};
    GLuint interiorList_ = 0;
    GLuint groundShellList_ = 0;
    GLuint upperTerminalList_ = 0;
    GLuint staticExteriorList_ = 0;
    GLuint welcomeCanopyList_ = 0;
    GLuint normalLinesList_ = 0;
    BusDisplayLists busLists_{};
    TerminalDynamicLists terminalDynLists_{};
    InteriorDynamicLists interiorDynLists_{};
    TerminalAnimState anim_{};
};

}  // namespace team18

CITYLAB_REGISTER_ZONE(team18::BusTerminalZone);
