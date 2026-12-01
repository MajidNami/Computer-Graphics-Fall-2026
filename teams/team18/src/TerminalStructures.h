#pragma once

#include <citylab/CityLab.h>

#include "TerminalInterior.h"

namespace team18 {

// Base ground, asphalt apron, bus lanes, markings, plazas, walkways, and medians.
void drawGroundAndCirculation(const citylab::PlotInfo& plot);

// 3-level hierarchical 2-story main terminal building (height ~9.2 m) with walkable ground concourse.
void drawMainTerminalHierarchy(const InteriorTextures& interiorTextures, GLuint interiorList, float daylight);

// Covered boarding platform with ramps, wave canopy, and bay signs.
void drawCoveredBoardingPlatform();

// Ticket & information kiosk with pivot-rotated folding awning.
void drawTicketKiosk();

// Passenger waiting pavilion with windbreaks, route board, and sloped roof.
void drawWaitingPavilion();

// 6.5 m terminal sign pylon landmark visible from the street.
void drawTerminalSignPylon();

// Right-lane bus entrance boom barrier with pivot-rotated barrier arm.
void drawBusLaneBoomBarrier();

}  // namespace team18
