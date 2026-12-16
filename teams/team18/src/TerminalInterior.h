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
};

// Creates crisp procedural RGBA textures for interior signs, screens, floor tiles, and road signs during Zone::init().
InteriorTextures createInteriorTextures(citylab::Context& ctx);

// Draws a textured XY quad facing +z centred on the origin, with optional self-illumination.
void drawTexturedSignQuad(GLuint texId, float width, float height, float emissionBoost);

// Compiles static concourse interior geometry into an OpenGL display list during Zone::init().
GLuint buildInteriorDisplayList(const InteriorTextures& textures);

// Enables local interior ceiling point lights (GL_LIGHT1, GL_LIGHT2) in TerminalRoot space.
void enableInteriorLighting(float daylight);

// Disables local interior ceiling point lights after ground-floor rendering.
void disableInteriorLighting();

// Draws interior floor, ceiling, ceiling light fixtures, trim, furniture, signage, and clerks.
void drawTerminalInterior(const InteriorTextures& textures);

// Reusable compiled OpenGL display lists for animated concourse conveyor components.
struct InteriorDynamicLists {
    GLuint conveyorRoller = 0;  // cylindrical drive roller (reused 2x/frame)
    GLuint conveyorSlat = 0;    // single belt cleat at origin (uses caller color, reused 18x/frame)
    GLuint luggage[4]{};        // 4 multi-part suitcase variants
};

// Compiles reusable dynamic interior sub-assemblies during Zone::init().
InteriorDynamicLists buildInteriorDynamicLists();

// Draws the moving conveyor belt slats, rotating end rollers, and synchronized luggage pieces.
void drawDynamicBaggageConveyor(float beltOffsetM, float rollerAngleDeg,
                                const InteriorDynamicLists* lists = nullptr);

}  // namespace team18
