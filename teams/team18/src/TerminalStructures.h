#pragma once

#include <citylab/CityLab.h>

#include "TerminalInterior.h"

namespace team18 {

// Base ground, asphalt apron, bus lanes, markings, plazas, walkways, and medians
// (subdivided and textured with mipmapped real-world materials).
void drawGroundAndCirculation(const citylab::PlotInfo& plot, const InteriorTextures& textures);

// Draws the ground-floor architectural shell (ramps, textured walls, pilasters, portals, tracks, glazing).
void drawTerminalGroundShell(const InteriorTextures& textures);

// Reusable compiled OpenGL display lists for animated terminal door leaves and boom barrier.
struct TerminalDynamicLists {
    GLuint slidingDoorOpaque = 0;  // steel door frame + orange push bar (reused 4x/frame)
    GLuint slidingDoorGlass = 0;   // glazed door pane (inherits caller color/alpha, reused 4x/frame)
    GLuint barrierBase = 0;        // concrete curb, pedestal, and hinge cap
    GLuint barrierArm = 0;         // 4-segment striped boom arm
};

// Compiles reusable sliding-door and boom-barrier sub-assemblies during Zone::init().
TerminalDynamicLists buildTerminalDynamicLists();

// Draws the symmetrical sliding glass entrance & rear doors on their tracks.
void drawTerminalSlidingDoors(float slideMeters, const TerminalDynamicLists* lists = nullptr);

// Draws the TerminalRoot upper hierarchy (plinth, 2nd floor, entrance canopy, penthouse, water tank).
void drawTerminalUpperHierarchy(const InteriorTextures& textures);

// 3-level hierarchical 2-story main terminal building (height ~9.2 m) with walkable ground concourse.
void drawMainTerminalHierarchy(const InteriorTextures& interiorTextures, GLuint interiorList, GLuint groundShellList,
                               GLuint upperList, float daylight, float terminalDoorSlideM, float conveyorOffsetM,
                               float conveyorRollerDeg, const TerminalDynamicLists* terminalDynLists = nullptr,
                               const InteriorDynamicLists* interiorDynLists = nullptr);

// Covered boarding platform with ramps, textured wave canopy, and bay signs.
void drawCoveredBoardingPlatform(const InteriorTextures& textures);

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

// Multi-tier decorative water fountain on the East Arrival Plaza (fixed winding basin + SoR center).
void drawDecorativeFountain(const InteriorTextures& textures);

// Dual C1-continuous bicubic Bezier welcome gateway canopy spanning the Central Walkway.
void drawWelcomeBezierCanopy(const InteriorTextures& textures);

// Cool-cyan East Plaza floodlight pole illuminating the sculpted fountain at night.
void drawFountainFloodlightPole(float daylight);

// Configures GL_LIGHT1..GL_LIGHT4 driven by frame.daylight (0 lights by day, 4 at night,
// including GL_LIGHT3 spotlight attached to moving Coach Bus #2).
void setupPlotLighting(const citylab::Frame& frame, const glm::vec3& busPos, float busYawDeg);

// Disables GL_LIGHT1..GL_LIGHT4 and restores material defaults after plot drawing.
void disablePlotLighting();

// Dynamic daytime directional shadows (opposite frame.sunDirection, clipped inside plot)
// and nighttime point-light shadows (away from GL_LIGHT1 and GL_LIGHT2).
void drawDynamicShadows(const citylab::Frame& frame, const glm::vec3& busPos, float busYawDeg);

// Dynamic night-time emissive overlays (street lamps, windows, beacon, canopy luminaire, kiosk/pavilion accents).
void drawNightEmissiveOverlays(float daylight);

// Normal visualization line overlay for all manually constructed shapes and curved surfaces (key 'n').
void drawCustomNormalsOverlay();

}  // namespace team18
