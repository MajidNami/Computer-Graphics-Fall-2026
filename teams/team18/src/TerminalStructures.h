#pragma once

#include <citylab/CityLab.h>

#include "TerminalInterior.h"

namespace team18 {

// Base ground, asphalt apron, bus lanes, markings, plazas, walkways, and medians.
void drawGroundAndCirculation(const citylab::PlotInfo& plot);

// Draws the ground-floor architectural shell (ramps, walls, pilasters, portals, tracks, glazing).
void drawTerminalGroundShell();

// Reusable compiled OpenGL display lists for animated terminal door leaves and boom barrier.
struct TerminalDynamicLists {
    GLuint slidingDoorOpaque = 0;  // steel door frame + orange push bar (reused 4x/frame)
    GLuint slidingDoorGlass = 0;   // glazed door pane (inherits caller color/alpha, reused 4x/frame)
    GLuint barrierBase = 0;        // concrete curb, pedestal, and hinge cap
    GLuint barrierArm = 0;         // 6-segment striped boom arm
};

// Compiles reusable sliding-door and boom-barrier sub-assemblies during Zone::init().
TerminalDynamicLists buildTerminalDynamicLists();

// Draws the symmetrical sliding glass entrance & rear doors on their tracks.
void drawTerminalSlidingDoors(float slideMeters, const TerminalDynamicLists* lists = nullptr);

// Draws the TerminalRoot upper hierarchy (plinth, 2nd floor, entrance canopy, penthouse).
void drawTerminalUpperHierarchy();

// 3-level hierarchical 2-story main terminal building (height ~9.2 m) with walkable ground concourse.
void drawMainTerminalHierarchy(const InteriorTextures& interiorTextures, GLuint interiorList, GLuint groundShellList,
                               GLuint upperList, float daylight, float terminalDoorSlideM, float conveyorOffsetM,
                               float conveyorRollerDeg, const TerminalDynamicLists* terminalDynLists = nullptr,
                               const InteriorDynamicLists* interiorDynLists = nullptr);

// Covered boarding platform with ramps, wave canopy, and bay signs.
void drawCoveredBoardingPlatform();

// Ticket & information kiosk with pivot-rotated folding awning.
void drawTicketKiosk();

// Passenger waiting pavilion with windbreaks, route board, and sloped roof.
void drawWaitingPavilion();

// 6.5 m terminal sign pylon landmark visible from the street.
void drawTerminalSignPylon();

// Right-lane bus entrance boom barrier with eased pivot rotation around its base hinge.
void drawBusLaneBoomBarrier(float barrierAngleDeg = 35.0f, const TerminalDynamicLists* lists = nullptr);

// Roadside "BUS ENTRY" and "BUS EXIT" signs flanking the gate vehicle throat.
void drawVehicleAccessSigns(const InteriorTextures& textures);

// Multi-tier decorative water fountain on the East Arrival Plaza (basin + central nozzle).
void drawDecorativeFountain();

}  // namespace team18
