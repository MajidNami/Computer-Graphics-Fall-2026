#include "Towers.h"

#include <array>
#include <cmath>

#include "Plaza.h"
#include "Surfaces.h"

namespace team07 {
namespace {

using V = glm::vec3;
enum SouthList { Lobby, OfficeOutside, OfficeInside, Canopy, Facade };
static_assert(Facade + 4 == kSouthLists);
constexpr float kHalf = kTowerHalfWidth;
constexpr float kWall = 0.19f;
constexpr float kInner = kHalf - kWall;
constexpr float kEntryHalf = 1.58f;
constexpr float kLobbyTop = 3.34f;
constexpr int kLevels = 7;
constexpr int kSkinStories = 10;
constexpr int kBays = 18;
constexpr float kSkinWidth = 2.0f * kHalf - 0.72f;

constexpr glm::vec3 kAluminum{0.77f, 0.78f, 0.76f};
constexpr glm::vec3 kLightMetal{0.90f, 0.88f, 0.81f};
constexpr glm::vec3 kGraphite{0.19f, 0.236f, 0.255f};
constexpr glm::vec3 kStone{0.54f, 0.52f, 0.47f};
constexpr glm::vec3 kDarkStone{0.29f, 0.31f, 0.29f};
constexpr glm::vec3 kOak{0.42f, 0.30f, 0.22f};

constexpr float kStairFront = 2.28f;
constexpr float kTread = 0.36f;
constexpr int kSteps = 8;
constexpr float kStairTurn = kStairFront - kSteps * kTread;
constexpr float kHalfRise = kLevelRise / 2.0f;
constexpr float kWestFlight = -5.68f;
constexpr float kEastFlight = -3.69f;
constexpr float kFlightWidth = 1.64f;
constexpr float kHoleLeft = -6.61f;
constexpr float kHoleRight = -2.71f;
constexpr float kHoleBack = -2.68f;
constexpr float kDeck = 0.19f;

constexpr float kJambWidth = kHalf - kEntryHalf;
constexpr float kJambX = (kHalf + kEntryHalf) / 2.0f;
constexpr std::array<Block, 5> kLobbyWalls{{
    {{-kHalf + kWall / 2.0f, kLobbyTop / 2.0f, 0.0f}, {kWall, kLobbyTop, 2.0f * kHalf}},
    {{kHalf - kWall / 2.0f, kLobbyTop / 2.0f, 0.0f}, {kWall, kLobbyTop, 2.0f * kHalf}},
    {{0.0f, kLobbyTop / 2.0f, -kHalf + kWall / 2.0f}, {2.0f * kHalf, kLobbyTop, kWall}},
    {{-kJambX, kLobbyTop / 2.0f, kHalf - kWall / 2.0f}, {kJambWidth, kLobbyTop, kWall}},
    {{kJambX, kLobbyTop / 2.0f, kHalf - kWall / 2.0f}, {kJambWidth, kLobbyTop, kWall}},
}};

Block slab(float left, float right, float back, float front, float y) {
    return {{(left + right) / 2.0f, y - kDeck / 2.0f, (back + front) / 2.0f}, {right - left, kDeck, front - back}};
}

std::array<Block, 4> floorDeck(float y) {
    // The upper facade is a single surface at the outside edge of the lobby walls.
    constexpr float edge = kHalf - 0.001f;
    return {{
        slab(-edge, edge, kStairFront - 0.045f, edge, y),
        slab(-edge, edge, -edge, kHoleBack, y),
        slab(-edge, kHoleLeft, kHoleBack, kStairFront - 0.045f, y),
        slab(kHoleRight, edge, kHoleBack, kStairFront - 0.045f, y),
    }};
}

Block stairStep(float floor, bool returning, int index) {
    const float y = floor + (returning ? kHalfRise : 0.0f);
    const float height = kHalfRise * (index + 1) / kSteps;
    const float travel = (index + 0.5f) * kTread;
    constexpr float thickness = 0.13f;
    return {{returning ? kEastFlight : kWestFlight, y + height - thickness / 2.0f,
             returning ? kStairTurn + travel : kStairFront - travel},
            {kFlightWidth, thickness, kTread}};
}

Block turnDeck(float y) {
    return slab(kHoleLeft, kHoleRight, kHoleBack + 0.08f, kStairTurn + 0.045f, y + kHalfRise);
}

std::array<Block, 3> deckGuards(float y) {
    constexpr float railHeight = 0.95f;
    return {{
        {{kHoleRight, y + railHeight / 2.0f, (kHoleBack + kStairFront) / 2.0f},
         {0.083f, railHeight, kStairFront - kHoleBack}},
        {{kHoleLeft, y + railHeight / 2.0f, (kHoleBack + kStairFront) / 2.0f},
         {0.083f, railHeight, kStairFront - kHoleBack}},
        {{(kHoleLeft + kHoleRight) / 2.0f, y + railHeight / 2.0f, kHoleBack},
         {kHoleRight - kHoleLeft, railHeight, 0.083f}},
    }};
}

// The full-height office wall encloses the east edge of this landing.
template <class Visit>
void visitGuards(int level, bool north, Visit visit) {
    const auto guards = deckGuards(level * kLevelRise);
    for (size_t i = !north && level == kScrantonLevel ? 1 : 0; i < guards.size(); ++i) {
        visit(guards[i]);
    }
}

void drawGuard(const Block& rail) {
    for (float d : {-0.30f, 0.41f}) {
        drawBlock({{rail.center.x, rail.center.y + d * rail.size.y, rail.center.z}, {rail.size.x, 0.059f, rail.size.z}},
                  kGraphite);
    }
    const bool alongX = rail.size.x > rail.size.z;
    for (float along : {-0.43f, 0.0f, 0.43f}) {
        drawBlock({{rail.center.x + (alongX ? along * rail.size.x : 0.0f), rail.center.y,
                    rail.center.z + (alongX ? 0.0f : along * rail.size.z)},
                   {0.047f, rail.size.y, 0.047f}},
                  kGraphite);
    }
}

void drawStairs(float y) {
    for (bool returning : {false, true}) {
        for (int index = 0; index < kSteps; ++index) {
            const Block step = stairStep(y, returning, index);
            drawBlock(step, kDarkStone);
            drawPaving({step.center.x, step.center.y + step.size.y / 2.0f + 0.007f,
                        step.center.z + (returning ? -0.147f : 0.147f)},
                       {kFlightWidth - 0.15f, 0.041f}, kLightMetal);
        }
    }
    drawBlock(turnDeck(y), kDarkStone);
    for (float x : {-6.46f, -2.89f}) {
        const bool east = x > -4.0f;
        const ModelMatrix rail;
        glTranslatef(x, y + (east ? 1.5f : 0.5f) * kHalfRise, (kStairFront + kStairTurn) / 2.0f);
        const float run = kStairFront - kStairTurn;
        glRotatef((east ? -1.0f : 1.0f) * glm::degrees(std::atan2(kHalfRise, run)), 1.0f, 0.0f, 0.0f);
        drawBlock({{0.0f, -0.14f, 0.0f}, {0.13f, 0.19f, std::hypot(kHalfRise, run)}}, kGraphite);
        glTranslatef(0.0f, 1.03f, 0.0f);
        drawBlock({{0.0f, 0.0f, 0.0f}, {0.069f, 0.047f, std::hypot(kHalfRise, run)}}, kAluminum);
    }
}

constexpr Block kReception{{2.80f, 0.54f, 3.30f}, {2.93f, 1.08f, 0.88f}};

void drawLobby(const Finishes& finishes) {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_TEXTURE_BIT);
    glDisable(GL_LIGHTING);
    surface::horizontal(finishes.marble, 0, .036f, 0, 15.6f, 15.6f, {.63f, .61f, .54f}, 3);
    drawBlock(kReception, kOak);
    drawBlock({{kReception.center.x, 1.08f, kReception.center.z}, {3.07f, 0.09f, 0.99f}}, kGraphite);
    drawBlock({{4.8f, 0.70f, -6.54f}, {4.24f, 0.84f, 0.45f}}, kOak);
    drawBlock({{4.8f, 1.16f, -6.54f}, {4.30f, 0.08f, 0.50f}}, kAluminum);
    for (float x : {-1.22f, 5.06f}) {
        drawBlock({{x, kLobbyTop - 0.19f, 3.58f}, {0.18f, 0.106f, 5.60f}}, kGraphite);
        drawBlock({{x, kLobbyTop - 0.247f, 3.58f}, {0.11f, 0.020f, 5.14f}}, kLightMetal);
    }
    for (float x : {-6.8f, -2.4f, 2.4f, 6.8f}) {
        surface::block({x, 1.55f, -7.52f}, {.068f, 3.1f, .05f}, kAmber);
        surface::block({x, 1.55f, -7.47f}, {.03f, 3.08f, .065f}, kLightMetal);
    }
    for (float x : {-1.22f, 5.06f}) {
        surface::pool({x, .055f, 3.58f}, 1.25f, 4.1f, kAmber, .33f);
        for (int i = 0; i < 7; ++i)
            surface::block({x, 2.98f, .98f + i * .86f}, {.055f, .14f, .055f}, kLightMetal);
    }
    for (float x : {-7.7f, 7.7f}) {
        surface::block({x, 1.55f, 0}, {.14f, 3.1f, 15.6f}, kStone, finishes.panels);
        surface::block({x, 2.74f, 0}, {.17f, .04f, 15.6f}, kAmber);
    }
    for (float x : {-1.38f, 1.38f}) surface::horizontal(0, x, .045f, .3f, .042f, 14.9f, kAmber, 1);
    surface::block({0, 1.57f, -7.68f}, {15.58f, 3.13f, .19f}, kOak, finishes.wood);
    drawSign(finishes.south, 0, {0, 1.68f, -7.57f}, 4.92f);
    drawSign(finishes.south, 29, {-4.72f, 1.72f, -7.57f}, 2.25f);
    drawSign(finishes.south, 15, {4.8f, 2.04f, -7.57f}, 2.38f);
    drawSign(finishes.south, 1, {2.8f, .62f, 3.75f}, 1.79f);
    glPopAttrib();
}

void drawInterior(const Tower& tower, const glm::vec3& eye, const Finishes& finishes, const citylab::Frame& frame) {
    // The lobby and first floor have open sightlines from the plaza.
    // Inside, keep the current floor and the levels at both stair landings.
    const bool indoors = std::fabs(eye.x) < kHalf && std::fabs(eye.z) < kHalf;
    if (!indoors && glm::length(eye) > 32) {
        drawBlock(slab(-kInner, kInner, -kInner, kInner, kLobbyTop), kStone);
        return;
    }
    const int eyeLevel = indoors ? static_cast<int>(eye.y / kLevelRise) : kScrantonLevel;
    drawBlock(slab(-kInner, kInner, -kInner, kInner, 0.0f), kStone);
    for (int level = 0; level < kLevels; ++level) {
        const float y = level * kLevelRise;
        if (level > 0) {
            for (const Block& part : floorDeck(y)) drawBlock(part, kStone);
        }
        if (std::abs(eyeLevel - level) > 1 || (!indoors && level > kScrantonLevel)) continue;
        if (level > 0) {
            visitGuards(level, tower.north, drawGuard);
        }
        if (level + 1 < kLevels) {
            glPushAttrib(GL_LIGHTING_BIT);
            if (!tower.north) material(satin, V{.095f, .079f, .057f});
            drawStairs(y);
            glPopAttrib();
        }
        const ModelMatrix furniture;
        glTranslatef(0.0f, y, 0.0f);
        if (tower.north) {
            // Leave all floor space available for future fit-outs.
            glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_TEXTURE_BIT);
            glDisable(GL_LIGHTING);
            for (float x : {-.85f, 4.7f}) {
                for (float z : {-4.f, 4.f}) {
                    drawBlock({{x, kLevelRise - kDeck - .035f, z}, {3.15f, .065f, .45f}}, kGraphite);
                    drawPaving({x, kLevelRise - kDeck - .072f, z}, {3.04f, .36f}, kLightMetal);
                }
            }
            glPopAttrib();
        } else if (themed(level)) {
            // Only the open stairwell can reveal a neighbouring interior.
            if (indoors && (level == eyeLevel || (eye.x < -2.1f && std::fabs(eye.y - y - 1.6f) < 3.5f)))
                drawLevel(finishes, level, frame.time, eye - glm::vec3{0, y, 0}, tower.actions);
        } else if (level == kScrantonLevel) {
            if (indoors && eyeLevel > 1 && eye.x >= -2.1f) continue;
            const bool close = indoors && eye.y > y && eye.y < y + 2.73f;
            if (tower.lists) glCallList(tower.lists + (close ? OfficeInside : OfficeOutside));
            else drawScrantonOffice(finishes, close);
            if (close) drawOfficeActions(finishes, tower.actions, frame.timeOfDay);
        } else if (indoors && eyeLevel == kScrantonLevel && eye.x > -2.6f) {
            // The office floor and stair enclosure hide the ground-floor lobby.
            continue;
        } else if (tower.lists) {
            glCallList(tower.lists + Lobby);
        } else {
            drawLobby(finishes);
        }
    }
    drawBlock(slab(-kInner, kInner, -kInner, kInner, kLevels * kLevelRise), kStone);
}

void businessPark(const Finishes& f) {
    using namespace surface;
    for (float side : {-1.f, 1.f}) {
        const float x = side * 4.8f;
        quad(f.concrete, {x - 3.12f, .02f, .01f}, {6.24f, 0, 0}, {0, 3.30f, 0},
             V{.67f, .68f, .65f}, V{1.f}, 3, 1.6f);
        block({x, 1.56f, .069f}, {3.38f, 1.77f, .099f}, kGraphite);
        for (float dx : {-2.66f, 2.66f}) {
            block({x + dx, 1.52f, .044f}, {.79f, 2.34f, .072f}, kGraphite);
            for (float y : {.42f, 1.54f})
                quad(0, {x + dx - .34f, y, .089f}, {.68f, 0, 0}, {0, 1.08f, 0},
                     {.065f, .13f, .16f}, {.37f, .55f, .63f});
        }
        for (float y : {.22f, 2.88f, 3.19f})
            block({x, y, .05f}, {6.22f, .059f, .105f}, kDarkStone);
    }
    // Raised metal address over the public entrance.
    block({0, 2.904f, 1.08f}, {2.68f, .594f, .22f}, kGraphite);
    const auto stroke = [](float x, float y, float length, float angle) {
        const ModelMatrix letter;
        glTranslatef(x, 2.90f + y, 1.23f);
        glRotatef(angle, 0, 0, 1);
        block({}, {length, .055f, .078f}, kLightMetal);
    };
    stroke(-.67f, 0, .39f, 90);
    stroke(-.71f, .161f, .124f, 32);
    stroke(-.24f, .18f, .28f, 0);
    stroke(-.226f, -.008f, .413f, 63);
    for (float x : {.22f, .68f}) {
        for (float y : {-.18f, 0.f, .18f}) stroke(x, y, .28f, 0);
        const float dx = x < .4f ? .114f : -.114f;
        stroke(x + dx, .09f, .18f, 90);
        stroke(x - dx, -.09f, .18f, 90);
    }
}

void drawEntrance() {
    constexpr float head = 2.66f;
    for (float x : {-kEntryHalf, kEntryHalf}) {
        drawBlock({{x, head / 2.0f, kHalf + 0.06f}, {0.21f, head, 0.27f}}, kLightMetal);
    }
    drawBlock({{0.0f, head + 0.14f, kHalf - 0.08f}, {2.0f * kEntryHalf, 0.28f, 0.24f}}, kGraphite);
    drawBlock({{0.0f, head + 0.16f, kHalf + 0.43f}, {4.43f, 0.16f, 1.17f}}, kAluminum);
    drawPaving({0.0f, 0.058f, kHalf + 0.09f}, {3.16f, 1.20f}, kStone);
}

// Coordinates on one tower face, with positive depth towards the plaza or street.
void faceQuad(float left, float right, float bottom, float top, float depth) {
    glVertex3f(left, bottom, depth);
    glVertex3f(right, bottom, depth);
    glVertex3f(right, top, depth);
    glVertex3f(left, top, depth);
}

void drawFirstFloorFacade(float top, int side) {
    constexpr glm::vec3 concrete{0.68f, 0.67f, 0.63f};
    constexpr glm::vec3 sash{0.19f, 0.22f, 0.23f};
    // The east accounting window ends before the entrance corridor.
    const std::array<float, 4> centers{side == 1 ? -5.28f : -5.90f, -1.97f, 1.97f, 5.90f};
    constexpr float halfWindow = 1.29f;
    constexpr float sill = kLobbyTop + 0.84f;
    constexpr float lintel = kLobbyTop + 2.24f;

    glNormal3f(0.0f, 0.0f, 1.0f);
    glBegin(GL_QUADS);
    glColor3fv(&concrete.x);
    faceQuad(-kHalf, kHalf, kLobbyTop, sill, 0.0f);
    faceQuad(-kHalf, kHalf, lintel, top, 0.0f);
    float last = -kHalf;
    for (float x : centers) {
        const float left = x - halfWindow;
        const float right = x + halfWindow;
        glColor3fv(&concrete.x);
        faceQuad(last, left, sill, lintel, 0.0f);
        glColor3fv(&sash.x);
        // Join each recessed window frame to the wall on all four edges.
        for (float edge : {left, right}) {
            const float inside = edge == left ? 0.f : -.045f;
            glNormal3f(edge == left ? 1.f : -1.f, 0, 0);
            glVertex3f(edge, sill, inside);
            glVertex3f(edge, sill, -.045f - inside);
            glVertex3f(edge, lintel, -.045f - inside);
            glVertex3f(edge, lintel, inside);
        }
        for (float edge : {sill, lintel}) {
            const float inside = edge == sill ? 0.f : -.045f;
            glNormal3f(0, edge == sill ? 1.f : -1.f, 0);
            glVertex3f(left, edge, inside);
            glVertex3f(right, edge, inside);
            glVertex3f(right, edge, -.045f - inside);
            glVertex3f(left, edge, -.045f - inside);
        }
        glNormal3f(0, 0, 1);
        faceQuad(left, left + 0.08f, sill, lintel, -0.02f);
        faceQuad(right - 0.08f, right, sill, lintel, -0.02f);
        faceQuad(left + 0.08f, right - 0.08f, sill, sill + 0.08f, -0.02f);
        faceQuad(left + 0.08f, right - 0.08f, lintel - 0.08f, lintel, -0.02f);
        faceQuad(x - 0.041f, x + 0.041f, sill, lintel, -0.03f);
        faceQuad(left, right, lintel - 0.56f, lintel - 0.52f, -0.03f);
        last = right;
    }
    glColor3fv(&concrete.x);
    faceQuad(last, kHalf, sill, lintel, 0.0f);
    glColor3fv(&kDarkStone.x);
    faceQuad(-kHalf, kHalf, kLobbyTop - 0.06f, kLobbyTop + 0.04f, 0.035f);
    faceQuad(-kHalf, kHalf, top - 0.09f, top, 0.035f);
    for (float seam : {-3.94f, 0.0f, 3.94f}) {
        faceQuad(seam - 0.012f, seam + 0.012f, kLobbyTop, top, 0.007f);
    }
    glEnd();

    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glColor4f(0.52f, 0.64f, 0.68f, 0.21f);
    glBegin(GL_QUADS);
    for (float x : centers) faceQuad(x - halfWindow, x + halfWindow, sill, lintel, -0.045f);
    glEnd();
    glPopAttrib();
}

void drawTowerFace(float roof, int side, float eyeDepth, bool close, float night, bool north) {
    const float height = roof - kLobbyTop;
    const float story = height / kSkinStories;
    const float pitch = kSkinWidth / kBays;
    const ModelMatrix face;
    glRotatef(90.0f * side, 0.0f, 1.0f, 0.0f);
    glTranslatef(0.0f, 0.0f, kHalf);

    constexpr int firstSkinStory = 1;
    const float skinBase = kLobbyTop + firstSkinStory * story;
    if (close) drawFirstFloorFacade(skinBase, side);
    else {
        glBegin(GL_QUADS);
        glNormal3f(0, 0, 1);
        glColor3fv(&kStone.x);
        faceQuad(-kHalf, kHalf, kLobbyTop, skinBase, 0);
        glColor3fv(&kGraphite.x);
        for (float x : {-5.9f, -1.97f, 1.97f, 5.9f}) faceQuad(x - 1.29f, x + 1.29f, 4.18f, 5.58f, .024f);
        glEnd();
    }
    glBegin(GL_QUADS);
    glNormal3f(0.0f, 0.0f, 1.0f);
    glColor3fv(&kGraphite.x);
    faceQuad(-kHalf, kHalf, skinBase, roof, 0.0f);
    glEnd();

    for (const float x : {-kHalf + 0.19f, kHalf - 0.19f}) {
        drawBlock({{x, roof / 2.0f, -0.075f}, {0.37f, roof, 0.22f}}, kLightMetal);
    }

    // Window panels and ribs lie on the outside of the opaque skin.
    if (eyeDepth < kHalf - 0.10f) return;
    const V light = north ? V{.56f, .85f, 1} : V{1, .71f, .34f};
    glPushAttrib(GL_LIGHTING_BIT | GL_CURRENT_BIT);
    for (int floor = firstSkinStory; floor < kSkinStories; ++floor) {
        const ModelMatrix facadeStory;
        glTranslatef(0, kLobbyTop + floor * story, 0);
        for (int lit = 0; lit <= 1; ++lit) {
            material(satin, light * (lit * night * (.59f + .094f * (floor % 4))));
            glBegin(GL_QUADS);
            glNormal3f(0, 0, 1);
            for (int bay = 0; bay < kBays; ++bay) {
                const int group = bay / 2;
                const int row = floor + (north ? 0 : 13) + 23 * side;
                const bool occupied = (row * row * 3 + group * 13 + group * group * 5 + row * group) % 31 < 12;
                if (occupied != bool(lit)) continue;
                const float left = -kSkinWidth / 2 + bay * pitch + .086f;
                const float hue = .13f + .012f * ((floor * 3 + side + bay * 5) % 6);
                const float right = left + pitch - .172f;
                glColor3f(hue * .57f, hue + .04f, hue + .11f);
                glVertex3f(left, .27f, .016f);
                glVertex3f(right, .27f, .016f);
                glColor3f(hue + .08f, hue + .23f, hue + .29f);
                glVertex3f(right, story - .16f, .016f);
                glVertex3f(left, story - .16f, .016f);
            }
            glEnd();
        }
    }
    material(satin, night * light);
    drawBlock({{0, roof - .23f, .10f}, {15.68f, .15f, .09f}}, light);
    glPopAttrib();

    for (int i = 0; i <= kBays; ++i) {
        const float x = -kSkinWidth / 2.0f + i * pitch;
        const float bottom = skinBase;
        constexpr float ribHalf = 0.0675f;
        constexpr float ribBack = -0.009f;
        constexpr float ribTip = 0.083f;
        glColor3fv(&kAluminum.x);
        glBegin(GL_QUADS);
        glNormal3f(0.0f, 0.0f, 1.0f);
        glVertex3f(x - ribHalf, bottom, ribTip);
        glVertex3f(x + ribHalf, bottom, ribTip);
        glVertex3f(x + ribHalf, roof, ribTip);
        glVertex3f(x - ribHalf, roof, ribTip);
        if (!close) {
            glEnd();
            continue;
        }
        for (float outward : {-1.0f, 1.0f}) {
            const float edge = x + outward * ribHalf;
            const float first = outward > 0.0f ? ribTip : ribBack;
            const float last = outward > 0.0f ? ribBack : ribTip;
            glNormal3f(outward, 0.0f, 0.0f);
            glVertex3f(edge, bottom, first);
            glVertex3f(edge, bottom, last);
            glVertex3f(edge, roof, last);
            glVertex3f(edge, roof, first);
        }
        glEnd();
    }
}

void drawRoof(float roof, bool north) {
    drawBlock({{0.0f, roof - 0.08f, 0.0f}, {2.0f * kHalf + 0.14f, 0.22f, 2.0f * kHalf + 0.14f}}, kAluminum);
    drawBlock({{0.0f, roof + 0.32f, 0.0f}, {5.4f, 0.63f, 4.7f}}, kGraphite);
    drawBlock({{0.0f, roof + 0.69f, 0.0f}, {3.3f, 0.22f, 2.9f}}, kAluminum);
    if (north) {
        drawBlock({{0.0f, roof + 2.22f, 0.0f}, {0.25f, 3.02f, 0.25f}}, kLightMetal);
        drawBlock({{0.0f, roof + 3.83f, 0.0f}, {0.094f, 0.43f, 0.094f}}, kAluminum);
        for (float y : {1.43f, 2.26f, 3.18f}) {
            drawBlock({{0.0f, roof + y, 0.0f}, {1.25f, 0.057f, 0.077f}}, kLightMetal);
            drawBlock({{0.0f, roof + y, 0.0f}, {0.077f, 0.057f, 1.25f}}, kLightMetal);
        }
    }
}

void shades(float angle, const Views& views, bool close) {
    for (float x : {-5.9f, -1.97f, 1.97f, 5.9f}) {
        const ModelMatrix shade;
        glTranslatef(x, 4.95f, kHalf + .16f);
        if (!views.swapped) glTranslatef(0, .65f, 0);  // T(p), hinge above the window
        glRotatef(-angle, 1, 0, 0);                   // R
        if (views.swapped) glTranslatef(0, .65f, 0);
        glTranslatef(0, -.65f, 0);                    // T(-p)
        // The edges of the slats are subpixel from the street.
        if (!close) {
            glBegin(GL_QUADS);
            glNormal3f(0, 0, 1);
            glColor3fv(&kLightMetal.x);
            for (int i = 0; i < 5; ++i) {
                const float y = -.52f + i * .26f;
                faceQuad(-1.395f, 1.395f, y - .095f, y + .095f, .0275f);
            }
            glColor3fv(&kGraphite.x);
            for (float x : {-1.36f, 1.36f}) faceQuad(x - .032f, x + .032f, -.65f, .65f, .041f);
            glEnd();
            continue;
        }
        for (int i = 0; i < 5; ++i)
            drawBlock({{0, -.52f + i * .26f, 0}, {2.79f, .19f, .055f}}, kLightMetal);
        for (float side : {-1.f, 1.f})
            drawBlock({{1.36f * side, 0, 0}, {.064f, 1.3f, .082f}}, kGraphite);
    }
}

void maintenanceLift(float height, float roof, float night) {
    const ModelMatrix carriage;
    glTranslatef(-5.1f, height, kHalf + .84f);
    const float cable = roof + .28f - height;
    glPushAttrib(GL_LIGHTING_BIT | GL_CURRENT_BIT);
    material(polished);
    for (float x : {-1.43f, 1.43f}) {
        drawBlock({{x, cable / 2, 0}, {.033f, cable, .033f}}, kGraphite);
        drawBlock({{x, cable, -.76f}, {.14f, .14f, 1.73f}}, kLightMetal);
        drawBlock({{x, cable - .18f, -1.43f}, {.19f, .3f, .19f}}, kGraphite);
        drawBlock({{x, .56f, 0}, {.11f, 1.17f, 1.01f}}, kGraphite);
    }
    drawBlock({{0, 0, 0}, {3.2f, .18f, 1.14f}}, kGraphite);
    for (float z : {-.49f, .49f})
        for (float y : {.52f, 1.06f}) drawBlock({{0, y, z}, {3.02f, .073f, .062f}}, kLightMetal);
    material(satin, kAmber * (.55f * night));
    drawBlock({{0, .26f, .54f}, {3.2f, .43f, .12f}}, kAmber);
    glPopAttrib();
}
}  // namespace

void compileSouthLists(GLuint lists, const Finishes& finishes) {
    glNewList(lists + Lobby, GL_COMPILE);
    drawLobby(finishes);
    glEndList();
    for (bool close : {false, true}) {
        glNewList(lists + (close ? OfficeInside : OfficeOutside), GL_COMPILE);
        drawScrantonOffice(finishes, close);
        glEndList();
    }
    glNewList(lists + Canopy, GL_COMPILE);
    drawCanopy(finishes, {}, 0);
    glEndList();
    for (int side = 0; side < 4; ++side) {
        glNewList(lists + Facade + side, GL_COMPILE);
        drawTowerFace(roofHeight(false), side, kHalf, false, 0, false);
        glEndList();
    }
}

void drawTower(const Tower& tower, const citylab::Frame& frame, const Finishes& finishes, const Motion& m,
               const Views& views, float night) {
    const ModelMatrix towerFrame;
    glTranslatef(tower.position.x, tower.position.y, tower.position.z);
    const float roof = roofHeight(tower.north);
    const V eye = frame.cameraPosition - tower.position;
    const bool outside = std::max(std::abs(eye.x), std::abs(eye.z)) > kHalf;
    const bool close = glm::length(eye) <= 32;
    constexpr V lobbyFinish{.60f, .59f, .56f};
    for (const Block& wall : kLobbyWalls) drawBlock(wall, lobbyFinish);
    drawEntrance();
    drawInterior(tower, eye, finishes, frame);
    if (!tower.north) tower.actions.prompt(finishes, eye);
    const std::array<float, 4> eyeDepth{eye.z, eye.x, -eye.z, -eye.x};
    for (int side = 0; side < 4; ++side) {
        if (outside && !close && eyeDepth[side] < kHalf - .1f) continue;
        if (tower.lists && outside && !close && night == 0) glCallList(tower.lists + Facade + side);
        else drawTowerFace(roof, side, eyeDepth[side], close, night, tower.north);
    }
    if (outside || (eye.z > kHalf - 2 && (tower.north || eye.y < 2 * kLevelRise))) {
        const ModelMatrix entrance;
        glTranslatef(0, 0, kHalf);
        if (tower.lists && night == 0 && !views.normals && !views.markers && !views.flat)
            glCallList(tower.lists + Canopy);
        else
            drawCanopy(finishes, views, night);
        drawBlock({{0, 4.33f, 3.55f}, {4.22f, 1.01f, .12f}}, kGraphite);
        drawName(finishes, tower.north ? 0 : 1, {0, 4.33f, 3.617f}, 4.16f);
        if (!tower.north) {
            glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_TEXTURE_BIT);
            glDisable(GL_LIGHTING);
            if (close && eye.z > kHalf) businessPark(finishes);
            drawSign(finishes.south, 28, {-4.8f, 1.56f, .126f}, 3.27f);
            drawSign(finishes.south, 0, {4.8f, 1.56f, .126f}, 3.27f);
            glPopAttrib();
        }
        glPushAttrib(GL_LIGHTING_BIT | GL_CURRENT_BIT);
        material(satin, (tower.north ? kAqua : kAmber) * night);
        drawBlock({{0, 2.7f, .98f}, {4.38f, .16f, .16f}}, kLightMetal);
        for (float x : {-1.56f, 1.56f}) drawBlock({{x, 1.34f, .21f}, {.096f, 2.67f, .06f}}, kLightMetal);
        glPopAttrib();
    }
    if (!tower.north && (outside || eye.y < 2 * kLevelRise)) {
        shades(m.shutter, views, close);
        maintenanceLift(m.lift, roof, night);
    }
    drawRoof(roof, tower.north);
    if (tower.north) {
        glPushAttrib(GL_LIGHTING_BIT | GL_CURRENT_BIT);
        material(matte, V{1, .06f, .01f} * night);
        drawBlock({{0, roof + 3.97f, 0}, {.27f, .22f, .27f}}, {1, .16f, .08f});
        glPopAttrib();
    }
}

void addTowerColliders(citylab::Context& ctx, const Tower& tower) {
    const glm::vec3 origin = tower.position;
    for (float side : {-1.f, 1.f})
        addBlockCollider(ctx, origin, {{side * 3.75f, 1.7f, kHalf + 3}, {.13f, 3.4f, .13f}});
    // Continue the three solid lobby walls up through the tower skin.
    for (size_t i = 3; i < kLobbyWalls.size(); ++i) addBlockCollider(ctx, origin, kLobbyWalls[i]);
    for (int side = 0; side < 4; ++side) {
        const bool alongX = side % 2 == 0;
        const float edge = (side < 2 ? 1.0f : -1.0f) * (kHalf - kWall / 2.0f);
        const float bottom = side == 0 ? kLobbyTop : 0.0f;
        const float top = roofHeight(tower.north);
        addBlockCollider(ctx, origin,
                         {{alongX ? 0.0f : edge, (top + bottom) / 2, alongX ? edge : 0.0f},
                          {alongX ? 2.0f * kHalf : kWall, top - bottom, alongX ? kWall : 2.0f * kHalf}});
    }
    for (int level = 0; level < kLevels; ++level) {
        const float y = level * kLevelRise;
        if (level > 0) {
            for (const Block& part : floorDeck(y)) addBlockCollider(ctx, origin, part);
            // The rails enclose the same stair opening on every upper floor.
            // One vertical strip per edge keeps the entire stairwell protected.
            if (level == 1) {
                for (Block guard : deckGuards(y)) {
                    const float span = (kLevels - 2) * kLevelRise;
                    guard.size.y += span;
                    guard.center.y += span / 2;
                    addBlockCollider(ctx, origin, guard);
                }
            }
        }
        if (level + 1 < kLevels) {
            addBlockCollider(ctx, origin, turnDeck(y));
            for (bool returning : {false, true}) {
                // Two treads rise 0.4175 m, within the camera's 0.45 m step.
                for (int i = 1; i < kSteps; i += 2) {
                    Block pair = stairStep(y, returning, i);
                    pair.center.z += (returning ? -0.5f : 0.5f) * kTread;
                    pair.size.z *= 2;
                    addBlockCollider(ctx, origin, pair);
                }
            }
        }
        if (tower.north) continue;
        const glm::vec3 floorOrigin = origin + glm::vec3{0.0f, y, 0.0f};
        if (level == kScrantonLevel)
            addScrantonColliders(ctx, floorOrigin);
        else if (themed(level))
            addLevelColliders(ctx, level, floorOrigin);
        else {
            addBlockCollider(ctx, floorOrigin, kReception);
            addBlockCollider(ctx, floorOrigin, {{4.8f, .70f, -6.54f}, {4.24f, .84f, .45f}});
        }
    }
}

}  // namespace team07
