#include <citylab/CityLab.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

#include "BatteryStorage.h"
#include "CoolingSpray.h"
#include "EntryRoof.h"
#include "NightLights.h"
#include "Reflection.h"
#include "Shadows.h"
#include "SteamEquipment.h"
#include "Surface.h"

namespace team25 {
namespace {

using citylab::Context;
using citylab::PlotInfo;
using citylab::Zone;
namespace shapes = citylab::shapes;

struct Color {
    float r;
    float g;
    float b;
};

constexpr Color kGround{0.40f, 0.51f, 0.28f};
constexpr Color kRoof{0.22f, 0.41f, 0.50f};
constexpr Color kGravel{0.56f, 0.51f, 0.39f};
constexpr Color kPlanting{0.37f, 0.46f, 0.30f};
constexpr Color kGrassLight{0.47f, 0.54f, 0.31f};
constexpr Color kPaving{0.56f, 0.57f, 0.53f};
constexpr Color kDarkPaving{0.32f, 0.37f, 0.36f};
constexpr Color kIvory{0.91f, 0.89f, 0.78f};
constexpr Color kSteel{0.29f, 0.39f, 0.41f};
constexpr Color kInk{0.08f, 0.16f, 0.21f};
constexpr Color kGlass{0.22f, 0.48f, 0.55f};
constexpr Color kTeal{0.10f, 0.46f, 0.45f};
constexpr Color kAmber{1.00f, 0.66f, 0.19f};
constexpr Color kPanelBlue{0.11f, 0.27f, 0.45f};
constexpr Color kPanelLight{0.18f, 0.37f, 0.57f};
constexpr Color kConduit{0.77f, 0.37f, 0.13f};
constexpr Color kTextureTint{0.78f, 0.78f, 0.76f};

constexpr float kEntryDepth = 13.0f;
constexpr float kPanelHeight = 1.55f;
constexpr float kPanelThickness = 0.14f;
constexpr float kPanelHalfDepth = 1.5f;
constexpr float kTilt = 30.0f;
constexpr float kSquareEdge = 2.0f;
constexpr int kPanelColumns = 6;
constexpr int kPanelRows = 4;
constexpr int kRackRows = 4;
constexpr int kRackColumns = 5;
constexpr float kPostHeight = 5.1f;
constexpr float kFrontPathWidth = 5.0f;
constexpr float kDirectLeverAngle = 34.0f;
constexpr float kBatteryLeverAngle = -34.0f;
constexpr float kLeverTravelSeconds = 1.4f;
constexpr float kWorkshopDoorRestDegrees = -34.0f;
constexpr float kWorkshopDoorOpenDegrees = -82.0f;
constexpr float kWorkshopDoorTravelSeconds = 2.5f;
constexpr float kWorkshopDoorHoldSeconds = 3.0f;
constexpr float kCartSegmentSeconds = 4.0f;
constexpr float kCartWheelRadius = 0.28f;  // m
constexpr float kRatedShaftSpeed = 180.0f;  // degrees/s
constexpr float kShaftResponseSeconds = 2.8f;
constexpr std::array<float, 3> kBatteryOffsets{{-2.05f, 0.0f, 2.05f}};
constexpr int kChargeSegments = 5;

// Attractions on the former reserve plots, in plot-local metres.
constexpr std::array<glm::vec3, 2> kTurbines{{{20.0f, 0.0f, -39.0f}, {30.5f, 0.0f, -32.5f}}};
constexpr float kTurbineSpeed = 40.0f;  // degrees/s
constexpr glm::vec3 kDronePad{-34.2f, 0.0f, 26.5f};
// One drone mission: fly two laps, land and charge, then speed up the propellers.
constexpr float kDroneFlightSeconds = 40.0f;
constexpr float kDroneClimbSeconds = 5.0f;  // the landing takes the same time
constexpr float kDroneChargeSeconds = 10.0f;
constexpr float kPropellerStartSeconds = 2.0f;
constexpr float kPropellerSpeed = 720.0f;  // degrees/s
constexpr glm::vec3 kGreenhouse{34.2f, 0.0f, 26.5f};
constexpr glm::vec3 kGreenhouseLamp{34.2f, 3.95f, 26.5f};
constexpr float kGlassWall = 2.4f;
constexpr float kGlassRidge = 3.8f;

constexpr float kNightLevel = 0.35f;  // frame.daylight below this is night
constexpr glm::vec3 kCartLamp{0.0f, 1.45f, 0.95f};  // front of the cab roof, cart frame

// The cart headlight in the cart frame. The C key steps through the other three:
// each one changes a single setting, to show what that setting does.
const std::array<night::Spot, 4> kCartSpots{{
    {glm::normalize(glm::vec3(0.0f, -0.5f, 1.0f)), 35.0f, 6.0f},
    {glm::normalize(glm::vec3(0.0f, -0.5f, 1.0f)), 180.0f, 6.0f},  // cutoff: no cone
    {glm::normalize(glm::vec3(0.0f, -0.5f, 1.0f)), 35.0f, 0.0f},   // exponent: no fading inside
    {glm::normalize(glm::vec3(0.0f, -1.0f, 0.4f)), 35.0f, 6.0f},   // direction: down at the road
}};
constexpr glm::vec3 kGateMast{-4.7f, 0.0f, 46.4f};
constexpr glm::vec3 kGateLamp{-4.7f, 4.0f, 46.0f};  // lights the tracker and the gate
constexpr glm::vec2 kLampBollard{2.9f, 2.4f};  // beside the path, canopy frame
constexpr float kLampBollardHeight = 1.2f;
constexpr glm::vec3 kShadowMarker{-32.52f, 0.13f, 36.33f};  // control building corner at 15:00

// Trees, mirrored left and right: x and z as fractions of the half plot, and scale.
constexpr std::array<glm::vec3, 7> kTrees{{
    {0.32f, 0.755f, 1.0f}, {0.61f, 0.73f, 0.89f}, {0.94f, 0.88f, 1.0f}, {0.94f, -0.45f, 1.0f},
    {0.29f, -0.45f, 0.92f}, {0.76f, -0.92f, 0.91f}, {0.35f, -0.92f, 0.87f},
}};

struct GroundSign {
    glm::vec3 base;
    std::string_view label;
    float cell;
};
constexpr std::array<GroundSign, 7> kGroundSigns{{
    {{-25.6f, 0.0f, 8.35f}, "PV FIELD A", 0.19f},
    {{25.6f, 0.0f, 8.35f}, "PV FIELD B", 0.19f},
    {{0.0f, 0.0f, -32.5f}, "THERMAL STORAGE", 0.10f},
    {{-25.3f, 0.0f, -26.5f}, "MIRROR FIELD", 0.15f},
    {{25.3f, 0.0f, -27.5f}, "WIND POWER", 0.16f},
    {{-34.2f, 0.0f, 32.9f}, "DRONE PAD", 0.17f},
    {{34.2f, 0.0f, 32.9f}, "GREENHOUSE", 0.16f},
}};

struct Textures {
    GLuint paver = 0, paverWithoutMipmaps = 0, membrane = 0, cladding = 0, sign = 0, surroundings = 0;
};

struct Site {
    explicit Site(const PlotInfo& plot)
        : halfWidth(plot.width / 2.0f), halfDepth(plot.depth / 2.0f),
          control{-0.39f * halfWidth, 0.0f, 0.51f * halfDepth},
          inverter{-0.19f * halfWidth, 0.0f, -0.09f * halfDepth},
          workshop{0.39f * halfWidth, 0.0f, 0.51f * halfDepth},
          transformer{0.19f * halfWidth, 0.0f, -0.09f * halfDepth},
          canopy{0.0f, 0.0f, halfDepth - kEntryDepth} {}

    glm::vec3 panel(int bank, int column, int row) const {
        return {bank * halfWidth * (0.4175f + 0.1175f * column), kPanelHeight,
                halfDepth * (0.11f - 0.13f * row)};
    }

    float rowCableZ(int row) const { return panel(1, 0, row).z - 2.15f; }

    glm::vec3 fieldCabinet(int bank, int row) const {
        return {bank * halfWidth * 0.345f, 0.0f, rowCableZ(row)};
    }

    glm::vec3 booth() const { return {7.25f, 0.0f, halfDepth - 3.9f}; }
    glm::vec3 batteryBank() const { return transformer + glm::vec3(0.0f, 0.0f, 8.0f); }
    glm::vec3 powerLever() const { return {3.72f, 0.0f, batteryBank().z + 2.25f}; }
    // Night lamps
    glm::vec3 canopyLamp() const { return canopy + glm::vec3(0.0f, 4.2f, 0.0f); }
    glm::vec3 controlLamp() const { return control + glm::vec3(-1.3f, 2.9f, 8.1f); }
    glm::vec3 workshopLamp() const { return workshop + glm::vec3(0.0f, 3.75f, 8.4f); }

    float halfWidth;
    float halfDepth;
    glm::vec3 control;
    glm::vec3 inverter;
    glm::vec3 workshop;
    glm::vec3 transformer;
    glm::vec3 canopy;
};

void color(Color c) {
    glColor3f(c.r, c.g, c.b);
}

void move(glm::vec3 p) {
    glTranslatef(p.x, p.y, p.z);
}

void box(Color c, glm::vec3 center, glm::vec3 size) {
    glPushMatrix();
    move(center);
    color(c);
    shapes::box(size.x, size.y, size.z);
    glPopMatrix();
}

void ground(Color c, float x, float z, float width, float depth, float height) {
    glPushMatrix();
    move({x, height, z});
    color(c);
    shapes::plane(width, depth);
    glPopMatrix();
}

// Crossing paths need different heights, or their surfaces flicker.
void path(Color c, float x1, float z1, float x2, float z2, float width, float height) {
    glPushMatrix();
    move({(x1 + x2) / 2.0f, height, (z1 + z2) / 2.0f});
    constexpr float degrees = 57.2957795f;
    glRotatef(std::atan2(x2 - x1, z2 - z1) * degrees, 0.0f, 1.0f, 0.0f);
    color(c);
    shapes::plane(width, std::hypot(x2 - x1, z2 - z1));
    glPopMatrix();
}

// Closed eight-sided panel shell: eight rim faces, top and bottom.
void panelShell(surface::Mesh& mesh) {
    constexpr std::array<glm::vec2, 8> outline{{
        {-kSquareEdge, -kPanelHalfDepth}, {kSquareEdge, -kPanelHalfDepth},
        {2.2f, -1.3f}, {2.2f, 1.3f},
        {kSquareEdge, kPanelHalfDepth}, {-kSquareEdge, kPanelHalfDepth},
        {-2.2f, 1.3f}, {-2.2f, -1.3f},
    }};
    color(kInk);
    glBegin(GL_TRIANGLE_FAN);
    for (auto it = outline.rbegin(); it != outline.rend(); ++it)
        mesh.vertex({it->x, kPanelThickness, it->y}, {0, 1, 0});
    glEnd();
    glBegin(GL_TRIANGLE_FAN);
    for (auto p : outline) mesh.vertex({p.x, 0, p.y}, {0, -1, 0});
    glEnd();

    color(kSteel);
    glBegin(GL_QUADS);
    for (std::size_t i = 0; i < outline.size(); ++i) {
        const auto a = outline[i], b = outline[(i + 1) % outline.size()];
        mesh.quad({a.x, 0, a.y}, {a.x, kPanelThickness, a.y},
                  {b.x, kPanelThickness, b.y}, {b.x, 0, b.y});
    }
    glEnd();
}

// Closed tapered roof slab, rising toward the street-facing edge.
void pitchedRoof(float width, float depth, float rise, bool normals, glm::vec3 scale) {
    surface::Mesh mesh(normals, scale);
    const float x = width / 2.0f, z = depth / 2.0f;
    const glm::vec3 a{-x, 0, -z}, b{x, 0, -z}, c{x, 0, z}, d{-x, 0, z};
    const glm::vec3 back{0, 0.20f, 0}, front{0, 0.20f + rise, 0};
    surface::Material paint(surface::kPaint);
    color(kRoof);
    glBegin(GL_QUADS);
    mesh.quad(a + back, d + front, c + front, b + back);
    mesh.quad(a, b, c, d);
    mesh.quad(a, a + back, b + back, b);
    mesh.quad(d, c, c + front, d + front);
    mesh.quad(a, d, d + front, a + back);
    mesh.quad(b, b + back, c + front, c);
    glEnd();
    mesh.drawNormals(0.55f);
}

void solarModule(bool normals, glm::vec3 scale) {
    glScalef(scale.x, scale.y, scale.z);
    surface::Mesh mesh(normals, scale);
    panelShell(mesh);
    constexpr float gap = 0.045f;
    constexpr float cellWidth = 0.64f;
    constexpr float cellDepth = 0.64f;
    constexpr float height = kPanelThickness + 0.005f;
    glBegin(GL_QUADS);
    for (int row = 0; row < kPanelRows; ++row) {
        for (int column = 0; column < kPanelColumns; ++column) {
            const float x = (column - (kPanelColumns - 1) / 2.0f) * (cellWidth + gap);
            const float z = (row - (kPanelRows - 1) / 2.0f) * (cellDepth + gap);
            const float x0 = x - cellWidth / 2.0f;
            const float x1 = x + cellWidth / 2.0f;
            const float z0 = z - cellDepth / 2.0f;
            const float z1 = z + cellDepth / 2.0f;
            color((row + column) % 3 == 0 ? kPanelLight : kPanelBlue);
            mesh.quad({x0, height, z0}, {x0, height, z1}, {x1, height, z1}, {x1, height, z0});
        }
    }
    glEnd();
    mesh.drawNormals(0.23f);
    ground(kGlass, 0.0f, 0.0f, 3.97f, 0.014f, kPanelThickness + 0.009f);
}

void glazedWindow() {
    box(kInk, {}, {2.45f, 1.60f, 0.16f});
    box(kGlass, {0.0f, 0.0f, 0.11f}, {2.23f, 1.29f, 0.08f});
    box(kSteel, {0.36f, 0.0f, 0.17f}, {0.08f, 1.37f, 0.05f});
    box(kIvory, {0.0f, -0.83f, 0.10f}, {2.58f, 0.13f, 0.38f});
}

void switchgear() {
    box(kInk, {0.0f, 0.15f, 0.0f}, {1.65f, 0.30f, 0.99f});
    box(kSteel, {0.0f, 0.99f, 0.0f}, {1.45f, 1.65f, 0.82f});
    box(kTeal, {0.0f, 1.02f, 0.44f}, {1.25f, 1.35f, 0.11f});
    box(kAmber, {0.0f, 1.46f, 0.52f}, {0.24f, 0.17f, 0.05f});
    for (int slat = 0; slat < 3; ++slat) {
        box(kInk, {0.08f, 0.7f + 0.11f * slat, 0.52f}, {0.71f, 0.035f, 0.038f});
    }
}

void bollard(float x, float z, float height) {
    glPushMatrix();
    move({x, 0.0f, z});
    color(kInk);
    glScalef(1.0f, height, 1.0f);
    shapes::cylinder(0.12f, 0.91f, 8);
    move({0.0f, 0.72f, 0.0f});
    color(kAmber);
    shapes::cylinder(0.124f, 0.14f, 8);
    glPopMatrix();
}

void tree(float x, float z, float scale) {
    glPushMatrix();
    move({x, 0.0f, z});
    glScalef(scale, scale, scale);
    color(kSteel);
    shapes::cylinder(0.15f, 2.15f, 7, false);
    constexpr std::array<glm::vec3, 2> crowns{{{-0.40f, 2.43f, 0.10f}, {0.34f, 2.65f, -0.25f}}};
    for (const auto& crown : crowns) {
        glPushMatrix();
        move(crown);
        glScalef(1.16f, 0.55f, 0.88f);
        color(crown.x < 0.0f ? kGrassLight : kPlanting);
        shapes::sphere(0.93f, 6, 3);
        glPopMatrix();
    }
    glPopMatrix();
}

void drawGrounds(const Site& site) {
    const float w = site.halfWidth;
    const float d = site.halfDepth;
    ground(kGround, 0.0f, 0.0f, 2.0f * w, 2.0f * d, 0.004f);
    for (int side : {-1, 1}) {
        const float fieldX = side * 0.64f * w;
        ground(kGravel, fieldX, -0.105f * d, 0.63f * w, 0.54f * d, 0.012f);
        for (int row = 0; row < kRackRows; ++row) {
            ground(kDarkPaving, fieldX, site.panel(side, 0, row).z, 0.59f * w, 4.0f, 0.026f);
        }
        ground(kPlanting, side * 0.969f * w, 0.0f, 0.043f * w, 1.94f * d, 0.018f);
        path(kPaving, 0.0f, 0.23f * d, side * 0.95f * w, 0.23f * d, 3.2f, 0.036f);
        for (auto t : kTrees) tree(side * t.x * w, t.y * d, t.z);
    }

    ground(kGravel, 0.0f, -35.0f, 11.0f, 7.0f, 0.019f);  // thermal storage
    ground(kGravel, -25.3f, -35.5f, 24.0f, 15.0f, 0.012f);  // mirror field
    ground(kPaving, 0.0f, site.inverter.z, 0.645f * w, 0.265f * d, 0.022f);
}

// A horizontal grid. Its texture coordinates are metres divided by the tile size.
void floorGrid(float centerX, float backZ, float frontZ, float width, float height, bool normals) {
    surface::Mesh mesh(normals);
    surface::grid(mesh, {centerX - width / 2.0f, height, frontZ}, {width, 0.0f, 0.0f},
                  {0.0f, 0.0f, backZ - frontZ}, glm::vec2(1.0f));
    mesh.drawNormals(0.25f);
}

// The main path: one 1 m paver tile per metre. draw() binds the texture.
void drawMainPath(const Site& site, bool normals) {
    color(kTextureTint);
    floorGrid(0.0f, -0.30f * site.halfDepth, site.halfDepth, kFrontPathWidth, 0.046f, normals);
}

// Pads and paths around the two main buildings.
void drawFrontPaths(const Site& site, GLuint paver, bool normals) {
    const float w = site.halfWidth, d = site.halfDepth;
    ground(kDarkPaving, site.control.x, site.control.z, 21.0f, 16.8f, 0.022f);
    ground(kDarkPaving, site.workshop.x, site.workshop.z, 21.0f, 16.8f, 0.022f);
    for (int side : {-1, 1}) {
        const float loopX = side * 0.72f * w;
        path(kPaving, loopX, 0.23f * d, loopX, 0.80f * d, 2.8f, 0.030f);
        path(kPaving, 0.0f, 0.80f * d, loopX, 0.80f * d, 2.9f, 0.036f);
    }
    surface::Textured image(paver);
    color(kTextureTint);
    floorGrid(site.control.x - 1.3f, site.control.z + 7.8f, 0.80f * d, 3.3f, 0.041f, normals);
    floorGrid(site.workshop.x, site.workshop.z + 6.7f, 0.80f * d, 4.3f, 0.041f, normals);
}

// The control room on the ground floor: an opening in the front wall, 2.6 m deep.
constexpr float kRoomLeft = 2.7f, kRoomRight = 7.8f, kRoomSill = 1.10f, kRoomTop = 3.30f;

void drawControlRoom() {
    constexpr float middle = (kRoomLeft + kRoomRight) / 2.0f, width = kRoomRight - kRoomLeft;
    // Walls around the opening
    box(kIvory, {0.0f, 2.12f, -1.3f}, {17.8f, 4.0f, 10.6f});
    box(kIvory, {(kRoomLeft - 8.9f) / 2.0f, 2.12f, 5.3f}, {kRoomLeft + 8.9f, 4.0f, 2.6f});
    box(kIvory, {(kRoomRight + 8.9f) / 2.0f, 2.12f, 5.3f}, {8.9f - kRoomRight, 4.0f, 2.6f});
    box(kIvory, {middle, (0.12f + kRoomSill) / 2.0f, 6.45f}, {width, kRoomSill - 0.12f, 0.30f});
    box(kIvory, {middle, (kRoomTop + 4.12f) / 2.0f, 5.3f}, {width, 4.12f - kRoomTop, 2.6f});
    // Desk, chairs and the frame of the window
    box(kConduit, {middle, 1.05f, 4.75f}, {4.4f, 0.10f, 0.80f});
    for (float x : {-1.1f, 1.1f}) box(kTeal, {middle + x, 1.00f, 5.75f}, {0.55f, 1.10f, 0.12f});
    box(kInk, {middle, kRoomSill, 6.66f}, {width + 0.16f, 0.12f, 0.16f});
    box(kInk, {middle, kRoomTop, 6.66f}, {width + 0.16f, 0.12f, 0.16f});
    for (float x : {kRoomLeft, middle, kRoomRight})
        box(kInk, {x, (kRoomSill + kRoomTop) / 2.0f, 6.66f}, {0.10f, kRoomTop - kRoomSill, 0.16f});
}

void controlFloor(int level) {
    constexpr float floorHeight = 4.1f;
    if (level == 0) drawControlRoom();
    else box(kIvory, {0.0f, 2.12f, 0.0f}, {17.8f, 4.0f, 13.2f});
    box(kTeal, {0.0f, 3.84f, 0.2f}, {18.3f, 0.30f, 13.5f});
    for (int column = 0; column < 6; ++column) {
        if (level == 0 && (column == 2 || column >= 4)) continue;  // door and control room
        glPushMatrix();
        move({(column - 2.5f) * 2.63f, 2.42f, 6.65f});
        glazedWindow();
        glPopMatrix();
    }
    for (int side : {-1, 1}) {
        for (int column = 0; column < 3; ++column) {
            glPushMatrix();
            move({side * 8.94f, 2.42f, (column - 1) * 3.65f});
            glRotatef(side * 90.0f, 0.0f, 1.0f, 0.0f);
            glazedWindow();
            glPopMatrix();
        }
    }
    box(kSteel, {0.0f, floorHeight, 0.0f}, {18.5f, 0.17f, 13.65f});
}

void drawControlBuilding(glm::vec3 position, const Textures& textures, bool normals) {
    glPushMatrix();
    move(position);
    surface::Mesh mesh(normals);
    color(kIvory);
    // The front wall in fine cells, left, right, below and above the control room window.
    constexpr float width = kRoomRight - kRoomLeft, wallTop = 3.72f;
    for (const auto& [corner, size] : {std::pair{glm::vec2(-8.9f, 0.32f), glm::vec2(kRoomLeft + 8.9f, 3.4f)},
                                       std::pair{glm::vec2(kRoomRight, 0.32f), glm::vec2(8.9f - kRoomRight, 3.4f)},
                                       std::pair{glm::vec2(kRoomLeft, 0.32f), glm::vec2(width, kRoomSill - 0.32f)},
                                       std::pair{glm::vec2(kRoomLeft, kRoomTop), glm::vec2(width, wallTop - kRoomTop)}})
        surface::grid(mesh, {corner.x, corner.y, 6.61f}, {size.x, 0.0f, 0.0f}, {0.0f, size.y, 0.0f}, glm::vec2(1.0f));
    // The identification sign shows its image exactly once.
    constexpr glm::vec2 signSize{4.8f, 1.2f};
    box(kInk, {-1.3f, 4.92f, 6.68f}, {5.0f, 1.4f, 0.12f});
    {
        surface::Textured image(textures.sign);
        color(kTextureTint);
        surface::grid(mesh, {-3.7f, 4.32f, 6.75f}, {signSize.x, 0.0f, 0.0f}, {0.0f, signSize.y, 0.0f}, signSize);
    }
    mesh.drawNormals(0.25f);
    box(kSteel, {0.0f, 0.16f, 0.4f}, {19.2f, 0.32f, 15.1f});
    for (int level = 0; level < 2; ++level) {
        glPushMatrix();
        move({0.0f, 4.1f * level, 0.0f});
        controlFloor(level);
        glPopMatrix();
    }
    box(kInk, {-1.3f, 1.36f, 6.66f}, {2.48f, 2.47f, 0.22f});
    box(kGlass, {-1.3f, 1.36f, 6.80f}, {2.11f, 2.15f, 0.13f});
    box(kAmber, {-1.3f, 3.17f, 7.37f}, {4.3f, 0.25f, 1.7f});
    box(kSteel, {-3.4f, 1.75f, 7.90f}, {0.19f, 2.85f, 0.19f});
    box(kSteel, {0.8f, 1.75f, 7.90f}, {0.19f, 2.85f, 0.19f});
    box(kRoof, {0.0f, 8.24f, 0.0f}, {19.4f, 0.19f, 14.0f});
    box(kTeal, {4.5f, 8.38f, -2.4f}, {5.8f, 0.39f, 5.5f});
    box(kSteel, {4.5f, 9.15f, -2.4f}, {0.17f, 1.55f, 0.17f});
    box(kAmber, {4.5f, 9.94f, -2.4f}, {0.27f, 0.22f, 0.27f});
    glPopMatrix();
}

void drawInverterHall(glm::vec3 position, bool normals) {
    glPushMatrix();
    move(position);
    constexpr glm::vec3 scale{0.56f, 0.86f, 0.73f};
    glScalef(scale.x, scale.y, scale.z);
    box(kSteel, {0.0f, 0.16f, 0.0f}, {19.6f, 0.32f, 13.1f});
    box(kIvory, {0.0f, 2.54f, 0.0f}, {17.5f, 4.8f, 11.4f});
    box(kTeal, {0.0f, 4.47f, 5.78f}, {17.7f, 0.45f, 0.27f});
    box(kInk, {0.0f, 1.76f, 5.80f}, {3.8f, 3.2f, 0.22f});
    box(kSteel, {0.0f, 1.76f, 5.95f}, {3.47f, 2.92f, 0.14f});
    for (int side : {-1, 1}) {
        box(kAmber, {side * 2.18f, 1.95f, 5.9f}, {0.24f, 3.59f, 0.30f});
        box(kInk, {side * 5.63f, 2.61f, 5.73f}, {3.67f, 1.67f, 0.13f});
    }
    glPushMatrix();
    move({0.0f, 4.93f, 0.0f});
    pitchedRoof(18.9f, 12.55f, 1.26f, normals, scale);
    glPopMatrix();
    glPopMatrix();
}

void drawInverterLouvers(glm::vec3 position, float angleDegrees) {
    glPushMatrix();
    move(position);
    constexpr glm::vec3 scale{0.56f, 0.86f, 0.73f};
    glScalef(scale.x, scale.y, scale.z);
    for (float side : {-1.0f, 1.0f}) {
        for (int slat = 0; slat < 7; ++slat) {
            glPushMatrix();
            move({side * 5.63f, 1.92f + 0.23f * slat, 5.86f});
            glRotatef(angleDegrees, 1.0f, 0.0f, 0.0f);
            box(kSteel, {0.0f, 0.0f, 0.10f}, {3.59f, 0.067f, 0.20f});
            glPopMatrix();
        }
    }
    glPopMatrix();
}

void drawWorkshopDoor(glm::vec3 workshop, float angleDegrees) {
    constexpr float halfWidth = 1.32f;
    glPushMatrix();
    move(workshop + glm::vec3(-9.68f, 1.95f, 1.5f));
    glRotatef(-90.0f, 0.0f, 1.0f, 0.0f);
    glTranslatef(-halfWidth, 0.0f, 0.0f);  // T(p)
    glRotatef(angleDegrees, 0.0f, 1.0f, 0.0f);  // R
    glTranslatef(halfWidth, 0.0f, 0.0f);  // T(-p)
    box(kTeal, {}, {2.0f * halfWidth, 3.28f, 0.19f});
    box(kAmber, {0.92f, 0.0f, 0.16f}, {0.13f, 0.37f, 0.17f});
    glPopMatrix();
}

void drawWorkshop(glm::vec3 position, GLuint cladding, bool normals) {
    glPushMatrix();
    move(position);
    box(kSteel, {0.0f, 0.15f, 0.0f}, {20.1f, 0.30f, 14.5f});
    {
        // One cladding tile covers 2 m. The lit front wall gets a finer grid.
        surface::Textured image(cladding);
        surface::Mesh front(normals);
        color(kTextureTint);
        surface::grid(front, {-9.5f, 0.115f, 6.51f}, {19.0f, 0.0f, 0.0f}, {0.0f, 4.55f, 0.0f}, glm::vec2(2.0f));
        glPushMatrix();
        move({0.0f, 2.39f, 0.0f});
        shapes::box(19.0f, 4.55f, 13.0f, 0.5f);
        glPopMatrix();
        front.drawNormals(0.25f);
    }
    for (float x : {-2.4f, 2.4f}) box(kSteel, {x, 3.85f, 7.5f}, {0.10f, 0.10f, 1.9f});
    box(kInk, {0.0f, 1.94f, 6.53f}, {6.0f, 3.55f, 0.12f});
    box(kSteel, {0.0f, 1.94f, 6.64f}, {5.63f, 3.31f, 0.14f});
    box(kTeal, {0.0f, 4.43f, 6.57f}, {19.1f, 0.34f, 0.20f});
    for (int slat = 0; slat < 8; ++slat) {
        box(kInk, {0.0f, 0.58f + 0.36f * slat, 6.73f}, {5.58f, 0.039f, 0.05f});
    }
    for (float x : {-3.15f, 3.15f}) {
        box(kAmber, {x, 1.96f, 6.69f}, {0.24f, 3.57f, 0.29f});
    }
    box(kInk, {-9.51f, 1.95f, 1.5f}, {0.19f, 3.46f, 2.75f});
    for (float x : {-6.05f, 6.05f}) {
        box(kGlass, {x, 2.57f, 6.59f}, {2.55f, 1.32f, 0.19f});
        box(kSteel, {x, 1.86f, 6.64f}, {2.68f, 0.12f, 0.31f});
    }
    glPushMatrix();
    move({0.0f, 4.66f, 0.0f});
    pitchedRoof(20.15f, 14.0f, 1.52f, normals, glm::vec3(1.0f));
    glPopMatrix();
    glPopMatrix();
}

void tiltPanel() {
    glTranslatef(0.0f, 0.0f, kPanelHalfDepth);  // T(p): lower edge
    glRotatef(kTilt, 1.0f, 0.0f, 0.0f);  // R
    glTranslatef(0.0f, 0.0f, -kPanelHalfDepth);  // T(-p)
}

void drawPanelRack(glm::vec3 origin, float yaw, float widthScale, bool normals, bool detailed) {
    glPushMatrix();
    move(origin);
    glRotatef(yaw, 0.0f, 1.0f, 0.0f);
    if (detailed) {
        for (int side : {-1, 1}) {
            const float x = side * 1.56f;
            box(kSteel, {x, -1.43f, 0.0f}, {0.40f, 0.24f, 2.32f});
            box(kInk, {x, -0.55f, 1.02f}, {0.16f, 1.83f, 0.17f});
            box(kInk, {x, -0.02f, -0.82f}, {0.16f, 2.68f, 0.17f});
        }
    } else {
        for (float x : {-1.56f, 1.56f})
            box(kInk, {x, -0.38f, 0.0f}, {0.18f, 2.34f, 0.28f});
    }
    tiltPanel();
    if (detailed) {
        for (float z : {-1.18f, 0.95f})
            box(kSteel, {0.0f, -0.082f, z}, {3.62f, 0.17f, 0.24f});
    }
    solarModule(normals, {widthScale, 1.0f, 1.0f});
    glPopMatrix();
}

void drawSolarField(const Site& site, int bank, bool normals, bool detailed) {
    // Service walk beside the cabinets, fine enough to show their lamps.
    surface::Mesh walk(normals);
    color(kPaving);
    surface::grid(walk, {bank * 13.1f - 1.5f, 0.030f, 7.5f}, {3.0f, 0.0f, 0.0f}, {0.0f, 0.0f, -25.0f}, glm::vec2(1.0f));
    walk.drawNormals(0.20f);
    for (int row = 0; row < kRackRows; ++row) {
        {
            surface::Material glass(surface::kPolished);
            for (int column = 0; column < kRackColumns; ++column) {
                const float yaw = column == kRackColumns - 1 ? bank * 5.0f : 0.0f;
                const float widthScale = row == kRackRows - 1 ? 0.93f : 1.0f;
                drawPanelRack(site.panel(bank, column, row), yaw, widthScale, normals, detailed);
            }
        }
        glPushMatrix();
        move(site.fieldCabinet(bank, row));
        glRotatef(bank * 90.0f, 0.0f, 1.0f, 0.0f);
        glScalef(0.74f, row % 2 == 0 ? 0.75f : 0.82f, 0.75f);
        switchgear();
        glPopMatrix();
    }
}

// Two pressure vessels beside the canopy share the same light and geometry.
constexpr Color kConcrete{0.70f, 0.70f, 0.70f};
constexpr Color kEnamel{0.10f, 0.30f, 0.32f};
constexpr Color kStainless{0.47f, 0.52f, 0.54f};
constexpr glm::vec3 kVesselBase{7.25f, 0.0f, 0.0f};

void drawPressureStation() {
    glPushMatrix();
    move(kVesselBase);
    surface::Material concrete(surface::kMatte);
    box(kConcrete, {0, 0.23f, 0}, {2.35f, 0.46f, 1.18f});
    for (int side : {-1, 1}) {
        glPushMatrix();
        move({side * 0.55f, 0.46f, 0});
        color(kInk);
        shapes::cylinder(0.42f, 0.13f, 16);
        move({0, 0.13f, 0});
        {
            surface::Material finish(side < 0 ? surface::kPaint : surface::kPolished);
            color(side < 0 ? kEnamel : kStainless);
            shapes::cylinder(0.385f, 1.02f, 24, false);
            move({0, 1.02f, 0});
            shapes::sphere(0.385f, 20, 10);
        }
        move({0, 0.36f, 0});
        color(kInk);
        shapes::cylinder(0.09f, 0.16f, 12);
        move({0, 0.16f, 0});
        color(kAmber);
        shapes::cylinder(0.16f, 0.06f, 12);
        glPopMatrix();
    }
    glPopMatrix();
}

void drawEntryCanopy(glm::vec3 position, GLuint membrane, bool normals) {
    glPushMatrix();
    move(position);
    drawPressureStation();
    for (int side : {-1, 1}) {
        const float x = side * 5.8f;
        for (float z : {-2.3f, 2.3f}) {
            box(kSteel, {x, 0.15f, z}, {0.85f, 0.30f, 0.85f});
            box(kInk, {x, kPostHeight / 2.0f, z}, {0.31f, kPostHeight, 0.31f});
            box(kAmber, {x, 3.85f, z}, {0.36f, 0.45f, 0.36f});
        }
        box(kSteel, {x, kPostHeight, 0.0f}, {0.38f, 0.46f, 5.55f});
    }
    box(kTeal, {0.0f, kPostHeight, 2.50f}, {13.45f, 0.42f, 0.35f});
    box(kAmber, {0.0f, kPostHeight + 0.13f, 2.71f}, {12.91f, 0.075f, 0.12f});
    box(kSteel, {0.0f, kPostHeight, -2.5f}, {13.45f, 0.35f, 0.31f});
    box(kInk, {0.0f, 5.35f, 0.0f}, {0.07f, 2.1f, 0.07f});
    box(kInk, {0.0f, 4.36f, 0.0f}, {0.80f, 0.14f, 0.80f});
    color(kGravel);
    floorGrid(0.0f, -3.5f, 3.5f, 15.0f, 0.019f, normals);
    for (float x : {-kLampBollard.x, kLampBollard.x}) bollard(x, kLampBollard.y, kLampBollardHeight);
    surface::Material paint(surface::kPaint);
    surface::Textured image(membrane);
    color(kTextureTint);
    entry::drawRoof(normals);
    glPopMatrix();
}

// The entrance demonstrator runs a calibration sweep on both axes.
class SolarTracker {
public:
    void init(Context& ctx, const Site& site) {
        origin_ = {-0.17f * site.halfWidth, 0.0f, site.halfDepth - 5.7f};
        const float half = kPadWidth * 0.5f;
        ctx.addCollider(origin_ + glm::vec3(-half, 0.0f, -half),
                        origin_ + glm::vec3(half, kRailHeight, half));
    }

    void update(double seconds) {
        yaw_ = kYawAmplitude * cycle(seconds, kYawPeriod);
        pitch_ = kPitchCenter + kPitchAmplitude * cycle(seconds, kPitchPeriod);
    }

    void reset() { update(0.0); }

    // Shadow boxes: the turning panel and the pedestal.
    std::vector<shadow::Solid> solids() const {
        auto panel = glm::translate(glm::mat4(1.0f), origin_ + glm::vec3(0.0f, kYawPivotHeight, 0.0f));
        panel = glm::rotate(panel, glm::radians(yaw_), glm::vec3(0.0f, 1.0f, 0.0f));
        panel = glm::translate(panel, glm::vec3(0.0f, kPitchPivotOffset, 0.0f));
        panel = glm::rotate(panel, glm::radians(pitch_), glm::vec3(1.0f, 0.0f, 0.0f));
        return {shadow::box(panel, {0.0f, 0.14f, 0.0f}, {3.3f, 0.14f, 2.04f}),
                shadow::standing(origin_, {0.39f, 2.1f, 0.39f}),
                shadow::standing(origin_, {kPadWidth, 0.27f, kPadWidth})};
    }

    void draw(bool normals, bool isNight) const {
        glPushMatrix();
        move(origin_);
        drawBase();

        // Level 2: the yoke turns around the pedestal's vertical axis.
        glPushMatrix();
        move({0.0f, kYawPivotHeight, 0.0f});
        glRotatef(yaw_, 0.0f, 1.0f, 0.0f);
        box(kTeal, {0.0f, 0.0f, 0.0f}, {3.55f, 0.22f, 0.42f});
        for (float side : {-1.0f, 1.0f}) {
            const float x = side * 1.69f;
            box(kSteel, {x, kPitchPivotOffset * 0.5f, 0.0f}, {0.20f, 0.54f, 0.30f});
            box(kAmber, {x, kPitchPivotOffset, 0.0f}, {0.18f, 0.27f, 0.27f});
        }

        // Level 3: the panel's hinge and pitch axis are in the rotating yoke.
        glPushMatrix();
        move({0.0f, kPitchPivotOffset, 0.0f});
        glRotatef(pitch_, 1.0f, 0.0f, 0.0f);
        box(kInk, {0.0f, 0.0f, 0.0f}, {3.46f, 0.12f, 0.18f});
        move({0.0f, 0.07f, 0.0f});
        surface::Material glass(surface::kPolished);
        // Warm edge strips keep the moving landmark visible at night.
        for (float x : {-1.66f, 1.66f}) night::lens(night::kWarm, {x, 0.07f, 0.0f}, {0.09f, 0.16f, 1.8f}, isNight);
        solarModule(normals, {0.73f, 1.0f, 0.68f});
        glPopMatrix();
        glPopMatrix();
        glPopMatrix();
    }

private:
    static constexpr float kPadWidth = 4.20f;
    static constexpr float kRailHeight = 0.88f;
    static constexpr float kYawPivotHeight = 2.11f;
    static constexpr float kPitchPivotOffset = 0.43f;
    static constexpr float kYawAmplitude = 28.0f;
    static constexpr float kPitchCenter = 32.0f;
    static constexpr float kPitchAmplitude = 20.0f;
    static constexpr double kYawPeriod = 19.0;
    static constexpr double kPitchPeriod = 13.0;

    static float cycle(double seconds, double period) {
        constexpr double fullTurn = 6.283185307179586;
        return static_cast<float>(std::sin(fullTurn * std::fmod(seconds, period) / period));
    }

    static void drawBase() {
        constexpr float railOffset = kPadWidth * 0.5f - 0.05f;
        box(kPaving, {0.0f, 0.13f, 0.0f}, {kPadWidth, 0.26f, kPadWidth});
        box(kSteel, {0.0f, 1.18f, 0.0f}, {0.36f, 1.86f, 0.39f});
        box(kInk, {0.0f, 1.99f, 0.0f}, {0.54f, 0.25f, 0.52f});
        for (float side : {-1.0f, 1.0f}) {
            const float edge = side * railOffset;
            for (float z : {-railOffset, railOffset}) {
                box(kSteel, {edge, 0.53f, z}, {0.10f, 0.56f, 0.10f});
            }
            const float railY = kRailHeight - 0.035f;
            box(kAmber, {edge, railY, 0.0f}, {0.06f, 0.07f, 2.0f * railOffset});
            box(kAmber, {0.0f, railY, edge}, {2.0f * railOffset, 0.07f, 0.06f});
        }
    }

    glm::vec3 origin_{0.0f};
    float yaw_ = 0.0f;
    float pitch_ = kPitchCenter;
};

void drawTransformerPad(glm::vec3 position, bool normals) {
    glPushMatrix();
    move(position);
    box(kSteel, {0.0f, 0.16f, 0.0f}, {11.6f, 0.32f, 9.4f});
    box(kPaving, {0.0f, 0.34f, 0.0f}, {10.7f, 0.16f, 8.5f});
    surface::Mesh padTop(normals);
    color(kPaving);
    surface::grid(padTop, {-5.35f, 0.43f, 4.25f}, {10.7f, 0.0f, 0.0f}, {0.0f, 0.0f, -8.5f}, glm::vec2(1.0f), 1.3f);
    padTop.drawNormals(0.20f);
    box(kInk, {-2.70f, 0.62f, 0.0f}, {4.7f, 0.38f, 4.35f});
    box(kTeal, {-2.70f, 2.0f, 0.0f}, {3.9f, 2.6f, 3.7f});
    for (int fin = 0; fin < 9; ++fin) {
        box(kRoof, {-4.40f + fin * 0.42f, 2.06f, 1.94f}, {0.17f, 2.38f, 0.43f});
    }
    box(kGlass, {-2.70f, 3.34f, 0.0f}, {4.11f, 0.21f, 3.96f});
    for (float x : {-3.8f, -2.7f, -1.6f}) {
        box(kIvory, {x, 3.73f, -0.5f}, {0.28f, 0.72f, 0.28f});
        box(kAmber, {x, 4.10f, -0.5f}, {0.36f, 0.15f, 0.36f});
    }
    for (int i = 0; i < 3; ++i) {
        glPushMatrix();
        move({0.60f + i * 1.71f, 0.42f, 0.0f});
        glScalef(0.92f, 1.43f, 1.86f);
        switchgear();
        glPopMatrix();
    }
    glPopMatrix();
}

void drawVisitorFurniture(const Site& site) {
    for (float x : {-4.1f, 4.1f}) {
        glPushMatrix();
        move(site.canopy + glm::vec3(x, 0.023f, -1.95f));
        citylab::props::bench();
        glPopMatrix();
    }
    const auto kiosk = site.canopy + glm::vec3(-3.9f, 0.0f, 1.25f);
    box(kSteel, kiosk + glm::vec3(0.0f, 0.65f, 0.0f), {0.25f, 1.30f, 0.28f});
    box(kTeal, kiosk + glm::vec3(0.0f, 1.38f, 0.0f), {0.86f, 0.62f, 0.17f});
    box(kIvory, kiosk + glm::vec3(0.0f, 1.42f, 0.10f), {0.105f, 0.32f, 0.03f});
}

void drawSecurity(const Site& site) {
    const glm::vec3 booth = site.booth();
    box(kSteel, booth + glm::vec3(0.0f, 0.13f, 0.0f), {3.5f, 0.26f, 3.55f});
    box(kIvory, booth + glm::vec3(0.0f, 1.45f, 0.0f), {2.9f, 2.4f, 2.9f});
    box(kGlass, booth + glm::vec3(0.0f, 1.65f, 1.47f), {1.98f, 1.0f, 0.11f});
    box(kGlass, booth + glm::vec3(-1.47f, 1.65f, 0.0f), {0.11f, 0.92f, 1.96f});
    box(kRoof, booth + glm::vec3(0.0f, 2.71f, 0.0f), {3.4f, 0.25f, 3.45f});
    const float z = site.halfDepth - 3.2f;
    box(kSteel, {-4.05f, 0.52f, z}, {0.57f, 1.04f, 0.66f});
    // Park the striped arm upright so the visitor route stays open.
    box(kIvory, {-4.05f, 2.33f, z}, {0.135f, 3.12f, 0.15f});
    for (int band = 0; band < 5; ++band) {
        box({0.78f, 0.16f, 0.10f}, {-4.05f, 1.02f + 0.61f * band, z}, {0.149f, 0.27f, 0.164f});
    }
}

// Rows of a 3-by-5 block alphabet, encoded as three-bit masks.
constexpr std::array<std::string_view, 26> kLetters{{
    "25755", "65656", "34443", "65556", "74647", "74644", "34553",
    "55755", "72227", "11152", "55655", "44447", "57755", "57775",
    "25552", "65644", "25573", "65655", "34216", "72222", "55557",
    "55552", "55775", "55255", "55222", "71247",
}};

std::string_view glyph(char letter) {
    if (letter >= 'A' && letter <= 'Z') return kLetters[letter - 'A'];
    if (letter == '1') return "26227";
    if (letter == '-') return "00700";
    return "00000";
}

void lettering(std::string_view label, float cell, bool normals) {
    const float width = (label.size() * 4 - 1) * cell;
    color(kInk);
    surface::Mesh mesh(normals);
    glBegin(GL_QUADS);
    for (std::size_t index = 0; index < label.size(); ++index) {
        const auto glyphRows = glyph(label[index]);
        std::array<int, 5> rows{};
        for (int r = 0; r < 5; ++r) rows[r] = glyphRows[r] - '0';
        // Merge each solid block into one quad so shared pixels don't need
        // four extra vertices and four more normal lines apiece.
        for (int row = 0; row < 5; ++row) {
            for (int col = 0; col < 3; ++col) {
                if (!(rows[row] & (4 >> col))) continue;
                int mask = 0, end = col;
                while (end < 3 && (rows[row] & (4 >> end))) mask |= 4 >> end++;
                int bottom = row;
                while (bottom < 5 && (rows[bottom] & mask) == mask) rows[bottom++] &= ~mask;
                const float x = (4 * index + col) * cell - width / 2.0f;
                const float right = x + (end - col) * cell;
                const float y = (3 - bottom) * cell, top = (3 - row) * cell;
                mesh.quad({x, y, 0}, {right, y, 0}, {right, top, 0}, {x, top, 0});
            }
        }
    }
    glEnd();
    mesh.drawNormals(cell * 0.7f);
}

void placard(glm::vec3 position, std::string_view label, float cell, bool normals) {
    glPushMatrix();
    move(position);
    box(kIvory, {}, {(label.size() * 4 + 4) * cell, 8.0f * cell, 0.13f});
    move({0.0f, -0.5f * cell, 0.071f});
    lettering(label, cell, normals);
    glPopMatrix();
}

// A placard standing on two short posts.
void groundSign(glm::vec3 base, std::string_view label, float cell, bool normals) {
    for (float dx : {-2.7f, 2.7f})
        box(kSteel, base + glm::vec3(dx, 0.46f, 0.0f), {0.09f, 0.92f, 0.10f});
    placard(base + glm::vec3(0.0f, 0.83f, 0.0f), label, cell, normals);
}

// Signs are drawn with the lamps of their own area: the front or the rear half.
void drawGroundSigns(bool front, bool normals) {
    for (const auto& sign : kGroundSigns)
        if ((sign.base.z > 10.0f) == front) groundSign(sign.base, sign.label, sign.cell, normals);
}

// Cable-tray covers are flat strips just above the paving. Call inside GL_QUADS.
void cableRun(surface::Mesh& mesh, glm::vec3 start, glm::vec3 end, float width) {
    const auto along = glm::normalize(end - start) * (width / 2.0f);
    const auto across = glm::cross(glm::vec3(0.0f, 1.0f, 0.0f), along);
    const glm::vec3 a = start - along, b = end + along;  // overlap at the corners
    mesh.quad(a + across, a - across, b - across, b + across);
}

void drawPowerLinks(const Site& site, const PlotInfo& plot, bool normals) {
    constexpr float y = 0.092f;
    surface::Mesh mesh(normals);
    color(kConduit);
    glBegin(GL_QUADS);
    const float busZ = site.inverter.z - 0.9f;
    const float transformerX = site.transformer.x;
    for (int bank : {-1, 1}) {
        const float trunkX = site.fieldCabinet(bank, 0).x;
        for (int row = 0; row < kRackRows; ++row) {
            const float rowZ = site.rowCableZ(row);
            const float outerX = site.panel(bank, kRackColumns - 1, row).x;
            cableRun(mesh, {trunkX, y, rowZ}, {outerX, y, rowZ}, 0.19f);
            for (int column = 0; column < kRackColumns; ++column) {
                const auto rack = site.panel(bank, column, row);
                cableRun(mesh, {rack.x, y, rack.z - 0.80f}, {rack.x, y, rowZ}, 0.12f);
            }
        }
        cableRun(mesh, {trunkX, y, site.rowCableZ(kRackRows - 1)}, {trunkX, y, site.rowCableZ(0)}, 0.27f);
        const float destinationX = bank < 0 ? site.inverter.x : transformerX;
        cableRun(mesh, {trunkX, y, busZ}, {destinationX, y, busZ}, 0.27f);
    }
    cableRun(mesh, {site.inverter.x, y, busZ}, {transformerX, y, busZ}, 0.30f);
    const auto turbineCabinet = steam::switchgearPosition(plot);
    const float rearTie = site.transformer.z - 5.1f;
    cableRun(mesh, {turbineCabinet.x, y, turbineCabinet.z}, {turbineCabinet.x, y, rearTie}, 0.25f);
    cableRun(mesh, {turbineCabinet.x, y, rearTie}, {transformerX, y, rearTie}, 0.25f);
    cableRun(mesh, {transformerX, y, rearTie}, {transformerX, y, busZ}, 0.28f);

    const auto battery = site.batteryBank();
    const auto lever = site.powerLever();
    const float batteryBusZ = battery.z - 1.72f;
    cableRun(mesh, {transformerX, y, busZ}, {battery.x, y, batteryBusZ}, 0.28f);
    cableRun(mesh, {battery.x + kBatteryOffsets.back(), y, batteryBusZ},
             {lever.x, y, batteryBusZ}, 0.22f);
    for (float offset : kBatteryOffsets) {
        cableRun(mesh, {battery.x + offset, y, batteryBusZ}, {battery.x + offset, y, battery.z}, 0.16f);
    }
    cableRun(mesh, {lever.x, y, batteryBusZ}, {lever.x, y, lever.z}, 0.18f);

    // Turbines feed the right-hand trunk, which also powers the greenhouse.
    const auto front = kTurbines[0], back = kTurbines[1];
    cableRun(mesh, {13.8f, y, -16.15f}, {13.8f, y, front.z}, 0.25f);
    cableRun(mesh, {13.8f, y, front.z}, {front.x, y, front.z}, 0.25f);
    cableRun(mesh, {13.8f, y, back.z}, {back.x, y, back.z}, 0.25f);
    cableRun(mesh, {33.15f, y, 3.35f}, {33.15f, y, kGreenhouse.z - 5.0f}, 0.25f);
    // Solar field A feeds the charging cabinet, and the cabinet feeds the pad.
    const float cabinetZ = kDronePad.z - 5.2f;
    cableRun(mesh, {-33.15f, y, 3.35f}, {-33.15f, y, cabinetZ}, 0.25f);
    cableRun(mesh, {-33.15f, y, cabinetZ}, {kDronePad.x, y, cabinetZ}, 0.25f);
    cableRun(mesh, {kDronePad.x, y, cabinetZ}, {kDronePad.x, y, kDronePad.z - 3.3f}, 0.25f);
    glEnd();
    mesh.drawNormals(0.20f);
}

// Back left: mirrors stand on arcs around the steam tower.
std::vector<glm::vec3> heliostatPositions(glm::vec3 receiver) {
    std::vector<glm::vec3> positions;
    for (float radius = 17.0f; radius < 37.0f; radius += 4.8f) {
        // Step 3.9 m along each arc until it leaves the mirror field.
        for (float angle = 0.17f; ; angle += 3.9f / radius) {
            const glm::vec3 p{receiver.x - radius * std::cos(angle), 0.0f,
                              receiver.z - radius * std::sin(angle)};
            if (p.x > -14.5f || p.z < -42.5f) break;
            positions.push_back(p);
        }
    }
    return positions;
}

// The mirrors track the sun when sunDirection.y is above this.
constexpr float kTrackingHeight = 0.15f;

// A mirror sends sunlight to the receiver when its normal is halfway between
// the direction to the sun and the direction to the receiver.
glm::mat4 heliostatTransform(glm::vec3 base, glm::vec3 receiver, glm::vec3 sun) {
    const glm::vec3 pivot = base + glm::vec3(0.0f, 1.75f, 0.0f);
    const glm::vec3 halfway = sun + glm::normalize(receiver - pivot);
    // The mirrors lie flat at night.
    const float day = glm::smoothstep(0.0f, kTrackingHeight, sun.y);
    const glm::vec3 normal = glm::normalize(glm::mix(glm::vec3(0.0f, 1.0f, 0.0f), halfway, day));
    // Turning local +y to the normal: first tilt about x, then turn about y.
    auto m = glm::translate(glm::mat4(1.0f), pivot);
    m = glm::rotate(m, std::atan2(normal.x, normal.z), glm::vec3(0.0f, 1.0f, 0.0f));
    return glm::rotate(m, std::acos(normal.y), glm::vec3(1.0f, 0.0f, 0.0f));
}

// The post and the frame. drawMirrors adds the reflecting face.
void drawHeliostat(glm::vec3 base, const glm::mat4& mirror) {
    // Thin enough that its top corners stay behind a steep mirror.
    box(kSteel, base + glm::vec3(0.0f, 0.85f, 0.0f), {0.10f, 1.70f, 0.10f});
    glPushMatrix();
    glMultMatrixf(glm::value_ptr(mirror));
    box(kInk, {}, {2.60f, 0.08f, 2.00f});
    glPopMatrix();
}

// Back right: the rotor turns around its own hub.
void drawWindTurbine(glm::vec3 base, float angleDegrees) {
    glPushMatrix();
    move(base);
    box(kPaving, {0.0f, 0.15f, 0.0f}, {3.6f, 0.30f, 3.6f});
    surface::Material paint(surface::kPaint);
    color(kIvory);
    shapes::cylinder(0.55f, 11.0f, 16);
    move({0.0f, 11.0f, 0.0f});
    shapes::cylinder(0.40f, 11.0f, 16, false);
    move({0.0f, 11.3f, 0.0f});
    box(kIvory, {0.0f, 0.0f, 0.0f}, {1.1f, 1.1f, 2.8f});
    move({0.0f, 0.0f, 1.7f});
    glRotatef(angleDegrees, 0.0f, 0.0f, 1.0f);
    color(kAmber);
    shapes::sphere(0.55f, 10, 5);
    color(kIvory);
    for (int blade = 0; blade < 3; ++blade) {
        glPushMatrix();
        glRotatef(blade * 120.0f, 0.0f, 0.0f, 1.0f);
        glScalef(1.0f, 1.0f, 0.25f);  // a flattened cone makes a tapered blade
        shapes::cone(0.50f, 8.0f, 8);
        glPopMatrix();
    }
    glPopMatrix();
}

// Side left: landing pad and charging cabinet of the inspection drone.
void drawDronePad() {
    glPushMatrix();
    move(kDronePad);
    ground(kGravel, 0.0f, 0.0f, 8.0f, 14.0f, 0.012f);
    glPushMatrix();
    move({0.0f, 0.03f, 0.0f});
    color(kAmber);
    shapes::disk(3.4f, 32);
    move({0.0f, 0.02f, 0.0f});
    color(kDarkPaving);
    shapes::disk(3.1f, 32);
    glPopMatrix();
    // The letter H
    for (float x : {-0.9f, 0.9f}) box(kIvory, {x, 0.07f, 0.0f}, {0.45f, 0.04f, 2.8f});
    box(kIvory, {0.0f, 0.07f, 0.0f}, {1.35f, 0.04f, 0.45f});
    move({0.0f, 0.0f, -5.2f});
    switchgear();
    glPopMatrix();
}

// A propeller is a child of the drone. x and z are its corner of the frame.
glm::mat4 propellerTransform(float x, float z, float angleDegrees) {
    const auto m = glm::translate(glm::mat4(1.0f), glm::vec3(x, 0.14f, z));
    return glm::rotate(m, glm::radians(angleDegrees), glm::vec3(0.0f, 1.0f, 0.0f));
}

void drawDrone(const glm::mat4& drone, float propellerAngle) {
    glPushMatrix();
    glMultMatrixf(glm::value_ptr(drone));
    box(kConduit, {0.0f, 0.0f, 0.0f}, {0.60f, 0.26f, 0.90f});
    box(kInk, {0.0f, -0.20f, -0.30f}, {0.22f, 0.20f, 0.22f});  // camera
    box(kIvory, {0.0f, 0.02f, -0.46f}, {0.30f, 0.10f, 0.06f});
    for (float x : {-0.22f, 0.22f}) box(kInk, {x, -0.23f, 0.10f}, {0.05f, 0.20f, 0.70f});  // landing skids
    for (float x : {-0.75f, 0.75f}) {
        box(kSteel, {x * 0.5f, 0.05f, 0.0f}, {0.75f, 0.07f, 0.10f});
        box(kSteel, {x, 0.05f, 0.0f}, {0.08f, 0.07f, 1.50f});
        for (float z : {-0.75f, 0.75f}) {
            glPushMatrix();
            glMultMatrixf(glm::value_ptr(propellerTransform(x, z, propellerAngle)));
            box(kInk, {}, {0.90f, 0.025f, 0.09f});
            glPopMatrix();
        }
    }
    glPopMatrix();
}

// Side right: opaque parts of the greenhouse.
void drawGreenhouse() {
    glPushMatrix();
    move(kGreenhouse);
    ground(kGravel, 0.0f, 0.0f, 8.0f, 14.0f, 0.012f);
    box(kConduit, {0.0f, 0.20f, 0.0f}, {6.2f, 0.40f, 10.2f});
    move({0.0f, 0.4f, 0.0f});
    const float slope = glm::degrees(std::atan2(kGlassRidge - kGlassWall, 3.0f));
    const float rafter = std::hypot(3.0f, kGlassRidge - kGlassWall);
    for (float z : {-5.0f, -2.5f, 0.0f, 2.5f, 5.0f}) {
        for (float side : {-1.0f, 1.0f}) {
            box(kSteel, {side * 3.0f, kGlassWall / 2.0f, z}, {0.12f, kGlassWall, 0.12f});
            glPushMatrix();
            move({side * 1.5f, (kGlassWall + kGlassRidge) / 2.0f, z});
            glRotatef(-side * slope, 0.0f, 0.0f, 1.0f);
            box(kSteel, {}, {rafter, 0.10f, 0.10f});
            glPopMatrix();
        }
    }
    box(kSteel, {0.0f, kGlassRidge, 0.0f}, {0.14f, 0.14f, 10.1f});
    for (float x : {-1.9f, 0.0f, 1.9f}) {
        for (int plant = 0; plant < 6; ++plant) {
            glPushMatrix();
            move({x, 0.0f, (plant - 2.5f) * 1.55f});
            color(plant % 2 == 0 ? kPlanting : kGrassLight);
            shapes::cone(0.55f, 1.5f, 7);
            glPopMatrix();
        }
    }
    glPopMatrix();
}

// Transparent glass: result = alpha * glass + (1 - alpha) * what is already drawn.
// End with glPopAttrib.
void beginGlass() {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);  // one pane must not hide the pane behind it
    glColor4f(0.60f, 0.86f, 0.92f, 0.28f);
}

void drawControlRoomGlass(const Site& site, bool normals) {
    surface::Mesh mesh(normals);
    glPushMatrix();
    move(site.control);
    beginGlass();
    {
        surface::Material shiny(surface::kPolished);
        surface::grid(mesh, {kRoomLeft, kRoomSill, 6.66f}, {kRoomRight - kRoomLeft, 0.0f, 0.0f},
                      {0.0f, kRoomTop - kRoomSill, 0.0f}, glm::vec2(1.0f));
    }
    glPopAttrib();
    mesh.drawNormals(0.25f);
    glPopMatrix();
}

// Glass is blended over the finished scene, so draw() calls this last.
void drawGreenhouseGlass(bool normals) {
    constexpr float x = 3.0f, z = 5.0f, wall = kGlassWall, ridge = kGlassRidge;
    surface::Mesh mesh(normals);
    glPushMatrix();
    move(kGreenhouse + glm::vec3(0.0f, 0.4f, 0.0f));
    beginGlass();
    glBegin(GL_QUADS);
    // Side walls and roof
    mesh.quad({-x, 0, -z}, {-x, 0, z}, {-x, wall, z}, {-x, wall, -z});
    mesh.quad({x, 0, z}, {x, 0, -z}, {x, wall, -z}, {x, wall, z});
    mesh.quad({-x, wall, -z}, {-x, wall, z}, {0, ridge, z}, {0, ridge, -z});
    mesh.quad({x, wall, z}, {x, wall, -z}, {0, ridge, -z}, {0, ridge, z});
    // Front and back, each split at the ridge
    mesh.quad({-x, 0, z}, {0, 0, z}, {0, ridge, z}, {-x, wall, z});
    mesh.quad({0, 0, z}, {x, 0, z}, {x, wall, z}, {0, ridge, z});
    mesh.quad({0, 0, -z}, {-x, 0, -z}, {-x, wall, -z}, {0, ridge, -z});
    mesh.quad({x, 0, -z}, {0, 0, -z}, {0, ridge, -z}, {x, wall, -z});
    glEnd();
    glPopAttrib();
    mesh.drawNormals(0.5f);
    glPopMatrix();
}

void drawBatteryStorage(const Site& site, bool normals) {
    const auto bank = site.batteryBank();
    box(kSteel, bank + glm::vec3(0.0f, 0.12f, 0.0f), {6.3f, 0.24f, 2.8f});
    for (float offset : kBatteryOffsets) {
        const auto cabinet = bank + glm::vec3(offset, 0.0f, 0.0f);
        box(kIvory, cabinet + glm::vec3(0.0f, 1.30f, 0.0f), {1.78f, 2.16f, 1.92f});
        box(kTeal, cabinet + glm::vec3(0.0f, 2.42f, 0.0f), {1.87f, 0.12f, 2.0f});
        box(kRoof, cabinet + glm::vec3(0.0f, 1.33f, 0.98f), {1.53f, 1.81f, 0.09f});
        box(kIvory, cabinet + glm::vec3(0.57f, 1.37f, 1.05f), {0.08f, 0.37f, 0.08f});
        for (int vent = 0; vent < 4; ++vent) {
            box(kInk, cabinet + glm::vec3(-0.15f, 0.58f + 0.14f * vent, 1.03f),
                {0.89f, 0.06f, 0.06f});
        }
        placard(cabinet + glm::vec3(0.0f, 2.04f, 1.12f), "BATTERY", 0.052f, normals);
    }

    const auto lever = site.powerLever();
    box(kSteel, lever + glm::vec3(0.0f, 0.12f, 0.0f), {1.48f, 0.24f, 0.85f});
    box(kTeal, lever + glm::vec3(0.0f, 1.02f, 0.0f), {1.28f, 1.80f, 0.52f});
    box(kInk, lever + glm::vec3(0.0f, 1.40f, 0.28f), {1.13f, 0.68f, 0.10f});
    placard(lever + glm::vec3(0.0f, 2.02f, 0.31f), "PRESS B", 0.046f, normals);
    placard(lever + glm::vec3(-0.34f, 1.67f, 0.36f), "DIRECT", 0.023f, normals);
    placard(lever + glm::vec3(0.34f, 1.67f, 0.36f), "BATTERY", 0.023f, normals);
    placard(lever + glm::vec3(0.0f, 0.76f, 0.29f), "CHARGE", 0.028f, normals);
    box(kSteel, lever + glm::vec3(0.0f, 1.20f, 0.40f), {0.15f, 0.14f, 0.12f});
}

void drawStorageControls(glm::vec3 lever, float leverAngle, float charge) {
    glPushMatrix();
    move(lever);
    constexpr glm::vec3 pivot{0.0f, 1.20f, 0.39f};
    move(pivot);  // T(p): selector hinge
    glRotatef(leverAngle, 0.0f, 0.0f, 1.0f);  // R
    move(-pivot);  // T(-p)
    box(kIvory, pivot + glm::vec3(0.0f, 0.15f, 0.0f), {0.07f, 0.34f, 0.10f});
    box(kAmber, pivot + glm::vec3(0.0f, 0.34f, 0.0f), {0.20f, 0.14f, 0.17f});
    glPopMatrix();
    constexpr GLfloat lit[]{0.14f, 0.44f, 0.27f, 1.0f};
    constexpr GLfloat dark[]{0.0f, 0.0f, 0.0f, 1.0f};
    for (int segment = 0; segment < kChargeSegments; ++segment) {
        const bool charged = charge * kChargeSegments > segment;
        glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, charged ? lit : dark);
        box(charged ? kTeal : kInk, lever + glm::vec3((segment - 2) * 0.178f, 0.98f, 0.28f),
            {0.138f, 0.13f, 0.08f});
    }
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, dark);
}

float ease(float progress) {
    const float u = std::clamp(progress, 0.0f, 1.0f);
    return u * u * (3.0f - 2.0f * u);
}

// Seconds since the drone last took off.
float droneMissionTime(double seconds) {
    constexpr double cycle = kDroneFlightSeconds + kDroneChargeSeconds + kPropellerStartSeconds;
    return static_cast<float>(std::fmod(seconds, cycle));
}

bool droneCharging(float missionTime) {
    return missionTime >= kDroneFlightSeconds && missionTime < kDroneFlightSeconds + kDroneChargeSeconds;
}

// lift is 0 on the pad and 1 on the circle. It scales both the radius and the height.
glm::mat4 droneTransform(float missionTime) {
    constexpr float kStanding = 0.59f;  // the skids touch the letter H
    const float untilLanding = kDroneFlightSeconds - missionTime;
    const float lift = ease(std::min(missionTime, untilLanding) / kDroneClimbSeconds);
    const float angle = glm::radians(720.0f * ease(missionTime / kDroneFlightSeconds));
    const float cruise = 3.0f + 0.6f * std::sin(2.0f * angle);
    auto m = glm::translate(glm::mat4(1.0f), kDronePad);
    m = glm::rotate(m, angle, glm::vec3(0.0f, 1.0f, 0.0f));
    // The nose points along -z, the flight direction.
    m = glm::translate(m, glm::vec3(2.0f * lift, glm::mix(kStanding, cruise, lift), 0.0f));
    return glm::scale(m, glm::vec3(1.5f));
}

float workshopDoorAngle(float timeSeconds) {
    constexpr float cycle = 2.0f * (kWorkshopDoorHoldSeconds + kWorkshopDoorTravelSeconds);
    const float phase = std::fmod(timeSeconds, cycle);
    const float travelTime = std::min(phase - kWorkshopDoorHoldSeconds, cycle - phase);
    return glm::mix(kWorkshopDoorRestDegrees, kWorkshopDoorOpenDegrees,
                    ease(travelTime / kWorkshopDoorTravelSeconds));
}

float louverAngle(double seconds) {
    constexpr float kOpenDegrees = 52.0f;
    constexpr double kCycleSeconds = 12.0;
    constexpr double kTravelSeconds = 2.0;
    const double phase = std::fmod(seconds, kCycleSeconds);
    const double travel = std::min(phase, kCycleSeconds - 2.0 - phase);
    return -kOpenDegrees * ease(static_cast<float>(travel / kTravelSeconds));
}

class TurbineDrive {
public:
    void update(float dt, float sunlight) {
        const float target = kRatedShaftSpeed * sunlight;
        const float difference = speed_ - target;
        const float ramp = -std::expm1(-dt / kShaftResponseSeconds);
        angle_ = std::fmod(angle_ + target * dt + difference * kShaftResponseSeconds * ramp, 360.0f);
        speed_ += (target - speed_) * ramp;
        if (target == 0.0f && speed_ < 0.1f) speed_ = 0.0f;
    }

    float angle() const { return angle_; }

private:
    float speed_ = 0.0f;
    float angle_ = 0.0f;
};

struct CubicBezier {
    glm::vec2 p0;
    glm::vec2 p1;
    glm::vec2 p2;
    glm::vec2 p3;

    glm::vec2 position(float t) const {
        const float u = 1.0f - t;
        return u * u * u * p0 + 3.0f * u * u * t * p1 + 3.0f * u * t * t * p2 + t * t * t * p3;
    }

    glm::vec2 tangent(float t) const {
        const float u = 1.0f - t;
        return 3.0f * (u * u * (p1 - p0) + 2.0f * u * t * (p2 - p1) + t * t * (p3 - p2));
    }
};

// Plot-local XZ coordinates. Each anchor has equal and opposite control handles.
constexpr std::array<CubicBezier, 4> kCartRoute{{
    {{0.0f, -28.0f}, {6.0f, -28.0f}, {11.0f, -31.0f}, {11.0f, -35.0f}},
    {{11.0f, -35.0f}, {11.0f, -39.0f}, {6.0f, -42.0f}, {0.0f, -42.0f}},
    {{0.0f, -42.0f}, {-6.0f, -42.0f}, {-11.0f, -39.0f}, {-11.0f, -35.0f}},
    {{-11.0f, -35.0f}, {-11.0f, -31.0f}, {-6.0f, -28.0f}, {0.0f, -28.0f}},
}};

struct CartPose {
    glm::vec2 position;
    float headingDegrees;
};

CartPose cartPose(float timeSeconds) {
    const float progress = std::fmod(timeSeconds / kCartSegmentSeconds, float(kCartRoute.size()));
    const auto index = static_cast<std::size_t>(progress);
    const float t = progress - index;
    const auto& segment = kCartRoute[index];
    const auto direction = segment.tangent(t);
    // The cart's nose points along its local +Z axis.
    return {segment.position(t), glm::degrees(std::atan2(direction.x, direction.y))};
}

// The body, its lamp and its shadow all use this one matrix: T(position) R(heading).
glm::mat4 cartTransform(const CartPose& pose) {
    const auto place = glm::translate(glm::mat4(1.0f), {pose.position.x, 0.07f, pose.position.y});
    return glm::rotate(place, glm::radians(pose.headingDegrees), glm::vec3(0.0f, 1.0f, 0.0f));
}

void drawMaintenanceCart(const glm::mat4& cart, float wheelAngle, bool isNight) {
    glPushMatrix();
    glMultMatrixf(glm::value_ptr(cart));
    night::lens(night::kCool, kCartLamp, {0.90f, 0.16f, 0.14f}, isNight);
    box(kInk, {0.0f, 1.31f, 0.90f}, {0.70f, 0.14f, 0.10f});
    box(kInk, {0.0f, 0.35f, 0.0f}, {1.38f, 0.25f, 2.36f});
    box(kTeal, {0.0f, 0.57f, 0.0f}, {1.42f, 0.32f, 2.38f});
    box(kGlass, {0.0f, 0.91f, 0.48f}, {1.15f, 0.48f, 0.95f});
    box(kIvory, {0.0f, 1.19f, 0.48f}, {1.27f, 0.12f, 1.03f});
    box(kSteel, {0.0f, 0.82f, -0.62f}, {1.19f, 0.24f, 0.94f});
    box(kAmber, {0.0f, 0.98f, -0.62f}, {0.81f, 0.17f, 0.58f});
    for (float x : {-0.68f, 0.68f}) {
        box(kIvory, {x * 0.74f, 0.59f, 1.20f}, {0.24f, 0.13f, 0.07f});
        for (float z : {-0.79f, 0.79f}) {
            glPushMatrix();
            move({x, kCartWheelRadius, z});
            glRotatef(wheelAngle, 1.0f, 0.0f, 0.0f);
            const float outside = x < 0.0f ? -0.12f : 0.12f;
            box(kPaving, {outside, 0.085f, 0.0f}, {0.025f, 0.23f, 0.052f});
            move({-0.11f, 0.0f, 0.0f});
            glRotatef(-90.0f, 0.0f, 0.0f, 1.0f);
            color(kInk);
            shapes::cylinder(kCartWheelRadius, 0.22f, 12);
            glPopMatrix();
        }
    }
    glPopMatrix();
}

// The road follows the cart's curve. Its cells are about 1 m, so the headlamp shows.
void drawServiceRoad(bool normals) {
    constexpr int samples = 16;
    constexpr float halfWidth = 1.4f;
    surface::Mesh mesh(normals);
    color(kDarkPaving);
    for (const auto& segment : kCartRoute) {
        for (float edge : {0.0f, 1.0f}) {
            glBegin(GL_TRIANGLE_STRIP);
            for (int i = 0; i <= samples; ++i) {
                const float t = static_cast<float>(i) / samples;
                const auto middle = segment.position(t);
                const auto forward = glm::normalize(segment.tangent(t));
                const glm::vec2 left(forward.y, -forward.x);
                for (float side : {edge, edge - 1.0f}) {
                    const auto p = middle + side * halfWidth * left;
                    mesh.vertex({p.x, 0.07f, p.y}, {0.0f, 1.0f, 0.0f});
                }
            }
            glEnd();
        }
    }
    mesh.drawNormals(0.25f);
}

void drawCartRoute() {
    constexpr float height = 0.14f;
    constexpr int samples = 32;
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LINE_BIT | GL_POINT_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glLineWidth(2.0f);
    for (const auto& segment : kCartRoute) {
        color(kAmber);
        glBegin(GL_LINE_STRIP);
        for (int i = 0; i <= samples; ++i) {
            const auto point = segment.position(static_cast<float>(i) / samples);
            glVertex3f(point.x, height, point.y);
        }
        glEnd();
        color(kInk);
        glBegin(GL_LINE_STRIP);
        for (const auto point : {segment.p0, segment.p1, segment.p2, segment.p3}) {
            glVertex3f(point.x, height, point.y);
        }
        glEnd();
    }
    glPointSize(8.0f);
    color(kIvory);
    glBegin(GL_POINTS);
    for (const auto& segment : kCartRoute) {
        for (const auto point : {segment.p0, segment.p1, segment.p2}) {
            glVertex3f(point.x, height, point.y);
        }
    }
    glEnd();
    const auto midpoint = kCartRoute.front().position(0.5f);
    glPushMatrix();
    move({midpoint.x, height, midpoint.y});
    color({1.0f, 0.18f, 0.12f});
    shapes::sphere(0.18f, 12, 8);
    glPopMatrix();
    glPopAttrib();
}

float solarOutput(const citylab::Frame& frame) {
    // Ambient twilight can persist after the sun has set.
    return frame.sunDirection.y > 0.0f ? frame.daylight : 0.0f;
}

// Lamps on the battery circuit. The bulb sits 0.37 * size from its socket.
struct WorkLamp {
    glm::vec3 socket;
    float size;
    float direction;  // 1 stands on its socket, -1 hangs from it
    glm::vec3 bulb() const { return socket + glm::vec3(0.0f, direction * 0.37f * size, 0.0f); }
};

// Four for each solar field, then the steam cabinet, the transformer and the canopy.
std::array<WorkLamp, 12> workLamps(const Site& site, const PlotInfo& plot) {
    std::array<WorkLamp, 12> lamps{};
    for (int row = 0; row < kRackRows; ++row) {
        const float top = 1.815f * (row % 2 == 0 ? 0.75f : 0.82f);
        lamps[row] = {site.fieldCabinet(-1, row) + glm::vec3(0.0f, top, 0.0f), 0.66f, 1.0f};
        lamps[row + 4] = {site.fieldCabinet(1, row) + glm::vec3(0.0f, top, 0.0f), 0.66f, 1.0f};
    }
    lamps[8] = {steam::switchgearPosition(plot) + glm::vec3(0.0f, 1.05f, 0.0f), 0.62f, 1.0f};
    lamps[9] = {site.transformer + glm::vec3(3.9f, 3.0f, 0.0f), 0.80f, 1.0f};
    lamps[10] = {site.canopy + glm::vec3(-2.5f, 4.89f, 2.46f), 1.15f, -1.0f};
    lamps[11] = {site.canopy + glm::vec3(2.5f, 4.89f, 2.46f), 1.15f, -1.0f};
    return lamps;
}

void drawWorkLamps(const std::array<WorkLamp, 12>& lamps, bool powered, bool daylight) {
    constexpr GLfloat dim[]{0.06f, 0.08f, 0.10f, 1.0f};
    constexpr GLfloat glow[]{0.58f, 0.80f, 1.0f, 1.0f};
    constexpr GLfloat dark[]{0.0f, 0.0f, 0.0f, 1.0f};
    for (const auto& lamp : lamps) {
        glPushMatrix();
        move(lamp.socket);
        glScalef(lamp.size, lamp.direction * lamp.size, lamp.size);
        color(kInk);
        shapes::cylinder(0.27f, 0.17f, 8);
        move({0.0f, 0.37f, 0.0f});
        glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, powered ? (daylight ? dim : glow) : dark);
        color(powered ? Color{0.70f, 0.82f, 0.90f} : Color{0.16f, 0.20f, 0.23f});
        shapes::sphere(0.26f, 8, 4);
        glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, dark);
        glPopMatrix();
    }
}

// Glowing parts of the site lamps. The lit windows appear only at night.
void drawLampLenses(const Site& site, bool on) {
    night::lens(night::kWarm, site.canopyLamp(), {0.70f, 0.16f, 0.70f}, on);
    night::lens(night::kWarm, kGateLamp, {0.36f, 0.16f, 0.80f}, on);
    night::lens(night::kWarm, site.controlLamp(), {3.60f, 0.12f, 0.16f}, on);
    night::lens(night::kCool, site.workshopLamp(), {5.40f, 0.14f, 0.18f}, on);
    night::lens(night::kWarm, kGreenhouseLamp, {0.16f, 0.10f, 9.4f}, on);
    // Inside the control room: three screens and a ceiling light
    for (float x : {-1.4f, 0.0f, 1.4f})
        night::lens(0.8f * night::kCool, site.control + glm::vec3(5.25f + x, 1.62f, 4.65f), {1.15f, 0.72f, 0.06f}, on);
    night::lens(night::kWarm, site.control + glm::vec3(5.25f, 3.24f, 5.2f), {3.6f, 0.08f, 0.25f}, on);
    if (!on) return;
    const auto windowColor = 0.55f * night::kWarm;
    for (glm::vec2 window : {glm::vec2(-2.5f, 2.42f), glm::vec2(-1.5f, 6.52f), glm::vec2(2.5f, 6.52f)})
        night::lens(windowColor, site.control + glm::vec3(window.x * 2.63f, window.y, 6.78f), {2.20f, 1.26f, 0.06f}, on);
    night::lens(windowColor, site.booth() + glm::vec3(0.0f, 1.65f, 1.48f), {1.90f, 0.92f, 0.12f}, on);
}

// Simple boxes and prisms for everything that stands still. The shadow of a solid
// is only as detailed as the solid.
std::vector<shadow::Solid> stillSolids(const Site& site, const PlotInfo& plot, glm::vec3 receiver) {
    using shadow::standing;
    const glm::mat4 plain(1.0f);
    std::vector<shadow::Solid> solids;
    const auto add = [&](shadow::Solid solid) { solids.push_back(std::move(solid)); };

    // Buildings. The workshop roof rises toward the street.
    add(standing(site.control, {19.4f, 8.34f, 14.0f}));
    auto workshop = standing(site.workshop, {20.15f, 4.86f, 14.0f});
    workshop.top[0].y = workshop.top[1].y = 6.38f;
    add(workshop);
    add(standing(site.inverter, {10.6f, 4.8f, 9.2f}));
    add(standing(site.booth(), {3.4f, 2.83f, 3.45f}));
    for (float x : {-3.4f, 0.8f}) add(standing(site.control + glm::vec3(x, 0.0f, 7.9f), {0.19f, 3.1f, 0.19f}));

    // Entrance
    add(shadow::box(plain, site.canopy + glm::vec3(0.0f, 5.95f, 0.0f), {13.4f, 0.10f, 6.0f}));
    for (float x : {-5.8f, 5.8f})
        for (float z : {-2.3f, 2.3f}) add(standing(site.canopy + glm::vec3(x, 0.0f, z), {0.31f, kPostHeight, 0.31f}));
    for (float x : {-kLampBollard.x, kLampBollard.x}) {
        add(standing(site.canopy + glm::vec3(x, 0.0f, kLampBollard.y), {0.24f, 0.91f * kLampBollardHeight, 0.24f}));
        add(standing({x > 0.0f ? 3.0f : -3.0f, 0.0f, site.halfDepth - 2.65f}, {0.24f, 0.82f, 0.24f}));
        add(standing(site.canopy + glm::vec3(x > 0.0f ? 4.1f : -4.1f, 0.0f, -1.95f), {2.0f, 0.47f, 0.55f}));
        add(shadow::round(site.canopy + kVesselBase + glm::vec3(x > 0.0f ? 0.55f : -0.55f, 0.0f, 0.0f), 0.40f, 2.0f));
    }
    add(standing(site.canopy + kVesselBase, {2.35f, 0.46f, 1.18f}));
    add(standing(site.canopy + glm::vec3(-3.9f, 0.0f, 1.25f), {0.86f, 1.69f, 0.20f}));
    add(standing({-4.05f, 0.0f, site.halfDepth - 3.2f}, {0.30f, 3.9f, 0.30f}));
    add(standing(kGateMast, {0.14f, 4.1f, 0.14f}));

    // Solar fields
    for (int bank : {-1, 1}) {
        for (int row = 0; row < kRackRows; ++row) {
            for (int column = 0; column < kRackColumns; ++column) {
                const auto rack = site.panel(bank, column, row);
                auto panel = glm::translate(plain, rack + glm::vec3(0.0f, 0.0f, kPanelHalfDepth));
                panel = glm::rotate(panel, glm::radians(kTilt), glm::vec3(1.0f, 0.0f, 0.0f));
                add(shadow::box(panel, {0.0f, 0.07f, -kPanelHalfDepth}, {4.3f, 0.14f, 3.0f}));
                for (float x : {-1.56f, 1.56f}) add(standing({rack.x + x, 0.0f, rack.z}, {0.18f, 2.3f, 0.28f}));
            }
            add(standing(site.fieldCabinet(bank, row), {0.70f, 1.45f, 1.10f}));
        }
    }

    // Electrical and steam yard
    add(standing(site.transformer + glm::vec3(-2.7f, 0.0f, 0.0f), {4.1f, 3.7f, 4.0f}));
    add(standing(site.transformer + glm::vec3(2.3f, 0.0f, 0.0f), {4.9f, 2.7f, 1.6f}));
    add(standing(site.batteryBank(), {5.9f, 2.48f, 2.0f}));
    add(standing(site.powerLever(), {1.28f, 2.1f, 0.60f}));
    add(standing(steam::switchgearPosition(plot), {1.1f, 1.05f, 0.5f}));
    const glm::vec3 tower(receiver.x, 0.0f, receiver.z);
    for (float x : {-1.08f, 1.08f})
        for (float z : {-1.08f, 1.08f}) add(standing(tower + glm::vec3(x, 0.0f, z), {0.16f, 7.2f, 0.16f}));
    add(shadow::box(plain, tower + glm::vec3(0.0f, 7.2f, 0.0f), {3.0f, 0.16f, 3.0f}));
    add(shadow::round(tower + glm::vec3(0.0f, 7.3f, 0.0f), 0.95f, 1.6f));
    add(standing({tower.x, 0.0f, -16.1f}, {1.9f, 1.8f, 5.6f}));
    add(standing({4.5f, 0.0f, -0.47f * site.halfDepth}, {1.88f, 0.26f, 1.88f}));

    // Reserve plots
    for (float x : {-2.16f, 2.16f}) add(shadow::round({x, 0.0f, -35.0f}, 1.68f, 3.45f));
    add(shadow::box(plain, {0.0f, 2.66f, -30.0f}, {0.74f, 0.20f, 10.0f}));
    for (auto turbine : kTurbines) add(standing(turbine, {0.9f, 22.0f, 0.9f}));
    add(standing(kDronePad + glm::vec3(0.0f, 0.0f, -5.2f), {1.65f, 1.85f, 0.99f}));
    add(standing(kGreenhouse, {6.2f, 0.40f, 10.2f}));
    for (float x : {-1.9f, 0.0f, 1.9f}) add(standing(kGreenhouse + glm::vec3(x, 0.0f, 0.0f), {0.7f, 1.7f, 9.0f}));
    for (glm::vec2 beam : {glm::vec2(0.0f, 4.2f), glm::vec2(-3.0f, 2.8f), glm::vec2(3.0f, 2.8f)})
        add(shadow::box(plain, kGreenhouse + glm::vec3(beam, 0.0f), {0.14f, 0.14f, 10.1f}));

    for (int side : {-1, 1}) {
        for (auto t : kTrees) {
            const glm::vec3 base(side * t.x * site.halfWidth, 0.0f, t.y * site.halfDepth);
            add(standing(base, {0.28f, 2.2f * t.z, 0.28f}));
            add(shadow::round(base + glm::vec3(0.0f, 2.1f * t.z, -0.1f), 1.35f * t.z, 0.9f * t.z));
        }
    }
    for (const auto& sign : kGroundSigns) {
        const float width = (sign.label.size() * 4 + 4) * sign.cell;
        add(shadow::box(plain, sign.base + glm::vec3(0.0f, 0.83f, 0.0f), {width, 8.0f * sign.cell, 0.13f}));
    }
    return solids;
}

// The plant is drawn in areas so that each one gets its own lamps.
void drawYard(const Site& site, const PlotInfo& plot, bool normals) {
    drawGrounds(site);
    drawInverterHall(site.inverter, normals);
    placard(site.inverter + glm::vec3(0.0f, 4.05f, 4.59f), "INVERTER ROOM", 0.15f, normals);
    drawTransformerPad(site.transformer, normals);
    placard(site.transformer + glm::vec3(0.0f, 1.25f, 4.42f), "TRANSFORMER PAD", 0.15f, normals);
    drawServiceRoad(normals);
    steam::draw(plot, normals);
    drawPowerLinks(site, plot, normals);
    drawBatteryStorage(site, normals);
    drawGroundSigns(false, normals);
}

void drawEntrance(const Site& site, const Textures& textures, bool normals) {
    drawEntryCanopy(site.canopy, textures.membrane, normals);
    placard(site.canopy + glm::vec3(0.0f, 5.11f, 2.75f), "SOLAR VISITOR CANOPY", 0.10f, normals);
    drawVisitorFurniture(site);
    drawSecurity(site);
    for (float x : {-3.0f, 3.0f}) bollard(x, site.halfDepth - 2.65f, 0.90f);
    box(kInk, kGateMast + glm::vec3(0.0f, 2.05f, 0.0f), {0.14f, 4.1f, 0.14f});
    box(kInk, kGateLamp + glm::vec3(0.0f, 0.12f, 0.0f), {0.44f, 0.10f, 0.90f});
}

void drawBuildings(const Site& site, const Textures& textures, bool normals) {
    drawFrontPaths(site, textures.paver, normals);
    drawControlBuilding(site.control, textures, normals);
    placard(site.control + glm::vec3(0.0f, 7.8f, 7.04f), "CONTROL OFFICE", 0.21f, normals);
    drawWorkshop(site.workshop, textures.cladding, normals);
    placard(site.workshop + glm::vec3(0.0f, 5.03f, 7.02f), "MAINTENANCE", 0.22f, normals);
}

void drawGardens(bool normals) {
    drawDronePad();
    drawGreenhouse();
    drawGroundSigns(true, normals);
}

void solid(Context& ctx, glm::vec3 base, float width, float height, float depth) {
    ctx.addCollider(base + glm::vec3(-width / 2.0f, 0.0f, -depth / 2.0f),
                    base + glm::vec3(width / 2.0f, height, depth / 2.0f));
}

void registerColliders(Context& ctx, const Site& site) {
    solid(ctx, site.canopy + kVesselBase, 2.35f, 2.20f, 1.18f);
    solid(ctx, site.control, 17.8f, 8.3f, 13.2f);
    solid(ctx, site.inverter, 9.8f, 4.3f, 8.32f);
    solid(ctx, site.transformer, 10.2f, 4.1f, 7.8f);
    for (float offset : kBatteryOffsets) {
        solid(ctx, site.batteryBank() + glm::vec3(offset, 0.0f, 0.0f), 1.78f, 2.48f, 1.92f);
    }
    solid(ctx, site.powerLever(), 1.48f, 2.21f, 0.85f);
    solid(ctx, site.booth(), 2.9f, 2.7f, 2.9f);
    solid(ctx, {-4.05f, 0.0f, site.halfDepth - 3.2f}, 0.57f, 1.04f, 0.66f);
    solid(ctx, site.workshop, 19.0f, 4.7f, 13.0f);
    for (int side : {-1, 1}) {
        for (float z : {-2.3f, 2.3f}) {
            solid(ctx, site.canopy + glm::vec3(5.8f * side, 0.0f, z), 0.4f, kPostHeight, 0.4f);
        }
    }
    for (int bank : {-1, 1}) {
        for (int row = 0; row < kRackRows; ++row) {
            for (int column = 0; column < kRackColumns; ++column) {
                glm::vec3 panel = site.panel(bank, column, row);
                panel.y = 0.0f;
                solid(ctx, panel, 4.42f, 2.9f, 2.93f);
            }
            solid(ctx, site.fieldCabinet(bank, row), 0.66f, 1.82f, 1.22f);
        }
    }
    for (float x : {-kLampBollard.x, kLampBollard.x})
        solid(ctx, site.canopy + glm::vec3(x, 0.0f, kLampBollard.y), 0.3f, 1.1f, 0.3f);
    solid(ctx, kGateMast, 0.3f, 4.0f, 0.3f);
    for (auto turbine : kTurbines) solid(ctx, turbine, 1.2f, 22.0f, 1.2f);
    solid(ctx, kDronePad + glm::vec3(0.0f, 0.0f, -5.2f), 1.65f, 1.9f, 1.0f);
    solid(ctx, kGreenhouse, 6.2f, 4.2f, 10.2f);
}

// Spheres at two points worked out by hand in the report. They only match if the
// roof and the shadow code are right.
void drawMarkers(const Site& site) {
    color({1.0f, 0.10f, 0.10f});
    for (auto point : {site.canopy + entry::kMidpoint, kShadowMarker}) {
        glPushMatrix();
        move(point);
        shapes::sphere(0.18f, 12, 8);
        glPopMatrix();
    }
}

class SolarPlantZone : public Zone {
public:
    void init(Context& ctx) override {
        const Site site(ctx.plot());
        leverPosition_ = site.powerLever();
        tracker_.init(ctx, site);
        spray_.init(ctx);
        workshopPosition_ = site.workshop;
        inverterPosition_ = site.inverter;
        registerColliders(ctx, site);
        receiver_ = steam::receiverPosition(ctx.plot());
        heliostats_ = heliostatPositions(receiver_);
        workLamps_ = workLamps(site, ctx.plot());
        solids_ = stillSolids(site, ctx.plot(), receiver_);
        for (auto base : heliostats_) solid(ctx, base, 2.4f, 2.8f, 2.4f);
        steam::addColliders(ctx);
        citylab::TextureOptions clamped, noMipmaps;
        clamped.repeat = false;
        noMipmaps.mipmaps = false;
        textures_.paver = ctx.loadTexture("assets/paver.png");
        textures_.paverWithoutMipmaps = ctx.loadTexture("assets/paver.png", noMipmaps);
        textures_.membrane = ctx.loadTexture("assets/membrane.png");
        textures_.cladding = ctx.loadTexture("assets/cladding.png");
        textures_.sign = ctx.loadTexture("assets/sign.png", clamped);
        textures_.surroundings = ctx.loadTexture("assets/surroundings.png");
        scenery_ = glGenLists(kListCount);
        if (scenery_ == 0) throw std::runtime_error("Could not allocate the Team 25 display lists");
        for (bool normals : {false, true}) {
            const auto compile = [&](GLuint list, auto draw) {
                glNewList(scenery_ + list + normals, GL_COMPILE);
                draw();
                glEndList();
            };
            compile(kYard, [&] { drawYard(site, ctx.plot(), normals); spray_.drawFixture(); });
            compile(kEntrance, [&] { drawEntrance(site, textures_, normals); });
            compile(kMainPath, [&] { drawMainPath(site, normals); });
            compile(kBuildings, [&] { drawBuildings(site, textures_, normals); });
            compile(kGardens, [&] { drawGardens(normals); });
            for (int bank : {-1, 1}) {
                for (bool detailed : {false, true}) {
                    glNewList(fieldList(bank, normals, detailed), GL_COMPILE);
                    drawSolarField(site, bank, normals, detailed);
                    glEndList();
                }
            }
            for (bool flat : {false, true}) {
                glNewList(receiverList(normals, flat), GL_COMPILE);
                steam::drawReceiverShell(ctx.plot(), normals, flat);
                glEndList();
            }
        }
        glNewList(scenery_ + kLitFixtures, GL_COMPILE);
        drawWorkLamps(workLamps_, true, false);
        glEndList();
        glNewList(scenery_ + kDayFixtures, GL_COMPILE);
        drawWorkLamps(workLamps_, true, true);
        glEndList();
        glNewList(scenery_ + kUnlitFixtures, GL_COMPILE);
        drawWorkLamps(workLamps_, false, false);
        glEndList();
    }

    void update(const citylab::Frame& frame) override {
        tracker_.update(frame.time);
        const float sunlight = solarOutput(frame);
        storage_.update(frame.dt, sunlight);
        turbine_.update(frame.dt, sunlight);
        spray_.update(frame.dt);
        const float target = storage_.usingBattery() ? kBatteryLeverAngle : kDirectLeverAngle;
        leverElapsed_ = std::min(leverElapsed_ + frame.dt, kLeverTravelSeconds);
        leverAngle_ = glm::mix(leverStartAngle_, target, ease(leverElapsed_ / kLeverTravelSeconds));
        doorAngle_ = workshopDoorAngle(frame.time);
        louverAngle_ = louverAngle(frame.time);
        windAngle_ = static_cast<float>(std::fmod(frame.time * kTurbineSpeed, 360.0));
        droneTime_ = droneMissionTime(frame.time);
        // The propellers need two seconds to reach full speed or to stop.
        const float speedGoal = droneCharging(droneTime_) ? 0.0f : kPropellerSpeed;
        const float speedStep = kPropellerSpeed / kPropellerStartSeconds * frame.dt;
        propellerSpeed_ += std::clamp(speedGoal - propellerSpeed_, -speedStep, speedStep);
        propellerAngle_ = std::fmod(propellerAngle_ + propellerSpeed_ * frame.dt, 360.0f);
        const CartPose next = cartPose(frame.time);
        const float travel = glm::length(next.position - cart_.position);
        wheelAngle_ = std::fmod(wheelAngle_ + glm::degrees(travel / kCartWheelRadius), 360.0f);
        cart_ = next;
    }

    void onKey(int key) override {
        if (key == 'b') {
            storage_.toggleSource();
            leverStartAngle_ = leverAngle_;
            leverElapsed_ = 0.0f;
        }
        if (key == 'n') showNormals_ = !showNormals_;
        if (key == 'm') flatReceiver_ = !flatReceiver_;
        if (key == 'p') showRoute_ = !showRoute_;
        if (key == 'r') showRays_ = !showRays_;
        // Comparison views for the report
        if (key == 'l') lampAmbient_ = !lampAmbient_;
        if (key == 'i') mipmaps_ = !mipmaps_;
        if (key == 'c') cartSpot_ = (cartSpot_ + 1) % kCartSpots.size();
        if (key == 'k') showMarkers_ = !showMarkers_;
    }

    void reset() override {
        tracker_.reset();
        spray_.reset();
        turbine_ = TurbineDrive{};
        storage_ = BatteryStorage{};
        leverAngle_ = kDirectLeverAngle;
        leverStartAngle_ = kDirectLeverAngle;
        leverElapsed_ = kLeverTravelSeconds;
        doorAngle_ = kWorkshopDoorRestDegrees;
        louverAngle_ = 0.0f;
        windAngle_ = 0.0f;
        droneTime_ = 0.0f;
        propellerSpeed_ = kPropellerSpeed;
        propellerAngle_ = 0.0f;
        wheelAngle_ = 0.0f;
        cart_ = cartPose(0.0f);
        showRoute_ = false;
        showRays_ = false;
        showNormals_ = false;
        flatReceiver_ = false;
        lampAmbient_ = true;
        mipmaps_ = true;
        showMarkers_ = false;
        cartSpot_ = 0;
    }

    void draw(const Context& ctx) const override {
        const Site site(ctx.plot());
        const auto& frame = ctx.frame();
        const bool isNight = frame.daylight < kNightLevel;
        const bool powered = storage_.lightsPowered(solarOutput(frame));
        const auto cart = cartTransform(cart_);
        const auto drone = droneTransform(droneTime_);

        // The site lamps follow the daylight only. The work lamps also need power
        // from the source chosen with the B lever.
        const night::Fixture canopyLamp{night::kCanopy, site.canopyLamp(), isNight};
        const night::Fixture controlLamp{night::kWarmDoor, site.controlLamp(), isNight};
        const night::Fixture workshopLamp{night::kCoolDoor, site.workshopLamp(), isNight};
        // The headlight turns with the cart: w = 1 moves a point, w = 0 only turns a direction.
        night::Spot headlight = kCartSpots[cartSpot_];
        headlight.direction = glm::vec3(cart * glm::vec4(headlight.direction, 0.0f));
        const night::Fixture cartLamp{night::kCart, glm::vec3(cart * glm::vec4(kCartLamp, 1.0f)), isNight, headlight};
        const night::Fixture gateLamp{night::kGate, kGateLamp, isNight};
        const night::Fixture greenhouseLamp{night::kWarmDoor, kGreenhouseLamp, isNight};
        const auto workLamp = [&](int i) {
            return night::Fixture{night::kWork, workLamps_[i].bulb(), isNight && powered};
        };

        // Rear yard
        const night::Fixture unused{night::kWork, {}, false};
        night::lightArea({workLamp(8), workLamp(9), unused, cartLamp}, lampAmbient_);
        glCallList(scenery_ + kYard + showNormals_);
        glCallList(receiverList(showNormals_, flatReceiver_));
        drawStorageControls(leverPosition_, leverAngle_, storage_.charge());
        drawInverterLouvers(inverterPosition_, louverAngle_);
        drawMaintenanceCart(cart, wheelAngle_, isNight);
        steam::drawRotors(ctx.plot(), turbine_.angle());
        spray_.drawParticles();
        drawMirrors(frame);
        drawWindTurbine(kTurbines[0], windAngle_);
        drawWindTurbine(kTurbines[1], windAngle_ + 40.0f);
        if (showRoute_) drawCartRoute();

        // Solar fields. Keep the cell pattern at all distances. The small feet and
        // braces, and the normals, are only visible close to a bank.
        for (int bank : {-1, 1}) {
            const int first = bank < 0 ? 0 : 4;
            night::lightArea({workLamp(first), workLamp(first + 1), workLamp(first + 2), workLamp(first + 3)}, lampAmbient_);
            const glm::vec3 center{bank * 26.1f, kPanelHeight, -4.25f};
            const bool nearBank = glm::distance(frame.cameraPosition, center) < 25.0f;
            glCallList(fieldList(bank, showNormals_ && nearBank, nearBank && !showNormals_));
        }

        // Entrance
        night::lightArea({canopyLamp, gateLamp, workLamp(10), workLamp(11)}, lampAmbient_);
        glCallList(scenery_ + kEntrance + showNormals_);
        {
            surface::Textured image(mipmaps_ ? textures_.paver : textures_.paverWithoutMipmaps);
            glCallList(scenery_ + kMainPath + showNormals_);
        }
        tracker_.draw(showNormals_, isNight);

        // Greenhouse and drone pad
        night::lightArea({greenhouseLamp, controlLamp, workshopLamp, cartLamp}, lampAmbient_);
        glCallList(scenery_ + kGardens + showNormals_);
        drawDrone(drone, propellerAngle_);
        // On the cabinet: amber while the drone charges, green otherwise.
        const glm::vec3 beacon = droneCharging(droneTime_) ? glm::vec3(1.0f, 0.50f, 0.05f) : glm::vec3(0.15f, 1.0f, 0.35f);
        night::lens(beacon, kDronePad + glm::vec3(0.0f, 1.92f, -5.2f), {0.40f, 0.20f, 0.40f}, isNight);

        // Main buildings. These four stay in place for the rest of the frame.
        night::lightArea({canopyLamp, controlLamp, workshopLamp, cartLamp}, lampAmbient_);
        glCallList(scenery_ + kBuildings + showNormals_);
        drawWorkshopDoor(workshopPosition_, doorAngle_);
        glCallList(scenery_ + (powered ? (isNight ? kLitFixtures : kDayFixtures) : kUnlitFixtures));
        drawLampLenses(site, isNight);
        if (showMarkers_) drawMarkers(site);

        // Blended surfaces come last: shadows on the ground, then the glass.
        drawShadows(site, cart, drone, frame.sunDirection, isNight);
        // Glass goes from back to front, so the farther building is first.
        const auto away = [&](glm::vec3 place) { return glm::distance(frame.cameraPosition, place); };
        const bool greenhouseFirst = away(kGreenhouse) > away(site.control);
        if (greenhouseFirst) drawGreenhouseGlass(showNormals_);
        drawControlRoomGlass(site, showNormals_);
        if (!greenhouseFirst) drawGreenhouseGlass(showNormals_);
    }

private:
    void drawMirrors(const citylab::Frame& frame) const {
        std::vector<glm::mat4> mirrors;
        for (auto base : heliostats_) {
            mirrors.push_back(heliostatTransform(base, receiver_, frame.sunDirection));
            drawHeliostat(base, mirrors.back());
        }

        // A mirror shows the picture, not its own colour, so lighting is off here.
        // The picture was taken by day and is darkened at night.
        surface::Mesh faces(showNormals_);
        glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LINE_BIT);
        glDisable(GL_LIGHTING);
        const auto tint = glm::mix(glm::vec3(0.10f, 0.13f, 0.22f), glm::vec3(1.0f), frame.daylight);
        glColor3fv(glm::value_ptr(tint));
        {
            surface::Textured picture(textures_.surroundings);
            for (const auto& mirror : mirrors) reflection::drawFace(faces, mirror, frame.cameraPosition);
        }
        if (showRays_) {
            glLineWidth(2.0f);
            glBegin(GL_LINES);
            for (const auto& mirror : mirrors)
                reflection::drawRays(mirror, receiver_, frame.sunDirection, frame.sunDirection.y > kTrackingHeight);
            glEnd();
        }
        glPopAttrib();
        faces.drawNormals(0.20f);
    }

    // The still solids were built once. The moving ones follow the matrices of this frame.
    void drawShadows(const Site& site, const glm::mat4& cart, const glm::mat4& drone, glm::vec3 sun, bool isNight) const {
        auto solids = solids_;
        const auto add = [&](const glm::mat4& model, glm::vec3 center, glm::vec3 size) {
            solids.push_back(shadow::box(model, center, size));
        };
        for (auto& solid : tracker_.solids()) solids.push_back(solid);
        add(cart, {0.0f, 0.37f, 0.0f}, {1.42f, 0.74f, 2.38f});
        add(cart, {0.0f, 0.98f, 0.48f}, {1.27f, 0.55f, 1.03f});
        // The drone needs its real parts: one box would give a plain square.
        add(drone, {}, {0.60f, 0.26f, 0.90f});
        add(drone, {0.0f, 0.05f, 0.0f}, {1.50f, 0.07f, 0.10f});
        for (float x : {-0.75f, 0.75f}) {
            add(drone, {x, 0.05f, 0.0f}, {0.08f, 0.07f, 1.50f});
            for (float z : {-0.75f, 0.75f})
                add(drone * propellerTransform(x, z, propellerAngle_), {}, {0.90f, 0.025f, 0.09f});
        }
        for (auto base : heliostats_) {
            add(heliostatTransform(base, receiver_, sun), {0.0f, 0.02f, 0.0f}, {2.60f, 0.13f, 2.00f});
            solids.push_back(shadow::standing(base, {0.10f, 1.7f, 0.10f}));
        }
        for (std::size_t i = 0; i < kTurbines.size(); ++i) {
            const auto hub = glm::translate(glm::mat4(1.0f), kTurbines[i] + glm::vec3(0.0f, 22.3f, 1.7f));
            for (int blade = 0; blade < 3; ++blade) {
                const float angle = windAngle_ + 40.0f * i + 120.0f * blade;
                add(glm::rotate(hub, glm::radians(angle), glm::vec3(0.0f, 0.0f, 1.0f)), {0.0f, 4.0f, 0.0f}, {0.55f, 8.0f, 0.20f});
            }
        }

        const glm::vec2 halfPlot(site.halfWidth, site.halfDepth);
        if (sun.y > 0.05f && !isNight) {
            const float darkness = 0.45f * glm::smoothstep(0.05f, 0.20f, sun.y);
            shadow::Painter(glm::vec4(sun, 0.0f), darkness, halfPlot).paint(solids);
        }
        if (isNight) {
            for (auto lamp : {site.canopyLamp(), kGateLamp, site.controlLamp(), site.workshopLamp()})
                shadow::Painter(glm::vec4(lamp, 1.0f), 0.55f, halfPlot).paint(solids);
        }
    }

    // The site, shell and each solar bank can switch detail independently.
    GLuint fieldList(int bank, bool normals, bool detailed) const {
        return scenery_ + 9 + (bank > 0 ? 4 : 0) + 2 * normals + detailed;
    }
    GLuint receiverList(bool normals, bool flat) const {
        return scenery_ + 2 + 2 * normals + flat;
    }
    static constexpr GLuint kLitFixtures = 6;
    static constexpr GLuint kUnlitFixtures = 7;
    static constexpr GLuint kDayFixtures = 8;
    // Two lists each: without and with normal lines.
    static constexpr GLuint kYard = 0, kEntrance = 17, kMainPath = 19, kBuildings = 21, kGardens = 23;
    static constexpr GLuint kListCount = 25;
    bool showNormals_ = false;
    bool flatReceiver_ = false;
    bool lampAmbient_ = true;
    bool mipmaps_ = true;
    bool showMarkers_ = false;
    std::size_t cartSpot_ = 0;
    Textures textures_;
    GLuint scenery_ = 0;
    glm::vec3 leverPosition_{0.0f};
    SolarTracker tracker_;
    CoolingSpray spray_;
    TurbineDrive turbine_;
    glm::vec3 workshopPosition_{0.0f};
    glm::vec3 inverterPosition_{0.0f};
    BatteryStorage storage_;
    float leverAngle_ = kDirectLeverAngle;
    float leverStartAngle_ = kDirectLeverAngle;
    float leverElapsed_ = kLeverTravelSeconds;
    float doorAngle_ = kWorkshopDoorRestDegrees;
    float louverAngle_ = 0.0f;
    float windAngle_ = 0.0f;
    float droneTime_ = 0.0f;
    float propellerSpeed_ = kPropellerSpeed;
    float propellerAngle_ = 0.0f;
    glm::vec3 receiver_{0.0f};
    std::vector<glm::vec3> heliostats_;
    std::array<WorkLamp, 12> workLamps_{};
    std::vector<shadow::Solid> solids_;
    float wheelAngle_ = 0.0f;
    CartPose cart_ = cartPose(0.0f);
    bool showRoute_ = false;
    bool showRays_ = false;
};

}  // namespace
}  // namespace team25

CITYLAB_REGISTER_ZONE(team25::SolarPlantZone);
