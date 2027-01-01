#pragma once

#include <citylab/CityLab.h>

namespace team18 {

struct InteriorTextures {
    GLuint ticketsSign = 0;
    GLuint infoSign = 0;
    GLuint departBoard = 0;
    GLuint atmScreen = 0;
    GLuint monitorScreen = 0;
    GLuint floorTile = 0;
    GLuint busEntrySign = 0;
    GLuint busExitSign = 0;
    // Phase 3 seamless repeating architectural textures (total 14 of 16 max).
    GLuint asphaltTex = 0;         // 256x256 aggregate asphalt (1 tile = 4 x 4 m)
    GLuint plazaPaverTex = 0;      // 256x256 running-bond stone pavers (1 tile = 3 x 3 m)
    GLuint concreteFacadeTex = 0;  // 256x256 precast concrete facade panels (1 tile = 4 x 4 m)
    GLuint grassTex = 0;           // 256x256 varied lawn grass (1 tile = 5 x 5 m)
    GLuint canopyRibTex = 0;       // 256x256 ribbed membrane for C1 Bezier canopy (u, v)
    GLuint stoneReliefTex = 0;     // 256x256 fluted travertine stone for SoR fountain & tank
};

// Creates crisp procedural RGBA textures for signs, screens, floors, roads, facades, and curved surfaces during Zone::init().
InteriorTextures createInteriorTextures(citylab::Context& ctx);

// Draws a textured XY quad facing +z centred on the origin, with optional self-illumination.
void drawTexturedSignQuad(GLuint texId, float width, float height, float emissionBoost);

// Compiles static concourse interior geometry into an OpenGL display list during Zone::init().
GLuint buildInteriorDisplayList(const InteriorTextures& textures);

// Draws the 4 day/night-aware emissive LED ceiling diffuser panels inside TerminalRoot space.
void drawInteriorCeilingEmissives(float daylight);

// Draws interior floor, ceiling, trim, furniture, signage, and clerks with Phase 3 materials.
void drawTerminalInterior(const InteriorTextures& textures);

// Reusable compiled OpenGL display lists for animated concourse conveyor components.
struct InteriorDynamicLists {
    GLuint conveyorRoller = 0;  // cylindrical drive roller (reused 2x/frame)
    GLuint conveyorSlat = 0;    // single belt cleat at origin (uses caller color, reused 8x/frame)
    GLuint luggage[4]{};        // 4 multi-part suitcase variants
};

// Compiles reusable dynamic interior sub-assemblies during Zone::init().
InteriorDynamicLists buildInteriorDynamicLists();

// Draws the moving conveyor belt slats, rotating end rollers, and synchronized luggage pieces.
void drawDynamicBaggageConveyor(float beltOffsetM, float rollerAngleDeg,
                                const InteriorDynamicLists* lists = nullptr);

}  // namespace team18
