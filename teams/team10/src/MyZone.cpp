#include "citylab/CityLab.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <iterator>
#include <limits>
#include <vector>

namespace team10 {

using citylab::PlotInfo;
namespace shapes = citylab::shapes;

namespace {

constexpr float kPi = 3.14159265359f;
constexpr float kGroundY = 0.01f;
constexpr float kDirtRoadY = 0.02f;
constexpr float kDirtRoadWidth = 7.0f;
constexpr float kRoadHalfW = kDirtRoadWidth * 0.5f;  // 3.5 m

struct Color3 {
    float r;
    float g;
    float b;
};

constexpr Color3 kStonePathColor{0.62f, 0.60f, 0.56f};

// Cafe 1 (Front-left treehouse + lower glass room)
constexpr Color3 kCrimson{0.36f, 0.02f, 0.08f};
constexpr Color3 kDarkCream{0.78f, 0.68f, 0.52f};
constexpr Color3 kTimber{0.38f, 0.22f, 0.11f};

// Cafe 2 (Back-left modern wood & dark green)
constexpr Color3 kCafe2Wood{0.44f, 0.26f, 0.13f};
constexpr Color3 kDarkGreen{0.08f, 0.28f, 0.12f};
constexpr Color3 kCanopyDark{0.16f, 0.17f, 0.18f};
constexpr Color3 kHedgeGreen{0.14f, 0.42f, 0.14f};

// Parquet & foliage
constexpr Color3 kParquetLight{0.58f, 0.39f, 0.21f};
constexpr Color3 kParquetDark{0.42f, 0.26f, 0.13f};
constexpr Color3 kPineGreen{0.09f, 0.30f, 0.12f};
constexpr Color3 kCypressGreen{0.07f, 0.24f, 0.10f};
constexpr Color3 kTrunkBrown{0.32f, 0.20f, 0.10f};
constexpr Color3 kMetalDark{0.24f, 0.27f, 0.30f};
constexpr Color3 kWaterBlue{0.22f, 0.64f, 0.90f};
constexpr Color3 kWaterLight{0.58f, 0.86f, 0.98f};

// Phase 2 right-side animation constants
constexpr float kEaseDurationSec = 1.4f;
constexpr float kDoorTargetDeg = 90.0f;
constexpr float kLanternPeriodSec = 3.0f;
constexpr float kPathSpeedSegPerSec = 0.12f;
constexpr int kSparkCount = 100;
constexpr float kSignPeriodSec = 4.0f;
constexpr float kSignAmpDeg = 14.0f;
constexpr std::array<float, 1> kSignPhases{{0.0f}};
// Phase 2 left-side animation constants
constexpr float kLeftCoffeeBotSpeedSegPerSec = 0.14f;
constexpr float kLeftTrashBinSpeedMps = 2.5f;  // Constant speed in m/s
constexpr int kTrashBinArcSamplesPerSeg = 64;
constexpr float kFountainX = -27.5f;
constexpr float kFountainZ = -5.0f;
constexpr float kFountainJetPeriodSec = 2.8f;
constexpr int kFountainDropCount = 110;

struct DoorSpec {
    float x;
    float bottomY;
    float centerZ;
    float width;
    float height;
    Color3 color;
};

constexpr std::array<DoorSpec, 6> kDoors{{
    {-22.5f, 0.03f, 30.0f, 2.35f, 2.55f, kCrimson},     // 0: Left Cafe 1 ground
    {-22.5f, 3.23f, 30.0f, 2.35f, 2.65f, kCrimson},     // 1: Left Cafe 1 upper
    {-22.5f, 0.03f, -30.0f, 2.35f, 2.75f, kDarkGreen},  // 2: Left Cafe 2 ground
    {22.5f, 0.03f, 30.0f, 2.35f, 2.85f, kCrimson},      // 3: Right Roasted Beans
    {22.5f, 0.03f, 0.0f, 2.35f, 2.85f, kDarkGreen},     // 4: Right Campfire Cafe
    {22.5f, 0.03f, -30.0f, 2.35f, 2.85f, kCrimson},     // 5: Right Cozy Corner
}};

constexpr float kCafe1Tables[6][2] = {
    {-29.2f, 20.5f}, {-29.2f, 39.5f}, {-25.4f, 20.5f}, {-25.4f, 25.5f}, {-25.4f, 34.5f}, {-25.4f, 39.5f},
};

constexpr float kCafe2Tables[6][2] = {
    {-29.2f, -39.5f}, {-29.2f, -20.5f}, {-25.4f, -39.5f}, {-25.4f, -34.5f}, {-25.4f, -25.5f}, {-25.4f, -20.5f},
};

constexpr float kCafe2PatioZ[4] = {-40.5f, -34.5f, -25.5f, -19.5f};

uint32_t nextRand(uint32_t& state) {
    state = state * 1664525u + 1013904223u;
    return state;
}

float randFloat(uint32_t& state, float lo, float hi) {
    float t = static_cast<float>(nextRand(state) & 0x00FFFFFFu) / static_cast<float>(0x01000000u);
    return lo + t * (hi - lo);
}

void drawBox(float cx, float cy, float cz, float sx, float sy, float sz, Color3 c) {
    const float hx = sx * 0.5f;
    const float hy = sy * 0.5f;
    const float hz = sz * 0.5f;

    glColor3f(c.r, c.g, c.b);
    glBegin(GL_QUADS);
    // +X
    glNormal3f(1.0f, 0.0f, 0.0f);
    glVertex3f(cx + hx, cy - hy, cz + hz);
    glVertex3f(cx + hx, cy - hy, cz - hz);
    glVertex3f(cx + hx, cy + hy, cz - hz);
    glVertex3f(cx + hx, cy + hy, cz + hz);
    // -X
    glNormal3f(-1.0f, 0.0f, 0.0f);
    glVertex3f(cx - hx, cy - hy, cz - hz);
    glVertex3f(cx - hx, cy - hy, cz + hz);
    glVertex3f(cx - hx, cy + hy, cz + hz);
    glVertex3f(cx - hx, cy + hy, cz - hz);
    // +Y
    glNormal3f(0.0f, 1.0f, 0.0f);
    glVertex3f(cx - hx, cy + hy, cz + hz);
    glVertex3f(cx + hx, cy + hy, cz + hz);
    glVertex3f(cx + hx, cy + hy, cz - hz);
    glVertex3f(cx - hx, cy + hy, cz - hz);
    // -Y
    glNormal3f(0.0f, -1.0f, 0.0f);
    glVertex3f(cx - hx, cy - hy, cz - hz);
    glVertex3f(cx + hx, cy - hy, cz - hz);
    glVertex3f(cx + hx, cy - hy, cz + hz);
    glVertex3f(cx - hx, cy - hy, cz + hz);
    // +Z
    glNormal3f(0.0f, 0.0f, 1.0f);
    glVertex3f(cx - hx, cy - hy, cz + hz);
    glVertex3f(cx + hx, cy - hy, cz + hz);
    glVertex3f(cx + hx, cy + hy, cz + hz);
    glVertex3f(cx - hx, cy + hy, cz + hz);
    // -Z
    glNormal3f(0.0f, 0.0f, -1.0f);
    glVertex3f(cx + hx, cy - hy, cz - hz);
    glVertex3f(cx - hx, cy - hy, cz - hz);
    glVertex3f(cx - hx, cy + hy, cz - hz);
    glVertex3f(cx + hx, cy + hy, cz - hz);
    glEnd();
}

void drawGlassBox(float cx, float cy, float cz, float sx, float sy, float sz) {
    const float hx = sx * 0.5f;
    const float hy = sy * 0.5f;
    const float hz = sz * 0.5f;

    glColor4f(0.68f, 0.86f, 0.94f, 0.34f);
    glBegin(GL_QUADS);
    glNormal3f(1.0f, 0.0f, 0.0f);
    glVertex3f(cx + hx, cy - hy, cz + hz);
    glVertex3f(cx + hx, cy - hy, cz - hz);
    glVertex3f(cx + hx, cy + hy, cz - hz);
    glVertex3f(cx + hx, cy + hy, cz + hz);

    glNormal3f(-1.0f, 0.0f, 0.0f);
    glVertex3f(cx - hx, cy - hy, cz - hz);
    glVertex3f(cx - hx, cy - hy, cz + hz);
    glVertex3f(cx - hx, cy + hy, cz + hz);
    glVertex3f(cx - hx, cy + hy, cz - hz);

    glNormal3f(0.0f, 0.0f, 1.0f);
    glVertex3f(cx - hx, cy - hy, cz + hz);
    glVertex3f(cx + hx, cy - hy, cz + hz);
    glVertex3f(cx + hx, cy + hy, cz + hz);
    glVertex3f(cx - hx, cy + hy, cz + hz);

    glNormal3f(0.0f, 0.0f, -1.0f);
    glVertex3f(cx + hx, cy - hy, cz - hz);
    glVertex3f(cx - hx, cy - hy, cz - hz);
    glVertex3f(cx - hx, cy + hy, cz - hz);
    glVertex3f(cx + hx, cy + hy, cz - hz);
    glEnd();
}

void drawCylinder(float cx, float bottomY, float cz, float radius, float height, int segs, Color3 c) {
    glColor3f(c.r, c.g, c.b);
    const float topY = bottomY + height;

    glBegin(GL_QUADS);
    for (int i = 0; i < segs; ++i) {
        float a0 = (2.0f * kPi * i) / segs;
        float a1 = (2.0f * kPi * (i + 1)) / segs;
        float x0 = std::cos(a0) * radius;
        float z0 = std::sin(a0) * radius;
        float x1 = std::cos(a1) * radius;
        float z1 = std::sin(a1) * radius;
        float nx = std::cos(0.5f * (a0 + a1));
        float nz = std::sin(0.5f * (a0 + a1));
        glNormal3f(nx, 0.0f, nz);
        glVertex3f(cx + x0, bottomY, cz + z0);
        glVertex3f(cx + x1, bottomY, cz + z1);
        glVertex3f(cx + x1, topY, cz + z1);
        glVertex3f(cx + x0, topY, cz + z0);
    }
    glEnd();

    glBegin(GL_TRIANGLES);
    glNormal3f(0.0f, 1.0f, 0.0f);
    for (int i = 0; i < segs; ++i) {
        float a0 = (2.0f * kPi * i) / segs;
        float a1 = (2.0f * kPi * (i + 1)) / segs;
        glVertex3f(cx, topY, cz);
        glVertex3f(cx + std::cos(a1) * radius, topY, cz + std::sin(a1) * radius);
        glVertex3f(cx + std::cos(a0) * radius, topY, cz + std::sin(a0) * radius);
    }
    glNormal3f(0.0f, -1.0f, 0.0f);
    for (int i = 0; i < segs; ++i) {
        float a0 = (2.0f * kPi * i) / segs;
        float a1 = (2.0f * kPi * (i + 1)) / segs;
        glVertex3f(cx, bottomY, cz);
        glVertex3f(cx + std::cos(a0) * radius, bottomY, cz + std::sin(a0) * radius);
        glVertex3f(cx + std::cos(a1) * radius, bottomY, cz + std::sin(a1) * radius);
    }
    glEnd();
}

void drawCone(float cx, float bottomY, float cz, float radius, float height, int segs, Color3 c) {
    glColor3f(c.r, c.g, c.b);
    const float topY = bottomY + height;

    glBegin(GL_TRIANGLES);
    for (int i = 0; i < segs; ++i) {
        float a0 = (2.0f * kPi * i) / segs;
        float a1 = (2.0f * kPi * (i + 1)) / segs;
        float mid = 0.5f * (a0 + a1);
        glNormal3f(std::cos(mid), 0.45f, std::sin(mid));
        glVertex3f(cx, topY, cz);
        glVertex3f(cx + std::cos(a1) * radius, bottomY, cz + std::sin(a1) * radius);
        glVertex3f(cx + std::cos(a0) * radius, bottomY, cz + std::sin(a0) * radius);
    }
    glNormal3f(0.0f, -1.0f, 0.0f);
    for (int i = 0; i < segs; ++i) {
        float a0 = (2.0f * kPi * i) / segs;
        float a1 = (2.0f * kPi * (i + 1)) / segs;
        glVertex3f(cx, bottomY, cz);
        glVertex3f(cx + std::cos(a0) * radius, bottomY, cz + std::sin(a0) * radius);
        glVertex3f(cx + std::cos(a1) * radius, bottomY, cz + std::sin(a1) * radius);
    }
    glEnd();
}

uint16_t glyph3x5(char ch) {
    switch (ch) {
        case 'b': return 0b100100111101111;
        case 'i': return 0b010000010010010;
        case 'E': return 0b111100111100111;
        case 'S': return 0b111100111001111;
        case 'P': return 0b111101111100100;
        case 'R': return 0b111101110101101;
        case 'O': return 0b111101101101111;
        case 'C': return 0b111100100100111;
        case 'A': return 0b010101111101101;
        case 'K': return 0b101101110101101;
        case 'L': return 0b100100100100111;
        case 'T': return 0b111010010010010;
        case 'M': return 0b101111111101101;
        case 'H': return 0b101101111101101;
        case 'U': return 0b101101101101111;
        case 'F': return 0b111100111100100;
        case 'N': return 0b101111111111101;
        case '1': return 0b010110010010111;
        case '2': return 0b111001111100111;
        case '3': return 0b111001111001111;
        case '4': return 0b101101111001001;
        case '+': return 0b000010111010000;
        case '.': return 0b000000000000010;
        case 'D': return 0b110101101101110;
        case 'I': return 0b111010010010111;
        case 'B': return 0b110101110101110;
        case 'Z': return 0b111001010100111;
        case 'Y': return 0b101101010010010;
        default: return 0;
    }
}

void drawText3x5FacingPlusX(const char* text, float x, float topY, float startZ, float px, float depth, Color3 c) {
    float cursorZ = startZ;
    for (const char* p = text; *p != '\0'; ++p) {
        uint16_t mask = glyph3x5(*p);
        if (mask != 0) {
            for (int r = 0; r < 5; ++r) {
                for (int col = 0; col < 3; ++col) {
                    int bit = (4 - r) * 3 + (2 - col);
                    if ((mask >> bit) & 1) {
                        drawBox(x, topY - r * px, cursorZ - col * px, depth, px * 0.92f, px * 0.92f, c);
                    }
                }
            }
        }
        cursorZ -= px * 4.0f;
    }
}

void drawOpenOnHangingSignMinusX(float topY, float startZ, Color3 textCol) {
    // Matches drawText3x5FacingMinusX (+Z advance, +col * px) so "OPEN" isn't mirrored.
    const float px = 0.085f;
    const float depth = 0.025f;
    const float x = -0.054f;
    float cursorZ = startZ;
    for (const char* p = "OPEN"; *p != '\0'; ++p) {
        const uint16_t mask = glyph3x5(*p);
        for (int r = 0; r < 5; ++r) {
            for (int col = 0; col < 3; ++col) {
                const int bit = (4 - r) * 3 + (2 - col);
                if ((mask >> bit) & 1) {
                    drawBox(x, topY - r * px, cursorZ + col * px, depth, px * 0.88f, px * 0.88f, textCol);
                }
            }
        }
        cursorZ += px * 4.0f;
    }
}

void drawText3x5FacingMinusX(const char* text, float x, float topY, float startZ, float px, float depth, Color3 c) {
    float cursorZ = startZ;
    for (const char* p = text; *p != '\0'; ++p) {
        uint16_t mask = glyph3x5(*p);
        if (mask != 0) {
            for (int r = 0; r < 5; ++r) {
                for (int col = 0; col < 3; ++col) {
                    int bit = (4 - r) * 3 + (2 - col);
                    if ((mask >> bit) & 1) {
                        drawBox(x, topY - r * px, cursorZ + col * px, depth, px * 0.92f, px * 0.92f, c);
                    }
                }
            }
        }
        cursorZ += px * 4.0f;
    }
}

void drawParquetFloor(float minX, float maxX, float minZ, float maxZ, float y) {
    const float plankW = 7.5f;
    const float plankL = 14.0f;
    int ix = 0;
    for (float x = minX; x < maxX - 0.01f; x += plankW, ++ix) {
        float w = std::min(plankW, maxX - x);
        int iz = 0;
        for (float z = minZ; z < maxZ - 0.01f; z += plankL, ++iz) {
            float l = std::min(plankL, maxZ - z);
            Color3 c = ((ix + iz) % 2 == 0) ? kParquetLight : kParquetDark;
            drawBox(x + w * 0.5f, y, z + l * 0.5f, w - 0.02f, 0.03f, l - 0.02f, c);
        }
    }
}

void drawCafeChair(Color3 seatCol, Color3 backCol) {
    const float seatY = 0.48f;
    const float seatW = 0.52f;
    const float seatD = 0.52f;
    const float legH = 0.48f;
    const float legT = 0.055f;

    glColor3f(seatCol.r, seatCol.g, seatCol.b);
    glPushMatrix();
    glTranslatef(0.0f, seatY - 0.03f, 0.0f);
    glScalef(seatW, 0.06f, seatD);
    shapes::box(1.0f, 1.0f, 1.0f);
    glPopMatrix();

    glColor3f(kMetalDark.r, kMetalDark.g, kMetalDark.b);
    const float ox = seatW * 0.38f;
    const float oz = seatD * 0.38f;
    const float legPos[4][2] = {{-ox, -oz}, {ox, -oz}, {-ox, oz}, {ox, oz}};
    for (const auto& lp : legPos) {
        glPushMatrix();
        glTranslatef(lp[0], legH * 0.5f, lp[1]);
        shapes::box(legT, legH, legT);
        glPopMatrix();
    }

    glColor3f(backCol.r, backCol.g, backCol.b);
    glPushMatrix();
    glTranslatef(0.0f, seatY + 0.25f, -seatD * 0.43f);
    shapes::box(seatW, 0.44f, 0.05f);
    glPopMatrix();
}

void drawCafeTable(Color3 topCol) {
    const float topY = 0.78f;
    const float baseW = 2.0f;

    glColor3f(kMetalDark.r, kMetalDark.g, kMetalDark.b);
    glPushMatrix();
    glTranslatef(0.0f, 0.025f, 0.0f);
    shapes::box(baseW, 0.05f, baseW);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0.0f, topY * 0.5f, 0.0f);
    shapes::box(0.09f, topY, 0.09f);
    glPopMatrix();

    glColor3f(topCol.r, topCol.g, topCol.b);
    glPushMatrix();
    glTranslatef(0.0f, topY, 0.0f);
    shapes::box(2.65f, 0.06f, 3.15f);
    glPopMatrix();
}

void rotateAroundPoint(float px, float py, float pz, float angleDeg, float ax, float ay, float az) {
    glTranslatef(px, py, pz);
    glRotatef(angleDeg, ax, ay, az);
    glTranslatef(-px, -py, -pz);
}

void drawTableAndChairs(float cx, float y, float cz, Color3 tableTop, Color3 seatColor, Color3 backrestColor) {
    drawCylinder(cx, y, cz, 0.07f, 0.72f, 6, kTimber);
    drawBox(cx, y + 0.74f, cz, 1.15f, 0.06f, 1.15f, tableTop);

    const float dz[2] = {-0.95f, 0.95f};
    for (int i = 0; i < 2; ++i) {
        float z = cz + dz[i];
        drawBox(cx, y + 0.44f, z, 0.46f, 0.06f, 0.46f, seatColor);
        drawBox(cx - 0.19f, y + 0.22f, z - 0.19f, 0.05f, 0.44f, 0.05f, kTimber);
        drawBox(cx + 0.19f, y + 0.22f, z - 0.19f, 0.05f, 0.44f, 0.05f, kTimber);
        drawBox(cx - 0.19f, y + 0.22f, z + 0.19f, 0.05f, 0.44f, 0.05f, kTimber);
        drawBox(cx + 0.19f, y + 0.22f, z + 0.19f, 0.05f, 0.44f, 0.05f, kTimber);
        float backZ = (i == 0) ? (z - 0.20f) : (z + 0.20f);
        drawBox(cx, y + 0.72f, backZ, 0.46f, 0.50f, 0.06f, backrestColor);
    }
}

void drawBench(float cx, float y, float cz, float length, bool alongZ, bool faceMinusX = false) {
    if (alongZ) {
        drawBox(cx, y + 0.45f, cz, 0.55f, 0.07f, length, kTimber);
        float backOffset = faceMinusX ? 0.23f : -0.23f;
        drawBox(cx + backOffset, y + 0.74f, cz, 0.07f, 0.42f, length, kTimber);
        drawBox(cx, y + 0.22f, cz - length * 0.4f, 0.48f, 0.44f, 0.08f, kMetalDark);
        drawBox(cx, y + 0.22f, cz + length * 0.4f, 0.48f, 0.44f, 0.08f, kMetalDark);
    } else {
        drawBox(cx, y + 0.45f, cz, length, 0.07f, 0.55f, kTimber);
        drawBox(cx, y + 0.74f, cz - 0.23f, length, 0.42f, 0.07f, kTimber);
        drawBox(cx - length * 0.4f, y + 0.22f, cz, 0.08f, 0.44f, 0.48f, kMetalDark);
        drawBox(cx + length * 0.4f, y + 0.22f, cz, 0.08f, 0.44f, 0.48f, kMetalDark);
    }
}

void drawPineTree(float x, float z, float scale) {
    drawCylinder(x, kGroundY, z, 0.28f * scale, 2.2f * scale, 5, kTrunkBrown);
    drawCone(x, kGroundY + 1.8f * scale, z, 1.8f * scale, 2.8f * scale, 5, kPineGreen);
    drawCone(x, kGroundY + 3.4f * scale, z, 1.4f * scale, 2.5f * scale, 5, kPineGreen);
    drawCone(x, kGroundY + 4.8f * scale, z, 0.95f * scale, 2.1f * scale, 5, kPineGreen);
}

void drawCypressTree(float x, float z, float scale) {
    drawCylinder(x, kGroundY, z, 0.22f * scale, 1.6f * scale, 5, kTrunkBrown);
    drawCone(x, kGroundY + 1.3f * scale, z, 1.05f * scale, 6.2f * scale, 5, kCypressGreen);
}

void drawFlowerCluster(float x, float z, uint32_t& rng) {
    drawBox(x, kGroundY + 0.14f, z, 0.70f, 0.28f, 0.70f, kHedgeGreen);
    const Color3 petals[3] = {
        {0.92f, 0.25f, 0.35f},
        {0.96f, 0.80f, 0.22f},
        {0.85f, 0.45f, 0.90f},
    };
    for (int i = 0; i < 4; ++i) {
        float fx = x + randFloat(rng, -0.25f, 0.25f);
        float fz = z + randFloat(rng, -0.25f, 0.25f);
        drawBox(fx, kGroundY + 0.32f, fz, 0.14f, 0.12f, 0.14f, petals[i % 3]);
    }
}

void drawFirewoodStack(float cx, float baseY, float cz) {
    drawBox(cx, baseY + 0.07f, cz - 0.22f, 1.15f, 0.14f, 0.16f, kTrunkBrown);
    drawBox(cx, baseY + 0.07f, cz, 1.15f, 0.14f, 0.16f, kCafe2Wood);
    drawBox(cx, baseY + 0.07f, cz + 0.22f, 1.15f, 0.14f, 0.16f, kTrunkBrown);

    drawBox(cx, baseY + 0.21f, cz - 0.11f, 1.00f, 0.14f, 0.16f, kCafe2Wood);
    drawBox(cx, baseY + 0.21f, cz + 0.11f, 1.00f, 0.14f, 0.16f, kCafe2Wood);

    drawBox(cx, baseY + 0.35f, cz, 0.85f, 0.14f, 0.16f, kCafe2Wood);
}

float easeInOutCubicSmooth(float u) {
    const float c = std::clamp(u, 0.0f, 1.0f);
    return c * c * (3.0f - 2.0f * c);
}

struct CubicBezierSeg {
    glm::vec3 p0;
    glm::vec3 p1;
    glm::vec3 p2;
    glm::vec3 p3;
};

glm::vec3 evalBezierPoint(const CubicBezierSeg& s, float t) {
    const float u = 1.0f - t;
    const float uu = u * u;
    const float tt = t * t;
    return (uu * u) * s.p0 + (3.0f * uu * t) * s.p1 + (3.0f * u * tt) * s.p2 + (tt * t) * s.p3;
}

glm::vec3 evalBezierTangent(const CubicBezierSeg& s, float t) {
    const float u = 1.0f - t;
    return 3.0f * u * u * (s.p1 - s.p0) + 6.0f * u * t * (s.p2 - s.p1) + 3.0f * t * t * (s.p3 - s.p2);
}

struct ArcLengthPath {
    std::vector<CubicBezierSeg> segs;
    std::vector<float> arcLengths;
    int samplesPerSeg{64};
    float totalLength{0.0f};

    void build(const std::vector<CubicBezierSeg>& inSegs, int samples = 64) {
        segs = inSegs;
        samplesPerSeg = std::max(1, samples);
        arcLengths.clear();
        totalLength = 0.0f;
        if (segs.empty()) return;

        const int totalSamples = static_cast<int>(segs.size()) * samplesPerSeg;
        arcLengths.reserve(static_cast<size_t>(totalSamples) + 1);
        arcLengths.push_back(0.0f);

        glm::vec3 prev = evalBezierPoint(segs[0], 0.0f);
        for (size_t s = 0; s < segs.size(); ++s) {
            for (int i = 1; i <= samplesPerSeg; ++i) {
                const float t = static_cast<float>(i) / static_cast<float>(samplesPerSeg);
                const glm::vec3 cur = evalBezierPoint(segs[s], t);
                totalLength += glm::length(cur - prev);
                arcLengths.push_back(totalLength);
                prev = cur;
            }
        }
    }

    void sampleAtDistance(float s, int& outSegIdx, float& outLocalT) const {
        if (segs.empty() || totalLength <= 0.0f || arcLengths.size() < 2) {
            outSegIdx = 0;
            outLocalT = 0.0f;
            return;
        }
        s = std::fmod(std::max(0.0f, s), totalLength);
        auto it = std::lower_bound(arcLengths.begin(), arcLengths.end(), s);
        size_t idx = static_cast<size_t>(std::distance(arcLengths.begin(), it));
        if (idx == 0) {
            outSegIdx = 0;
            outLocalT = 0.0f;
            return;
        }
        if (idx >= arcLengths.size()) {
            outSegIdx = static_cast<int>(segs.size()) - 1;
            outLocalT = 1.0f;
            return;
        }
        const float l0 = arcLengths[idx - 1];
        const float l1 = arcLengths[idx];
        const float frac = (l1 > l0) ? ((s - l0) / (l1 - l0)) : 0.0f;
        const float globalSample = static_cast<float>(idx - 1) + frac;
        const float globalT = globalSample / static_cast<float>(samplesPerSeg);
        outSegIdx = std::min(static_cast<int>(globalT), static_cast<int>(segs.size()) - 1);
        outLocalT = std::clamp(globalT - static_cast<float>(outSegIdx), 0.0f, 1.0f);
    }
};

struct DoorAnim {
    bool open{false};
    float angle{0.0f};
    float startAngle{0.0f};
    float targetAngle{0.0f};
    float elapsed{kEaseDurationSec};

    void reset() {
        open = false;
        angle = 0.0f;
        startAngle = 0.0f;
        targetAngle = 0.0f;
        elapsed = kEaseDurationSec;
    }

    void toggle() {
        open = !open;
        startAngle = angle;
        targetAngle = open ? kDoorTargetDeg : 0.0f;
        elapsed = 0.0f;
    }

    void update(float dt) {
        if (dt <= 0.0f || elapsed >= kEaseDurationSec) return;
        elapsed = std::min(kEaseDurationSec, elapsed + dt);
        const float u = elapsed / kEaseDurationSec;
        angle = startAngle + (targetAngle - startAngle) * easeInOutCubicSmooth(u);
    }
};

struct CafeCartRoute {
    std::vector<CubicBezierSeg> path;
    float pathU{0.0f};
    Color3 bodyColor{kCafe2Wood};
    Color3 accentColor{kCrimson};
};

glm::vec3 clampLoopPointZ(const glm::vec3& p, float minZ = -48.0f, float maxZ = 48.0f) {
    glm::vec3 out = p;
    out.z = std::clamp(out.z, minZ, maxZ);
    return out;
}

std::vector<CubicBezierSeg> makeCafeCounterLoop(float centerZ) {
    const float y = 0.12f;
    const float behindCounterX = 35.2f;
    const float slitX = 29.8f;
    const bool isCampfire = (std::abs(centerZ) < 0.5f);

    const float midTableX = isCampfire ? 11.0f : 11.2f;
    const float outerSwingZ = isCampfire ? 16.2f : 13.8f;
    const float slitCurveZ = isCampfire ? 17.2f : 15.2f;

    const float zMinusSlit = centerZ - 11.0f;
    const float zPlusSlit = centerZ + 11.0f;
    const float zOuterMin = std::clamp(centerZ - outerSwingZ, -47.5f, 47.5f);
    const float zOuterMax = std::clamp(centerZ + outerSwingZ, -47.5f, 47.5f);

    const glm::vec3 pBack{behindCounterX, y, centerZ};
    const glm::vec3 pSlitMinus{slitX, y, zMinusSlit};
    const glm::vec3 pLaneMinus{midTableX, y, centerZ - 9.0f};
    const glm::vec3 pLanePlus{midTableX, y, centerZ + 9.0f};
    const glm::vec3 pSlitPlus{slitX, y, zPlusSlit};

    CubicBezierSeg s0{
        pBack,
        {behindCounterX, y, centerZ - 7.0f},
        {slitX + 3.2f, y, centerZ - 8.5f},
        pSlitMinus,
    };

    CubicBezierSeg s1{
        s0.p3,
        2.0f * s0.p3 - s0.p2,
        {midTableX, y, zOuterMin},
        pLaneMinus,
    };

    CubicBezierSeg s2{
        s1.p3,
        2.0f * s1.p3 - s1.p2,
        {midTableX, y, centerZ + 4.0f},
        pLanePlus,
    };

    CubicBezierSeg s3{
        pLanePlus,
        {midTableX, y, zOuterMax},
        clampLoopPointZ({slitX, y, centerZ + slitCurveZ}),
        pSlitPlus,
    };

    CubicBezierSeg s4{
        pSlitPlus,
        {slitX + 3.2f, y, centerZ + 8.5f},
        {behindCounterX, y, centerZ + 7.0f},
        pBack,
    };

    return {s0, s1, s2, s3, s4};
}

struct RightPhase2State {
    std::array<DoorAnim, 6> doors{};

    float elapsedTime{0.0f};
    float lanternSwingAngle{0.0f};
    std::array<float, 1> signAngles{};
    std::array<CafeCartRoute, 3> carts{};
    bool showPathDebug{true};
    float mastYawAngle{0.0f};
    struct Spark {
        glm::vec3 pos{15.1f, 0.50f, 0.0f};
        glm::vec3 vel{0.0f, 2.0f, 0.0f};
        float age{0.0f};
        float maxAge{1.5f};
        float baseSize{0.12f};
    };
    std::vector<Spark> sparks;
    uint32_t rng{20261216u};

    void respawnSpark(Spark& sp) {
        const float theta = randFloat(rng, 0.0f, 2.0f * kPi);
        const float radial = randFloat(rng, 0.25f, 1.15f);
        sp.pos = glm::vec3(15.1f + randFloat(rng, -0.35f, 0.35f), 0.50f, randFloat(rng, -0.35f, 0.35f));
        sp.vel = glm::vec3(std::cos(theta) * radial, randFloat(rng, 2.5f, 4.6f), std::sin(theta) * radial);
        sp.age = 0.0f;
        sp.maxAge = randFloat(rng, 0.9f, 2.1f);
        sp.baseSize = randFloat(rng, 0.09f, 0.17f);
    }

    void initPaths() {
        carts[0].path = makeCafeCounterLoop(30.0f);
        carts[0].bodyColor = kDarkCream;
        carts[0].accentColor = kCrimson;

        carts[1].path = makeCafeCounterLoop(0.0f);
        carts[1].bodyColor = kCafe2Wood;
        carts[1].accentColor = kDarkGreen;

        carts[2].path = makeCafeCounterLoop(-30.0f);
        carts[2].bodyColor = kDarkCream;
        carts[2].accentColor = kCrimson;
    }

    void reset() {
        for (auto& d : doors) {
            d.reset();
        }
        elapsedTime = 0.0f;
        lanternSwingAngle = 0.0f;
        carts[0].pathU = 0.0f;
        carts[1].pathU = 1.0f;
        carts[2].pathU = 2.0f;
        showPathDebug = true;
        rng = 20261216u;
        sparks.assign(kSparkCount, Spark{});
        for (auto& sp : sparks) {
            respawnSpark(sp);
            sp.age = randFloat(rng, 0.0f, sp.maxAge);
        }
        mastYawAngle = 0.0f;
        signAngles.fill(0.0f);
    }

    void toggleNearestDoor(const glm::vec3& pos) {
        size_t bestIdx = 0;
        float bestDistSq = std::numeric_limits<float>::max();
        for (size_t i = 0; i < kDoors.size(); ++i) {
            const float doorMidY = kDoors[i].bottomY + kDoors[i].height * 0.5f;
            const float dx = pos.x - kDoors[i].x;
            const float dy = pos.y - doorMidY;
            const float dz = pos.z - kDoors[i].centerZ;
            const float distSq = dx * dx + dy * dy + dz * dz;
            if (distSq < bestDistSq) {
                bestDistSq = distSq;
                bestIdx = i;
            }
        }
        doors[bestIdx].toggle();
    }

    void update(float dt) {
        if (dt <= 0.0f) return;
        elapsedTime += dt;

        for (auto& d : doors) {
            d.update(dt);
        }

        const float phase = std::fmod(elapsedTime, kLanternPeriodSec) / kLanternPeriodSec;
        const float tri = (phase < 0.5f) ? (phase * 2.0f) : ((1.0f - phase) * 2.0f);
        lanternSwingAngle = -24.0f + 48.0f * easeInOutCubicSmooth(tri);

        mastYawAngle = -20.0f + 40.0f * easeInOutCubicSmooth(tri);
        for (auto& cart : carts) {
            if (!cart.path.empty()) {
                cart.pathU = std::fmod(cart.pathU + kPathSpeedSegPerSec * dt, static_cast<float>(cart.path.size()));
            }
        }

        const glm::vec3 gravity(0.0f, -4.8f, 0.0f);
        const glm::vec3 wind(0.65f, 0.0f, -0.35f);
        constexpr float kDrag = 0.45f;
        for (auto& sp : sparks) {
            sp.age += dt;
            if (sp.age >= sp.maxAge) {
                respawnSpark(sp);
                continue;
            }
            const glm::vec3 accel = gravity + wind - kDrag * sp.vel;
            sp.vel += accel * dt;
            sp.pos += sp.vel * dt;
        }
        for (size_t i = 0; i < signAngles.size(); ++i) {
            signAngles[i] = kSignAmpDeg * std::sin((2.0f * kPi * elapsedTime) / kSignPeriodSec + kSignPhases[i]);
        }
    }
};

// ==================== Phase 2 Left-Side Additions (Constant Speed m/s for TrashBin) ====================
std::vector<CubicBezierSeg> makeLeftCoffeeBotDoorLoop() {
    const float yGround = 0.08f;
    const float yHigh = 3.30f;
    const float zStair = 34.8f;
    const float zReturn = 35.4f;

    const glm::vec3 p0{-12.0f, yGround, zStair};
    const glm::vec3 p1{-14.6f, 1.15f, zStair};
    const glm::vec3 p2{-17.2f, 2.22f, zStair};
    const glm::vec3 p3{-19.8f, yHigh, zStair};

    const glm::vec3 q0 = p3;
    const glm::vec3 q1 = 2.0f * p3 - p2;
    const glm::vec3 q2{-20.4f, yHigh, zReturn};
    const glm::vec3 q3{-19.8f, yHigh, zReturn};

    const glm::vec3 r0 = q3;
    const glm::vec3 r1 = 2.0f * q3 - q2;
    const glm::vec3 r2{-14.6f, 1.15f, zReturn};
    const glm::vec3 r3{-12.0f, yGround, zReturn};

    const glm::vec3 s0 = r3;
    const glm::vec3 s1{-11.2f, yGround, 35.1f};
    const glm::vec3 s2{-11.2f, yGround, 34.8f};
    const glm::vec3 s3 = p0;

    return {
        {p0, p1, p2, p3},
        {q0, q1, q2, q3},
        {r0, r1, r2, r3},
        {s0, s1, s2, s3},
    };
}

std::vector<CubicBezierSeg> makeLeftTrashBinDoorLoop() {
    const float y = 0.08f;
    const float cx = -12.5f;
    const float cz = 0.0f;
    const float r = 6.2f;
    const float k = 0.55228475f;

    const glm::vec3 ptEast{cx + r, y, cz};
    const glm::vec3 ptNorth{cx, y, cz - r};
    const glm::vec3 ptWest{cx - r, y, cz};
    const glm::vec3 ptSouth{cx, y, cz + r};

    CubicBezierSeg s0{
        ptEast,
        {cx + r, y, cz - k * r},
        {cx + k * r, y, cz - r},
        ptNorth,
    };

    CubicBezierSeg s1{
        ptNorth,
        2.0f * ptNorth - s0.p2,
        {cx - r, y, cz - k * r},
        ptWest,
    };

    CubicBezierSeg s2{
        ptWest,
        2.0f * ptWest - s1.p2,
        {cx - k * r, y, cz + r},
        ptSouth,
    };

    CubicBezierSeg s3{
        ptSouth,
        2.0f * ptSouth - s2.p2,
        2.0f * ptEast - s0.p1,
        ptEast,
    };

    return {s0, s1, s2, s3};
}

struct LeftPhase2State {
    float elapsedTime{0.0f};
    float jetHeightScale{0.80f};

    std::vector<CubicBezierSeg> coffeeBotPath;
    float coffeeBotU{0.0f};

    std::vector<CubicBezierSeg> trashBinPath;
    ArcLengthPath trashBinArc;
    float trashBinDistMeters{0.0f};

    struct WaterDrop {
        glm::vec3 pos{kFountainX, 1.62f, kFountainZ};
        glm::vec3 vel{0.0f, 3.0f, 0.0f};
        float age{0.0f};
        float maxAge{1.3f};
        float size{0.10f};
    };
    std::vector<WaterDrop> drops;
    uint32_t rng{773311u};

    void respawnDrop(WaterDrop& d) {
        const float theta = randFloat(rng, 0.0f, 2.0f * kPi);
        const float radial = randFloat(rng, 0.45f, 1.65f);
        const float surge = 0.72f + 0.52f * jetHeightScale;
        d.pos =
            glm::vec3(kFountainX + randFloat(rng, -0.18f, 0.18f), 1.60f, kFountainZ + randFloat(rng, -0.18f, 0.18f));
        d.vel = glm::vec3(std::cos(theta) * radial, randFloat(rng, 2.8f, 4.4f) * surge, std::sin(theta) * radial);
        d.age = 0.0f;
        d.maxAge = randFloat(rng, 0.85f, 1.45f);
        d.size = randFloat(rng, 0.08f, 0.14f);
    }

    void initPaths() {
        coffeeBotPath = makeLeftCoffeeBotDoorLoop();
        trashBinPath = makeLeftTrashBinDoorLoop();
        trashBinArc.build(trashBinPath, kTrashBinArcSamplesPerSeg);
    }

    void reset() {
        elapsedTime = 0.0f;
        jetHeightScale = 0.80f;
        coffeeBotU = 0.0f;
        trashBinDistMeters = 0.0f;
        rng = 773311u;
        drops.assign(kFountainDropCount, WaterDrop{});
        for (auto& d : drops) {
            respawnDrop(d);
            d.age = randFloat(rng, 0.0f, d.maxAge);
        }
    }

    void update(float dt) {
        if (dt <= 0.0f) return;
        elapsedTime += dt;

        const float phase = std::fmod(elapsedTime, kFountainJetPeriodSec) / kFountainJetPeriodSec;
        const float tri = (phase < 0.5f) ? (phase * 2.0f) : ((1.0f - phase) * 2.0f);
        jetHeightScale = 0.65f + 0.60f * easeInOutCubicSmooth(tri);

        if (!coffeeBotPath.empty()) {
            coffeeBotU =
                std::fmod(coffeeBotU + kLeftCoffeeBotSpeedSegPerSec * dt, static_cast<float>(coffeeBotPath.size()));
        }

        if (trashBinArc.totalLength > 0.0f) {
            trashBinDistMeters = std::fmod(trashBinDistMeters + kLeftTrashBinSpeedMps * dt, trashBinArc.totalLength);
        }

        const glm::vec3 gravity(0.0f, -6.0f, 0.0f);
        const glm::vec3 wind(0.24f, 0.0f, -0.15f);
        constexpr float kDrag = 0.28f;
        for (auto& d : drops) {
            d.age += dt;
            if (d.age >= d.maxAge || d.pos.y < 0.56f) {
                respawnDrop(d);
                continue;
            }
            const glm::vec3 accel = gravity + wind - kDrag * d.vel;
            d.vel += accel * dt;
            d.pos += d.vel * dt;
        }
    }
};

void drawLeftFountain(const LeftPhase2State& st) {
    drawBox(kFountainX, kGroundY + 0.05f, kFountainZ, 5.10f, 0.10f, 5.10f, kStonePathColor);
    drawBox(kFountainX, kGroundY + 0.28f, kFountainZ, 4.60f, 0.46f, 4.60f, kStonePathColor);
    drawBox(kFountainX, kGroundY + 0.54f, kFountainZ, 4.72f, 0.08f, 4.72f, kCafe2Wood);

    drawBox(kFountainX, kGroundY + 0.50f, kFountainZ, 4.02f, 0.08f, 4.02f, kWaterBlue);
    const float rippleSpan = 1.35f + 0.95f * st.jetHeightScale;
    drawBox(kFountainX, kGroundY + 0.545f, kFountainZ, rippleSpan, 0.02f, rippleSpan, kWaterLight);

    drawCylinder(kFountainX, kGroundY + 0.52f, kFountainZ, 0.52f, 0.45f, 14, kStonePathColor);
    drawCylinder(kFountainX, kGroundY + 0.97f, kFountainZ, 1.05f, 0.14f, 14, kStonePathColor);
    drawCylinder(kFountainX, kGroundY + 1.06f, kFountainZ, 0.88f, 0.06f, 14, kWaterBlue);
    drawCylinder(kFountainX, kGroundY + 1.11f, kFountainZ, 0.26f, 0.48f, 12, kMetalDark);

    const float jetH = 0.58f * st.jetHeightScale;
    drawCylinder(kFountainX, kGroundY + 1.59f, kFountainZ, 0.13f, jetH, 10, kWaterLight);

    for (const auto& d : st.drops) {
        const float life = std::clamp(d.age / d.maxAge, 0.0f, 1.0f);
        const float sz = d.size * (1.0f - 0.30f * life);
        drawBox(d.pos.x, d.pos.y, d.pos.z, sz, sz * 1.30f, sz, {0.42f, 0.80f, 0.99f});
    }
}

void drawBezierCurveDebug(const std::vector<CubicBezierSeg>& path, Color3 curveCol) {
    glLineWidth(2.5f);
    glBegin(GL_LINE_STRIP);
    glColor3f(curveCol.r, curveCol.g, curveCol.b);
    for (const auto& seg : path) {
        for (int i = 0; i <= 24; ++i) {
            const glm::vec3 pt = evalBezierPoint(seg, static_cast<float>(i) / 24.0f);
            glVertex3f(pt.x, pt.y + 0.05f, pt.z);
        }
    }
    glEnd();

    glLineWidth(1.5f);
    glColor3f(0.95f, 0.85f, 0.15f);
    for (const auto& seg : path) {
        glBegin(GL_LINE_STRIP);
        glVertex3f(seg.p0.x, seg.p0.y + 0.08f, seg.p0.z);
        glVertex3f(seg.p1.x, seg.p1.y + 0.08f, seg.p1.z);
        glVertex3f(seg.p2.x, seg.p2.y + 0.08f, seg.p2.z);
        glVertex3f(seg.p3.x, seg.p3.y + 0.08f, seg.p3.z);
        glEnd();
    }
}

void drawLeftCoffeeBot(const LeftPhase2State& st, bool showPathDebug) {
    if (st.coffeeBotPath.empty()) return;

    if (showPathDebug) {
        drawBezierCurveDebug(st.coffeeBotPath, {0.10f, 0.45f, 0.92f});
    }

    const int segIdx = std::min(static_cast<int>(st.coffeeBotU), static_cast<int>(st.coffeeBotPath.size()) - 1);
    const float localT = st.coffeeBotU - static_cast<float>(segIdx);
    const glm::vec3 pos = evalBezierPoint(st.coffeeBotPath[segIdx], localT);
    const glm::vec3 tan = evalBezierTangent(st.coffeeBotPath[segIdx], localT);
    const float yawDeg = std::atan2(tan.x, tan.z) * (180.0f / kPi);

    glPushMatrix();
    glTranslatef(pos.x, pos.y, pos.z);
    glRotatef(yawDeg, 0.0f, 1.0f, 0.0f);
    drawCylinder(0.0f, 0.06f, 0.0f, 0.36f, 0.54f, 12, kDarkCream);
    drawCylinder(0.0f, 0.60f, 0.0f, 0.40f, 0.08f, 12, kDarkGreen);
    drawBox(-0.32f, 0.14f, 0.0f, 0.10f, 0.22f, 0.22f, kMetalDark);
    drawBox(0.32f, 0.14f, 0.0f, 0.10f, 0.22f, 0.22f, kMetalDark);
    drawCylinder(-0.13f, 0.68f, 0.07f, 0.065f, 0.15f, 8, kCafe2Wood);
    drawCylinder(0.13f, 0.68f, -0.06f, 0.065f, 0.15f, 8, kCrimson);
    drawBox(0.0f, 0.40f, 0.34f, 0.26f, 0.09f, 0.06f, {0.20f, 0.88f, 0.98f});
    glPopMatrix();
}

void drawLeftTrashBin(const LeftPhase2State& st, bool showPathDebug) {
    if (st.trashBinPath.empty()) return;

    if (showPathDebug) {
        drawBezierCurveDebug(st.trashBinPath, {0.90f, 0.18f, 0.18f});
    }

    int segIdx = 0;
    float localT = 0.0f;
    st.trashBinArc.sampleAtDistance(st.trashBinDistMeters, segIdx, localT);

    const glm::vec3 pos = evalBezierPoint(st.trashBinPath[segIdx], localT);
    const glm::vec3 tan = evalBezierTangent(st.trashBinPath[segIdx], localT);
    const float yawDeg = std::atan2(tan.x, tan.z) * (180.0f / kPi);

    glPushMatrix();
    glTranslatef(pos.x, pos.y, pos.z);
    glRotatef(yawDeg, 0.0f, 1.0f, 0.0f);
    drawCylinder(0.0f, 0.05f, 0.0f, 0.34f, 0.72f, 10, kMetalDark);
    drawCylinder(0.0f, 0.77f, 0.0f, 0.38f, 0.08f, 10, kDarkGreen);
    drawBox(0.0f, 0.65f, -0.36f, 0.42f, 0.07f, 0.08f, kDarkCream);
    drawBox(-0.26f, 0.12f, 0.0f, 0.08f, 0.16f, 0.16f, kTrunkBrown);
    drawBox(0.26f, 0.12f, 0.0f, 0.08f, 0.16f, 0.16f, kTrunkBrown);
    glPopMatrix();
}

void drawRightCafeBuilding(float centerZ, float yawDeg, int cafeStyle, Color3 wallCol, Color3 trimCol, Color3 accentCol,
                           const char* signText) {
    const float minX = 22.5f;
    const float maxX = 36.5f;
    const float midX = (minX + maxX) * 0.5f;
    const float widthX = maxX - minX;
    const float halfW = widthX * 0.5f;
    const float depthZ = 22.0f;
    const float halfD = depthZ * 0.5f;
    const float wallH = 4.0f;

    glPushMatrix();
    glTranslatef(midX, 0.0f, centerZ);
    glRotatef(yawDeg, 0.0f, 1.0f, 0.0f);

    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 0.0f);

    drawBox(-halfW - 1.35f, 0.03f, 0.0f, 2.7f, 0.06f, depthZ + 1.2f, kStonePathColor);
    drawBox(halfW, wallH * 0.5f, 0.0f, 0.26f, wallH, depthZ, wallCol);

    for (float sideSign : {-1.0f, 1.0f}) {
        const float sz = sideSign * halfD;
        drawBox(-4.025f, wallH * 0.5f, sz, 5.95f, wallH, 0.26f, wallCol);
        drawBox(4.325f, wallH * 0.5f, sz, 5.35f, wallH, 0.26f, wallCol);
        drawBox(0.30f, wallH - 0.15f, sz, 2.70f, 0.30f, 0.26f, trimCol);
    }

    drawBox(-halfW, 3.45f, 0.0f, 0.30f, 1.10f, depthZ, trimCol);

    for (float pz : {-halfD + 0.15f, -4.8f, -1.3f, 1.3f, 4.8f, halfD - 0.15f}) {
        drawBox(-halfW, wallH * 0.5f, pz, 0.28f, wallH, 0.28f, trimCol);
    }
    drawBox(-halfW, 0.45f, -6.1f, 0.24f, 0.90f, 9.2f, wallCol);
    drawBox(-halfW, 0.45f, 6.1f, 0.24f, 0.90f, 9.2f, wallCol);

    drawBox(-0.2f, wallH + 0.22f, 0.0f, widthX + 0.9f, 0.28f, depthZ, trimCol);
    drawBox(0.0f, wallH + 0.65f, 0.0f, widthX - 1.2f, 0.60f, depthZ - 1.6f, accentCol);

    drawText3x5FacingMinusX(signText, -halfW - 0.20f, 3.82f, -4.2f, 0.12f, 0.06f, kDarkCream);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0.0f, 0.03f, 0.0f);

    drawParquetFloor(-halfW + 0.15f, halfW - 0.15f, -halfD + 0.15f, halfD - 0.15f, 0.0f);

    drawBox(halfW - 3.0f, 0.52f, 0.0f, 1.30f, 1.10f, 6.8f, accentCol);
    drawBox(halfW - 3.0f, 1.09f, 0.0f, 1.45f, 0.08f, 7.0f, kDarkCream);

    for (float tx : {-4.2f, -1.4f}) {
        for (float dz : {-7.5f, -3.5f, 3.5f, 7.5f}) {
            drawTableAndChairs(tx, 0.01f, dz, kDarkCream, trimCol, accentCol);
        }
    }

    if (cafeStyle == 1) {
        for (float wz : {-6.1f, 6.1f}) {
            drawBox(-halfW - 0.85f, 3.15f, wz, 1.20f, 0.09f, 3.8f, accentCol);
            drawBox(-halfW - 1.40f, 2.95f, wz, 0.09f, 0.40f, 3.8f, trimCol);
        }
        drawCylinder(halfW - 3.0f, 1.13f, -2.2f, 0.52f, 0.90f, 8, kMetalDark);
        drawCylinder(halfW - 3.0f, 2.03f, -2.2f, 0.16f, 1.50f, 6, trimCol);
        drawBox(halfW - 3.0f, 1.35f, 2.0f, 0.80f, 0.44f, 1.25f, kTrunkBrown);
    } else if (cafeStyle == 2) {
        const float porchRoofX = -halfW - 2.4f;
        const float porchRoofW = 4.8f;
        const float porchSpanZ = depthZ - 2.2f;

        drawBox(porchRoofX, 2.92f, 0.0f, porchRoofW, 0.12f, porchSpanZ, trimCol);
        for (float pz : {-halfD + 1.6f, halfD - 1.6f}) {
            drawBox(-halfW - 4.6f, 1.47f, pz, 0.24f, 3.0f, 0.24f, kTrunkBrown);
        }

        for (float tz : {-7.5f, -4.0f, 4.0f, 7.5f}) {
            const float tableX = -halfW - 1.15f;
            drawCylinder(tableX, 0.03f, tz, 0.06f, 0.72f, 6, kTimber);
            drawBox(tableX, 0.75f, tz, 0.95f, 0.06f, 0.95f, kDarkCream);
            drawBox(tableX - 0.68f, 0.45f, tz, 0.44f, 0.06f, 0.44f, trimCol);
            drawBox(tableX - 0.88f, 0.73f, tz, 0.06f, 0.48f, 0.44f, accentCol);
            for (float lx : {-0.84f, -0.52f}) {
                for (float lz : {-0.18f, 0.18f}) {
                    drawBox(tableX + lx, 0.23f, tz + lz, 0.05f, 0.44f, 0.05f, kTimber);
                }
            }
        }

        const float fireX = -halfW - 7.4f;
        drawFirewoodStack(fireX, -0.01f, -2.6f);
        drawFirewoodStack(fireX, -0.01f, 2.6f);
        drawCylinder(fireX, 0.0f, 0.0f, 1.25f, 0.06f, 8, kMetalDark);
        drawBox(fireX - 0.34f, 0.14f, -0.10f, 0.95f, 0.16f, 0.18f, kTrunkBrown);
        drawBox(fireX + 0.30f, 0.14f, 0.12f, 0.95f, 0.16f, 0.18f, kTrunkBrown);
        drawBox(fireX, 0.18f, -0.26f, 0.20f, 0.16f, 0.95f, kTrunkBrown);
        drawBox(fireX, 0.18f, 0.26f, 0.20f, 0.16f, 0.95f, kTrunkBrown);
        drawBox(fireX - 0.12f, 0.32f, 0.0f, 0.75f, 0.15f, 0.17f, kTrunkBrown);
        drawBox(fireX + 0.12f, 0.34f, 0.06f, 0.17f, 0.15f, 0.75f, kTrunkBrown);
        drawBox(fireX, 0.48f, 0.0f, 0.36f, 0.34f, 0.36f, {0.95f, 0.42f, 0.12f});
        drawBox(fireX, 0.68f, 0.0f, 0.18f, 0.26f, 0.18f, {0.98f, 0.78f, 0.20f});
    } else if (cafeStyle == 3) {
        drawBox(-1.5f, 0.022f, 0.0f, 5.2f, 0.016f, 12.0f, accentCol);
        drawBox(-halfW - 2.2f, 1.52f, -halfD + 1.1f, 0.26f, 3.10f, 0.26f, trimCol);
        drawBox(-halfW - 2.2f, 3.12f, -halfD + 1.1f, 0.65f, 0.35f, 0.65f, accentCol);
    }

    glPopMatrix();
    glPopMatrix();
}

void drawRoastedBeansLantern(float mastYawDeg, float swingAngleDeg) {
    glPushMatrix();
    glTranslatef(21.60f, 0.03f, 20.4f);
    glRotatef(-180.0f, 0.0f, 1.0f, 0.0f);

    drawBox(0.0f, 0.15f, 0.0f, 0.70f, 0.30f, 0.70f, kMetalDark);

    glPushMatrix();
    glTranslatef(0.0f, 0.30f, 0.0f);
    glRotatef(mastYawDeg, 0.0f, 1.0f, 0.0f);
    drawCylinder(0.0f, 0.0f, 0.0f, 0.10f, 2.90f, 8, kTimber);
    drawBox(0.45f, 2.80f, 0.0f, 1.05f, 0.10f, 0.10f, kMetalDark);

    glPushMatrix();
    glTranslatef(0.92f, 2.75f, 0.0f);
    glRotatef(swingAngleDeg, 0.0f, 0.0f, 1.0f);
    glTranslatef(-0.92f, -2.75f, 0.0f);
    drawCylinder(0.92f, 2.45f, 0.0f, 0.02f, 0.30f, 6, kMetalDark);
    drawBox(0.92f, 2.22f, 0.0f, 0.34f, 0.44f, 0.34f, kCrimson);
    drawBox(0.92f, 2.22f, 0.0f, 0.24f, 0.30f, 0.38f, {0.98f, 0.84f, 0.42f});
    glPopMatrix();

    glPopMatrix();
    glPopMatrix();
}

void drawPeriodicHangingSigns(const RightPhase2State& st) {
    struct SignSpec {
        float x, y, z;
        Color3 col;
    };
    const std::array<SignSpec, 1> signs{{
        {21.8f, 2.75f, -6.0f, kDarkGreen},  // Campfire Cafe only
    }};

    for (size_t i = 0; i < signs.size(); ++i) {
        const auto& s = signs[i];
        glPushMatrix();
        // Hinge pivot at top edge of sign
        glTranslatef(s.x, s.y, s.z);
        glRotatef(st.signAngles[i], 0.0f, 0.0f, 1.0f);
        drawBox(0.0f, -0.35f, 0.0f, 0.08f, 0.65f, 1.55f, s.col);
        drawOpenOnHangingSignMinusX(-0.18f, -0.64f, kDarkCream);
        glPopMatrix();
    }
}

void drawRightCafeCarts(const RightPhase2State& st) {
    if (st.showPathDebug) {
        glLineWidth(2.5f);
        for (const auto& cart : st.carts) {
            if (cart.path.empty()) continue;

            glBegin(GL_LINE_STRIP);
            glColor3f(cart.accentColor.r, cart.accentColor.g, cart.accentColor.b);
            for (const auto& seg : cart.path) {
                constexpr int kSamples = 24;
                for (int i = 0; i <= kSamples; ++i) {
                    const float t = static_cast<float>(i) / static_cast<float>(kSamples);
                    const glm::vec3 pt = evalBezierPoint(seg, t);
                    glVertex3f(pt.x, pt.y + 0.05f, pt.z);
                }
            }
            glEnd();

            glBegin(GL_LINE_STRIP);
            glColor3f(0.30f, 0.85f, 0.95f);
            for (const auto& seg : cart.path) {
                glVertex3f(seg.p0.x, seg.p0.y + 0.08f, seg.p0.z);
                glVertex3f(seg.p1.x, seg.p1.y + 0.08f, seg.p1.z);
                glVertex3f(seg.p2.x, seg.p2.y + 0.08f, seg.p2.z);
                glVertex3f(seg.p3.x, seg.p3.y + 0.08f, seg.p3.z);
            }
            glEnd();
        }
    }

    for (const auto& cart : st.carts) {
        if (cart.path.empty()) continue;

        const int segIdx = std::min(static_cast<int>(cart.pathU), static_cast<int>(cart.path.size()) - 1);
        const float localT = cart.pathU - static_cast<float>(segIdx);
        const glm::vec3 pos = evalBezierPoint(cart.path[segIdx], localT);
        const glm::vec3 tan = evalBezierTangent(cart.path[segIdx], localT);
        const float yawDeg = std::atan2(tan.x, tan.z) * (180.0f / kPi);

        glPushMatrix();
        glTranslatef(pos.x, pos.y, pos.z);
        glRotatef(yawDeg, 0.0f, 1.0f, 0.0f);
        drawBox(0.0f, 0.42f, 0.0f, 0.78f, 0.52f, 1.15f, cart.bodyColor);
        drawBox(0.0f, 0.74f, 0.42f, 0.34f, 0.14f, 0.24f, cart.accentColor);
        glPopMatrix();
    }
}

void drawRightCampfireSparks(const RightPhase2State& st) {
    for (const auto& sp : st.sparks) {
        const float lifeRatio = std::clamp(sp.age / sp.maxAge, 0.0f, 1.0f);
        const float sz = sp.baseSize * (1.0f - 0.65f * lifeRatio);
        const Color3 col{
            1.0f,
            std::max(0.15f, 0.85f - 0.65f * lifeRatio),
            0.10f * (1.0f - lifeRatio),
        };
        drawBox(sp.pos.x, sp.pos.y, sp.pos.z, sz, sz, sz, col);
    }
}

}  // namespace

class MyZone final : public citylab::Zone {
public:
    ~MyZone() override {
        if (scenery_ != 0) glDeleteLists(scenery_, 1);
        if (glassList_ != 0) glDeleteLists(glassList_, 1);
    }

    void init(citylab::Context& ctx) override {
        const auto& plot = ctx.plot();
        halfW_ = plot.width * 0.5f;
        halfD_ = plot.depth * 0.5f;

        colliders_.clear();
        leftProps_.clear();
        rightProps_.clear();
        generateLeftSideProps();
        generateRightSideProps();
        generateRightSideTrees();
        registerColliders();

        for (const auto& box : colliders_) {
            ctx.addCollider(box.min, box.max);
        }

        scenery_ = glGenLists(1);
        glNewList(scenery_, GL_COMPILE);
        buildOpaqueScene(plot);
        glEndList();

        glassList_ = glGenLists(1);
        glNewList(glassList_, GL_COMPILE);
        buildGlassScene();
        glEndList();

        rightAnim_.initPaths();
        rightAnim_.reset();
        leftAnim_.initPaths();
        leftAnim_.reset();
    }

    void update(const citylab::Frame& frame) override {
        lastPlayerPos_ = frame.cameraPosition;
        rightAnim_.update(frame.dt);
        leftAnim_.update(frame.dt);
    }

    void draw(const citylab::Context& ctx) const override {
        (void)ctx;
        if (scenery_ != 0) glCallList(scenery_);

        for (size_t i = 0; i < 3; ++i) {
            const auto& spec = kDoors[i];
            drawAnimatedDoor(spec.x, spec.bottomY, spec.centerZ, spec.width, spec.height, spec.color,
                             rightAnim_.doors[i].angle, +0.08f);
        }

        if (glassList_ != 0) {
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glDepthMask(GL_FALSE);
            glCallList(glassList_);
            glDepthMask(GL_TRUE);
            glDisable(GL_BLEND);
        }

        for (size_t i = 3; i < kDoors.size(); ++i) {
            const auto& spec = kDoors[i];
            drawAnimatedDoor(spec.x, spec.bottomY, spec.centerZ, spec.width, spec.height, spec.color,
                             rightAnim_.doors[i].angle, -0.08f);
        }

        drawRoastedBeansLantern(rightAnim_.mastYawAngle, rightAnim_.lanternSwingAngle);
        drawPeriodicHangingSigns(rightAnim_);
        drawRightCafeCarts(rightAnim_);
        drawRightCampfireSparks(rightAnim_);

        drawLeftFountain(leftAnim_);
        drawLeftCoffeeBot(leftAnim_, rightAnim_.showPathDebug);
        drawLeftTrashBin(leftAnim_, rightAnim_.showPathDebug);
    }

    void reset() override {
        rightAnim_.reset();
        leftAnim_.reset();
    }

    void onKey(int key) override {
        if (key == 'o') {
            rightAnim_.toggleNearestDoor(lastPlayerPos_);
        }
        if (key == 'b') {
            rightAnim_.showPathDebug = !rightAnim_.showPathDebug;
        }
    }

private:
    struct AABB {
        glm::vec3 min;
        glm::vec3 max;
    };

    struct RightProp {
        float x{0.0f};
        float y{0.0f};
        float z{0.0f};
        float w{1.5f};
        float h{1.1f};
        float d{1.5f};
        float yawDeg{0.0f};
        bool hasUmbrella{false};
    };

    enum class PropKind { Bench, TableSet, PineTree, CypressTree, Flower };

    struct LeftProp {
        PropKind kind;
        float x;
        float z;
        float param;
        bool flag;
    };

    float halfW_ = 40.0f;
    float halfD_ = 50.0f;
    GLuint scenery_ = 0;
    GLuint glassList_ = 0;
    glm::vec3 lastPlayerPos_{kDoors[0].x, kDoors[0].bottomY + kDoors[0].height * 0.5f, kDoors[0].centerZ};
    RightPhase2State rightAnim_;
    LeftPhase2State leftAnim_;
    std::vector<AABB> colliders_;
    std::vector<LeftProp> leftProps_;
    std::vector<RightProp> rightProps_;

    struct RightTree {
        bool isPine{true};
        float x{0.0f};
        float z{0.0f};
        float scale{1.2f};
    };
    std::vector<RightTree> rightTrees_;

    void drawGroundAndRoad(const PlotInfo& plot) const {
        glColor3f(0.14f, 0.30f, 0.10f);
        glPushMatrix();
        glTranslatef(0.0f, kGroundY, 0.0f);
        shapes::plane(plot.width, plot.depth);
        glPopMatrix();

        glColor3f(0.34f, 0.30f, 0.27f);
        glPushMatrix();
        glTranslatef(0.0f, kDirtRoadY, 0.0f);
        shapes::plane(kDirtRoadWidth, plot.depth);
        glPopMatrix();
    }

    void addBoxCollider(float cx, float minY, float cz, float sx, float sy, float sz) {
        colliders_.push_back({
            {cx - sx * 0.5f, minY, cz - sz * 0.5f},
            {cx + sx * 0.5f, minY + sy, cz + sz * 0.5f},
        });
    }

    void drawAnimatedDoor(float x, float bottomY, float centerZ, float width, float height, Color3 color,
                          float angleDeg, float handleSideX) const {
        const float hingeZ = centerZ - width * 0.5f;
        glPushMatrix();
        glTranslatef(x, bottomY, hingeZ);
        glRotatef(-angleDeg, 0.0f, 1.0f, 0.0f);
        glTranslatef(0.0f, 0.0f, 0.0f);
        drawBox(0.0f, height * 0.5f, width * 0.5f, 0.10f, height, width, color);
        drawBox(handleSideX, height * 0.48f, width * 0.85f, 0.05f, 0.35f, 0.06f, kDarkCream);
        glPopMatrix();
    }

    float minDistToLeftPaths(float x, float z) const {
        float minD = std::numeric_limits<float>::max();
        for (const auto& seg : leftAnim_.coffeeBotPath) {
            for (int i = 0; i <= 16; ++i) {
                const glm::vec3 pt = evalBezierPoint(seg, static_cast<float>(i) / 16.0f);
                minD = std::min(minD, std::hypot(x - pt.x, z - pt.z));
            }
        }
        for (const auto& seg : leftAnim_.trashBinPath) {
            for (int i = 0; i <= 16; ++i) {
                const glm::vec3 pt = evalBezierPoint(seg, static_cast<float>(i) / 16.0f);
                minD = std::min(minD, std::hypot(x - pt.x, z - pt.z));
            }
        }
        return minD;
    }

    bool isClearForLeftProp(float x, float z, float margin, bool isFlower = false) const {
        if (x > -kRoadHalfW - margin || x < -halfW_ + margin) return false;
        if (z < -halfD_ + margin || z > halfD_ - margin) return false;
        if (x > -39.0f && x < -11.0f && z > 14.5f && z < 45.5f) return false;
        if (x > -16.0f && x < -4.0f && z > 31.0f && z < 38.5f) return false;
        if (z > 28.0f && z < 32.0f) return false;
        if (x > -39.0f && x < -13.5f && z > -45.5f && z < -14.5f) return false;
        if (z > -32.0f && z < -28.0f) return false;
        if (x > -17.0f && x < -8.0f && z > -6.8f && z < 6.5f) return false;
        if (std::hypot(x - kFountainX, z - kFountainZ) < 4.4f + margin) return false;

        const float clearance = isFlower ? 2.6f : 2.1f;
        if (minDistToLeftPaths(x, z) < clearance) return false;
        return true;
    }

    void generateLeftSideProps() {
        leftProps_.clear();
        leftAnim_.initPaths();

        const float cafe1Trees[][3] = {
            {-28.0f, 12.5f, 1.35f},
            {-9.0f, 23.0f, 1.20f},
        };
        for (int i = 0; i < 2; ++i) {
            if (isClearForLeftProp(cafe1Trees[i][0], cafe1Trees[i][1], 1.2f)) {
                leftProps_.push_back({(i % 2 == 0) ? PropKind::PineTree : PropKind::CypressTree, cafe1Trees[i][0],
                                      cafe1Trees[i][1], cafe1Trees[i][2], false});
            }
        }

        const float maxLeftX = -5.2f;
        const float minLeftX = std::min(-38.5f, -halfW_ + 1.5f);
        const float spanZ = std::max(0.0f, halfD_ - 2.5f);

        uint32_t rng = 987654u;
        int placedBenches = 0;
        int placedSets = 0;
        int placedTrees = 0;
        int placedFlowers = 0;

        for (int attempt = 0; attempt < 500; ++attempt) {
            float x = randFloat(rng, minLeftX, maxLeftX);
            float z = randFloat(rng, -spanZ, spanZ);

            if (placedBenches < 7) {
                if (!isClearForLeftProp(x, z, 1.6f, false)) continue;
                bool tooClose = false;
                for (const auto& existing : leftProps_) {
                    float dx = existing.x - x;
                    float dz = existing.z - z;
                    if (dx * dx + dz * dz < 3.4f * 3.4f) {
                        tooClose = true;
                        break;
                    }
                }
                if (tooClose) continue;

                leftProps_.push_back({PropKind::Bench, x, z, 2.2f, (placedBenches % 2 == 0)});
                ++placedBenches;
            } else if (placedSets < 6) {
                if (!isClearForLeftProp(x, z, 1.6f, false)) continue;
                bool tooClose = false;
                for (const auto& existing : leftProps_) {
                    float dx = existing.x - x;
                    float dz = existing.z - z;
                    if (dx * dx + dz * dz < 3.8f * 3.8f) {
                        tooClose = true;
                        break;
                    }
                }
                if (tooClose) continue;

                leftProps_.push_back({PropKind::TableSet, x, z, 1.0f, false});
                ++placedSets;
            } else if (placedTrees < 8) {
                if (!isClearForLeftProp(x, z, 1.6f, false)) continue;
                bool tooClose = false;
                for (const auto& existing : leftProps_) {
                    float dx = existing.x - x;
                    float dz = existing.z - z;
                    float minDist =
                        (existing.kind == PropKind::PineTree || existing.kind == PropKind::CypressTree) ? 5.5f : 3.2f;
                    if (dx * dx + dz * dz < minDist * minDist) {
                        tooClose = true;
                        break;
                    }
                }
                if (tooClose) continue;

                float sc = randFloat(rng, 1.15f, 1.65f);
                leftProps_.push_back(
                    {(placedTrees % 2 == 0) ? PropKind::PineTree : PropKind::CypressTree, x, z, sc, false});
                ++placedTrees;
            } else if (placedFlowers < 14) {
                if (!isClearForLeftProp(x, z, 1.8f, true)) continue;
                bool nearProp = false;
                for (const auto& existing : leftProps_) {
                    float dx = existing.x - x;
                    float dz = existing.z - z;
                    float minD =
                        (existing.kind == PropKind::TableSet || existing.kind == PropKind::Bench) ? 3.4f : 2.5f;
                    if (dx * dx + dz * dz < minD * minD) {
                        nearProp = true;
                        break;
                    }
                }
                if (nearProp) continue;
                leftProps_.push_back({PropKind::Flower, x, z, 1.0f, false});
                ++placedFlowers;
            } else {
                break;
            }
        }
    }

    bool isClearForRightProp(float x, float z, float margin) const {
        if (x < kRoadHalfW + margin || x > halfW_ - margin) return false;
        if (z < -halfD_ + margin || z > halfD_ - margin) return false;
        if (std::abs(x - 18.8f) < 2.8f) return false;
        return true;
    }

    void generateRightSideProps() {
        const float roadRightEdge = kRoadHalfW;
        const float grassBandWidth = halfW_ - roadRightEdge;
        if (grassBandWidth < 7.0f) return;

        const float row1X = roadRightEdge + std::min(4.8f, grassBandWidth * 0.40f);
        const float row2X = roadRightEdge + std::min(10.6f, grassBandWidth * 0.68f);

        const float startZ = halfD_ - 10.0f;
        const float endZ = -halfD_ + 10.0f;
        const float stepZ = 20.0f;

        uint32_t rng = 135791u;
        int idx = 0;
        for (float z = startZ; z >= endZ; z -= stepZ, ++idx) {
            const float jitter1 = randFloat(rng, -0.25f, 0.25f);
            const float yaw1 = randFloat(rng, -14.0f, 14.0f);
            if (isClearForRightProp(row1X + jitter1, z, 1.8f)) {
                RightProp t1;
                t1.x = row1X + jitter1;
                t1.y = kGroundY;
                t1.z = z;
                t1.w = 2.8f;
                t1.h = 1.15f;
                t1.d = 2.0f;
                t1.yawDeg = yaw1;
                t1.hasUmbrella = (idx % 2 == 0);
                rightProps_.push_back(t1);
            }

            const float z2 = z - stepZ * 0.5f;
            const float jitter2 = randFloat(rng, -0.25f, 0.25f);
            const float yaw2 = randFloat(rng, -14.0f, 14.0f);
            if (z2 >= endZ && isClearForRightProp(row2X + jitter2, z2, 1.8f)) {
                RightProp t2;
                t2.x = row2X + jitter2;
                t2.y = kGroundY;
                t2.z = z2;
                t2.w = 2.8f;
                t2.h = 1.15f;
                t2.d = 2.0f;
                t2.yawDeg = yaw2;
                t2.hasUmbrella = (idx % 2 == 1);
                rightProps_.push_back(t2);
            }
        }
    }

    bool isClearForRightTree(float x, float z, float margin) const {
        if (x < kRoadHalfW + margin || x > halfW_ - margin) return false;
        if (z < -halfD_ + margin || z > halfD_ - margin) return false;

        if (std::abs(x - 11.2f) < 2.2f) return false;

        for (float cz : {30.0f, 0.0f, -30.0f}) {
            if (x > 19.0f && x < 37.5f && std::abs(z - cz) < 12.2f) return false;
            if (x > 27.0f && x < 32.6f && std::abs(std::abs(z - cz) - 11.0f) < 4.5f) return false;
        }

        if (x > 13.2f && x < 22.8f && std::abs(z) < 10.5f) return false;

        for (const auto& prop : rightProps_) {
            float dx = prop.x - x;
            float dz = prop.z - z;
            if (dx * dx + dz * dz < 3.6f * 3.6f) return false;
        }
        return true;
    }

    void generateRightSideTrees() {
        rightTrees_.clear();
        const float fixedRightTrees[][4] = {
            {1.0f, 14.5f, 43.0f, 1.30f},
            {0.0f, 15.0f, 15.5f, 1.20f},
            {0.0f, 15.0f, -15.5f, 1.25f},
            {1.0f, 14.5f, -43.0f, 1.35f},
        };
        for (const auto& ft : fixedRightTrees) {
            if (isClearForRightTree(ft[1], ft[2], 1.2f)) {
                rightTrees_.push_back({ft[0] > 0.5f, ft[1], ft[2], ft[3]});
            }
        }

        const float minRightX = 7.5f;
        const float maxRightX = std::max(minRightX, std::min(18.5f, halfW_ - 1.5f));
        const float spanZ = std::max(0.0f, halfD_ - 4.0f);

        uint32_t rng = 551122u;
        int placed = 0;
        for (int attempt = 0; attempt < 180 && placed < 4; ++attempt) {
            float x = randFloat(rng, minRightX, maxRightX);
            float z = randFloat(rng, -spanZ, spanZ);
            if (!isClearForRightTree(x, z, 1.6f)) continue;

            bool tooClose = false;
            for (const auto& existing : rightTrees_) {
                float dx = existing.x - x;
                float dz = existing.z - z;
                if (dx * dx + dz * dz < 6.5f * 6.5f) {
                    tooClose = true;
                    break;
                }
            }
            if (tooClose) continue;

            rightTrees_.push_back({(placed % 2 == 0), x, z, randFloat(rng, 1.10f, 1.50f)});
            ++placed;
        }
    }

    void registerColliders() {
        colliders_.clear();
        addBoxCollider(kFountainX, 0.0f, kFountainZ, 5.20f, 2.30f, 5.20f);
        for (const auto& tree : rightTrees_) {
            addBoxCollider(tree.x, 0.0f, tree.z, 0.90f * tree.scale, 2.2f, 0.90f * tree.scale);
        }
        addBoxCollider(-37.4f, 0.0f, 30.0f, 0.3f, 3.1f, 28.0f);
        addBoxCollider(-30.0f, 0.0f, 43.9f, 15.0f, 3.1f, 0.3f);
        addBoxCollider(-30.0f, 0.0f, 16.1f, 15.0f, 3.1f, 0.3f);
        addBoxCollider(-22.5f, 0.0f, 22.4f, 0.3f, 3.1f, 12.8f);
        addBoxCollider(-22.5f, 0.0f, 37.6f, 0.3f, 3.1f, 12.8f);
        addBoxCollider(-28.6f, 3.05f, 30.0f, 17.8f, 0.18f, 28.0f);

        const float stairZ = 34.8f;
        const float stairStartX = -12.0f;
        const float stairEndX = -19.8f;
        const int steps = 12;
        const float stepRun = (stairStartX - stairEndX) / steps;
        const float stepRise = 3.20f / steps;
        for (int i = 0; i < steps; ++i) {
            float sx = stairStartX - (i + 0.5f) * stepRun;
            float sy = (i + 1) * stepRise;
            addBoxCollider(sx, 0.0f, stairZ, stepRun + 0.12f, sy, 2.5f);
        }

        addBoxCollider(-37.4f, 3.2f, 30.0f, 0.3f, 4.0f, 28.0f);
        addBoxCollider(-30.0f, 3.2f, 43.9f, 15.0f, 4.0f, 0.3f);
        addBoxCollider(-30.0f, 3.2f, 16.1f, 15.0f, 4.0f, 0.3f);
        addBoxCollider(-22.5f, 3.2f, 22.4f, 0.3f, 4.0f, 12.8f);
        addBoxCollider(-22.5f, 3.2f, 37.6f, 0.3f, 4.0f, 12.8f);
        for (float z = 17.2f; z <= 42.8f; z += 2.2f) {
            if (z > 32.5f && z < 37.1f) continue;
            addBoxCollider(-20.1f, 3.20f, z, 0.65f, 0.85f, 1.90f);
        }

        addBoxCollider(-34.2f, 0.0f, 30.0f, 1.4f, 1.1f, 7.0f);
        addBoxCollider(-34.2f, 3.2f, 30.0f, 1.4f, 1.1f, 7.0f);
        for (const auto& t : kCafe1Tables) {
            addBoxCollider(t[0], 0.0f, t[1], 1.30f, 0.85f, 2.35f);
            addBoxCollider(t[0], 3.20f, t[1], 1.30f, 0.85f, 2.35f);
        }

        addBoxCollider(-37.4f, 0.0f, -30.0f, 0.3f, 4.2f, 28.0f);
        addBoxCollider(-30.0f, 0.0f, -43.9f, 15.0f, 4.2f, 0.3f);
        addBoxCollider(-30.0f, 0.0f, -16.1f, 15.0f, 4.2f, 0.3f);
        addBoxCollider(-22.5f, 0.0f, -37.6f, 0.3f, 4.2f, 12.8f);
        addBoxCollider(-22.5f, 0.0f, -22.4f, 0.3f, 4.2f, 12.8f);
        addBoxCollider(-34.2f, 0.0f, -30.0f, 1.4f, 1.1f, 7.5f);
        addBoxCollider(-19.0f, 0.0f, -43.6f, 7.0f, 1.1f, 0.4f);
        addBoxCollider(-19.0f, 0.0f, -16.4f, 7.0f, 1.1f, 0.4f);
        addBoxCollider(-15.7f, 0.0f, -37.5f, 0.4f, 1.1f, 12.2f);
        addBoxCollider(-15.7f, 0.0f, -22.5f, 0.4f, 1.1f, 12.2f);

        for (const auto& t : kCafe2Tables) {
            addBoxCollider(t[0], 0.0f, t[1], 1.30f, 0.85f, 2.35f);
        }
        for (float uz : kCafe2PatioZ) {
            addBoxCollider(-19.0f, 0.0f, uz, 1.30f, 0.85f, 2.35f);
        }

        addBoxCollider(-15.5f, 0.0f, -4.5f, 0.35f, 3.0f, 0.35f);
        addBoxCollider(-15.5f, 0.0f, 4.5f, 0.35f, 3.0f, 0.35f);
        addBoxCollider(-9.5f, 0.0f, -4.5f, 0.35f, 3.0f, 0.35f);
        addBoxCollider(-9.5f, 0.0f, 4.5f, 0.35f, 3.0f, 0.35f);
        addBoxCollider(-14.3f, 0.0f, 0.0f, 0.7f, 0.8f, 3.2f);
        addBoxCollider(-10.7f, 0.0f, 0.0f, 0.7f, 0.8f, 3.2f);
        addBoxCollider(-12.5f, 0.0f, 0.0f, 1.1f, 0.75f, 1.1f);

        for (const auto& p : leftProps_) {
            switch (p.kind) {
                case PropKind::Flower: addBoxCollider(p.x, 0.0f, p.z, 0.80f, 0.85f, 0.80f); break;
                case PropKind::PineTree:
                case PropKind::CypressTree:
                    addBoxCollider(p.x, 0.0f, p.z, 0.90f * p.param, 2.2f, 0.90f * p.param);
                    break;
                case PropKind::Bench:
                    if (p.flag)
                        addBoxCollider(p.x, 0.0f, p.z, 0.70f, 0.85f, p.param);
                    else
                        addBoxCollider(p.x, 0.0f, p.z, p.param, 0.85f, 0.70f);
                    break;
                case PropKind::TableSet: addBoxCollider(p.x, 0.0f, p.z, 1.35f, 0.85f, 2.40f); break;
            }
        }
        for (const auto& prop : rightProps_) {
            AABB box;
            box.min = {prop.x - prop.w * 0.5f, prop.y, prop.z - prop.d * 0.5f};
            box.max = {prop.x + prop.w * 0.5f, prop.y + prop.h, prop.z + prop.d * 0.5f};
            colliders_.push_back(box);
        }

        for (float cz : {30.0f, 0.0f, -30.0f}) {
            addBoxCollider(36.5f, 0.0f, cz, 0.35f, 4.0f, 22.0f);

            for (float sideSign : {-1.0f, 1.0f}) {
                const float sz = cz + sideSign * 11.0f;
                addBoxCollider(25.475f, 0.0f, sz, 5.95f, 4.0f, 0.35f);
                addBoxCollider(33.825f, 0.0f, sz, 5.35f, 4.0f, 0.35f);
            }

            addBoxCollider(22.5f, 0.0f, cz - 6.15f, 0.35f, 4.0f, 9.7f);
            addBoxCollider(22.5f, 0.0f, cz + 6.15f, 0.35f, 4.0f, 9.7f);
            addBoxCollider(33.5f, 0.0f, cz, 1.45f, 1.15f, 7.0f);
            for (float tx : {25.3f, 28.0f}) {
                for (float dz : {-7.5f, -3.5f, 3.5f, 7.5f}) {
                    addBoxCollider(tx, 0.0f, cz + dz, 1.30f, 0.85f, 2.35f);
                }
            }
            if (cz > 20.0f) {
                addBoxCollider(33.5f, 0.0f, cz, 1.55f, 2.20f, 8.2f);
            }
            if (std::abs(cz) < 1.0f) {
                for (float dz : {-7.5f, -4.0f, 4.0f, 7.5f}) {
                    addBoxCollider(21.15f, 0.0f, cz + dz, 1.45f, 1.00f, 1.05f);
                }
                for (float pz : {-9.4f, 9.4f}) {
                    addBoxCollider(17.9f, 0.0f, cz + pz, 0.45f, 3.00f, 0.45f);
                }
                addBoxCollider(15.1f, 0.0f, cz, 2.50f, 0.90f, 2.50f);
                addBoxCollider(15.1f, 0.0f, cz - 2.6f, 1.25f, 0.55f, 0.70f);
                addBoxCollider(15.1f, 0.0f, cz + 2.6f, 1.25f, 0.55f, 0.70f);
            }
            if (cz < -20.0f) {
                addBoxCollider(20.3f, 0.0f, cz - 9.9f, 0.55f, 3.10f, 0.55f);
            }
        }
    }

    void buildOpaqueScene(const PlotInfo& plot) {
        drawGroundAndRoad(plot);
        buildCafe1Opaque();
        buildCafe2Opaque();
        buildCanopyPavilion();
        buildLeftSideEnvironment();

        for (const auto& tree : rightTrees_) {
            if (tree.isPine) {
                drawPineTree(tree.x, tree.z, tree.scale);
            } else {
                drawCypressTree(tree.x, tree.z, tree.scale);
            }
        }

        for (size_t i = 0; i < rightProps_.size(); ++i) {
            const auto& prop = rightProps_[i];
            glPushMatrix();
            glTranslatef(prop.x, prop.y, prop.z);
            glRotatef(prop.yawDeg, 0.0f, 1.0f, 0.0f);

            {
                const Color3 tablePalette[3] = {kDarkCream, kCafe2Wood, kStonePathColor};
                const Color3 seatPalette[3] = {kTimber, kDarkGreen, kCrimson};
                const Color3 backPalette[3] = {kDarkGreen, kTimber, kDarkCream};

                const Color3 topCol = tablePalette[i % 3];
                const Color3 seatCol = seatPalette[(i + 1) % 3];
                const Color3 backCol = backPalette[(i + 2) % 3];

                drawCafeTable(topCol);

                const float chairOffsets[4][3] = {
                    {-1.62f, -0.72f, 90.0f},
                    {-1.62f, 0.72f, 90.0f},
                    {1.62f, -0.72f, -90.0f},
                    {1.62f, 0.72f, -90.0f},
                };
                for (const auto& co : chairOffsets) {
                    glPushMatrix();
                    glTranslatef(co[0], 0.0f, co[1]);
                    glRotatef(co[2], 0.0f, 1.0f, 0.0f);
                    drawCafeChair(seatCol, backCol);
                    glPopMatrix();
                }

                if (prop.hasUmbrella) {
                    const float topY = 2.65f;
                    drawBox(0.0f, (topY + 0.78f) * 0.5f, 0.0f, 0.08f, topY - 0.78f, 0.08f, kTrunkBrown);
                    glPushMatrix();
                    rotateAroundPoint(0.0f, topY, 0.0f, 8.0f, 1.0f, 0.0f, 0.0f);
                    drawBox(0.0f, topY, 0.0f, 3.40f, 0.07f, 3.60f, backCol);
                    glPopMatrix();
                }
            }

            glPopMatrix();
        }
        drawRightCafeBuilding(30.0f, 0.0f, 1, kDarkCream, kTimber, kCrimson, "ROASTED BEANS");
        drawRightCafeBuilding(0.0f, 0.0f, 2, kCafe2Wood, kCanopyDark, kDarkGreen, "CAMPFIRE CAFE");
        drawRightCafeBuilding(-30.0f, 0.0f, 3, kDarkCream, kCanopyDark, kCrimson, "THE COZY CORNER");
    }

    void buildCafe1Opaque() {
        drawParquetFloor(-37.4f, -22.6f, 16.2f, 43.8f, 0.03f);
        drawBox(-37.4f, 1.55f, 30.0f, 0.24f, 3.1f, 28.0f, kDarkCream);
        for (float z : {16.2f, 23.0f, 28.7f, 31.3f, 37.0f, 43.8f}) {
            drawBox(-22.5f, 1.55f, z, 0.25f, 3.1f, 0.25f, kCrimson);
        }
        drawBox(-22.5f, 2.95f, 30.0f, 0.25f, 0.3f, 2.8f, kCrimson);

        drawBox(-34.2f, 0.55f, 30.0f, 1.3f, 1.1f, 7.0f, kCrimson);
        drawBox(-34.2f, 1.12f, 30.0f, 1.45f, 0.08f, 7.2f, kDarkCream);

        for (const auto& t : kCafe1Tables) {
            drawTableAndChairs(t[0], 0.04f, t[1], kDarkCream, kTimber, kCrimson);
        }

        for (float px : {-37.0f, -29.5f, -22.5f}) {
            for (float pz : {16.6f, 43.4f}) {
                drawBox(px, 1.60f, pz, 0.42f, 3.20f, 0.42f, kTimber);
            }
        }

        drawBox(-28.65f, 3.12f, 30.0f, 17.7f, 0.16f, 28.0f, kTimber);
        drawParquetFloor(-37.4f, -22.6f, 16.2f, 43.8f, 3.22f);

        const float stairZ = 34.8f;
        const float stairStartX = -12.0f;
        const float stairEndX = -19.8f;
        const int steps = 12;
        const float stepRun = (stairStartX - stairEndX) / steps;
        const float stepRise = 3.20f / steps;
        for (int i = 0; i < steps; ++i) {
            float sx = stairStartX - (i + 0.5f) * stepRun;
            float sy = (i + 1) * stepRise;
            drawBox(sx, sy - 0.08f, stairZ, stepRun + 0.04f, 0.16f, 2.2f, kTimber);
        }

        drawBox(-37.4f, 5.20f, 30.0f, 0.24f, 4.0f, 28.0f, kDarkCream);
        drawBox(-30.0f, 5.20f, 43.9f, 15.0f, 4.0f, 0.24f, kDarkCream);
        drawBox(-30.0f, 5.20f, 16.1f, 15.0f, 4.0f, 0.24f, kDarkCream);
        for (float z : {16.2f, 28.7f, 31.3f, 43.8f}) {
            drawBox(-22.5f, 5.20f, z, 0.25f, 4.0f, 0.25f, kCrimson);
        }
        drawBox(-22.5f, 6.55f, 30.0f, 0.25f, 1.3f, 2.8f, kCrimson);
        drawBox(-28.65f, 7.35f, 30.0f, 18.4f, 0.35f, 28.8f, kCrimson);

        drawBox(-34.2f, 3.75f, 30.0f, 1.3f, 1.1f, 7.0f, kCrimson);
        drawBox(-34.2f, 4.32f, 30.0f, 1.45f, 0.08f, 7.2f, kDarkCream);

        for (const auto& t : kCafe1Tables) {
            drawTableAndChairs(t[0], 3.24f, t[1], kDarkCream, kDarkCream, kCrimson);
        }

        for (float z = 17.2f; z <= 42.8f; z += 2.2f) {
            if (z > 32.5f && z < 37.1f) continue;
            drawBox(-20.1f, 3.45f, z, 0.55f, 0.45f, 1.8f, kHedgeGreen);
            drawBox(-20.1f, 3.74f, z, 0.20f, 0.14f, 0.20f, {0.95f, 0.35f, 0.42f});
        }
    }

    void buildCafe2Opaque() {
        drawParquetFloor(-37.4f, -15.6f, -43.8f, -16.2f, 0.03f);

        drawBox(-37.4f, 0.70f, -30.0f, 0.24f, 1.4f, 28.0f, kCafe2Wood);
        drawBox(-37.4f, 2.80f, -30.0f, 0.24f, 2.8f, 28.0f, kDarkCream);
        drawBox(-30.0f, 0.70f, -43.9f, 15.0f, 1.4f, 0.24f, kCafe2Wood);
        drawBox(-30.0f, 2.80f, -43.9f, 15.0f, 2.8f, 0.24f, kDarkCream);

        for (float z : {-43.8f, -37.0f, -31.3f, -28.7f, -23.0f, -16.2f}) {
            drawBox(-22.5f, 2.10f, z, 0.24f, 4.2f, 0.24f, kCanopyDark);
        }
        for (float x : {-37.0f, -30.0f, -22.5f}) {
            drawBox(x, 2.10f, -16.2f, 0.24f, 4.2f, 0.24f, kCanopyDark);
        }

        drawBox(-26.5f, 4.30f, -30.0f, 22.5f, 0.26f, 29.0f, kCanopyDark);
        drawBox(-16.0f, 2.15f, -43.5f, 0.30f, 4.3f, 0.30f, kCanopyDark);
        drawBox(-16.0f, 2.15f, -16.5f, 0.30f, 4.3f, 0.30f, kCanopyDark);
        drawBox(-29.0f, 5.05f, -30.0f, 17.0f, 1.25f, 27.6f, kCafe2Wood);
        drawText3x5FacingPlusX("bib", -20.42f, 5.35f, -28.3f, 0.20f, 0.08f, kDarkCream);

        drawBox(-34.2f, 0.55f, -30.0f, 1.35f, 1.1f, 7.5f, kDarkGreen);
        drawBox(-34.2f, 1.13f, -30.0f, 1.50f, 0.08f, 7.7f, kCafe2Wood);
        drawBox(-34.2f, 1.42f, -28.0f, 0.55f, 0.50f, 0.90f, kMetalDark);

        for (const auto& t : kCafe2Tables) {
            drawTableAndChairs(t[0], 0.04f, t[1], kDarkCream, kCafe2Wood, kDarkGreen);
        }

        drawBox(-19.0f, 0.55f, -43.6f, 7.0f, 1.1f, 0.35f, kHedgeGreen);
        drawBox(-19.0f, 0.55f, -16.4f, 7.0f, 1.1f, 0.35f, kHedgeGreen);
        drawBox(-15.7f, 0.55f, -37.5f, 0.35f, 1.1f, 12.2f, kHedgeGreen);
        drawBox(-15.7f, 0.55f, -22.5f, 0.35f, 1.1f, 12.2f, kHedgeGreen);

        for (float uz : kCafe2PatioZ) {
            drawTableAndChairs(-19.0f, 0.04f, uz, kDarkCream, kCafe2Wood, kDarkGreen);
            drawCylinder(-19.0f, 0.78f, uz, 0.05f, 1.9f, 6, kCanopyDark);
            drawCone(-19.0f, 2.50f, uz, 1.65f, 0.55f, 6, kDarkCream);
        }

        drawBox(-14.6f, 1.05f, -26.2f, 0.14f, 2.1f, 1.6f, kCanopyDark);
        drawBox(-14.51f, 1.15f, -26.2f, 0.04f, 1.75f, 1.4f, kDarkGreen);
        drawText3x5FacingPlusX("1.ESPRESSO+CAKE", -14.47f, 1.80f, -25.60f, 0.020f, 0.02f, kDarkCream);
        drawText3x5FacingPlusX("2.LATTE+COOKIE", -14.47f, 1.50f, -25.60f, 0.020f, 0.02f, kDarkCream);
        drawText3x5FacingPlusX("3.MOCHA+MUFFIN", -14.47f, 1.20f, -25.60f, 0.020f, 0.02f, kDarkCream);
        drawText3x5FacingPlusX("4.TEA+TART", -14.47f, 0.90f, -25.60f, 0.020f, 0.02f, kDarkCream);
    }

    void buildCanopyPavilion() {
        drawBox(-12.5f, 0.03f, 0.0f, 7.0f, 0.06f, 10.2f, kStonePathColor);

        for (float px : {-15.5f, -9.5f}) {
            for (float pz : {-4.5f, 4.5f}) {
                drawBox(px, 1.50f, pz, 0.28f, 3.0f, 0.28f, kTimber);
            }
        }

        drawBox(-12.5f, 3.02f, 0.0f, 6.8f, 0.14f, 9.8f, kTimber);
        for (float bz = -4.2f; bz <= 4.2f; bz += 1.4f) {
            drawBox(-12.5f, 3.12f, bz, 7.2f, 0.10f, 0.16f, kCafe2Wood);
        }
        drawBox(-12.5f, 3.22f, 0.0f, 7.0f, 0.10f, 9.6f, kDarkCream);

        drawBench(-14.3f, 0.06f, 0.0f, 3.2f, true, false);
        drawBench(-10.7f, 0.06f, 0.0f, 3.2f, true, true);
        drawCylinder(-12.5f, 0.06f, 0.0f, 0.07f, 0.72f, 6, kTimber);
        drawBox(-12.5f, 0.78f, 0.0f, 1.05f, 0.06f, 1.05f, kDarkCream);
    }

    void buildLeftSideEnvironment() {
        uint32_t flowerRng = 424242u;
        for (const auto& p : leftProps_) {
            switch (p.kind) {
                case PropKind::PineTree: drawPineTree(p.x, p.z, p.param); break;
                case PropKind::CypressTree: drawCypressTree(p.x, p.z, p.param); break;
                case PropKind::Bench: drawBench(p.x, kGroundY, p.z, p.param, p.flag); break;
                case PropKind::TableSet: drawTableAndChairs(p.x, kGroundY, p.z, kDarkCream, kTimber, kDarkGreen); break;
                case PropKind::Flower: drawFlowerCluster(p.x, p.z, flowerRng); break;
            }
        }
    }

    void buildGlassScene() {
        drawGlassBox(-22.5f, 1.55f, 22.4f, 0.08f, 2.8f, 12.2f);
        drawGlassBox(-22.5f, 1.55f, 37.6f, 0.08f, 2.8f, 12.2f);
        drawGlassBox(-30.0f, 1.55f, 43.8f, 14.6f, 2.8f, 0.08f);
        drawGlassBox(-30.0f, 1.55f, 16.2f, 14.6f, 2.8f, 0.08f);

        drawGlassBox(-22.5f, 5.15f, 22.4f, 0.08f, 3.6f, 12.2f);
        drawGlassBox(-22.5f, 5.15f, 37.6f, 0.08f, 3.6f, 12.2f);

        drawGlassBox(-22.5f, 2.10f, -37.6f, 0.08f, 3.9f, 12.2f);
        drawGlassBox(-22.5f, 2.10f, -22.4f, 0.08f, 3.9f, 12.2f);
        drawGlassBox(-30.0f, 2.10f, -16.2f, 14.6f, 3.9f, 0.08f);

        for (float cz : {30.0f, 0.0f, -30.0f}) {
            drawGlassBox(22.5f, 1.90f, cz - 6.1f, 0.08f, 2.0f, 9.0f);
            drawGlassBox(22.5f, 1.90f, cz + 6.1f, 0.08f, 2.0f, 9.0f);
        }
    }
};

}  // namespace team10

CITYLAB_REGISTER_ZONE(team10::MyZone);
