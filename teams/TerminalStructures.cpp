#include "TerminalStructures.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>
#include <vector>

#include "CustomShapes.h"
#include "TerminalTypes.h"

namespace team18 {
namespace {

using namespace citylab;

constexpr float kPi = 3.14159265358979323846f;
constexpr float kTwoPi = 6.28318530717958647692f;
constexpr float kDegToRad = kPi / 180.0f;

// Plot-safe clipping margin inside the 80 x 100 m plot bounds.
constexpr float kShadowClipMinX = -39.4f;
constexpr float kShadowClipMaxX = 39.4f;
constexpr float kShadowClipMinZ = -49.4f;
constexpr float kShadowClipMaxZ = 49.4f;

void drawBoxAt(float x, float yBase, float z, float w, float h, float d) {
    glPushMatrix();
    glTranslatef(x, yBase + h * 0.5f, z);
    shapes::box(w, h, d);
    glPopMatrix();
}

void drawPlaneAt(float x, float y, float z, float w, float d) {
    glPushMatrix();
    glTranslatef(x, y, z);
    shapes::plane(w, d);
    glPopMatrix();
}

void drawTexturedSubdividedPlaneY(float cx, float y, float cz, float w, float d,
                                   int segX, int segZ, float uvPerMeter,
                                   GLuint texId, const MaterialSpec& mat,
                                   const Rgb& tint = {1.0f, 1.0f, 1.0f}) {
    glPushAttrib(GL_LIGHTING_BIT | GL_TEXTURE_BIT | GL_ENABLE_BIT);
    applyMaterialSpec(mat);
    if (texId != 0) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texId);
        setColor(tint);
    } else {
        glDisable(GL_TEXTURE_2D);
        setColor(tint);
    }

    const float x0 = cx - w * 0.5f;
    const float z0 = cz - d * 0.5f;
    const float dx = w / static_cast<float>(segX);
    const float dz = d / static_cast<float>(segZ);

    glBegin(GL_QUADS);
    glNormal3f(0.0f, 1.0f, 0.0f);
    for (int iz = 0; iz < segZ; ++iz) {
        const float za = z0 + static_cast<float>(iz) * dz;
        const float zb = z0 + static_cast<float>(iz + 1) * dz;
        const float va = (za - z0) * uvPerMeter;
        const float vb = (zb - z0) * uvPerMeter;
        for (int ix = 0; ix < segX; ++ix) {
            const float xa = x0 + static_cast<float>(ix) * dx;
            const float xb = x0 + static_cast<float>(ix + 1) * dx;
            const float ua = (xa - x0) * uvPerMeter;
            const float ub = (xb - x0) * uvPerMeter;
            glTexCoord2f(ua, va); glVertex3f(xa, y, za);
            glTexCoord2f(ua, vb); glVertex3f(xa, y, zb);
            glTexCoord2f(ub, vb); glVertex3f(xb, y, zb);
            glTexCoord2f(ub, va); glVertex3f(xb, y, za);
        }
    }
    glEnd();

    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);
    glPopAttrib();
}

// Draws a closed box with outward cross-product normals and world-meter UV tiling.
void drawTexturedBoxAt(float cx, float yBase, float cz, float w, float h, float d,
                       float uvPerMeter, GLuint texId, const MaterialSpec& mat,
                       const Rgb& tint = {1.0f, 1.0f, 1.0f}) {
    glPushAttrib(GL_LIGHTING_BIT | GL_TEXTURE_BIT | GL_ENABLE_BIT);
    applyMaterialSpec(mat);
    if (texId != 0) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texId);
    } else {
        glDisable(GL_TEXTURE_2D);
    }
    setColor(tint);

    const float hx = w * 0.5f;
    const float hz = d * 0.5f;
    const float x0 = cx - hx, x1 = cx + hx;
    const float y0 = yBase, y1 = yBase + h;
    const float z0 = cz - hz, z1 = cz + hz;
    const float uw = w * uvPerMeter;
    const float uh = h * uvPerMeter;
    const float ud = d * uvPerMeter;

    glBegin(GL_QUADS);
    // +Z front
    glNormal3f(0.0f, 0.0f, 1.0f);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(x0, y0, z1);
    glTexCoord2f(uw,   0.0f); glVertex3f(x1, y0, z1);
    glTexCoord2f(uw,   uh);   glVertex3f(x1, y1, z1);
    glTexCoord2f(0.0f, uh);   glVertex3f(x0, y1, z1);
    // -Z back
    glNormal3f(0.0f, 0.0f, -1.0f);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(x1, y0, z0);
    glTexCoord2f(uw,   0.0f); glVertex3f(x0, y0, z0);
    glTexCoord2f(uw,   uh);   glVertex3f(x0, y1, z0);
    glTexCoord2f(0.0f, uh);   glVertex3f(x1, y1, z0);
    // +X right
    glNormal3f(1.0f, 0.0f, 0.0f);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(x1, y0, z1);
    glTexCoord2f(ud,   0.0f); glVertex3f(x1, y0, z0);
    glTexCoord2f(ud,   uh);   glVertex3f(x1, y1, z0);
    glTexCoord2f(0.0f, uh);   glVertex3f(x1, y1, z1);
    // -X left
    glNormal3f(-1.0f, 0.0f, 0.0f);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(x0, y0, z0);
    glTexCoord2f(ud,   0.0f); glVertex3f(x0, y0, z1);
    glTexCoord2f(ud,   uh);   glVertex3f(x0, y1, z1);
    glTexCoord2f(0.0f, uh);   glVertex3f(x0, y1, z0);
    // +Y top
    glNormal3f(0.0f, 1.0f, 0.0f);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(x0, y1, z1);
    glTexCoord2f(uw,   0.0f); glVertex3f(x1, y1, z1);
    glTexCoord2f(uw,   ud);   glVertex3f(x1, y1, z0);
    glTexCoord2f(0.0f, ud);   glVertex3f(x0, y1, z0);
    // -Y bottom
    glNormal3f(0.0f, -1.0f, 0.0f);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(x0, y0, z0);
    glTexCoord2f(uw,   0.0f); glVertex3f(x1, y0, z0);
    glTexCoord2f(uw,   ud);   glVertex3f(x1, y0, z1);
    glTexCoord2f(0.0f, ud);   glVertex3f(x0, y0, z1);
    glEnd();

    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);
    glPopAttrib();
}

glm::vec3 computeQuadNormal(const glm::vec3& p0, const glm::vec3& p1, const glm::vec3& p3) {
    const glm::vec3 n = glm::cross(p1 - p0, p3 - p0);
    const float len = glm::length(n);
    return (len > 1e-6f) ? (n / len) : glm::vec3(0.0f, 1.0f, 0.0f);
}

void drawArrowAt(float x, float z, float yawDeg) {
    glPushMatrix();
    glTranslatef(x, kMarkingY + 0.002f, z);
    glRotatef(yawDeg, 0.0f, 1.0f, 0.0f);
    drawRoadArrow(0.38f, 1.45f, 1.05f, 1.00f);
    glPopMatrix();
}

void drawRoadSignPost(float x, float z, float yawDeg, GLuint texId, const Rgb& accentColor) {
    glPushAttrib(GL_LIGHTING_BIT);
    glPushMatrix();
    glTranslatef(x, kLawnY, z);
    glRotatef(yawDeg, 0.0f, 1.0f, 0.0f);

    // Concrete footing (matte) & vertical steel post (polished)
    applyMaterialSpec(kMatConcrete);
    setColor(kConcreteMid);
    drawBoxAt(0.0f, 0.0f, 0.0f, 0.48f, 0.14f, 0.48f);
    applyMaterialSpec(kMatSteel);
    setColor(kSteelDark);
    glPushMatrix();
    glTranslatef(0.0f, 0.14f, 0.0f);
    shapes::cylinder(0.075f, 2.55f, 6, true);
    glPopMatrix();

    // Sign backing cabinet & top accent bar
    drawBoxAt(0.0f, 2.02f, 0.0f, 1.88f, 0.72f, 0.10f);
    applyMaterialSpec(kMatPlastic);
    setColor(accentColor);
    drawBoxAt(0.0f, 2.74f, 0.0f, 1.92f, 0.08f, 0.12f);

    // Front (+z) and back (-z) textured sign faces
    glPushMatrix();
    glTranslatef(0.0f, 2.38f, 0.056f);
    drawTexturedSignQuad(texId, 1.78f, 0.64f, 0.25f);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0.0f, 2.38f, -0.056f);
    glRotatef(180.0f, 0.0f, 1.0f, 0.0f);
    drawTexturedSignQuad(texId, 1.78f, 0.64f, 0.25f);
    glPopMatrix();

    glPopMatrix();
    glPopAttrib();
}

void drawSlidingDoorOpaqueGeometry() {
    glPushAttrib(GL_LIGHTING_BIT);
    applyMaterialSpec(kMatSteel);
    setColor(kSteelDark);
    drawBoxAt(0.0f, 0.04f, 0.0f, 2.28f, 0.08f, 0.08f);
    drawBoxAt(0.0f, 2.72f, 0.0f, 2.28f, 0.08f, 0.08f);
    drawBoxAt(-1.10f, 0.04f, 0.0f, 0.08f, 2.76f, 0.08f);
    drawBoxAt(1.10f, 0.04f, 0.0f, 0.08f, 2.76f, 0.08f);
    applyMaterialSpec(kMatPlastic);
    setColor(kTransitOrange);
    drawBoxAt(0.0f, 1.15f, 0.0f, 2.24f, 0.12f, 0.11f);
    glPopAttrib();
}

void drawSlidingDoorGlassGeometry() {
    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT | GL_TEXTURE_BIT | GL_CURRENT_BIT);
    glDisable(GL_TEXTURE_2D);
    applyMaterialSpec(kMatGlass);
    clearMaterialEmission();
    glColor4f(kGlassTint.r, kGlassTint.g, kGlassTint.b, 0.36f);
    drawBoxAt(0.0f, 0.12f, 0.0f, 2.16f, 2.60f, 0.05f);
    glPopAttrib();
}

// Non-emissive, cool blue-gray translucent architectural glass with full state isolation.
// Caller must render opaque geometry behind the pane before invoking this helper.
void drawArchitecturalGlassPane(float x, float yBase, float z, float w, float h, float d,
                                float alpha = kGlassPaneAlpha) {
    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT | GL_COLOR_BUFFER_BIT |
                 GL_DEPTH_BUFFER_BIT | GL_TEXTURE_BIT | GL_CURRENT_BIT);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);

    applyMaterialSpec(kMatGlass);
    clearMaterialEmission();
    glColor4f(kGlassPaneTint.r, kGlassPaneTint.g, kGlassPaneTint.b, alpha);
    drawBoxAt(x, yBase, z, w, h, d);

    glDepthMask(GL_TRUE);
    glPopAttrib();
}

void drawSlidingDoorLeaf(float centerX, float doorZ, bool glassPass, const TerminalDynamicLists* lists) {
    glPushMatrix();
    glTranslatef(centerX, 0.0f, doorZ);
    if (glassPass) {
        if (lists && lists->slidingDoorGlass != 0) {
            glCallList(lists->slidingDoorGlass);
        } else {
            drawSlidingDoorGlassGeometry();
        }
    } else {
        if (lists && lists->slidingDoorOpaque != 0) {
            glCallList(lists->slidingDoorOpaque);
        } else {
            drawSlidingDoorOpaqueGeometry();
        }
    }
    glPopMatrix();
}

void drawBarrierBaseGeometry() {
    glPushAttrib(GL_LIGHTING_BIT);
    // 1. Concrete control island curb (matte)
    applyMaterialSpec(kMatConcrete);
    setColor(kConcreteMid);
    drawBoxAt(-2.2f, 0.0f, 0.0f, 0.90f, 0.20f, 1.10f);

    // 2. Barrier motor housing pedestal (semi-gloss painted steel)
    applyMaterialSpec(kMatPlastic);
    setColor(kTransitOrange);
    drawBoxAt(-2.2f, 0.20f, 0.0f, 0.48f, 0.95f, 0.48f);

    // 3. Hinge cap cylinder (polished steel)
    applyMaterialSpec(kMatSteel);
    setColor(kSteelDark);
    glPushMatrix();
    glTranslatef(-2.2f, 0.95f, 0.25f);
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    shapes::cylinder(0.12f, 0.50f, 6, true);
    glPopMatrix();
    glPopAttrib();
}

void drawBarrierArmGeometry() {
    glPushAttrib(GL_LIGHTING_BIT);
    applyMaterialSpec(kMatPlastic);
    for (int s = 0; s < 4; ++s) {
        setColor(s % 2 == 0 ? Rgb{0.88f, 0.20f, 0.18f} : kMarkingWhite);
        drawBoxAt(-1.65f + 1.08f * static_cast<float>(s), 0.91f, 0.0f, 1.06f, 0.08f, 0.08f);
    }
    glPopAttrib();
}

template <typename Fn>
GLuint compileList(Fn&& fn) {
    const GLuint id = glGenLists(1);
    glNewList(id, GL_COMPILE);
    fn();
    glEndList();
    return id;
}

// Level 2B under TerminalRoot: cantilevered 2nd story with real recessed window openings,
// minimal interior lounge structure, mullions, and parapet. Glass & interior night lights
// are drawn separately after opaque geometry so windows remain truly transparent.
void drawTerminalSecondFloor(const InteriorTextures& textures) {
    glPushAttrib(GL_LIGHTING_BIT | GL_TEXTURE_BIT | GL_ENABLE_BIT);
    glPushMatrix();
    glTranslatef(0.0f, kTerminalGroundH, 0.0f);

    // Inter-story slab overhang (matte concrete)
    applyMaterialSpec(kMatConcrete);
    setColor(kConcreteMid);
    drawBoxAt(0.0f, 0.0f, 0.0f, 33.2f, 0.35f, 16.8f);

    // Hollow 2nd-story perimeter walls matching the exact front (29.0 m) and rear (26.8 m)
    // panoramic window openings (y = 0.85..3.00 m), keeping facade dimensions unchanged.
    const Rgb wallTint{0.98f, 0.98f, 0.96f};
    const float wallT = 0.30f;
    const float coreH = kTerminalSecondH - 0.35f;  // 3.45 m (y = 0.35..3.80)
    // Side walls (-X, +X)
    for (const float sx : {-15.55f, 15.55f}) {
        drawTexturedBoxAt(sx, 0.35f, 0.0f, wallT, coreH, 15.2f,
                          0.25f, textures.concreteFacadeTex, kMatConcrete, wallTint);
    }
    // Front (+Z) wall with opening x in [-14.5, +14.5], y in [0.85, 3.00]
    drawTexturedBoxAt(0.0f, 0.35f, 7.45f, 30.8f, 0.50f, wallT,
                      0.25f, textures.concreteFacadeTex, kMatConcrete, wallTint);
    drawTexturedBoxAt(0.0f, 3.00f, 7.45f, 30.8f, 0.80f, wallT,
                      0.25f, textures.concreteFacadeTex, kMatConcrete, wallTint);
    drawTexturedBoxAt(-14.95f, 0.85f, 7.45f, 0.90f, 2.15f, wallT,
                      0.25f, textures.concreteFacadeTex, kMatConcrete, wallTint);
    drawTexturedBoxAt(14.95f, 0.85f, 7.45f, 0.90f, 2.15f, wallT,
                      0.25f, textures.concreteFacadeTex, kMatConcrete, wallTint);
    // Rear (-Z) wall with opening x in [-13.4, +13.4], y in [0.85, 3.00]
    drawTexturedBoxAt(0.0f, 0.35f, -7.45f, 30.8f, 0.50f, wallT,
                      0.25f, textures.concreteFacadeTex, kMatConcrete, wallTint);
    drawTexturedBoxAt(0.0f, 3.00f, -7.45f, 30.8f, 0.80f, wallT,
                      0.25f, textures.concreteFacadeTex, kMatConcrete, wallTint);
    drawTexturedBoxAt(-14.40f, 0.85f, -7.45f, 2.00f, 2.15f, wallT,
                      0.25f, textures.concreteFacadeTex, kMatConcrete, wallTint);
    drawTexturedBoxAt(14.40f, 0.85f, -7.45f, 2.00f, 2.15f, wallT,
                      0.25f, textures.concreteFacadeTex, kMatConcrete, wallTint);

    // Lightweight 2nd-floor interior shell visible through the transparent panoramic glass
    applyMaterialSpec(kMatMatte);
    setColor({0.46f, 0.48f, 0.50f});
    drawBoxAt(0.0f, 0.35f, 0.0f, 30.8f, 0.04f, 14.6f);  // interior floor slab
    setColor({0.78f, 0.77f, 0.74f});
    drawBoxAt(0.0f, 3.31f, 0.0f, 30.8f, 0.04f, 14.6f);  // interior ceiling slab
    setColor(kConcreteMid);
    for (const float cx : {-9.0f, -3.0f, 3.0f, 9.0f}) {
        drawBoxAt(cx, 0.39f, 0.0f, 0.48f, 2.92f, 0.48f);  // interior structural columns
    }
    // Subtle low office partition/console strip inside for realistic silhouette depth
    setColor({0.34f, 0.39f, 0.45f});
    drawBoxAt(0.0f, 0.39f, -1.2f, 14.0f, 0.92f, 0.55f);

    // Roof fascia parapet band (semi-gloss enamel)
    applyMaterialSpec(kMatPlastic);
    setColor(kTransitBlue);
    drawBoxAt(0.0f, kTerminalSecondH - 0.45f, 0.0f, 32.8f, 0.48f, 16.4f);

    // Level 3 leaves: 5 vertical architectural steel mullions between upper bays (opaque)
    applyMaterialSpec(kMatSteel);
    setColor(kSteelDark);
    for (int i = 0; i < 5; ++i) {
        const float mx = -10.0f + 5.0f * static_cast<float>(i);
        drawBoxAt(mx, 0.55f, 7.68f, 0.30f, 2.75f, 0.22f);
    }

    glPopMatrix();
    glPopAttrib();
}

// Warm recessed ceiling light bars inside the 2nd-floor lounge (drawn BEFORE transparent glass).
// Dim off during daytime; glow softly inside the building at dusk/night.
void drawSecondFloorInteriorEmissives(float daylight) {
    const float nf = computeNightFactor(daylight);
    if (nf <= 0.01f) return;

    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT | GL_TEXTURE_BIT | GL_CURRENT_BIT);
    glDisable(GL_TEXTURE_2D);
    applyMaterialSpec(kMatMatte);
    setColor(kLampGlow);
    setEmissionRgb(kEmitLampWarm.r * nf * 0.92f,
                   kEmitLampWarm.g * nf * 0.86f,
                   kEmitLampWarm.b * nf * 0.62f);

    glPushMatrix();
    glTranslatef(0.0f, kTerminalGroundH, 0.0f);
    for (const float lx : {-10.5f, -5.0f, 0.0f, 5.0f, 10.5f}) {
        for (const float lz : {-5.4f, 5.4f}) {
            drawBoxAt(lx, 3.24f, lz, 2.20f, 0.06f, 0.52f);
        }
    }
    glPopMatrix();

    glPopAttrib();
}

// Transparent non-emissive panoramic glass ribbons for the 2nd floor (drawn AFTER opaque walls & interior lights).
void drawTerminalSecondFloorGlass() {
    glPushMatrix();
    glTranslatef(0.0f, kTerminalGroundH, 0.0f);
    // Rear (-Z) then front (+Z) ordering for clean exterior front-facing composition.
    drawArchitecturalGlassPane(0.0f, 0.85f, -7.62f, 26.8f, 2.15f, 0.08f);
    drawArchitecturalGlassPane(0.0f, 0.85f, 7.62f, 29.0f, 2.15f, 0.08f);
    glPopMatrix();
}

// Level 2C under TerminalRoot: front entrance wave canopy & tie rods.
void drawTerminalEntranceCanopy(const InteriorTextures& textures) {
    glPushAttrib(GL_LIGHTING_BIT | GL_TEXTURE_BIT | GL_ENABLE_BIT);
    glPushMatrix();
    glTranslatef(0.0f, kTerminalGroundH + 0.15f, 9.6f);

    // Level 3 leaf: custom closed wave canopy (semi-gloss ribbed membrane)
    applyMaterialSpec(kMatCanopyMembrane);
    if (textures.canopyRibTex != 0) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, textures.canopyRibTex);
        setColor({0.28f, 0.62f, 0.90f});
    } else {
        setColor(kTransitBlue);
    }
    drawWaveCanopySegment(12.0f, 4.2f, 0.24f, 3, 0.35f);
    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);

    // Level 3 leaves: 2 angled steel tension tie rods (polished steel, non-Y rotation)
    applyMaterialSpec(kMatSteel);
    setColor(kSteelDark);
    for (const float rx : {-4.8f, 4.8f}) {
        glPushMatrix();
        glTranslatef(rx, 0.12f, 1.1f);
        glRotatef(-42.0f, 1.0f, 0.0f, 0.0f);
        shapes::cylinder(0.06f, 3.6f, 8, true);
        glPopMatrix();
    }

    glPopMatrix();
    glPopAttrib();
}

// Level 2D under TerminalRoot: rooftop mechanical penthouse, skylight ribs & SoR water tank.
void drawTerminalRoofPenthouse(const InteriorTextures& textures) {
    glPushAttrib(GL_LIGHTING_BIT | GL_TEXTURE_BIT | GL_ENABLE_BIT);
    glPushMatrix();
    glTranslatef(0.0f, kTerminalGroundH + kTerminalSecondH, 0.0f);

    // Main penthouse enclosure (matte precast concrete)
    applyMaterialSpec(kMatConcrete);
    setColor(kConcreteMid);
    drawBoxAt(0.0f, 0.0f, -0.5f, 14.0f, 1.15f, 6.0f);

    // Level 3 leaves: 3 skylight/louver ribs atop the penthouse
    setColor(kConcreteLight);
    for (const float rx : {-4.2f, 0.0f, 4.2f}) {
        drawBoxAt(rx, 1.15f, -0.5f, 2.4f, 0.25f, 4.8f);
    }

    // Level 3 leaf: front rooftop transit fascia bar (semi-gloss enamel)
    applyMaterialSpec(kMatPlastic);
    setColor(kTransitOrange);
    drawBoxAt(0.0f, 0.15f, 7.9f, 12.0f, 0.55f, 0.22f);

    // Level 3 leaf: rooftop pressurized water tank (Surface of Revolution, 10 profile pts x 20 slices)
    const float tankX = 11.2f;
    const float tankZ = -0.5f;
    applyMaterialSpec(kMatConcrete);
    setColor(kConcreteMid);
    drawBoxAt(tankX, 0.03f, tankZ, 2.2f, 0.14f, 2.2f);

    glPushMatrix();
    glTranslatef(tankX, 0.17f, tankZ);
    applyMaterialSpec(kMatTile);
    if (textures.stoneReliefTex != 0) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, textures.stoneReliefTex);
        setColor({0.95f, 0.96f, 0.97f});
    } else {
        setColor(kConcreteLight);
    }
    drawLatheWaterTank(1.65f);
    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);
    glPopMatrix();

    glPopMatrix();
    glPopAttrib();
}

// ---------------------------------------------------------------------------
// Dynamic Shadow Geometry Helpers (Convex Hull + Sutherland-Hodgman Clipping)
// ---------------------------------------------------------------------------

float cross2D(const glm::vec2& o, const glm::vec2& a, const glm::vec2& b) {
    return (a.x - o.x) * (b.y - o.y) - (a.y - o.y) * (b.x - o.x);
}

std::vector<glm::vec2> buildConvexHullXZ(std::vector<glm::vec2> pts) {
    if (pts.size() <= 3) return pts;
    std::sort(pts.begin(), pts.end(), [](const glm::vec2& a, const glm::vec2& b) {
        return (a.x < b.x) || (a.x == b.x && a.y < b.y);
    });
    std::vector<glm::vec2> h;
    h.reserve(pts.size() * 2);
    for (const auto& p : pts) {
        while (h.size() >= 2 && cross2D(h[h.size() - 2], h[h.size() - 1], p) <= 1e-6f) {
            h.pop_back();
        }
        h.push_back(p);
    }
    const std::size_t lowerSize = h.size();
    for (int i = static_cast<int>(pts.size()) - 2; i >= 0; --i) {
        const auto& p = pts[static_cast<std::size_t>(i)];
        while (h.size() > lowerSize && cross2D(h[h.size() - 2], h[h.size() - 1], p) <= 1e-6f) {
            h.pop_back();
        }
        h.push_back(p);
    }
    if (!h.empty()) h.pop_back();
    return h;
}

template <typename InsideFn, typename IntersectFn>
std::vector<glm::vec2> clipPolygonEdge(const std::vector<glm::vec2>& poly,
                                       InsideFn&& inside, IntersectFn&& intersect) {
    std::vector<glm::vec2> out;
    if (poly.empty()) return out;
    out.reserve(poly.size() + 1);
    glm::vec2 prev = poly.back();
    bool prevIn = inside(prev);
    for (const auto& curr : poly) {
        const bool currIn = inside(curr);
        if (currIn) {
            if (!prevIn) out.push_back(intersect(prev, curr));
            out.push_back(curr);
        } else if (prevIn) {
            out.push_back(intersect(prev, curr));
        }
        prev = curr;
        prevIn = currIn;
    }
    return out;
}

std::vector<glm::vec2> clipPolygonToPlot(std::vector<glm::vec2> poly) {
    poly = clipPolygonEdge(
        poly, [](const glm::vec2& p) { return p.x >= kShadowClipMinX; },
        [](const glm::vec2& a, const glm::vec2& b) {
            const float t = (kShadowClipMinX - a.x) / (b.x - a.x);
            return glm::vec2(kShadowClipMinX, a.y + t * (b.y - a.y));
        });
    poly = clipPolygonEdge(
        poly, [](const glm::vec2& p) { return p.x <= kShadowClipMaxX; },
        [](const glm::vec2& a, const glm::vec2& b) {
            const float t = (kShadowClipMaxX - a.x) / (b.x - a.x);
            return glm::vec2(kShadowClipMaxX, a.y + t * (b.y - a.y));
        });
    poly = clipPolygonEdge(
        poly, [](const glm::vec2& p) { return p.y >= kShadowClipMinZ; },
        [](const glm::vec2& a, const glm::vec2& b) {
            const float t = (kShadowClipMinZ - a.y) / (b.y - a.y);
            return glm::vec2(a.x + t * (b.x - a.x), kShadowClipMinZ);
        });
    poly = clipPolygonEdge(
        poly, [](const glm::vec2& p) { return p.y <= kShadowClipMaxZ; },
        [](const glm::vec2& a, const glm::vec2& b) {
            const float t = (kShadowClipMaxZ - a.y) / (b.y - a.y);
            return glm::vec2(a.x + t * (b.x - a.x), kShadowClipMaxZ);
        });
    return poly;
}

void emitClippedShadowPoly(const std::vector<glm::vec2>& hull, float yDraw) {
    const auto clipped = clipPolygonToPlot(hull);
    if (clipped.size() < 3) return;
    glBegin(GL_POLYGON);
    glNormal3f(0.0f, 1.0f, 0.0f);
    for (const auto& p : clipped) {
        glVertex3f(p.x, yDraw, p.y);
    }
    glEnd();
}

glm::vec2 projectDirectionalXZ(const glm::vec3& pt, const glm::vec3& sunDir, float yGround) {
    const float sy = std::max(sunDir.y, 0.04f);
    const float h = std::max(pt.y - yGround, 0.0f);
    const float t = std::min(h / sy, 34.0f);  // cap extreme sunset grazing tail cleanly
    return {pt.x - sunDir.x * t, pt.z - sunDir.z * t};
}

glm::vec2 projectPointLightXZ(const glm::vec3& pt, const glm::vec3& lightPos, float yGround) {
    const float py = std::min(pt.y, lightPos.y - 0.16f);
    const float dy = py - lightPos.y;  // strictly negative
    if (dy >= -0.02f) return {pt.x, pt.z};
    const float t = (yGround - lightPos.y) / dy;
    return {lightPos.x + (pt.x - lightPos.x) * t, lightPos.z + (pt.z - lightPos.z) * t};
}

void drawDirectionalBoxShadow(float cx, float cz, float halfW, float halfD,
                              float yBot, float yTop, float yawDeg,
                              const glm::vec3& sunDir, float yGround) {
    const float rad = yawDeg * kDegToRad;
    const float c = std::cos(rad);
    const float s = std::sin(rad);
    const float lx[4] = {-halfW, halfW, halfW, -halfW};
    const float lz[4] = {-halfD, -halfD, halfD, halfD};

    std::vector<glm::vec2> pts;
    pts.reserve(8);
    for (int i = 0; i < 4; ++i) {
        const float wx = cx + lx[i] * c + lz[i] * s;
        const float wz = cz - lx[i] * s + lz[i] * c;
        pts.push_back(projectDirectionalXZ({wx, yBot, wz}, sunDir, yGround));
        pts.push_back(projectDirectionalXZ({wx, yTop, wz}, sunDir, yGround));
    }
    emitClippedShadowPoly(buildConvexHullXZ(std::move(pts)), yGround);
}

void drawDirectionalCylinderShadow(float cx, float cz, float radius,
                                   float yBot, float yTop, int sides,
                                   const glm::vec3& sunDir, float yGround) {
    std::vector<glm::vec2> pts;
    pts.reserve(static_cast<std::size_t>(sides) * 2);
    for (int i = 0; i < sides; ++i) {
        const float a = kTwoPi * static_cast<float>(i) / static_cast<float>(sides);
        const float wx = cx + radius * std::cos(a);
        const float wz = cz + radius * std::sin(a);
        pts.push_back(projectDirectionalXZ({wx, yBot, wz}, sunDir, yGround));
        pts.push_back(projectDirectionalXZ({wx, yTop, wz}, sunDir, yGround));
    }
    emitClippedShadowPoly(buildConvexHullXZ(std::move(pts)), yGround);
}

void drawPointCylinderShadow(float cx, float cz, float radius,
                             float yBot, float yTop, int sides,
                             const glm::vec3& lightPos, float yGround) {
    std::vector<glm::vec2> pts;
    pts.reserve(static_cast<std::size_t>(sides) * 2);
    for (int i = 0; i < sides; ++i) {
        const float a = kTwoPi * static_cast<float>(i) / static_cast<float>(sides);
        const float wx = cx + radius * std::cos(a);
        const float wz = cz + radius * std::sin(a);
        pts.push_back(projectPointLightXZ({wx, yBot, wz}, lightPos, yGround));
        pts.push_back(projectPointLightXZ({wx, yTop, wz}, lightPos, yGround));
    }
    emitClippedShadowPoly(buildConvexHullXZ(std::move(pts)), yGround);
}

void drawPointBoxShadow(float cx, float cz, float halfW, float halfD,
                        float yBot, float yTop,
                        const glm::vec3& lightPos, float yGround) {
    const float lx[4] = {-halfW, halfW, halfW, -halfW};
    const float lz[4] = {-halfD, -halfD, halfD, halfD};
    std::vector<glm::vec2> pts;
    pts.reserve(8);
    for (int i = 0; i < 4; ++i) {
        pts.push_back(projectPointLightXZ({cx + lx[i], yBot, cz + lz[i]}, lightPos, yGround));
        pts.push_back(projectPointLightXZ({cx + lx[i], yTop, cz + lz[i]}, lightPos, yGround));
    }
    emitClippedShadowPoly(buildConvexHullXZ(std::move(pts)), yGround);
}

void drawLampDiffuserGlow(const LampPlacement& lamp, float nf) {
    glPushMatrix();
    glTranslatef(lamp.x, lamp.y, lamp.z);
    glRotatef(lamp.yawDeg, 0.0f, 1.0f, 0.0f);
    glScalef(lamp.heightScale, lamp.heightScale, lamp.heightScale);
    setColor(kEmitLampWarm);
    setEmissionRgb(kEmitLampWarm.r * nf * 0.96f,
                   kEmitLampWarm.g * nf * 0.90f,
                   kEmitLampWarm.b * nf * 0.65f);
    drawBoxAt(0.0f, 5.178f, 1.35f, 0.34f, 0.025f, 0.68f);
    glPopMatrix();
}

}  // namespace

void drawTerminalGroundShell(const InteriorTextures& textures) {
    glPushAttrib(GL_LIGHTING_BIT);
    glPushMatrix();

    // Front & rear access ramps (custom shape, cross-product normals, stone paver texture)
    applyMaterialSpec(kMatConcrete);
    if (textures.plazaPaverTex != 0) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, textures.plazaPaverTex);
        setColor({0.95f, 0.94f, 0.91f});
    } else {
        setColor(kPlazaStone);
    }
    glPushMatrix();
    glTranslatef(0.0f, -kTerminalPlinthY + kPlazaY, 9.6f);
    drawAccessRamp(10.0f, kTerminalPlinthY - kPlazaY, 2.2f);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0.0f, -kTerminalPlinthY + kConcourseY, -9.6f);
    glRotatef(180.0f, 0.0f, 1.0f, 0.0f);
    drawAccessRamp(10.0f, kTerminalPlinthY - kConcourseY, 2.2f);
    glPopMatrix();
    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);

    // Ground-floor perimeter walls (matte precast concrete panels, world-meter tiling)
    const Rgb wallTint{0.97f, 0.97f, 0.95f};
    for (const float sx : {-15.65f, 15.65f}) {
        drawTexturedBoxAt(sx, 0.0f, 0.0f, kTerminalWallT, kTerminalGroundH, 15.6f,
                          0.25f, textures.concreteFacadeTex, kMatConcrete, wallTint);
    }
    for (const float wz : {7.65f, -7.65f}) {
        drawTexturedBoxAt(-14.30f, 0.0f, wz, 2.40f, kTerminalGroundH, kTerminalWallT,
                          0.25f, textures.concreteFacadeTex, kMatConcrete, wallTint);
        drawTexturedBoxAt(14.30f, 0.0f, wz, 2.40f, kTerminalGroundH, kTerminalWallT,
                          0.25f, textures.concreteFacadeTex, kMatConcrete, wallTint);
        for (const float wx : {-10.50f, 10.50f}) {
            drawTexturedBoxAt(wx, 0.0f, wz, 5.20f, kTerminalWinMinY, kTerminalWallT,
                              0.25f, textures.concreteFacadeTex, kMatConcrete, wallTint);
            drawTexturedBoxAt(wx, kTerminalWinMaxY, wz, 5.20f, kTerminalGroundH - kTerminalWinMaxY, kTerminalWallT,
                              0.25f, textures.concreteFacadeTex, kMatConcrete, wallTint);
        }
        drawTexturedBoxAt(-5.10f, 0.0f, wz, 5.60f, kTerminalGroundH, kTerminalWallT,
                          0.25f, textures.concreteFacadeTex, kMatConcrete, wallTint);
        drawTexturedBoxAt(5.10f, 0.0f, wz, 5.60f, kTerminalGroundH, kTerminalWallT,
                          0.25f, textures.concreteFacadeTex, kMatConcrete, wallTint);
        drawTexturedBoxAt(0.0f, kTerminalDoorH, wz, kTerminalDoorHalfW * 2.0f, kTerminalGroundH - kTerminalDoorH,
                          kTerminalWallT, 0.25f, textures.concreteFacadeTex, kMatConcrete, wallTint);
    }

    // Level 3 leaves: 4 front facade structural pilasters (matte architectural concrete)
    applyMaterialSpec(kMatConcrete);
    setColor(kConcreteMid);
    for (const float px : {-14.0f, -7.0f, 7.0f, 14.0f}) {
        drawBoxAt(px, 0.0f, 7.85f, 0.90f, kTerminalGroundH, 0.45f);
    }

    // Level 3 leaves: curtain window mullions & sills (polished steel)
    applyMaterialSpec(kMatSteel);
    setColor(kSteelDark);
    for (const float wz : {7.66f, -7.66f}) {
        for (const float wx : {-10.5f, 10.5f}) {
            drawBoxAt(wx, kTerminalWinMinY, wz, 5.20f, 0.07f, 0.34f);
            drawBoxAt(wx, kTerminalWinMaxY - 0.07f, wz, 5.20f, 0.07f, 0.34f);
            drawBoxAt(wx, kTerminalWinMinY, wz, 0.09f, kTerminalWinMaxY - kTerminalWinMinY, 0.14f);
        }
    }

    // Level 3 leaves: open front & rear entrance portal frames + overhead sliding door track rails
    setColor(kSteelDark);
    for (const float pz : {7.68f, -7.68f}) {
        drawBoxAt(-2.50f, 0.0f, pz, 0.40f, 3.25f, 0.44f);
        drawBoxAt(2.50f, 0.0f, pz, 0.40f, 3.25f, 0.44f);
        drawBoxAt(0.0f, kTerminalDoorH, pz, 5.40f, 0.30f, 0.44f);
    }
    for (const float tz : {7.96f, -7.96f}) {
        drawBoxAt(0.0f, 2.82f, tz, 9.20f, 0.12f, 0.14f);
    }

    // Translucent non-emissive architectural glass pass for static curtain windows
    // (rear -Z panes first, then front +Z panes; drawn after opaque interior & walls).
    for (const float wx : {-10.5f, 10.5f}) {
        drawArchitecturalGlassPane(wx, kTerminalWinMinY + 0.07f, -7.72f, 5.12f,
                                   kTerminalWinMaxY - kTerminalWinMinY - 0.14f, 0.06f);
    }
    for (const float wx : {-10.5f, 10.5f}) {
        drawArchitecturalGlassPane(wx, kTerminalWinMinY + 0.07f, 7.72f, 5.12f,
                                   kTerminalWinMaxY - kTerminalWinMinY - 0.14f, 0.06f);
    }

    glPopMatrix();
    glPopAttrib();
}

TerminalDynamicLists buildTerminalDynamicLists() {
    TerminalDynamicLists lists;
    lists.slidingDoorOpaque = compileList(drawSlidingDoorOpaqueGeometry);
    lists.slidingDoorGlass = compileList(drawSlidingDoorGlassGeometry);
    lists.barrierBase = compileList(drawBarrierBaseGeometry);
    lists.barrierArm = compileList(drawBarrierArmGeometry);
    return lists;
}

void drawTerminalSlidingDoors(float slideMeters, const TerminalDynamicLists* lists) {
    const float leftCenterX = -1.15f - slideMeters;
    const float rightCenterX = 1.15f + slideMeters;

    for (const float tz : {7.96f, -7.96f}) {
        drawSlidingDoorLeaf(leftCenterX, tz, false, lists);
        drawSlidingDoorLeaf(rightCenterX, tz, false, lists);
    }

    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    // Draw rear (-Z) door glass first, then front (+Z) door glass.
    for (const float tz : {-7.96f, 7.96f}) {
        drawSlidingDoorLeaf(leftCenterX, tz, true, lists);
        drawSlidingDoorLeaf(rightCenterX, tz, true, lists);
    }
    glDepthMask(GL_TRUE);
    glPopAttrib();
}

void drawTerminalUpperHierarchy(const InteriorTextures& textures) {
    glPushAttrib(GL_LIGHTING_BIT);
    applyMaterialSpec(kMatConcrete);
    setColor(kConcreteMid);
    drawBoxAt(0.0f, -kTerminalPlinthY, 0.0f, kTerminalWidth + 1.2f, kTerminalPlinthY, kTerminalDepth + 1.2f);
    drawTerminalSecondFloor(textures);
    drawTerminalEntranceCanopy(textures);
    drawTerminalRoofPenthouse(textures);
    glPopAttrib();
}

void drawGroundAndCirculation(const PlotInfo& plot, const InteriorTextures& textures) {
    // 1. Base lawn (subdivided 12x15 grid, mipmapped grass texture, 1 repeat = 5x5 m, matte)
    drawTexturedSubdividedPlaneY(0.0f, kLawnY, 0.0f, plot.width, plot.depth,
                                 12, 15, 0.20f, textures.grassTex, kMatGrass, {0.98f, 0.99f, 0.96f});

    // 2. Continuous bus circulation asphalt (subdivided for Gouraud light pools, 1 repeat = 4x4 m, matte):
    const Rgb asphaltTint{0.96f, 0.97f, 0.99f};
    drawTexturedSubdividedPlaneY(0.0f, kAsphaltY, -26.5f, 72.0f, 35.0f,
                                 18, 9, 0.25f, textures.asphaltTex, kMatAsphalt, asphaltTint);
    drawTexturedSubdividedPlaneY(-30.0f, kAsphaltY, 14.0f, 12.0f, 46.0f,
                                 3, 12, 0.25f, textures.asphaltTex, kMatAsphalt, asphaltTint);
    drawTexturedSubdividedPlaneY(30.0f, kAsphaltY, 14.0f, 12.0f, 46.0f,
                                 3, 12, 0.25f, textures.asphaltTex, kMatAsphalt, asphaltTint);
    drawTexturedSubdividedPlaneY(0.0f, kAsphaltY, 40.75f, 72.0f, 7.5f,
                                 24, 4, 0.25f, textures.asphaltTex, kMatAsphalt, asphaltTint);
    drawTexturedSubdividedPlaneY(0.0f, kAsphaltY, 47.25f, kGateRoadHalfW * 2.0f, 5.5f,
                                 4, 3, 0.25f, textures.asphaltTex, kMatAsphalt, asphaltTint);

    // 3. Lane dividers, edge lines, stop bars, crosswalks, and directional arrows (matte paint)
    glPushAttrib(GL_LIGHTING_BIT);
    applyMaterialSpec(kMatMatte);
    setColor(kMarkingYellow);
    drawPlaneAt(-0.12f, kMarkingY, 47.25f, 0.10f, 5.4f);
    drawPlaneAt(0.12f, kMarkingY, 47.25f, 0.10f, 5.4f);
    for (int i = 0; i < 3; ++i) {
        drawPlaneAt(0.0f, kMarkingY, 38.2f + 2.4f * static_cast<float>(i), 0.16f, 1.3f);
    }

    setColor(kMarkingWhite);
    drawPlaneAt(-kGateRoadHalfW + 0.12f, kMarkingY, 47.25f, 0.14f, 5.4f);
    drawPlaneAt(kGateRoadHalfW - 0.12f, kMarkingY, 47.25f, 0.14f, 5.4f);

    for (const float fx : {-19.95f, 19.95f}) {
        drawPlaneAt(fx, kMarkingY, kCollectorZMax - 0.14f, 32.1f, 0.14f);
    }
    drawPlaneAt(0.0f, kMarkingY, kCollectorZMin + 0.14f, 48.0f, 0.14f);

    for (const float sx : {-24.15f, 24.15f}) {
        drawPlaneAt(sx, kMarkingY, 14.0f, 0.14f, 45.6f);
    }
    for (const float sx : {-35.85f, 35.85f}) {
        drawPlaneAt(sx, kMarkingY, 17.75f, 0.14f, 53.3f);
    }

    for (int i = 0; i < 8; ++i) {
        const float mz = -6.0f + 5.6f * static_cast<float>(i);
        drawPlaneAt(-30.0f, kMarkingY, mz, 0.22f, 2.6f);
        drawPlaneAt(30.0f, kMarkingY, mz, 0.22f, 2.6f);
    }
    for (int i = 0; i < 4; ++i) {
        const float mx = 8.5f + 5.0f * static_cast<float>(i);
        drawPlaneAt(-mx, kMarkingY, 40.75f, 2.4f, 0.18f);
        drawPlaneAt(mx, kMarkingY, 40.75f, 2.4f, 0.18f);
    }
    for (int i = 0; i < 9; ++i) {
        const float mx = -28.0f + 7.0f * static_cast<float>(i);
        drawPlaneAt(mx, kMarkingY, -29.5f, 3.6f, 0.24f);
    }

    drawPlaneAt(-1.95f, kMarkingY, 49.2f, 3.3f, 0.36f);
    drawPlaneAt(-6.25f, kMarkingY, 40.75f, 0.36f, 6.4f);
    drawPlaneAt(30.0f, kMarkingY, 16.4f, 11.0f, 0.36f);

    drawArrowAt(1.95f, 47.0f, 0.0f);
    drawArrowAt(-1.95f, 47.0f, 180.0f);
    drawArrowAt(10.5f, 40.75f, -90.0f);
    drawArrowAt(20.5f, 40.75f, -90.0f);
    drawArrowAt(-20.5f, 40.75f, -90.0f);
    drawArrowAt(-10.5f, 40.75f, -90.0f);
    for (const float az : {-4.0f, 8.0f, 20.0f, 32.0f}) {
        drawArrowAt(30.0f, az, 0.0f);
        drawArrowAt(-30.0f, az, 180.0f);
    }
    drawArrowAt(18.0f, -31.8f, 90.0f);
    drawArrowAt(-18.0f, -31.8f, 90.0f);

    for (const float cx : {-4.60f, 4.60f}) {
        for (int s = 0; s < 6; ++s) {
            drawPlaneAt(cx, kMarkingY, 37.8f + 1.15f * static_cast<float>(s), 1.35f, 0.55f);
        }
    }

    for (const float bx : {-10.0f, 10.0f}) {
        drawPlaneAt(bx - 2.6f, kMarkingY, -17.5f, 0.20f, 12.5f);
        drawPlaneAt(bx + 2.6f, kMarkingY, -17.5f, 0.20f, 12.5f);
        drawPlaneAt(bx, kMarkingY, -23.8f, 5.4f, 0.22f);
    }
    setColor(kMarkingYellow);
    for (int i = -6; i <= 6; ++i) {
        drawPlaneAt(2.8f * static_cast<float>(i), kMarkingY, -10.5f, 1.3f, 1.6f);
    }

    // 4. Rear Apron Median Island
    applyMaterialSpec(kMatConcrete);
    setColor(kConcreteMid);
    drawBoxAt(0.0f, kAsphaltY, -39.5f, 20.0f, 0.14f, 7.0f);
    applyMaterialSpec(kMatGrass);
    setColor(kGrassColor);
    drawBoxAt(0.0f, kAsphaltY + 0.14f, -39.5f, 18.6f, 0.04f, 5.6f);
    glPopAttrib();

    // 5. Arrival Plaza, Gate Sidewalks, Central Path, Side Paths, Rear Concourse
    //    (finely subdivided in the lit zones so GL_LIGHT1, GL_LIGHT2, and GL_LIGHT3 produce crisp pools!)
    drawTexturedSubdividedPlaneY(0.0f, kPlazaY, 31.0f, 48.0f, 12.0f,
                                 24, 8, 0.333f, textures.plazaPaverTex, kMatConcrete, {0.98f, 0.97f, 0.94f});

    const float gateSwW = kGateSidewalkOuterX - kGateRoadHalfW;
    const float gateSwX = (kGateSidewalkOuterX + kGateRoadHalfW) * 0.5f;
    const Rgb walkTint{1.0f, 0.97f, 0.90f};
    drawTexturedSubdividedPlaneY(-gateSwX, kWalkwayY, 47.25f, gateSwW, 5.5f,
                                 1, 3, 0.333f, textures.plazaPaverTex, kMatConcrete, walkTint);
    drawTexturedSubdividedPlaneY(gateSwX, kWalkwayY, 47.25f, gateSwW, 5.5f,
                                 1, 3, 0.333f, textures.plazaPaverTex, kMatConcrete, walkTint);
    drawTexturedSubdividedPlaneY(0.0f, kWalkwayY, 30.0f, 11.0f, 14.0f,
                                 8, 10, 0.333f, textures.plazaPaverTex, kMatConcrete, walkTint);
    drawTexturedSubdividedPlaneY(-18.5f, kWalkwayY, 15.0f, 5.0f, 20.0f,
                                 2, 8, 0.333f, textures.plazaPaverTex, kMatConcrete, walkTint);
    drawTexturedSubdividedPlaneY(18.5f, kWalkwayY, 15.0f, 5.0f, 20.0f,
                                 2, 8, 0.333f, textures.plazaPaverTex, kMatConcrete, walkTint);
    drawTexturedSubdividedPlaneY(0.0f, kConcourseY, 4.0f, 48.0f, 6.0f,
                                 16, 2, 0.333f, textures.plazaPaverTex, kMatConcrete, {0.95f, 0.95f, 0.92f});

    // 6. Front landscaped planter beds flanking the gate sidewalks
    glPushAttrib(GL_LIGHTING_BIT);
    for (const float fx : {-11.5f, 11.5f}) {
        applyMaterialSpec(kMatConcrete);
        setColor(kConcreteLight);
        drawBoxAt(fx, kLawnY, 47.3f, 7.6f, 0.28f, 2.4f);
        applyMaterialSpec(kMatGrass);
        setColor(kGrassColor);
        drawBoxAt(fx, kLawnY + 0.28f, 47.3f, 6.8f, 0.05f, 1.6f);
    }
    glPopAttrib();
}

void drawMainTerminalHierarchy(const InteriorTextures& interiorTextures, GLuint interiorList, GLuint groundShellList,
                               GLuint upperList, float daylight, float terminalDoorSlideM, float conveyorOffsetM,
                               float conveyorRollerDeg, const TerminalDynamicLists* terminalDynLists,
                               const InteriorDynamicLists* interiorDynLists) {
    glPushMatrix();
    glTranslatef(kTerminalCenterX, kTerminalPlinthY, kTerminalCenterZ);

    // Level 2A: Ground-floor interior, day/night ceiling emissives, conveyor, shell, sliding doors
    if (interiorList != 0) {
        glCallList(interiorList);
    } else {
        drawTerminalInterior(interiorTextures);
    }
    drawInteriorCeilingEmissives(daylight);
    drawDynamicBaggageConveyor(conveyorOffsetM, conveyorRollerDeg, interiorDynLists);
    if (groundShellList != 0) {
        glCallList(groundShellList);
    } else {
        drawTerminalGroundShell(interiorTextures);
    }
    drawTerminalSlidingDoors(terminalDoorSlideM, terminalDynLists);

    // Level 2B..2D: Opaque plinth, 2nd floor shell & interior, entrance canopy, penthouse & SoR water tank
    if (upperList != 0) {
        glCallList(upperList);
    } else {
        drawTerminalUpperHierarchy(interiorTextures);
    }
    // Dynamic 2nd-floor interior ceiling lights rendered behind the transparent glass ribbons
    drawSecondFloorInteriorEmissives(daylight);
    drawTerminalSecondFloorGlass();

    glPopMatrix();
}

void drawCoveredBoardingPlatform(const InteriorTextures& textures) {
    glPushAttrib(GL_LIGHTING_BIT | GL_TEXTURE_BIT | GL_ENABLE_BIT);
    glPushMatrix();
    glTranslatef(kPlatformCenterX, 0.0f, kPlatformCenterZ);

    // 1. Raised concrete platform deck (matte concrete)
    applyMaterialSpec(kMatConcrete);
    setColor(kConcreteLight);
    drawBoxAt(0.0f, 0.0f, 0.0f, kPlatformWidth, kPlatformDeckY, kPlatformDepth);

    // 2 & 3. Safety tactile edge strips (matte yellow)
    applyMaterialSpec(kMatMatte);
    setColor(kMarkingYellow);
    drawBoxAt(0.0f, kPlatformDeckY, -4.75f, kPlatformWidth - 0.4f, 0.02f, 0.40f);
    drawBoxAt(0.0f, kPlatformDeckY, 4.75f, kPlatformWidth - 0.4f, 0.02f, 0.40f);

    // 4, 5, 6. Three custom access ramps (stone paver texture, cross-product normals)
    applyMaterialSpec(kMatConcrete);
    if (textures.plazaPaverTex != 0) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, textures.plazaPaverTex);
        setColor({0.95f, 0.94f, 0.91f});
    } else {
        setColor(kPlazaStone);
    }
    glPushMatrix();
    glTranslatef(0.0f, kConcourseY, 6.0f);
    drawAccessRamp(12.0f, kPlatformDeckY - kConcourseY, 2.0f);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(-23.0f, kAsphaltY, 0.0f);
    glRotatef(-90.0f, 0.0f, 1.0f, 0.0f);
    drawAccessRamp(4.0f, kPlatformDeckY - kAsphaltY, 2.0f);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(23.0f, kAsphaltY, 0.0f);
    glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
    drawAccessRamp(4.0f, kPlatformDeckY - kAsphaltY, 2.0f);
    glPopMatrix();
    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);

    // 7. Longitudinal steel spine beam (polished steel)
    applyMaterialSpec(kMatSteel);
    setColor(kSteelDark);
    drawBoxAt(0.0f, 4.68f, 0.0f, kPlatformWidth - 2.0f, 0.24f, 0.45f);

    // 8. Custom handcrafted Wave Canopy Roof (semi-gloss ribbed membrane)
    applyMaterialSpec(kMatCanopyMembrane);
    if (textures.canopyRibTex != 0) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, textures.canopyRibTex);
        setColor({0.28f, 0.62f, 0.90f});
    } else {
        setColor(kTransitBlue);
    }
    glPushMatrix();
    glTranslatef(0.0f, kPlatformRoofY + 0.22f, 0.0f);
    drawWaveCanopySegment(kPlatformWidth + 1.0f, kPlatformDepth + 0.6f, 0.26f, 4, 0.25f);
    glPopMatrix();
    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);

    // 9 & 10. Two departure bay gate totems
    for (const float bx : {-10.0f, 10.0f}) {
        applyMaterialSpec(kMatSteel);
        setColor(kSteelDark);
        drawBoxAt(bx, kPlatformDeckY, -4.1f, 0.22f, 2.4f, 0.22f);
        applyMaterialSpec(kMatPlastic);
        setColor(kTransitOrange);
        drawBoxAt(bx, kPlatformDeckY + 2.0f, -4.1f, 1.6f, 0.65f, 0.28f);
    }

    glPopMatrix();
    glPopAttrib();
}

void drawTicketKiosk() {
    glPushAttrib(GL_LIGHTING_BIT);
    glPushMatrix();
    glTranslatef(kKioskCenterX, kPlazaY, kKioskCenterZ);

    applyMaterialSpec(kMatConcrete);
    setColor(kConcreteMid);
    drawBoxAt(0.0f, 0.0f, 0.0f, 6.4f, 0.16f, 5.4f);
    setColor(kConcreteLight);
    drawBoxAt(0.0f, 0.16f, 0.0f, 5.6f, 2.95f, 4.6f);

    applyMaterialSpec(kMatPlastic);
    setColor(kTransitBlue);
    drawBoxAt(-2.85f, 0.16f, 2.35f, 0.36f, 3.10f, 0.36f);
    drawBoxAt(2.85f, 0.16f, 2.35f, 0.36f, 3.10f, 0.36f);

    applyMaterialSpec(kMatWood);
    setColor(kWoodWarm);
    drawBoxAt(0.0f, 1.05f, 2.45f, 4.4f, 0.14f, 0.55f);

    applyMaterialSpec(kMatSteel);
    setColor(kGlassTint);
    drawBoxAt(-1.15f, 1.19f, 2.32f, 1.8f, 1.25f, 0.08f);
    drawBoxAt(1.15f, 1.19f, 2.32f, 1.8f, 1.25f, 0.08f);
    setColor(kSteelDark);
    drawBoxAt(0.0f, 1.19f, 2.33f, 0.18f, 1.25f, 0.12f);

    drawBoxAt(0.0f, 3.11f, 0.0f, 6.6f, 0.28f, 5.6f);
    applyMaterialSpec(kMatPlastic);
    setColor(kTransitOrange);
    drawBoxAt(0.0f, 3.39f, 2.25f, 4.6f, 0.52f, 0.26f);

    {
        const float px = 0.0f;
        const float py = 2.65f;
        const float pz = 2.32f;
        glPushMatrix();
        glTranslatef(px, py, pz);
        glRotatef(-28.0f, 1.0f, 0.0f, 0.0f);
        glTranslatef(-px, -py, -pz);
        setColor(kTransitOrange);
        drawBoxAt(0.0f, 2.60f, 3.10f, 4.8f, 0.10f, 1.55f);
        glPopMatrix();
    }

    glPopMatrix();
    glPopAttrib();
}

void drawWaitingPavilion() {
    glPushAttrib(GL_LIGHTING_BIT);
    glPushMatrix();
    glTranslatef(kWaitPavilionX, kPlazaY, kWaitPavilionZ);

    applyMaterialSpec(kMatConcrete);
    setColor(kConcreteMid);
    drawBoxAt(0.0f, 0.0f, 0.0f, 8.2f, 0.12f, 5.2f);

    applyMaterialSpec(kMatSteel);
    setColor(kSteelDark);
    for (const float px : {-3.6f, 3.6f}) {
        for (const float pz : {-2.1f, 2.1f}) {
            drawBoxAt(px, 0.12f, pz, 0.22f, 3.10f, 0.22f);
        }
    }

    setColor(kGlassTint);
    drawBoxAt(0.0f, 0.25f, -2.1f, 6.9f, 2.35f, 0.08f);
    drawBoxAt(-3.6f, 0.25f, 0.0f, 0.08f, 2.35f, 3.9f);
    drawBoxAt(3.6f, 0.25f, 0.0f, 0.08f, 2.35f, 3.9f);

    applyMaterialSpec(kMatPlastic);
    setColor(kTransitBlue);
    drawBoxAt(0.0f, 0.90f, -1.96f, 2.8f, 1.45f, 0.14f);

    glPushMatrix();
    glTranslatef(0.0f, 3.25f, 0.0f);
    glRotatef(-7.0f, 1.0f, 0.0f, 0.0f);
    applyMaterialSpec(kMatConcrete);
    setColor(kConcreteLight);
    shapes::box(8.8f, 0.22f, 5.8f);
    applyMaterialSpec(kMatPlastic);
    setColor(kTransitOrange);
    drawBoxAt(0.0f, 0.11f, 2.80f, 8.8f, 0.14f, 0.22f);
    glPopMatrix();

    glPopMatrix();
    glPopAttrib();
}

void drawTerminalSignPylon() {
    glPushAttrib(GL_LIGHTING_BIT);
    glPushMatrix();
    glTranslatef(kLandmarkX, kPlazaY, kLandmarkZ);

    applyMaterialSpec(kMatConcrete);
    setColor(kConcreteMid);
    drawBoxAt(0.0f, 0.0f, 0.0f, 3.2f, 0.30f, 1.8f);
    setColor(kConcreteLight);
    drawBoxAt(0.0f, 0.30f, 0.0f, 2.6f, 0.30f, 1.3f);

    applyMaterialSpec(kMatSteel);
    setColor(kSteelDark);
    drawBoxAt(-0.95f, 0.60f, 0.0f, 0.32f, 5.20f, 0.42f);
    drawBoxAt(0.95f, 0.60f, 0.0f, 0.32f, 5.20f, 0.42f);

    applyMaterialSpec(kMatPlastic);
    setColor(kTransitBlue);
    drawBoxAt(0.0f, 1.40f, 0.0f, 1.55f, 3.60f, 0.26f);
    setColor(kTransitOrange);
    drawBoxAt(0.0f, 4.35f, 0.0f, 2.80f, 0.80f, 0.36f);

    // Top polished brass transit ring emblem + matte beacon core (glows at night via overlay)
    applyMaterialSpec(kMatBrass);
    setColor(kTransitOrange);
    glPushMatrix();
    glTranslatef(0.0f, 5.85f, 0.0f);
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    shapes::torus(0.55f, 0.10f, 10, 4);
    glPopMatrix();

    applyMaterialSpec(kMatMatte);
    setColor({0.84f, 0.82f, 0.74f});
    glPushMatrix();
    glTranslatef(0.0f, 5.85f, 0.0f);
    glScalef(0.28f, 0.35f, 0.22f);
    drawSmoothIcoSphere(1.0f);
    glPopMatrix();

    glPopMatrix();
    glPopAttrib();
}

void drawBusLaneBoomBarrier(float barrierAngleDeg, const TerminalDynamicLists* lists) {
    glPushMatrix();
    glTranslatef(kBarrierX, kAsphaltY, kBarrierZ);

    if (lists && lists->barrierBase != 0) {
        glCallList(lists->barrierBase);
    } else {
        drawBarrierBaseGeometry();
    }

    {
        const float px = -2.2f;
        const float py = 0.95f;
        const float pz = 0.0f;
        glPushMatrix();
        glTranslatef(px, py, pz);
        glRotatef(barrierAngleDeg, 0.0f, 0.0f, 1.0f);
        glTranslatef(-px, -py, -pz);
        if (lists && lists->barrierArm != 0) {
            glCallList(lists->barrierArm);
        } else {
            drawBarrierArmGeometry();
        }
        glPopMatrix();
    }

    glPopMatrix();
}

void drawVehicleAccessSigns(const InteriorTextures& textures) {
    drawRoadSignPost(kEntrySignX, kEntrySignZ, 0.0f, textures.busEntrySign, {0.18f, 0.70f, 0.36f});
    drawRoadSignPost(kExitSignX, kExitSignZ, 0.0f, textures.busExitSign, kTransitOrange);
}

void drawDecorativeFountain(const InteriorTextures& textures) {
    constexpr int kSlices = 12;
    constexpr float kBaseStepH = 0.14f;
    constexpr float kWallTopY = 0.48f;
    constexpr float kOuterWallR = 1.82f;
    constexpr float kInnerWallR = kFountainPoolRadius;

    glPushAttrib(GL_LIGHTING_BIT | GL_TEXTURE_BIT | GL_ENABLE_BIT);
    glPushMatrix();
    glTranslatef(kFountainX, kPlazaY, kFountainZ);

    // 1. Outer stepped plinth base (matte concrete)
    applyMaterialSpec(kMatConcrete);
    setColor(kConcreteMid);
    shapes::cylinder(kFountainOuterRadius, kBaseStepH, kSlices, true);

    // 2. Dark tiled recessed basin floor (semi-gloss wet ceramic tile)
    applyMaterialSpec(kMatTile);
    setColor({0.16f, 0.28f, 0.38f});
    glPushMatrix();
    glTranslatef(0.0f, kBaseStepH, 0.0f);
    shapes::cylinder(kInnerWallR + 0.02f, 0.04f, kSlices, true);
    glPopMatrix();

    // 3. Closed annular basin curb wall — FIXED CCW outward/upward/inward winding & cross-product normals!
    if (textures.stoneReliefTex != 0) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, textures.stoneReliefTex);
        setColor({0.95f, 0.94f, 0.91f});
    } else {
        setColor(kConcreteLight);
    }

    glBegin(GL_QUADS);
    for (int i = 0; i < kSlices; ++i) {
        const float u0 = static_cast<float>(i) / static_cast<float>(kSlices) * 4.0f;
        const float u1 = static_cast<float>(i + 1) / static_cast<float>(kSlices) * 4.0f;
        const float a0 = kTwoPi * static_cast<float>(i) / static_cast<float>(kSlices);
        const float a1 = kTwoPi * static_cast<float>(i + 1) / static_cast<float>(kSlices);
        const float c0 = std::cos(a0), s0 = std::sin(a0);
        const float c1 = std::cos(a1), s1 = std::sin(a1);

        // Outer wall (CCW outward: p0 bottom-a0 -> p3 top-a0 -> p2 top-a1 -> p1 bottom-a1)
        {
            const glm::vec3 p0{kOuterWallR * c0, kBaseStepH, kOuterWallR * s0};
            const glm::vec3 p1{kOuterWallR * c0, kWallTopY,  kOuterWallR * s0};
            const glm::vec3 p2{kOuterWallR * c1, kWallTopY,  kOuterWallR * s1};
            const glm::vec3 p3{kOuterWallR * c1, kBaseStepH, kOuterWallR * s1};
            const glm::vec3 n = computeQuadNormal(p0, p1, p3);
            glNormal3f(n.x, n.y, n.z);
            glTexCoord2f(u0, 0.0f); glVertex3f(p0.x, p0.y, p0.z);
            glTexCoord2f(u0, 0.35f); glVertex3f(p1.x, p1.y, p1.z);
            glTexCoord2f(u1, 0.35f); glVertex3f(p2.x, p2.y, p2.z);
            glTexCoord2f(u1, 0.0f); glVertex3f(p3.x, p3.y, p3.z);
        }

        // Top stone coping rim (CCW upward +Y: outer-a0 -> inner-a0 -> inner-a1 -> outer-a1)
        {
            const glm::vec3 p0{kOuterWallR * c0, kWallTopY, kOuterWallR * s0};
            const glm::vec3 p1{kInnerWallR * c0, kWallTopY, kInnerWallR * s0};
            const glm::vec3 p2{kInnerWallR * c1, kWallTopY, kInnerWallR * s1};
            const glm::vec3 p3{kOuterWallR * c1, kWallTopY, kOuterWallR * s1};
            const glm::vec3 n = computeQuadNormal(p0, p1, p3);
            glNormal3f(n.x, n.y, n.z);
            glTexCoord2f(u0, 0.35f); glVertex3f(p0.x, p0.y, p0.z);
            glTexCoord2f(u0, 0.65f); glVertex3f(p1.x, p1.y, p1.z);
            glTexCoord2f(u1, 0.65f); glVertex3f(p2.x, p2.y, p2.z);
            glTexCoord2f(u1, 0.35f); glVertex3f(p3.x, p3.y, p3.z);
        }

        // Inner pool wall (CCW inward: bottom-a0 -> bottom-a1 -> top-a1 -> top-a0)
        {
            const glm::vec3 p0{kInnerWallR * c0, kBaseStepH, kInnerWallR * s0};
            const glm::vec3 p1{kInnerWallR * c1, kBaseStepH, kInnerWallR * s1};
            const glm::vec3 p2{kInnerWallR * c1, kWallTopY,  kInnerWallR * s1};
            const glm::vec3 p3{kInnerWallR * c0, kWallTopY,  kInnerWallR * s0};
            const glm::vec3 n = computeQuadNormal(p0, p1, p3);
            glNormal3f(n.x, n.y, n.z);
            glTexCoord2f(u0, 0.0f); glVertex3f(p0.x, p0.y, p0.z);
            glTexCoord2f(u1, 0.0f); glVertex3f(p1.x, p1.y, p1.z);
            glTexCoord2f(u1, 0.35f); glVertex3f(p2.x, p2.y, p2.z);
            glTexCoord2f(u0, 0.35f); glVertex3f(p3.x, p3.y, p3.z);
        }
    }
    glEnd();

    // 4. Transit blue trim band around outer basin coping
    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);
    applyMaterialSpec(kMatPlastic);
    setColor(kTransitBlue);
    glPushMatrix();
    glTranslatef(0.0f, kWallTopY - 0.07f, 0.0f);
    shapes::cylinder(kOuterWallR + 0.025f, 0.06f, kSlices, false);
    glPopMatrix();

    // 5. Sculpted central Surface of Revolution pedestal & catch bowl (13 profile pts x 24 slices)
    applyMaterialSpec(kMatTile);
    if (textures.stoneReliefTex != 0) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, textures.stoneReliefTex);
        setColor({0.95f, 0.94f, 0.91f});
    } else {
        setColor(kConcreteLight);
    }
    drawFountainSculptedCenter(false);
    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);

    // Polished brass spray nozzle finial tip right at y_local = kFountainNozzleLocalY (1.48 m)
    applyMaterialSpec(kMatBrass);
    setColor({0.88f, 0.72f, 0.34f});
    glPushMatrix();
    glTranslatef(0.0f, kFountainNozzleLocalY - 0.10f, 0.0f);
    shapes::cylinder(0.075f, 0.10f, 10, true);
    glPopMatrix();

    // 6. Translucent shallow water pool discs (lower basin + upper catch bowl, semi-gloss reflective)
    applyMaterialSpec(kMatSteel);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glColor4f(0.32f, 0.74f, 0.94f, 0.56f);
    glBegin(GL_TRIANGLES);
    glNormal3f(0.0f, 1.0f, 0.0f);
    for (int i = 0; i < kSlices; ++i) {
        const float a0 = kTwoPi * static_cast<float>(i) / static_cast<float>(kSlices);
        const float a1 = kTwoPi * static_cast<float>(i + 1) / static_cast<float>(kSlices);
        const float c0 = std::cos(a0), s0 = std::sin(a0);
        const float c1 = std::cos(a1), s1 = std::sin(a1);

        glVertex3f(0.0f, kFountainWaterLocalY, 0.0f);
        glVertex3f(kInnerWallR * c1, kFountainWaterLocalY, kInnerWallR * s1);
        glVertex3f(kInnerWallR * c0, kFountainWaterLocalY, kInnerWallR * s0);

        glVertex3f(0.0f, 1.13f, 0.0f);
        glVertex3f(0.64f * c1, 1.13f, 0.64f * s1);
        glVertex3f(0.64f * c0, 1.13f, 0.64f * s0);
    }
    glEnd();
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    glPopMatrix();
    glPopAttrib();
}

void drawWelcomeBezierCanopy(const InteriorTextures& textures) {
    glPushAttrib(GL_LIGHTING_BIT | GL_TEXTURE_BIT | GL_ENABLE_BIT);

    // Dual C1-continuous bicubic Bezier gull-wing shell spanning x in [-5.4, +5.4] across Central Walkway
    glPushMatrix();
    glTranslatef(0.0f, kWelcomeCanopyBaseY, kWelcomeCanopyCenterZ);
    applyMaterialSpec(kMatCanopyMembrane);
    if (textures.canopyRibTex != 0) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, textures.canopyRibTex);
        setColor({0.95f, 0.97f, 1.0f});
    } else {
        setColor({0.84f, 0.90f, 0.96f});
    }
    drawDualC1BezierCanopy(kWelcomeCanopyThickness, false);
    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);
    glPopMatrix();

    // 4 slender polished steel support piers anchored cleanly outside the gate pedestrian strip
    applyMaterialSpec(kMatSteel);
    for (const float px : {-5.15f, 5.15f}) {
        for (const float pz : {32.2f, 35.6f}) {
            applyMaterialSpec(kMatConcrete);
            setColor(kConcreteMid);
            drawBoxAt(px, kWalkwayY, pz, 0.36f, 0.16f, 0.36f);
            applyMaterialSpec(kMatSteel);
            setColor(kSteelDark);
            glPushMatrix();
            glTranslatef(px, kWalkwayY + 0.16f, pz);
            shapes::cylinder(0.095f, kWelcomeCanopyBaseY - kWalkwayY + 0.14f, 8, true);
            glPopMatrix();
        }
    }

    glPopAttrib();
}

void drawFountainFloodlightPole(float daylight) {
    const float nf = computeNightFactor(daylight);
    glPushAttrib(GL_LIGHTING_BIT);
    glPushMatrix();
    glTranslatef(kFountainLightX, kPlazaY, kFountainLightZ);

    applyMaterialSpec(kMatConcrete);
    setColor(kConcreteMid);
    shapes::cylinder(0.22f, 0.24f, 8, true);

    applyMaterialSpec(kMatSteel);
    setColor(kSteelDark);
    glPushMatrix();
    glTranslatef(0.0f, 0.24f, 0.0f);
    shapes::cylinder(0.075f, kFountainLightY - kPlazaY - 0.32f, 8, true);
    glPopMatrix();

    // Aimed floodlight head toward East Plaza fountain (8.8, 1.0, 29.8)
    const float headYaw = std::atan2(kFountainX - kFountainLightX, kFountainZ - kFountainLightZ) * (180.0f / kPi);
    glPushMatrix();
    glTranslatef(0.0f, kFountainLightY - kPlazaY - 0.06f, 0.0f);
    glRotatef(headYaw, 0.0f, 1.0f, 0.0f);
    glRotatef(36.0f, 1.0f, 0.0f, 0.0f);
    applyMaterialSpec(kMatSteel);
    setColor(kSteelDark);
    shapes::box(0.38f, 0.22f, 0.30f);

    applyMaterialSpec(kMatPlastic);
    setColor(nf > 0.05f ? Rgb{0.78f, 0.92f, 1.0f} : Rgb{0.72f, 0.78f, 0.84f});
    setEmissionRgb(0.68f * nf, 0.88f * nf, 1.00f * nf);
    drawBoxAt(0.0f, -0.09f, 0.16f, 0.32f, 0.18f, 0.04f);
    glPopMatrix();

    glPopMatrix();
    glPopAttrib();
}

void setupPlotLighting(const Frame& frame, const glm::vec3& busPos, float busYawDeg) {
    const float nf = computeNightFactor(frame.daylight);
    if (nf <= 0.01f) {
        glDisable(GL_LIGHT1);
        glDisable(GL_LIGHT2);
        glDisable(GL_LIGHT3);
        glDisable(GL_LIGHT4);
        return;
    }

    auto enablePointLight = [nf](GLenum lightId, const LightSpec& spec) {
        const GLfloat amb[4] = {spec.ambient[0] * nf, spec.ambient[1] * nf, spec.ambient[2] * nf, 1.0f};
        const GLfloat dif[4] = {spec.diffuse[0] * nf, spec.diffuse[1] * nf, spec.diffuse[2] * nf, 1.0f};
        const GLfloat spc[4] = {spec.specular[0] * nf, spec.specular[1] * nf, spec.specular[2] * nf, 1.0f};
        glLightfv(lightId, GL_POSITION, spec.pos);
        glLightfv(lightId, GL_AMBIENT, amb);
        glLightfv(lightId, GL_DIFFUSE, dif);
        glLightfv(lightId, GL_SPECULAR, spc);
        glLightf(lightId, GL_CONSTANT_ATTENUATION, spec.constAtten);
        glLightf(lightId, GL_LINEAR_ATTENUATION, spec.linearAtten);
        glLightf(lightId, GL_QUADRATIC_ATTENUATION, spec.quadAtten);
        glLightf(lightId, GL_SPOT_CUTOFF, 180.0f);
        glEnable(lightId);
    };

    // GL_LIGHT1: Warm golden point light beneath the Welcome Bezier Canopy
    enablePointLight(GL_LIGHT1, kLightArrivalCanopy);

    // GL_LIGHT2: Cool-cyan point light illuminating the East Plaza Fountain
    enablePointLight(GL_LIGHT2, kLightFountainCool);

    // GL_LIGHT3: Moving Coach Bus #2 headlight SPOTLIGHT (Bonus #3)
    {
        const float rad = busYawDeg * kDegToRad;
        const float c = std::cos(rad);
        const float s = std::sin(rad);
        const float wx = busPos.x + kBusHeadlightLocalX * c + kBusHeadlightLocalZ * s;
        const float wy = busPos.y + kBusHeadlightLocalY;
        const float wz = busPos.z - kBusHeadlightLocalX * s + kBusHeadlightLocalZ * c;
        const GLfloat pos[4] = {wx, wy, wz, 1.0f};
        const glm::vec3 dir = glm::normalize(glm::vec3(s, kBusSpotPitchDown, c));
        const GLfloat spotDir[3] = {dir.x, dir.y, dir.z};

        const GLfloat amb[4] = {kLightBusHeadlight.ambient[0] * nf, kLightBusHeadlight.ambient[1] * nf,
                                kLightBusHeadlight.ambient[2] * nf, 1.0f};
        const GLfloat dif[4] = {kLightBusHeadlight.diffuse[0] * nf, kLightBusHeadlight.diffuse[1] * nf,
                                kLightBusHeadlight.diffuse[2] * nf, 1.0f};
        const GLfloat spc[4] = {kLightBusHeadlight.specular[0] * nf, kLightBusHeadlight.specular[1] * nf,
                                kLightBusHeadlight.specular[2] * nf, 1.0f};

        glLightfv(GL_LIGHT3, GL_POSITION, pos);
        glLightfv(GL_LIGHT3, GL_AMBIENT, amb);
        glLightfv(GL_LIGHT3, GL_DIFFUSE, dif);
        glLightfv(GL_LIGHT3, GL_SPECULAR, spc);
        glLightf(GL_LIGHT3, GL_CONSTANT_ATTENUATION, kLightBusHeadlight.constAtten);
        glLightf(GL_LIGHT3, GL_LINEAR_ATTENUATION, kLightBusHeadlight.linearAtten);
        glLightf(GL_LIGHT3, GL_QUADRATIC_ATTENUATION, kLightBusHeadlight.quadAtten);
        glLightfv(GL_LIGHT3, GL_SPOT_DIRECTION, spotDir);
        glLightf(GL_LIGHT3, GL_SPOT_CUTOFF, kBusSpotCutoffDeg);
        glLightf(GL_LIGHT3, GL_SPOT_EXPONENT, kBusSpotExponent);
        glEnable(GL_LIGHT3);
    }

    // GL_LIGHT4: Warm amber-white interior concourse point light
    enablePointLight(GL_LIGHT4, kLightTerminalInterior);
}

void disablePlotLighting() {
    glLightf(GL_LIGHT3, GL_SPOT_CUTOFF, 180.0f);
    glDisable(GL_LIGHT1);
    glDisable(GL_LIGHT2);
    glDisable(GL_LIGHT3);
    glDisable(GL_LIGHT4);
    resetMaterialDefaults();
}

void drawDynamicShadows(const Frame& frame, const glm::vec3& busPos, float busYawDeg) {
    const float nf = computeNightFactor(frame.daylight);
    const bool drawSun = (frame.sunDirection.y > 0.04f && frame.daylight > 0.08f);
    const bool drawNight = (nf > 0.02f);
    if (!drawSun && !drawNight) return;

    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_POLYGON_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(-2.0f, -2.0f);

    if (drawSun) {
        const glm::vec3 sunDir = glm::normalize(frame.sunDirection);
        const float sunStrength = std::clamp((sunDir.y - 0.04f) / 0.25f, 0.0f, 1.0f);
        const float alpha = 0.30f * sunStrength * std::clamp(frame.daylight, 0.0f, 1.0f);
        glColor4f(0.08f, 0.11f, 0.16f, alpha);

        // Main Terminal 2-story building
        drawDirectionalBoxShadow(kTerminalCenterX, kTerminalCenterZ,
                                 kTerminalWidth * 0.5f, kTerminalDepth * 0.5f,
                                 kTerminalPlinthY, kTerminalPlinthY + kTerminalGroundH + kTerminalSecondH,
                                 0.0f, sunDir, kAsphaltY + 0.020f);

        // Covered Boarding Platform canopy
        drawDirectionalBoxShadow(kPlatformCenterX, kPlatformCenterZ,
                                 kPlatformWidth * 0.5f + 0.5f, kPlatformDepth * 0.5f + 0.3f,
                                 kPlatformRoofY, kPlatformRoofY + 0.45f,
                                 0.0f, sunDir, kAsphaltY + 0.019f);

        // Ticket Kiosk & Waiting Pavilion on Arrival Plaza
        drawDirectionalBoxShadow(kKioskCenterX, kKioskCenterZ, 3.0f, 2.5f,
                                 kPlazaY, kPlazaY + 3.4f, 0.0f, sunDir, kPlazaY + 0.016f);
        drawDirectionalBoxShadow(kWaitPavilionX, kWaitPavilionZ, 4.2f, 2.7f,
                                 kPlazaY + 2.9f, kPlazaY + 3.5f, 0.0f, sunDir, kPlazaY + 0.016f);

        // Sign Pylon Landmark
        drawDirectionalBoxShadow(kLandmarkX, kLandmarkZ, 1.4f, 0.4f,
                                 kPlazaY, kPlazaY + 5.8f, 0.0f, sunDir, kPlazaY + 0.016f);

        // Dual C1 Welcome Bezier Canopy (over Central Walkway)
        drawDirectionalBoxShadow(0.0f, kWelcomeCanopyCenterZ, 5.4f, 2.2f,
                                 kWelcomeCanopyBaseY, kWelcomeCanopyBaseY + 1.05f,
                                 0.0f, sunDir, kWalkwayY + 0.015f);

        // East Plaza Decorative Fountain
        drawDirectionalCylinderShadow(kFountainX, kFountainZ, kFountainOuterRadius,
                                      kPlazaY, kPlazaY + 1.15f, 10, sunDir, kPlazaY + 0.016f);

        // Parked Bus #1 & Moving Bus #2 (updates position + yaw every frame!)
        const auto& bus1 = kStaticBuses[0];
        drawDirectionalBoxShadow(bus1.x, bus1.z, 1.42f, 5.55f,
                                 bus1.y + 0.32f, bus1.y + 3.35f, bus1.yawDeg, sunDir, kAsphaltY + 0.020f);
        drawDirectionalBoxShadow(busPos.x, busPos.z, 1.42f, 5.55f,
                                 busPos.y + 0.32f, busPos.y + 3.35f, busYawDeg, sunDir, kAsphaltY + 0.020f);

        // 6 Stylized Trees around the street greenbelt
        for (const auto& tree : kStylizedTrees) {
            drawDirectionalCylinderShadow(tree.x, tree.z, 1.45f * tree.scaleX,
                                          tree.y + 2.1f, tree.y + 4.4f * tree.scaleY,
                                          8, sunDir, kLawnY + 0.015f);
        }
    }

    if (drawNight) {
        const float nightAlpha = 0.34f * nf;
        glColor4f(0.04f, 0.06f, 0.11f, nightAlpha);

        // Nighttime point-light shadow #1: Fountain cast AWAY from GL_LIGHT2 (6.20, 3.85, 32.40) onto East Plaza
        drawPointCylinderShadow(kFountainX, kFountainZ, kFountainOuterRadius * 0.96f,
                                kPlazaY, kPlazaY + 1.25f, 12,
                                {kFountainLightX, kFountainLightY, kFountainLightZ}, kPlazaY + 0.016f);

        // Nighttime point-light shadow #2: Sign Pylon blade cast AWAY from GL_LIGHT1 (0.0, 4.10, 33.90) onto West Plaza
        drawPointBoxShadow(kLandmarkX, kLandmarkZ, 1.15f, 0.32f,
                           kPlazaY, kPlazaY + 3.60f,
                           {kLightArrivalCanopy.pos[0], kLightArrivalCanopy.pos[1], kLightArrivalCanopy.pos[2]},
                           kPlazaY + 0.016f);
    }

    glPopAttrib();
}

void drawNightEmissiveOverlays(float daylight) {
    const float nf = computeNightFactor(daylight);
    if (nf <= 0.01f) return;

    glPushAttrib(GL_LIGHTING_BIT | GL_ENABLE_BIT);
    applyMaterialSpec(kMatMatte);

    // 1. Six transit street/plaza lamp diffusers (warm gold)
    for (const auto& lamp : kTransitLamps) {
        drawLampDiffuserGlow(lamp, nf);
    }

    // 2. Arrival Welcome Canopy recessed luminaire puck under GL_LIGHT1
    setColor(kEmitLampWarm);
    setEmissionRgb(kEmitLampWarm.r * nf, kEmitLampWarm.g * nf * 0.94f, kEmitLampWarm.b * nf * 0.72f);
    glPushMatrix();
    glTranslatef(0.0f, kWelcomeCanopyBaseY + 0.12f, kWelcomeCanopyCenterZ);
    shapes::box(1.10f, 0.08f, 0.42f);
    glPopMatrix();

    // 3. Sign Pylon beacon sphere & glowing header accent
    glPushMatrix();
    glTranslatef(kLandmarkX, kPlazaY, kLandmarkZ);
    setColor(kEmitBeaconAmber);
    setEmissionRgb(kEmitBeaconAmber.r * nf, kEmitBeaconAmber.g * nf * 0.85f, kEmitBeaconAmber.b * nf * 0.40f);
    glPushMatrix();
    glTranslatef(0.0f, 5.85f, 0.0f);
    glScalef(0.30f, 0.37f, 0.24f);
    drawSmoothIcoSphere(1.0f);
    glPopMatrix();
    drawBoxAt(0.0f, 4.38f, 0.19f, 2.66f, 0.74f, 0.02f);
    drawBoxAt(0.0f, 4.38f, -0.19f, 2.66f, 0.74f, 0.02f);
    glPopMatrix();

    // 4. Ticket Kiosk & Waiting Pavilion glowing header strips
    // (Central terminal windows remain transparent non-emissive glass; warm night lighting
    // comes from interior ceiling fixtures visible through the panes.)
    setColor(kEmitLampWarm);
    setEmissionRgb(kEmitLampWarm.r * nf * 0.62f,
                   kEmitLampWarm.g * nf * 0.56f,
                   kEmitLampWarm.b * nf * 0.36f);
    drawBoxAt(kKioskCenterX, kPlazaY + 3.42f, kKioskCenterZ + 2.39f, 4.4f, 0.42f, 0.02f);
    drawBoxAt(kWaitPavilionX, kPlazaY + 2.25f, kWaitPavilionZ - 1.90f, 2.6f, 0.18f, 0.04f);

    glPopAttrib();
}

void drawCustomNormalsOverlay() {
    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT | GL_LINE_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glLineWidth(1.5f);

    // Dual C1 Bezier Welcome Canopy normals
    glPushMatrix();
    glTranslatef(0.0f, kWelcomeCanopyBaseY, kWelcomeCanopyCenterZ);
    glColor3f(0.15f, 1.00f, 0.92f);
    drawDualC1BezierCanopy(kWelcomeCanopyThickness, true, 0.45f);
    glPopMatrix();

    // Terminal entrance wave canopy + access ramp normals
    glPushMatrix();
    glTranslatef(kTerminalCenterX, kTerminalPlinthY, kTerminalCenterZ);
    glPushMatrix();
    glTranslatef(0.0f, kTerminalGroundH + 0.15f, 9.6f);
    glColor3f(1.00f, 0.32f, 0.88f);
    drawWaveCanopySegment(12.0f, 4.2f, 0.24f, 3, 0.35f, true, 0.45f);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0.0f, -kTerminalPlinthY + kPlazaY, 9.6f);
    glColor3f(1.00f, 0.90f, 0.20f);
    drawAccessRamp(10.0f, kTerminalPlinthY - kPlazaY, 2.2f, 0.45f, true, 0.35f);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0.0f, -kTerminalPlinthY + kConcourseY, -9.6f);
    glRotatef(180.0f, 0.0f, 1.0f, 0.0f);
    drawAccessRamp(10.0f, kTerminalPlinthY - kConcourseY, 2.2f, 0.45f, true, 0.35f);
    glPopMatrix();

    // Rooftop Surface of Revolution water tank normals
    glPushMatrix();
    glTranslatef(11.2f, kTerminalGroundH + kTerminalSecondH + 0.17f, -0.5f);
    glColor3f(0.25f, 1.00f, 0.45f);
    drawLatheWaterTank(1.65f, true, 0.40f);
    glPopMatrix();
    glPopMatrix();

    // Boarding Platform wave canopy + 3 access ramp normals
    glPushMatrix();
    glTranslatef(kPlatformCenterX, 0.0f, kPlatformCenterZ);
    glPushMatrix();
    glTranslatef(0.0f, kPlatformRoofY + 0.22f, 0.0f);
    glColor3f(1.00f, 0.32f, 0.88f);
    drawWaveCanopySegment(kPlatformWidth + 1.0f, kPlatformDepth + 0.6f, 0.26f, 4, 0.25f, true, 0.45f);
    glPopMatrix();

    glColor3f(1.00f, 0.90f, 0.20f);
    glPushMatrix();
    glTranslatef(0.0f, kConcourseY, 6.0f);
    drawAccessRamp(12.0f, kPlatformDeckY - kConcourseY, 2.0f, 0.45f, true, 0.35f);
    glPopMatrix();
    glPushMatrix();
    glTranslatef(-23.0f, kAsphaltY, 0.0f);
    glRotatef(-90.0f, 0.0f, 1.0f, 0.0f);
    drawAccessRamp(4.0f, kPlatformDeckY - kAsphaltY, 2.0f, 0.45f, true, 0.35f);
    glPopMatrix();
    glPushMatrix();
    glTranslatef(23.0f, kAsphaltY, 0.0f);
    glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
    drawAccessRamp(4.0f, kPlatformDeckY - kAsphaltY, 2.0f, 0.45f, true, 0.35f);
    glPopMatrix();
    glPopMatrix();

    // Sculpted fountain Surface of Revolution + basin wall outward/upward/inward normals
    glPushMatrix();
    glTranslatef(kFountainX, kPlazaY, kFountainZ);
    glColor3f(0.25f, 1.00f, 0.45f);
    drawFountainSculptedCenter(true, 0.30f);

    glColor3f(1.00f, 0.52f, 0.16f);
    constexpr int kSlices = 12;
    constexpr float kBaseStepH = 0.14f;
    constexpr float kWallTopY = 0.48f;
    constexpr float kOuterWallR = 1.82f;
    constexpr float kInnerWallR = kFountainPoolRadius;
    constexpr float kLen = 0.28f;
    glBegin(GL_LINES);
    for (int i = 0; i < kSlices; ++i) {
        const float a0 = kTwoPi * static_cast<float>(i) / static_cast<float>(kSlices);
        const float a1 = kTwoPi * static_cast<float>(i + 1) / static_cast<float>(kSlices);
        const float c0 = std::cos(a0), s0 = std::sin(a0);
        const float c1 = std::cos(a1), s1 = std::sin(a1);
        const float am = 0.5f * (a0 + a1);
        const float cm = std::cos(am), sm = std::sin(am);

        // Outer wall outward normal
        {
            const glm::vec3 p0{kOuterWallR * c0, kBaseStepH, kOuterWallR * s0};
            const glm::vec3 p1{kOuterWallR * c0, kWallTopY,  kOuterWallR * s0};
            const glm::vec3 p3{kOuterWallR * c1, kBaseStepH, kOuterWallR * s1};
            const glm::vec3 n = computeQuadNormal(p0, p1, p3);
            const glm::vec3 m{kOuterWallR * cm, 0.5f * (kBaseStepH + kWallTopY), kOuterWallR * sm};
            glVertex3f(m.x, m.y, m.z);
            glVertex3f(m.x + n.x * kLen, m.y + n.y * kLen, m.z + n.z * kLen);
        }
        // Top rim upward normal
        {
            const glm::vec3 m{0.5f * (kOuterWallR + kInnerWallR) * cm, kWallTopY,
                              0.5f * (kOuterWallR + kInnerWallR) * sm};
            glVertex3f(m.x, m.y, m.z);
            glVertex3f(m.x, m.y + kLen, m.z);
        }
        // Inner wall inward normal
        {
            const glm::vec3 p0{kInnerWallR * c0, kBaseStepH, kInnerWallR * s0};
            const glm::vec3 p1{kInnerWallR * c1, kBaseStepH, kInnerWallR * s1};
            const glm::vec3 p3{kInnerWallR * c0, kWallTopY,  kInnerWallR * s0};
            const glm::vec3 n = computeQuadNormal(p0, p1, p3);
            const glm::vec3 m{kInnerWallR * cm, 0.5f * (kBaseStepH + kWallTopY), kInnerWallR * sm};
            glVertex3f(m.x, m.y, m.z);
            glVertex3f(m.x + n.x * kLen, m.y + n.y * kLen, m.z + n.z * kLen);
        }
    }
    glEnd();
    glPopMatrix();

    // Sample road directional arrow normals
    glColor3f(1.00f, 0.90f, 0.20f);
    for (const auto& sample : std::array<std::pair<float, float>, 2>{{{1.95f, 47.0f}, {-1.95f, 47.0f}}}) {
        glPushMatrix();
        glTranslatef(sample.first, kMarkingY + 0.002f, sample.second);
        drawRoadArrow(0.38f, 1.45f, 1.05f, 1.00f, true, 0.45f);
        glPopMatrix();
    }

    glPopAttrib();
}

}  // namespace team18
