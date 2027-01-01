#include "TerminalInterior.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

#include "CustomShapes.h"
#include "TerminalAnimation.h"
#include "TerminalTypes.h"

namespace team18 {
namespace {

using namespace citylab;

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

void setEmission(float r, float g, float b) {
    const GLfloat e[4] = {r, g, b, 1.0f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, e);
}

void clearEmission() {
    setEmission(0.0f, 0.0f, 0.0f);
}

// Draws a textured quad in the local XY plane facing +z, centred on the origin.
void drawTexturedPanel(GLuint texId, float width, float height, float emissionBoost) {
    if (texId) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texId);
        glColor3f(1.0f, 1.0f, 1.0f);
    } else {
        setColor(kTransitBlue);
    }
    setEmission(emissionBoost, emissionBoost, emissionBoost);
    const float hw = width * 0.5f;
    const float hh = height * 0.5f;
    glBegin(GL_QUADS);
    glNormal3f(0.0f, 0.0f, 1.0f);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-hw, -hh, 0.0f);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(hw, -hh, 0.0f);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(hw, hh, 0.0f);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-hw, hh, 0.0f);
    glEnd();
    clearEmission();
    if (texId) {
        glBindTexture(GL_TEXTURE_2D, 0);
        glDisable(GL_TEXTURE_2D);
    }
}

// ---------------------------------------------------------------------------
// Minimal 5x7 ASCII bitmap font & procedural RGBA texture canvas
// ---------------------------------------------------------------------------

std::array<std::uint8_t, 7> glyph5x7(char raw) {
    const char c = static_cast<char>(std::toupper(static_cast<unsigned char>(raw)));
    switch (c) {
    case 'A': return {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11};
    case 'B': return {0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E};
    case 'C': return {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E};
    case 'D': return {0x1C, 0x12, 0x11, 0x11, 0x11, 0x12, 0x1C};
    case 'E': return {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F};
    case 'F': return {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10};
    case 'G': return {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0E};
    case 'H': return {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11};
    case 'I': return {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E};
    case 'J': return {0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C};
    case 'K': return {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11};
    case 'L': return {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F};
    case 'M': return {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11};
    case 'N': return {0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11};
    case 'O': return {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E};
    case 'P': return {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10};
    case 'Q': return {0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D};
    case 'R': return {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11};
    case 'S': return {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E};
    case 'T': return {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04};
    case 'U': return {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E};
    case 'V': return {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04};
    case 'W': return {0x11, 0x11, 0x11, 0x15, 0x15, 0x1B, 0x11};
    case 'X': return {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11};
    case 'Y': return {0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04};
    case 'Z': return {0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F};
    case '0': return {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E};
    case '1': return {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E};
    case '2': return {0x0E, 0x11, 0x01, 0x06, 0x08, 0x10, 0x1F};
    case '3': return {0x1E, 0x01, 0x01, 0x0E, 0x01, 0x01, 0x1E};
    case '4': return {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02};
    case '5': return {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E};
    case '6': return {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E};
    case '7': return {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08};
    case '8': return {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E};
    case '9': return {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C};
    case ':': return {0x00, 0x04, 0x04, 0x00, 0x04, 0x04, 0x00};
    case '-': return {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00};
    case '.': return {0x00, 0x00, 0x00, 0x00, 0x00, 0x06, 0x06};
    case '/': return {0x01, 0x02, 0x02, 0x04, 0x08, 0x08, 0x10};
    default:  return {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    }
}

struct PixelColor {
    std::uint8_t r;
    std::uint8_t g;
    std::uint8_t b;
};

class TextureCanvas {
public:
    TextureCanvas(int width, int height, PixelColor bg)
        : w_(width), h_(height), pixels_(static_cast<size_t>(width) * height * 4, 255) {
        fillRect(0, 0, width, height, bg);
    }

    // Top-down pixel coordinates mapped to OpenGL bottom-up rows for Context::createTexture().
    void fillRect(int x, int y, int w, int h, PixelColor col) {
        const int x0 = std::max(0, x);
        const int y0 = std::max(0, y);
        const int x1 = std::min(w_, x + w);
        const int y1 = std::min(h_, y + h);
        for (int py = y0; py < y1; ++py) {
            const int glY = h_ - 1 - py;
            for (int px = x0; px < x1; ++px) {
                const size_t idx = (static_cast<size_t>(glY) * w_ + px) * 4;
                pixels_[idx + 0] = col.r;
                pixels_[idx + 1] = col.g;
                pixels_[idx + 2] = col.b;
                pixels_[idx + 3] = 255;
            }
        }
    }

    void drawText(int x, int y, const char* text, int scale, PixelColor col) {
        const int len = static_cast<int>(std::strlen(text));
        for (int i = 0; i < len; ++i) {
            const auto g = glyph5x7(text[i]);
            const int cx = x + i * 6 * scale;
            for (int row = 0; row < 7; ++row) {
                for (int bit = 0; bit < 5; ++bit) {
                    if (g[static_cast<size_t>(row)] & (1u << (4 - bit))) {
                        fillRect(cx + bit * scale, y + row * scale, scale, scale, col);
                    }
                }
            }
        }
    }

    void drawTextCentered(int centerX, int y, const char* text, int scale, PixelColor col) {
        const int len = static_cast<int>(std::strlen(text));
        if (len <= 0) return;
        const int totalW = (len * 6 - 1) * scale;
        drawText(centerX - totalW / 2, y, text, scale, col);
    }

    void setPixel(int x, int y, PixelColor col) {
        if (x < 0 || x >= w_ || y < 0 || y >= h_) return;
        const int glY = h_ - 1 - y;
        const size_t idx = (static_cast<size_t>(glY) * w_ + x) * 4;
        pixels_[idx + 0] = col.r;
        pixels_[idx + 1] = col.g;
        pixels_[idx + 2] = col.b;
        pixels_[idx + 3] = 255;
    }

    GLuint upload(Context& ctx, bool repeat = false) const {
        TextureOptions opts;
        opts.repeat = repeat;
        opts.mipmaps = true;
        opts.nearest = false;
        return ctx.createTexture(w_, h_, pixels_.data(), opts);
    }

private:
    int w_;
    int h_;
    std::vector<unsigned char> pixels_;
};

// Subdivided horizontal plane with outward +Y normal and real-world UV coordinates.
void drawSubdividedPlaneY(float cx, float y, float cz, float width, float depth,
                          int segX, int segZ, float uvPerMeter) {
    const float x0 = cx - width * 0.5f;
    const float z0 = cz - depth * 0.5f;
    const float dx = width / static_cast<float>(segX);
    const float dz = depth / static_cast<float>(segZ);
    const float uScale = uvPerMeter > 0.0f ? uvPerMeter : (1.0f / width);
    const float vScale = uvPerMeter > 0.0f ? uvPerMeter : (1.0f / depth);

    glBegin(GL_QUADS);
    glNormal3f(0.0f, 1.0f, 0.0f);
    for (int ix = 0; ix < segX; ++ix) {
        const float px0 = x0 + dx * static_cast<float>(ix);
        const float px1 = px0 + dx;
        const float u0 = (px0 - x0) * uScale;
        const float u1 = (px1 - x0) * uScale;
        for (int iz = 0; iz < segZ; ++iz) {
            const float pz0 = z0 + dz * static_cast<float>(iz);
            const float pz1 = pz0 + dz;
            const float v0 = (pz0 - z0) * vScale;
            const float v1 = (pz1 - z0) * vScale;
            glTexCoord2f(u0, v1); glVertex3f(px0, y, pz1);
            glTexCoord2f(u1, v1); glVertex3f(px1, y, pz1);
            glTexCoord2f(u1, v0); glVertex3f(px1, y, pz0);
            glTexCoord2f(u0, v0); glVertex3f(px0, y, pz0);
        }
    }
    glEnd();
}

// Fast deterministic integer hash in [0, 1) for seamless procedural noise.
float hashNoise(int x, int y, int period, std::uint32_t seed) {
    const int wx = ((x % period) + period) % period;
    const int wy = ((y % period) + period) % period;
    std::uint32_t h = static_cast<std::uint32_t>(wx) * 374761393u +
                      static_cast<std::uint32_t>(wy) * 668265263u + seed * 1442695041u;
    h = (h ^ (h >> 13u)) * 1274126177u;
    h = h ^ (h >> 16u);
    return static_cast<float>(h & 0xFFFFu) / 65535.0f;
}

std::uint8_t clampByte(float v) {
    return static_cast<std::uint8_t>(std::clamp(static_cast<int>(v + 0.5f), 0, 255));
}

// ---------------------------------------------------------------------------
// Reusable interior sub-assemblies
// ---------------------------------------------------------------------------

// Ceiling LED fixture frame (emissive diffuser panel is drawn dynamically by daylight).
void drawCeilingLightFixture(float emissionScale) {
    glPushAttrib(GL_LIGHTING_BIT);
    setColor(kLampGlow);
    if (emissionScale > 0.01f) {
        setEmission(kEmitLampWarm.r * emissionScale, kEmitLampWarm.g * emissionScale,
                    kEmitLampWarm.b * emissionScale);
    } else {
        clearEmission();
    }
    drawBoxAt(0.0f, -0.06f, 0.0f, 1.80f, 0.05f, 0.54f);
    glPopAttrib();
}

// Desktop POS computer monitor + keyboard standing on y = 0, screen facing +z.
void drawCounterMonitor(GLuint screenTex) {
    setColor(kSteelDark);
    drawBoxAt(0.0f, 0.0f, -0.05f, 0.20f, 0.16f, 0.10f);      // base + neck
    drawBoxAt(0.0f, 0.14f, -0.03f, 0.52f, 0.34f, 0.04f);     // monitor housing

    glPushMatrix();
    glTranslatef(0.0f, 0.31f, -0.008f);
    drawTexturedPanel(screenTex, 0.46f, 0.28f, 0.42f);
    glPopMatrix();

    // Compact keyboard & card reader on desk in front of monitor
    setColor(kSteelDark);
    drawBoxAt(-0.04f, 0.0f, 0.15f, 0.34f, 0.025f, 0.13f);
    setColor(kTransitOrange);
    drawBoxAt(0.22f, 0.0f, 0.16f, 0.09f, 0.045f, 0.11f);
}

// Multi-seat waiting bench row (3 contoured seats) standing on y = 0, facing +z.
void drawTerminalBenchRow() {
    // Twin floor-mounted steel pedestal legs
    setColor(kSteelDark);
    for (const float lx : {-0.78f, 0.78f}) {
        drawBoxAt(lx, 0.0f, 0.0f, 0.10f, 0.42f, 0.44f);
    }

    // Continuous ergonomic 3-seat cushion & reclined backrest
    setColor(kTransitBlue);
    drawBoxAt(0.0f, 0.42f, 0.02f, 2.04f, 0.06f, 0.44f);

    glPushMatrix();
    glTranslatef(0.0f, 0.67f, -0.20f);
    glRotatef(-12.0f, 1.0f, 0.0f, 0.0f);
    setColor(kTransitBlue);
    shapes::box(2.04f, 0.42f, 0.06f);
    setColor(kTransitOrange);
    drawBoxAt(0.0f, 0.21f, 0.0f, 2.04f, 0.05f, 0.065f);
    glPopMatrix();

    // End armrest dividers
    setColor(kSteelDark);
    for (const float ax : {-1.01f, 1.01f}) {
        drawBoxAt(ax, 0.44f, 0.0f, 0.05f, 0.20f, 0.42f);
    }
}

// Stylized static human figure standing or seated on an office chair (y = 0 base, facing +z).
void drawStylizedPerson(bool seated, const Rgb& vestColor, float rightShoulderDeg, float rightElbowDeg,
                        float leftShoulderDeg, float leftElbowDeg) {
    const float hipY = seated ? 0.53f : 0.88f;

    // Legs (hierarchical hip -> thigh -> knee -> shin -> shoe)
    for (const float side : {-0.11f, 0.11f}) {
        glPushMatrix();
        glTranslatef(side, hipY, 0.0f);
        if (seated) {
            setColor(kUniformPants);
            drawBoxAt(0.0f, -0.07f, 0.18f, 0.15f, 0.14f, 0.38f);
            drawBoxAt(0.0f, -0.45f, 0.36f, 0.13f, 0.45f, 0.13f);
            setColor(kSteelDark);
            drawBoxAt(0.0f, -0.53f, 0.42f, 0.13f, 0.08f, 0.22f);
        } else {
            setColor(kUniformPants);
            drawBoxAt(0.0f, -0.80f, 0.0f, 0.15f, 0.80f, 0.16f);
            setColor(kSteelDark);
            drawBoxAt(0.0f, -0.88f, 0.04f, 0.13f, 0.08f, 0.23f);
        }
        glPopMatrix();
    }

    // Torso & uniform vest
    setColor(kUniformShirt);
    drawBoxAt(0.0f, hipY, 0.0f, 0.40f, 0.56f, 0.22f);
    setColor(vestColor);
    drawBoxAt(0.0f, hipY + 0.03f, 0.0f, 0.42f, 0.46f, 0.24f);

    // Neck & stylized head
    setColor(kSkinTone);
    glPushMatrix();
    glTranslatef(0.0f, hipY + 0.56f, 0.0f);
    shapes::cylinder(0.06f, 0.08f, 8, true);
    glTranslatef(0.0f, 0.16f, 0.0f);
    glScalef(0.115f, 0.135f, 0.12f);
    shapes::sphere(1.0f, 10, 6);
    glPopMatrix();

    // Hair cap
    setColor(kHairDark);
    glPushMatrix();
    glTranslatef(0.0f, hipY + 0.77f, -0.015f);
    glScalef(0.12f, 0.08f, 0.125f);
    shapes::sphere(1.0f, 10, 6);
    glPopMatrix();

    // Articulated arms (shoulder -> upper arm -> elbow -> forearm -> hand)
    auto drawArm = [&](float xOffset, float shoulderDeg, float elbowDeg) {
        glPushMatrix();
        glTranslatef(xOffset, hipY + 0.49f, 0.0f);
        glRotatef(shoulderDeg, 1.0f, 0.0f, 0.0f);
        setColor(kUniformShirt);
        drawBoxAt(0.0f, -0.26f, 0.0f, 0.10f, 0.26f, 0.10f);
        glTranslatef(0.0f, -0.26f, 0.0f);
        glRotatef(elbowDeg, 1.0f, 0.0f, 0.0f);
        setColor(kUniformShirt);
        drawBoxAt(0.0f, -0.22f, 0.0f, 0.085f, 0.22f, 0.085f);
        setColor(kSkinTone);
        drawBoxAt(0.0f, -0.28f, 0.0f, 0.075f, 0.075f, 0.075f);
        glPopMatrix();
    };
    drawArm(-0.25f, rightShoulderDeg, rightElbowDeg);
    drawArm(0.25f, leftShoulderDeg, leftElbowDeg);
}

// ---------------------------------------------------------------------------
// Interior architectural shell & concourse zones
// ---------------------------------------------------------------------------

void drawInteriorShellDetails(GLuint floorTileTex) {
    // 1. Subdivided semi-gloss terrazzo tile concourse floor (catches GL_LIGHT4 spot smoothly)
    glPushAttrib(GL_LIGHTING_BIT);
    applyMaterialSpec(kMatTile);
    if (floorTileTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, floorTileTex);
        glColor3f(0.95f, 0.94f, 0.91f);
        drawSubdividedPlaneY(0.0f, kInteriorFloorY, 0.0f, 31.0f, 15.0f, 16, 8, 0.5f);
        setColor(kInteriorRunner);
        drawSubdividedPlaneY(0.0f, kInteriorFloorY + 0.005f, 0.0f, 4.6f, 15.0f, 4, 8, 0.5f);
        drawSubdividedPlaneY(-11.4f, kInteriorFloorY + 0.005f, -1.5f, 1.8f, 6.6f, 2, 4, 0.5f);
        drawSubdividedPlaneY(8.2f, kInteriorFloorY + 0.004f, -0.2f, 6.8f, 8.6f, 4, 4, 0.5f);
        glBindTexture(GL_TEXTURE_2D, 0);
        glDisable(GL_TEXTURE_2D);
    } else {
        setColor(kInteriorFloor);
        drawSubdividedPlaneY(0.0f, kInteriorFloorY, 0.0f, 31.0f, 15.0f, 16, 8, 0.5f);
        setColor(kInteriorRunner);
        drawPlaneAt(0.0f, kInteriorFloorY + 0.005f, 0.0f, 4.6f, 15.0f);
    }

    setColor(kTransitBlue);
    for (const float sx : {-2.38f, 2.38f}) {
        drawPlaneAt(sx, kInteriorFloorY + 0.008f, 0.0f, 0.14f, 15.0f);
    }

    // 2. Matte interior ceiling slab (the 4 emissive LED panels draw dynamically by daylight)
    applyMaterialSpec(kMatConcrete);
    setColor(kInteriorCeiling);
    drawBoxAt(0.0f, kInteriorCeilingY, 0.0f, 31.0f, 0.06f, 15.0f);
    glPopAttrib();

    // 3. Interior baseboards & transit blue wall accent bands on solid walls/piers
    setColor(kSteelDark);
    drawBoxAt(-15.46f, kInteriorFloorY, 0.0f, 0.08f, 0.16f, 15.0f);   // West wall baseboard
    drawBoxAt(15.46f, kInteriorFloorY, 0.0f, 0.08f, 0.16f, 15.0f);    // East wall baseboard

    setColor(kTransitBlue);
    drawBoxAt(-15.46f, 3.65f, 0.0f, 0.06f, 0.12f, 15.0f);
    drawBoxAt(15.46f, 3.65f, 0.0f, 0.06f, 0.12f, 15.0f);
    for (const float wz : {-7.46f, 7.46f}) {
        drawBoxAt(0.0f, 3.65f, wz, 31.0f, 0.12f, 0.06f);
    }
    // Orange boarding-exit transom accent inside rear doorway
    setColor(kTransitOrange);
    drawBoxAt(0.0f, 3.05f, -7.45f, 4.6f, 0.16f, 0.08f);
}

void drawTicketCounterArea(const InteriorTextures& textures) {
    glPushMatrix();
    glTranslatef(kTicketCounterX, kInteriorFloorY, 0.0f);

    // Continuous counter body spanning 3 ticket stations (z in -4.8 .. +1.8)
    setColor(kSteelDark);
    drawBoxAt(0.0f, 0.0f, -1.50f, 0.82f, 0.14f, 6.60f);       // toe kick
    setColor(kConcreteLight);
    drawBoxAt(0.0f, 0.14f, -1.50f, 0.80f, 0.86f, 6.60f);      // counter core
    setColor(kTransitBlue);
    drawBoxAt(0.41f, 0.18f, -1.50f, 0.04f, 0.64f, 6.20f);     // continuous blue front panel
    setColor(kTransitOrange);
    drawBoxAt(0.39f, 0.88f, -1.50f, 0.06f, 0.10f, 6.62f);     // orange waist accent
    setColor(kWoodWarm);
    drawBoxAt(0.10f, 1.00f, -1.50f, 1.10f, 0.08f, 6.72f);     // service countertop

    // 3 individual counter monitors and customer pass-through trays
    for (const float cz : kTicketCounterZ) {
        glPushMatrix();
        glTranslatef(-0.04f, 1.08f, cz + 0.52f);
        glRotatef(-75.0f, 0.0f, 1.0f, 0.0f);
        drawCounterMonitor(textures.monitorScreen);
        glPopMatrix();

        setColor(kConcreteMid);
        drawBoxAt(0.44f, 1.08f, cz, 0.24f, 0.02f, 0.42f);
    }

    // 4 divider posts + overhead "TICKETS" sign beam + continuous glass transaction screen
    setColor(kSteelDark);
    for (const float pz : {-4.75f, -2.60f, -0.40f, 1.75f}) {
        drawBoxAt(0.10f, 1.08f, pz, 0.12f, 1.56f, 0.12f);
    }
    setColor(kTransitBlue);
    drawBoxAt(0.15f, 2.64f, -1.50f, 0.36f, 0.62f, 6.66f);      // sign fascia box
    setColor(kTransitOrange);
    drawBoxAt(0.15f, 3.26f, -1.50f, 0.40f, 0.08f, 6.72f);      // top orange trim

    // Crisp "TICKETS" sign mounted on +x face toward concourse
    glPushMatrix();
    glTranslatef(0.34f, 2.95f, -1.50f);
    glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
    drawTexturedPanel(textures.ticketsSign, 3.20f, 0.52f, 0.48f);
    glPopMatrix();

    // Translucent glass transaction screen above counter (open pass-through below y = 1.38)
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glColor4f(kGlassTint.r, kGlassTint.g, kGlassTint.b, 0.32f);
    drawBoxAt(0.12f, 1.38f, -1.50f, 0.04f, 0.96f, 6.40f);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    glPopMatrix();

    // Standing Ticket Clerk behind Center Counter #2, facing +x toward customers
    glPushMatrix();
    glTranslatef(kTicketClerkX, kInteriorFloorY, kTicketClerkZ);
    glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
    drawStylizedPerson(false, kTransitBlue, -32.0f, -48.0f, -14.0f, -20.0f);
    glPopMatrix();
}

void drawInformationDesk(const InteriorTextures& textures) {
    glPushMatrix();
    glTranslatef(kInfoDeskX, kInteriorFloorY, kInfoDeskZ);

    // Main seated reception desk body facing +z entrance (top surface at y = 0.90 m)
    setColor(kSteelDark);
    drawBoxAt(0.0f, 0.0f, 0.0f, 3.00f, 0.12f, 0.82f);
    setColor(kConcreteLight);
    drawBoxAt(0.0f, 0.12f, 0.0f, 2.98f, 0.71f, 0.80f);
    setColor(kTransitBlue);
    drawBoxAt(0.0f, 0.16f, 0.41f, 2.60f, 0.48f, 0.04f);
    setColor(kTransitOrange);
    drawBoxAt(0.0f, 0.70f, 0.415f, 2.98f, 0.09f, 0.05f);
    setColor(kWoodWarm);
    drawBoxAt(0.0f, 0.83f, 0.0f, 3.20f, 0.07f, 1.00f);

    // Desk computer monitor facing seated clerk (-z)
    glPushMatrix();
    glTranslatef(0.62f, 0.90f, -0.05f);
    glRotatef(165.0f, 0.0f, 1.0f, 0.0f);
    drawCounterMonitor(textures.monitorScreen);
    glPopMatrix();

    // Leaflet/map holder stand on customer side
    setColor(kSteelDark);
    drawBoxAt(-0.88f, 0.90f, 0.15f, 0.42f, 0.04f, 0.24f);
    setColor(kTransitBlue);
    drawBoxAt(-0.96f, 0.94f, 0.15f, 0.16f, 0.18f, 0.05f);
    setColor(kTransitOrange);
    drawBoxAt(-0.78f, 0.94f, 0.15f, 0.16f, 0.16f, 0.05f);

    // Twin steel sign uprights supporting the overhead "INFORMATION" header
    setColor(kSteelDark);
    for (const float px : {-1.30f, 1.30f}) {
        glPushMatrix();
        glTranslatef(px, 0.90f, -0.05f);
        shapes::cylinder(0.055f, 1.48f, 6, false);
        glPopMatrix();
    }
    setColor(kTransitBlue);
    drawBoxAt(0.0f, 2.38f, -0.05f, 3.00f, 0.56f, 0.16f);
    setColor(kTransitOrange);
    drawBoxAt(0.0f, 2.94f, -0.05f, 3.06f, 0.07f, 0.20f);

    // Front (+z) and back (-z) "INFORMATION" signs
    glPushMatrix();
    glTranslatef(0.0f, 2.66f, 0.035f);
    drawTexturedPanel(textures.infoSign, 2.84f, 0.48f, 0.48f);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0.0f, 2.66f, -0.135f);
    glRotatef(180.0f, 0.0f, 1.0f, 0.0f);
    drawTexturedPanel(textures.infoSign, 2.84f, 0.48f, 0.48f);
    glPopMatrix();

    glPopMatrix();

    // Swivel office chair & seated Information Clerk behind desk, facing +z entrance
    glPushMatrix();
    glTranslatef(kInfoClerkX, kInteriorFloorY, kInfoClerkZ);
    setColor(kSteelDark);
    drawBoxAt(0.0f, 0.0f, 0.0f, 0.50f, 0.05f, 0.50f);       // 5-star base footprint
    shapes::cylinder(0.045f, 0.43f, 6, false);                 // pedestal column
    setColor(kTransitBlue);
    drawBoxAt(0.0f, 0.43f, 0.0f, 0.48f, 0.08f, 0.46f);       // cushioned seat
    drawBoxAt(0.0f, 0.51f, -0.21f, 0.44f, 0.58f, 0.07f);     // backrest pad

    drawStylizedPerson(true, kTransitBlue, -32.0f, -58.0f, -32.0f, -58.0f);
    glPopMatrix();
}

void drawAtmMachine(GLuint atmScreenTex) {
    glPushMatrix();
    glTranslatef(kAtmX, kInteriorFloorY, kAtmZ);
    glRotatef(90.0f, 0.0f, 1.0f, 0.0f);  // local +z faces +x concourse

    // Outer ATM cabinet
    setColor(kConcreteMid);
    drawBoxAt(0.0f, 0.0f, 0.0f, 0.90f, 2.02f, 0.76f);
    setColor(kTransitBlue);
    drawBoxAt(0.0f, 1.72f, 0.03f, 0.92f, 0.34f, 0.80f);      // top illuminated canopy
    setColor(kTransitOrange);
    drawBoxAt(0.0f, 1.84f, 0.44f, 0.64f, 0.10f, 0.02f);

    // Recessed screen bezel & screen
    setColor(kSteelDark);
    drawBoxAt(0.0f, 1.12f, 0.36f, 0.76f, 0.54f, 0.08f);
    glPushMatrix();
    glTranslatef(-0.10f, 1.39f, 0.405f);
    drawTexturedPanel(atmScreenTex, 0.42f, 0.34f, 0.50f);
    glPopMatrix();

    // Card slot + contactless reader beside screen
    setColor(kTransitOrange);
    drawBoxAt(0.24f, 1.44f, 0.40f, 0.14f, 0.045f, 0.03f);
    setColor(kTransitBlue);
    drawBoxAt(0.24f, 1.28f, 0.40f, 0.13f, 0.10f, 0.02f);

    // Sloped keypad deck (non-Y pivot rotation)
    glPushMatrix();
    glTranslatef(0.0f, 0.98f, 0.44f);
    glRotatef(-22.0f, 1.0f, 0.0f, 0.0f);
    setColor(kSteelDark);
    shapes::box(0.74f, 0.06f, 0.26f);
    setColor(kConcreteLight);
    drawBoxAt(-0.02f, 0.03f, 0.0f, 0.34f, 0.015f, 0.16f);
    glPopMatrix();

    // Cash dispenser slot & receipt tray
    setColor(kSteelDark);
    drawBoxAt(-0.08f, 0.72f, 0.38f, 0.34f, 0.09f, 0.04f);
    setColor(kConcreteLight);
    drawBoxAt(0.22f, 0.74f, 0.38f, 0.12f, 0.05f, 0.03f);

    glPopMatrix();
}

void drawVendingMachine() {
    glPushMatrix();
    glTranslatef(kVendingX, kInteriorFloorY, kVendingZ);
    glRotatef(-90.0f, 0.0f, 1.0f, 0.0f);  // local +z faces -x waiting lounge

    // Outer cabinet body & top transit header
    setColor(kTransitBlue);
    drawBoxAt(0.0f, 0.0f, 0.0f, 1.38f, 2.08f, 0.88f);
    setColor(kTransitOrange);
    drawBoxAt(0.0f, 1.90f, 0.01f, 1.40f, 0.18f, 0.90f);

    // Recessed dark product display bay (left side)
    setColor(kSteelDark);
    drawBoxAt(-0.16f, 0.56f, 0.34f, 0.84f, 1.24f, 0.24f);

    // 4 visible product shelves with colorful drink & snack packs
    const Rgb itemColors[4][2] = {
        {{0.86f, 0.22f, 0.20f}, kTransitOrange},
        {kTransitBlue, {0.92f, 0.76f, 0.18f}},
        {{0.20f, 0.65f, 0.32f}, kTransitBlue},
        {kTransitOrange, {0.86f, 0.24f, 0.20f}},
    };
    for (int shelf = 0; shelf < 4; ++shelf) {
        const float sy = 0.64f + 0.29f * static_cast<float>(shelf);
        setColor(kConcreteMid);
        drawBoxAt(-0.16f, sy, 0.36f, 0.80f, 0.025f, 0.20f);
        for (int col = 0; col < 2; ++col) {
            const float ix = -0.32f + 0.32f * static_cast<float>(col);
            setColor(itemColors[shelf][col]);
            drawBoxAt(ix, sy + 0.025f, 0.38f, 0.22f, 0.15f, 0.09f);
        }
    }

    // Payment column (right side): digital display, bill slot, keypad, coin return
    setColor(kConcreteMid);
    drawBoxAt(0.45f, 0.62f, 0.44f, 0.30f, 1.12f, 0.04f);
    setColor({0.14f, 0.72f, 0.92f});
    setEmission(0.45f, 0.45f, 0.45f);
    drawBoxAt(0.45f, 1.54f, 0.465f, 0.20f, 0.10f, 0.015f);  // price display
    clearEmission();
    setColor(kTransitOrange);
    drawBoxAt(0.45f, 1.36f, 0.465f, 0.16f, 0.05f, 0.02f);   // bill acceptor
    setColor(kConcreteLight);
    drawBoxAt(0.45f, 0.96f, 0.465f, 0.18f, 0.20f, 0.015f);  // keypad panel
    setColor(kSteelDark);
    drawBoxAt(0.45f, 0.70f, 0.465f, 0.12f, 0.10f, 0.03f);   // coin return cup

    // Bottom pickup dispenser flap
    setColor(kSteelDark);
    drawBoxAt(-0.16f, 0.14f, 0.44f, 0.80f, 0.28f, 0.05f);

    // Translucent glass front over product display bay
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glColor4f(kGlassTint.r, kGlassTint.g, kGlassTint.b, 0.26f);
    drawBoxAt(-0.16f, 0.58f, 0.455f, 0.82f, 1.20f, 0.02f);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    glPopMatrix();
}

void drawWaitingLounge() {
    for (const auto& bench : kInteriorBenchRows) {
        glPushMatrix();
        glTranslatef(bench.x, bench.y, bench.z);
        glRotatef(bench.yawDeg, 0.0f, 1.0f, 0.0f);
        glScalef(bench.lengthScale, 1.0f, 1.0f);
        drawTerminalBenchRow();
        glPopMatrix();
    }
}

void drawDepartureBoard(GLuint departTex) {
    glPushMatrix();
    glTranslatef(kDepartBoardX, kDepartBoardY, kDepartBoardZ);

    // Sturdy outer frame mounted on the rear-right concourse wall pier
    setColor(kSteelDark);
    drawBoxAt(0.0f, 0.0f, 0.0f, 4.60f, 2.15f, 0.16f);
    setColor(kTransitBlue);
    drawBoxAt(0.0f, 0.05f, 0.01f, 4.46f, 2.05f, 0.16f);
    setColor(kTransitOrange);
    drawBoxAt(0.0f, 2.15f, 0.01f, 4.60f, 0.12f, 0.18f);

    // Glowing LED departures display panel facing +z concourse
    glPushMatrix();
    glTranslatef(0.0f, 1.075f, 0.095f);
    drawTexturedPanel(departTex, 4.30f, 1.88f, 0.55f);
    glPopMatrix();

    glPopMatrix();
}

// Static baggage conveyor frame, side guide rails, intake hood, and X-ray scanner arch
// placed in the west-rear concourse (x in [-9.85, -3.75], z = -5.40 in TerminalRoot space).
void drawBaggageConveyorFrame() {
    constexpr float kZ = -5.40f;
    constexpr float kBedY = 0.34f;

    glPushMatrix();
    glTranslatef(0.0f, kInteriorFloorY, kZ);

    // 1. Twin support leg pedestals at start and end
    setColor(kSteelDark);
    for (const float lx : {-9.40f, -4.20f}) {
        drawBoxAt(lx, 0.0f, -0.38f, 0.10f, kBedY, 0.10f);
        drawBoxAt(lx, 0.0f, 0.38f, 0.10f, kBedY, 0.10f);
        drawBoxAt(lx, 0.08f, 0.0f, 0.08f, 0.06f, 0.80f);
    }

    // 2. Main steel conveyor deck bed & dark rubber belt base
    setColor(kConcreteMid);
    drawBoxAt(-6.75f, kBedY, 0.0f, 5.70f, 0.07f, 0.96f);
    setColor({0.14f, 0.15f, 0.18f});
    drawPlaneAt(-6.75f, kBedY + 0.075f, 0.0f, 5.50f, 0.82f);

    // 3. Raised side guide rails along z = +-0.46
    setColor(kSteelDark);
    drawBoxAt(-6.75f, kBedY + 0.07f, -0.46f, 5.70f, 0.10f, 0.05f);
    drawBoxAt(-6.75f, kBedY + 0.07f, 0.46f, 5.70f, 0.10f, 0.05f);

    // 4. Intake drop-in hood (left end: x in [-9.85, -9.00]) shrouds belt/luggage entry
    setColor(kSteelDark);
    drawBoxAt(-9.82f, kBedY, 0.0f, 0.06f, 0.68f, 1.02f);         // closed left end plate
    drawBoxAt(-9.425f, kBedY, -0.48f, 0.85f, 0.68f, 0.06f);      // back side wall
    drawBoxAt(-9.425f, kBedY, 0.48f, 0.85f, 0.68f, 0.06f);       // front side wall
    setColor(kTransitBlue);
    drawBoxAt(-9.425f, kBedY + 0.68f, 0.0f, 0.86f, 0.08f, 1.04f); // top hood cap
    setColor({0.10f, 0.11f, 0.13f});
    drawBoxAt(-9.01f, kBedY + 0.28f, 0.0f, 0.02f, 0.40f, 0.86f); // dark rubber strip curtain

    // 5. X-ray baggage scanner tunnel (right end: x in [-4.75, -3.75])
    setColor(kConcreteLight);
    drawBoxAt(-3.78f, kBedY, 0.0f, 0.06f, 0.86f, 1.06f);         // closed right end plate
    drawBoxAt(-4.25f, kBedY, -0.50f, 1.00f, 0.86f, 0.06f);       // back scanner wall
    drawBoxAt(-4.25f, kBedY, 0.50f, 1.00f, 0.86f, 0.06f);        // front scanner wall
    setColor(kTransitBlue);
    drawBoxAt(-4.25f, kBedY + 0.86f, 0.0f, 1.02f, 0.12f, 1.08f); // scanner housing crown
    setColor(kTransitOrange);
    drawBoxAt(-4.25f, kBedY + 0.98f, 0.0f, 0.42f, 0.07f, 0.24f); // top indicator beacon
    setColor({0.10f, 0.11f, 0.13f});
    drawBoxAt(-4.74f, kBedY + 0.30f, 0.0f, 0.02f, 0.56f, 0.90f); // entry rubber curtain

    glPopMatrix();
}

// Reusable multi-part luggage piece standing on y = 0 (belt top surface).
void drawLuggagePiece(int variant) {
    struct LuggageSpec {
        float w, h, d;
        Rgb body;
        Rgb accent;
    };
    static constexpr LuggageSpec kSpecs[4] = {
        {0.46f, 0.34f, 0.32f, kTransitBlue, kTransitOrange},
        {0.40f, 0.28f, 0.28f, kTransitOrange, kSteelDark},
        {0.52f, 0.26f, 0.34f, {0.26f, 0.29f, 0.34f}, kMarkingYellow},
        {0.44f, 0.32f, 0.30f, kWoodWarm, kSteelDark},
    };
    const LuggageSpec& spec = kSpecs[variant % 4];

    // 1. Main suitcase shell
    setColor(spec.body);
    drawBoxAt(0.0f, 0.0f, 0.0f, spec.w, spec.h, spec.d);

    // 2. Central luggage strap / bumper band
    setColor(spec.accent);
    drawBoxAt(0.0f, 0.0f, 0.0f, 0.07f, spec.h + 0.015f, spec.d + 0.015f);

    // 3. Carry handle on top face
    setColor(kSteelDark);
    drawBoxAt(0.0f, spec.h, 0.0f, 0.16f, 0.045f, 0.04f);
}

void drawConveyorRollerGeometry() {
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    glTranslatef(0.0f, -0.41f, 0.0f);
    shapes::cylinder(kConveyorRollerRadiusM, 0.82f, 6, false);
}

void drawConveyorSlatGeometry() {
    drawBoxAt(0.0f, 0.0f, 0.0f, 0.04f, 0.012f, 0.80f);
}

template <typename Fn>
GLuint compileList(Fn&& fn) {
    const GLuint id = glGenLists(1);
    glNewList(id, GL_COMPILE);
    fn();
    glEndList();
    return id;
}

}  // namespace

InteriorTextures createInteriorTextures(Context& ctx) {
    InteriorTextures out;

    const PixelColor cBlue{36, 115, 184};
    const PixelColor cDarkBlue{22, 54, 90};
    const PixelColor cOrange{235, 122, 36};
    const PixelColor cWhite{245, 247, 250};
    const PixelColor cSlate{20, 26, 36};
    const PixelColor cSlateAlt{28, 36, 50};
    const PixelColor cGreen{92, 224, 132};
    const PixelColor cCyan{102, 206, 245};
    const PixelColor cAmber{250, 198, 72};
    const PixelColor cGray{176, 186, 202};

    // 1. "TICKETS" header sign (256x64)
    {
        TextureCanvas c(256, 64, cBlue);
        c.fillRect(0, 0, 256, 5, cOrange);
        c.fillRect(0, 59, 256, 5, cOrange);
        c.fillRect(8, 10, 240, 2, cWhite);
        c.fillRect(8, 52, 240, 2, cWhite);
        c.drawTextCentered(128, 18, "TICKETS", 4, cWhite);
        out.ticketsSign = c.upload(ctx);
    }

    // 2. "INFORMATION" header sign (256x64)
    {
        TextureCanvas c(256, 64, cDarkBlue);
        c.fillRect(0, 0, 256, 5, cOrange);
        c.fillRect(0, 59, 256, 5, cOrange);
        c.fillRect(10, 12, 34, 40, cOrange);
        c.drawTextCentered(27, 18, "I", 4, cWhite);
        c.drawText(54, 21, "INFORMATION", 3, cWhite);
        out.infoSign = c.upload(ctx);
    }

    // 3. Bus Departure Information Board (512x256)
    {
        TextureCanvas c(512, 256, cSlate);
        c.fillRect(0, 0, 512, 40, cBlue);
        c.fillRect(0, 40, 512, 4, cOrange);
        c.drawTextCentered(256, 13, "BUS DEPARTURES  -  CONCOURSE", 2, cWhite);

        c.fillRect(0, 44, 512, 26, cDarkBlue);
        c.drawText(20, 50, "BAY", 2, cAmber);
        c.drawText(72, 50, "DESTINATION", 2, cAmber);
        c.drawText(278, 50, "TIME", 2, cAmber);
        c.drawText(366, 50, "STATUS", 2, cAmber);

        struct Row {
            const char* bay;
            const char* dest;
            const char* time;
            const char* status;
            PixelColor statusColor;
        };
        const Row rows[6] = {
            {"01", "NORTH HARBOR", "14:15", "BOARDING", cOrange},
            {"02", "PINEWOOD", "14:30", "ON TIME", cGreen},
            {"03", "RIVERGATE", "15:00", "ON TIME", cGreen},
            {"04", "SUNSET BAY", "15:25", "GATE 2", cCyan},
            {"05", "OAKHURST", "16:00", "ON TIME", cGreen},
            {"06", "MEADOWBROOK", "16:40", "SCHED", cGray},
        };
        for (int i = 0; i < 6; ++i) {
            const int yTop = 74 + i * 29;
            if (i % 2 == 1) {
                c.fillRect(8, yTop, 496, 27, cSlateAlt);
            }
            c.drawText(20, yTop + 7, rows[i].bay, 2, cAmber);
            c.drawText(72, yTop + 7, rows[i].dest, 2, cWhite);
            c.drawText(278, yTop + 7, rows[i].time, 2, cWhite);
            c.drawText(366, yTop + 7, rows[i].status, 2, rows[i].statusColor);
        }
        out.departBoard = c.upload(ctx);
    }

    // 4. ATM Screen (128x128)
    {
        TextureCanvas c(128, 128, cDarkBlue);
        c.fillRect(0, 0, 128, 22, cBlue);
        c.fillRect(0, 22, 128, 3, cOrange);
        c.drawTextCentered(64, 7, "CITY BANK ATM", 1, cWhite);
        c.drawTextCentered(64, 34, "WELCOME", 1, cAmber);
        c.fillRect(10, 50, 108, 14, cBlue);
        c.drawText(16, 53, "1. WITHDRAW", 1, cWhite);
        c.fillRect(10, 68, 108, 14, cBlue);
        c.drawText(16, 71, "2. BALANCE", 1, cWhite);
        c.fillRect(10, 86, 108, 14, cBlue);
        c.drawText(16, 89, "3. TICKET PAY", 1, cWhite);
        c.drawTextCentered(64, 110, "INSERT CARD", 1, cGreen);
        out.atmScreen = c.upload(ctx);
    }

    // 5. Counter POS Monitor Screen (128x128)
    {
        TextureCanvas c(128, 128, cSlate);
        c.fillRect(0, 0, 128, 20, cBlue);
        c.drawTextCentered(64, 6, "TRANSIT POS", 1, cWhite);
        c.fillRect(8, 28, 52, 56, cDarkBlue);
        c.fillRect(66, 28, 54, 56, cDarkBlue);
        for (int r = 0; r < 4; ++r) {
            c.fillRect(12, 34 + r * 12, 44, 8, r == 0 ? cOrange : cBlue);
            c.fillRect(72, 34 + r * 12, 18, 8, r == 1 ? cAmber : cGreen);
            c.fillRect(94, 34 + r * 12, 18, 8, cGreen);
        }
        c.fillRect(8, 94, 112, 22, cDarkBlue);
        c.drawTextCentered(64, 101, "READY", 1, cGreen);
        out.monitorScreen = c.upload(ctx);
    }

    // 6. Light tiled concourse floor texture (256x256, 2x2 tiles per tile repeat)
    {
        TextureCanvas c(256, 256, {236, 234, 228});
        const PixelColor grout{188, 186, 180};
        const PixelColor tileAlt{226, 224, 218};
        c.fillRect(0, 0, 128, 128, tileAlt);
        c.fillRect(128, 128, 128, 128, tileAlt);
        c.fillRect(0, 0, 256, 4, grout);
        c.fillRect(0, 126, 256, 4, grout);
        c.fillRect(0, 0, 4, 256, grout);
        c.fillRect(126, 0, 4, 256, grout);
        out.floorTile = c.upload(ctx, true);
    }

    // 7. "BUS ENTRY" roadside sign texture (256x96)
    {
        TextureCanvas c(256, 96, cBlue);
        c.fillRect(0, 0, 256, 6, {46, 178, 92});
        c.fillRect(0, 90, 256, 6, {46, 178, 92});
        c.fillRect(8, 12, 240, 2, cWhite);
        c.fillRect(8, 82, 240, 2, cWhite);
        c.drawTextCentered(128, 22, "BUS ENTRY", 4, cWhite);
        c.drawTextCentered(128, 60, "KEEP RIGHT", 2, cAmber);
        out.busEntrySign = c.upload(ctx);
    }

    // 8. "BUS EXIT" roadside sign texture (256x96)
    {
        TextureCanvas c(256, 96, cDarkBlue);
        c.fillRect(0, 0, 256, 6, cOrange);
        c.fillRect(0, 90, 256, 6, cOrange);
        c.fillRect(8, 12, 240, 2, cWhite);
        c.fillRect(8, 82, 240, 2, cWhite);
        c.drawTextCentered(128, 22, "BUS EXIT", 4, cWhite);
        c.drawTextCentered(128, 60, "STOP ON EXIT", 2, cOrange);
        out.busExitSign = c.upload(ctx);
    }

    // 9. Seamless Aggregate Asphalt texture (256x256, repeat, mipmap)
    {
        TextureCanvas c(256, 256, {54, 58, 66});
        for (int y = 0; y < 256; ++y) {
            for (int x = 0; x < 256; ++x) {
                const float nFine = hashNoise(x, y, 256, 101u);
                const float nCoarse = hashNoise(x / 4, y / 4, 64, 202u);
                const float tireBand = 0.08f * std::sin(static_cast<float>(x) * 6.2831853f / 128.0f);
                const float delta = (nFine - 0.5f) * 24.0f + (nCoarse - 0.5f) * 14.0f + tireBand * 16.0f;
                const float speckle = (nFine > 0.965f) ? 26.0f : ((nFine < 0.03f) ? -14.0f : 0.0f);
                c.setPixel(x, y, {
                    clampByte(52.0f + delta + speckle),
                    clampByte(56.0f + delta + speckle),
                    clampByte(63.0f + delta + speckle),
                });
            }
        }
        out.asphaltTex = c.upload(ctx, true);
    }

    // 10. Seamless Running-Bond Stone Plaza Pavers (256x256, repeat, mipmap)
    {
        TextureCanvas c(256, 256, {194, 190, 181});
        constexpr int kRows = 8;
        constexpr int kCols = 4;
        constexpr int kCellH = 256 / kRows;  // 32 px
        constexpr int kCellW = 256 / kCols;  // 64 px
        for (int y = 0; y < 256; ++y) {
            const int row = y / kCellH;
            const int ry = y % kCellH;
            const int offsetX = (row % 2) * (kCellW / 2);
            for (int x = 0; x < 256; ++x) {
                const int sx = (x + offsetX) % 256;
                const int col = sx / kCellW;
                const int rx = sx % kCellW;
                const bool isJoint = (ry < 2 || rx < 2);
                if (isJoint) {
                    const float jn = (hashNoise(x, y, 256, 303u) - 0.5f) * 14.0f;
                    c.setPixel(x, y, {clampByte(132.0f + jn), clampByte(129.0f + jn), clampByte(122.0f + jn)});
                } else {
                    const float blockVar = (hashNoise(col, row, 16, 404u) - 0.5f) * 24.0f;
                    const float grain = (hashNoise(x, y, 256, 505u) - 0.5f) * 14.0f;
                    const float bevel = (ry == 2 || rx == 2) ? 10.0f : ((ry == kCellH - 1 || rx == kCellW - 1) ? -10.0f : 0.0f);
                    c.setPixel(x, y, {
                        clampByte(198.0f + blockVar + grain + bevel),
                        clampByte(194.0f + blockVar + grain + bevel),
                        clampByte(184.0f + blockVar + grain + bevel),
                    });
                }
            }
        }
        out.plazaPaverTex = c.upload(ctx, true);
    }

    // 11. Seamless Precast Architectural Concrete Panels (256x256, repeat, mipmap)
    {
        TextureCanvas c(256, 256, {218, 219, 215});
        for (int y = 0; y < 256; ++y) {
            const int py = y % 128;
            const int row = y / 128;
            for (int x = 0; x < 256; ++x) {
                const int px = x % 128;
                const int col = x / 128;
                const bool seam = (px < 3 || py < 3);
                const float panelTint = (hashNoise(col, row, 8, 606u) - 0.5f) * 14.0f;
                const float grain = (hashNoise(x, y, 256, 707u) - 0.5f) * 10.0f;
                const float weather = (1.0f - static_cast<float>(py) / 128.0f) * -8.0f;
                // Formwork tie-rod holes
                const bool tieHole = ((px == 18 || px == 110) && (py == 18 || py == 110)) ||
                                     ((px == 19 || px == 109) && (py == 18 || py == 110));
                if (seam) {
                    c.setPixel(x, y, {158, 160, 158});
                } else if (tieHole) {
                    c.setPixel(x, y, {138, 140, 142});
                } else {
                    c.setPixel(x, y, {
                        clampByte(218.0f + panelTint + grain + weather),
                        clampByte(219.0f + panelTint + grain + weather),
                        clampByte(214.0f + panelTint + grain + weather),
                    });
                }
            }
        }
        out.concreteFacadeTex = c.upload(ctx, true);
    }

    // 12. Seamless Natural Lawn Grass (256x256, repeat, mipmap)
    {
        TextureCanvas c(256, 256, {86, 128, 61});
        for (int y = 0; y < 256; ++y) {
            for (int x = 0; x < 256; ++x) {
                const float patch = hashNoise(x / 8, y / 8, 32, 808u);
                const float blade = hashNoise(x, y, 256, 909u);
                const float vShift = (patch - 0.5f) * 28.0f + (blade - 0.5f) * 26.0f;
                c.setPixel(x, y, {
                    clampByte(82.0f + vShift * 0.8f),
                    clampByte(128.0f + vShift),
                    clampByte(58.0f + vShift * 0.5f),
                });
            }
        }
        out.grassTex = c.upload(ctx, true);
    }

    // 13. Seamless Standing-Seam Architectural Canopy Membrane (256x256, repeat, mipmap)
    {
        TextureCanvas c(256, 256, {38, 118, 186});
        for (int y = 0; y < 256; ++y) {
            const int vStripe = y % 64;
            for (int x = 0; x < 256; ++x) {
                const int uRib = x % 32;
                const float sheen = std::sin(static_cast<float>(uRib) * 3.14159265f / 32.0f) * 14.0f;
                const float grain = (hashNoise(x, y, 256, 1111u) - 0.5f) * 6.0f;
                if (uRib < 2) {
                    // Raised crisp silver-white standing seam rib
                    c.setPixel(x, y, {205, 224, 240});
                } else if (uRib == 2) {
                    // Subtle rib shadow line
                    c.setPixel(x, y, {22, 74, 124});
                } else if (vStripe < 2) {
                    // Cross purlin tension seam
                    c.setPixel(x, y, {28, 92, 150});
                } else {
                    c.setPixel(x, y, {
                        clampByte(42.0f + sheen * 0.7f + grain),
                        clampByte(122.0f + sheen + grain),
                        clampByte(192.0f + sheen + grain),
                    });
                }
            }
        }
        out.canopyRibTex = c.upload(ctx, true);
    }

    // 14. Seamless Fluted Travertine Stone / Brushed Ribbing for Surfaces of Revolution (256x256)
    {
        TextureCanvas c(256, 256, {212, 208, 198});
        for (int y = 0; y < 256; ++y) {
            const float band = std::sin(static_cast<float>(y) * 6.2831853f / 64.0f) * 12.0f;
            const bool ringGroove = (y % 64) < 3;
            for (int x = 0; x < 256; ++x) {
                const float flute = std::sin(static_cast<float>(x) * 6.2831853f / 16.0f) * 10.0f;
                const float pore = (hashNoise(x, y, 256, 1313u) - 0.5f) * 14.0f;
                const float total = band + flute + pore + (ringGroove ? -24.0f : 0.0f);
                c.setPixel(x, y, {
                    clampByte(214.0f + total),
                    clampByte(210.0f + total),
                    clampByte(200.0f + total),
                });
            }
        }
        out.stoneReliefTex = c.upload(ctx, true);
    }

    return out;
}

void drawTexturedSignQuad(GLuint texId, float width, float height, float emissionBoost) {
    drawTexturedPanel(texId, width, height, emissionBoost);
}

GLuint buildInteriorDisplayList(const InteriorTextures& textures) {
    const GLuint list = glGenLists(1);
    glNewList(list, GL_COMPILE);
    drawTerminalInterior(textures);
    glEndList();
    return list;
}

void drawInteriorCeilingEmissives(float daylight) {
    const float nightFactor = computeNightFactor(daylight);
    // Dim off in bright daylight; glowing warmly at dusk/night.
    const float emitScale = 0.04f + 0.90f * nightFactor;
    for (const float lx : {-7.5f, 7.5f}) {
        for (const float lz : {-3.5f, 3.5f}) {
            glPushMatrix();
            glTranslatef(lx, kInteriorCeilingY, lz);
            drawCeilingLightFixture(emitScale);
            glPopMatrix();
        }
    }
}

void drawTerminalInterior(const InteriorTextures& textures) {
    drawInteriorShellDetails(textures.floorTile);
    drawTicketCounterArea(textures);
    drawInformationDesk(textures);
    drawAtmMachine(textures.atmScreen);
    drawVendingMachine();
    drawWaitingLounge();
    drawDepartureBoard(textures.departBoard);
    drawBaggageConveyorFrame();
    resetMaterialDefaults();
}

InteriorDynamicLists buildInteriorDynamicLists() {
    InteriorDynamicLists lists;
    lists.conveyorRoller = compileList(drawConveyorRollerGeometry);
    lists.conveyorSlat = compileList(drawConveyorSlatGeometry);
    for (int k = 0; k < 4; ++k) {
        lists.luggage[k] = compileList([k]() { drawLuggagePiece(k); });
    }
    return lists;
}

void drawDynamicBaggageConveyor(float beltOffsetM, float rollerAngleDeg, const InteriorDynamicLists* lists) {
    constexpr float kZ = -5.40f;
    constexpr float kBeltTopY = kInteriorFloorY + 0.435f;
    constexpr int kBeltSlats = 8;
    constexpr int kLuggageCount = 4;

    // 1. Rotating cylindrical drive rollers at both belt ends (around local Z axle)
    setColor(kConcreteMid);
    for (const float rx : {kConveyorBeltStartX, kConveyorBeltEndX}) {
        glPushMatrix();
        glTranslatef(rx, kInteriorFloorY + 0.36f, kZ);
        glRotatef(rollerAngleDeg, 0.0f, 0.0f, 1.0f);
        if (lists && lists->conveyorRoller != 0) {
            glCallList(lists->conveyorRoller);
        } else {
            drawConveyorRollerGeometry();
        }
        glPopMatrix();
    }

    // 2. Continuous moving belt cleats travelling from -9.45 m to -4.05 m
    const float slatSpacing = kConveyorBeltLengthM / static_cast<float>(kBeltSlats);
    for (int i = 0; i < kBeltSlats; ++i) {
        const float x = kConveyorBeltStartX +
                        std::fmod(beltOffsetM + slatSpacing * static_cast<float>(i), kConveyorBeltLengthM);
        setColor(i % 3 == 0 ? kTransitOrange : kSteelDark);
        if (lists && lists->conveyorSlat != 0) {
            glPushMatrix();
            glTranslatef(x, kBeltTopY, kZ);
            glCallList(lists->conveyorSlat);
            glPopMatrix();
        } else {
            drawBoxAt(x, kBeltTopY, kZ, 0.04f, 0.012f, 0.80f);
        }
    }

    // 3. Synchronized luggage pieces riding on the moving belt
    const float bagSpacing = kConveyorBeltLengthM / static_cast<float>(kLuggageCount);
    for (int k = 0; k < kLuggageCount; ++k) {
        const float relX = std::fmod(beltOffsetM + bagSpacing * static_cast<float>(k), kConveyorBeltLengthM);
        const float worldX = kConveyorBeltStartX + relX;

        // Smooth scale envelope inside the opaque intake hood & scanner tunnel so wraparound has zero pop.
        float shroudScale = 1.0f;
        if (relX < 0.35f) {
            shroudScale = std::clamp(relX / 0.35f, 0.0f, 1.0f);
        } else if (relX > kConveyorBeltLengthM - 0.35f) {
            shroudScale = std::clamp((kConveyorBeltLengthM - relX) / 0.35f, 0.0f, 1.0f);
        }
        if (shroudScale <= 0.02f) {
            continue;
        }

        glPushMatrix();
        glTranslatef(worldX, kBeltTopY + 0.012f, kZ);
        glRotatef((k % 2 == 0) ? 5.0f : -6.0f, 0.0f, 1.0f, 0.0f);
        glScalef(shroudScale, shroudScale, shroudScale);
        if (lists && lists->luggage[k] != 0) {
            glCallList(lists->luggage[k]);
        } else {
            drawLuggagePiece(k);
        }
        glPopMatrix();
    }
}

}  // namespace team18
