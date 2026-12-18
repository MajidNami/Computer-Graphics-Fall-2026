#include <citylab/CityLab.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <string>

namespace team13 {
namespace {
using namespace citylab;
constexpr float kPi = 3.141592654f;
constexpr int kCabins = 12;
constexpr int kTrackSegments = 48;
constexpr int kTreeDepth = 3;  // recursion depth of the fractal tree
constexpr float kWheelRadius = 11.5f;
constexpr float kWheelHeight = 15.5f;
const glm::vec3 kNavy{0.07f, 0.17f, 0.25f};
const glm::vec3 kTeal{0.04f, 0.61f, 0.62f};
const glm::vec3 kCoral{0.94f, 0.29f, 0.22f};
const glm::vec3 kGold{1.0f, 0.72f, 0.23f};
const glm::vec3 kCream{0.96f, 0.91f, 0.77f};
const glm::vec3 kSteel{0.60f, 0.73f, 0.75f};
// Attraction positions in the park's design coordinate system.
constexpr float kWheelX = 0.0f;
constexpr float kWheelZ = -29.0f;
constexpr float kCoasterX = -24.0f;
constexpr float kCoasterZ = 0.5f;
constexpr float kCarouselX = 24.0f;
constexpr float kCarouselZ = 0.0f;
constexpr float kBumperX = 24.0f;
constexpr float kBumperZ = -27.0f;
// One record per fenced ride: drawing and colliders both read it.
struct Enclosure {
    float halfWidth, halfDepth, opening;
};
constexpr Enclosure kWheelPen{14.5f, 6.0f, 4.0f};
constexpr Enclosure kCoasterPen{12.5f, 22.5f, 5.0f};
constexpr Enclosure kCarouselPen{9.0f, 9.0f, 4.0f};
constexpr Enclosure kBumperPen{8.8f, 7.6f, 4.0f};
constexpr float kFenceHeight = 1.4f;

constexpr float kTrackHalfWidth = 10.2f;
constexpr float kTrackHalfDepth = 20.0f;
constexpr float kTrackLowY = 1.15f;
constexpr float kBoardingBlendStart = 0.72f;
constexpr float kBoardingBlendEnd = 0.90f;
constexpr float kBoardingBlendWidth = kBoardingBlendEnd - kBoardingBlendStart;
constexpr float kBoardingTrackZ = kTrackHalfDepth * (kBoardingBlendStart + kBoardingBlendWidth / 2);
constexpr float kCoasterGroundY = 0.08f;
constexpr float kStationBackZ = kBoardingTrackZ + 1.0f;
constexpr float kStationDeckY = kTrackLowY + 0.075f;  // boarding height at the car floor
constexpr float kStationHalfWidth = 4.2f;
constexpr int kStationSteps = 3;
constexpr float kStationStepDepth = 0.48f;
constexpr float kStationStepWidth = 4.0f;
constexpr float kStationFrontZ = kCoasterPen.halfDepth - 0.2f - kStationSteps * kStationStepDepth;
constexpr float kStationDepth = kStationFrontZ - kStationBackZ;
constexpr float kStationCenterZ = (kStationBackZ + kStationFrontZ) / 2;

struct StationTread {
    float z;
    float height;
};

constexpr StationTread stationTread(int step) {
    return {kStationFrontZ + (step + 0.5f) * kStationStepDepth,
            kStationDeckY - (step + 1) * (kStationDeckY - kCoasterGroundY) / (kStationSteps + 1)};
}
// Layout grid for the park furniture
constexpr float kLampX = 6.3f;         // lamp rows beside the main promenade
constexpr float kLampSpacing = 18.0f;  // one lamp every 18 m, benches halfway between
constexpr float kBenchX = 8.0f;
constexpr float kGardenX = 12.5f;  // garden east of the promenade
constexpr float kEdgeTreeX = 37.0f;
constexpr float kEdgeTreeSpacing = 11.0f;
constexpr float kTicketX = -25.0f;  // ticket plaza, left of the entrance
constexpr float kTicketZ = 38.0f;
constexpr float kColumnX = 9.0f;  // turned columns flanking the gate
constexpr float kColumnZ = 42.0f;
constexpr int kStalls = 6;  // rear food avenue
constexpr float kStallX0 = -30.0f, kStallSpacing = 12.0f, kStallZ = -45.0f;
constexpr float kFountainZ = 19.0f;
constexpr float kTowerX = 29.0f, kTowerZ = 20.0f;  // leaning tower
constexpr float kGateZ = 45.0f;                    // entrance arch
constexpr float kOuterHalfWidth = 38.5f, kOuterHalfDepth = 48.5f;
constexpr float kBackFenceLength = 76.0f;
constexpr float kFrontFenceX = 22.0f, kFrontFenceZ = 48.0f, kFrontFenceLength = 32.0f;

void color(const glm::vec3& value) { glColor3f(value.x, value.y, value.z); }

void box(float x, float y, float z, float width, float height, float depth,
         const glm::vec3& tint) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(width, height, depth);
    color(tint);
    shapes::box(1, 1, 1);
    glPopMatrix();
}

void cylinder(float x, float y, float z, float radius, float height,
              const glm::vec3& tint, int slices = 12) {
    glPushMatrix();
    glTranslatef(x, y, z);
    color(tint);
    shapes::cylinder(radius, height, slices);
    glPopMatrix();
}

void beam(const glm::vec3& start, const glm::vec3& end, float thickness,
          const glm::vec3& tint) {
    const glm::vec3 delta = end - start;
    const float length = glm::length(delta);
    if (length < 0.0001f) return;
    glPushMatrix();
    glTranslatef(start.x, start.y, start.z);
    const glm::vec3 axis = glm::cross(glm::vec3(0, 1, 0), delta);
    if (glm::length(axis) > 0.0001f)
        glRotatef(std::acos(std::clamp(delta.y / length, -1.0f, 1.0f)) * 180 / kPi,
                  axis.x, axis.y, axis.z);
    else if (delta.y < 0) glRotatef(180, 1, 0, 0);
    box(0, length * 0.5f, 0, thickness, length, thickness, tint);
    glPopMatrix();
}

// Handmade closed roof: twelve sloping faces and twelve underside triangles.
void drawCanopy(float radius, float height, const glm::vec3& accent) {
    constexpr int kPanels = 12;
    glNormal3f(0.0f, 1.0f, 0.0f);
    glBegin(GL_TRIANGLES);
    for (int panel = 0; panel < kPanels; ++panel) {
        const float first = 2 * kPi * panel / kPanels;
        const float next = 2 * kPi * (panel + 1) / kPanels;
        const float firstRadius = radius * (panel % 2 == 0 ? 1.0f : 0.92f);
        const float nextRadius = radius * (panel % 2 == 0 ? 0.92f : 1.0f);
        const float middle = (first + next) * 0.5f;
        const float normalLength = std::sqrt(height * height + radius * radius);
        color(panel % 2 == 0 ? accent : kCream);
        glNormal3f(height * std::cos(middle) / normalLength, radius / normalLength,
                   height * std::sin(middle) / normalLength);
        glVertex3f(0, height, 0);
        glVertex3f(nextRadius * std::cos(next), 0, nextRadius * std::sin(next));
        glVertex3f(firstRadius * std::cos(first), 0, firstRadius * std::sin(first));
        color(kCream);
        glNormal3f(0, -1, 0);
        glVertex3f(0, 0, 0);
        glVertex3f(firstRadius * std::cos(first), 0, firstRadius * std::sin(first));
        glVertex3f(nextRadius * std::cos(next), 0, nextRadius * std::sin(next));
    }
    glEnd();
}

// Handmade closed six-sided roof profile with a flat ridge and bevelled eaves.
void drawPrismRoof() {
    const std::array<glm::vec2, 6> profile{{{-1, 0}, {1, 0}, {1, 0.35f},
                                          {0.25f, 1}, {-0.25f, 1}, {-1, 0.35f}}};
    glNormal3f(0.0f, 1.0f, 0.0f);
    color(kCoral);
    glBegin(GL_TRIANGLES);
    for (std::size_t edge = 0; edge < profile.size(); ++edge) {
        const auto& first = profile[edge];
        const auto& next = profile[(edge + 1) % profile.size()];
        glNormal3f(0, 0, 1);
        glVertex3f(0, 0.35f, 1);
        glVertex3f(first.x, first.y, 1);
        glVertex3f(next.x, next.y, 1);
        glNormal3f(0, 0, -1);
        glVertex3f(0, 0.35f, -1);
        glVertex3f(next.x, next.y, -1);
        glVertex3f(first.x, first.y, -1);
    }
    glEnd();
    glNormal3f(0.0f, 1.0f, 0.0f);
    glBegin(GL_QUADS);
    for (std::size_t edge = 0; edge < profile.size(); ++edge) {
        const auto& first = profile[edge];
        const auto& next = profile[(edge + 1) % profile.size()];
        const glm::vec2 normal = glm::normalize(glm::vec2(next.y - first.y, first.x - next.x));
        glNormal3f(normal.x, normal.y, 0);
        glVertex3f(first.x, first.y, 1);
        glVertex3f(first.x, first.y, -1);
        glVertex3f(next.x, next.y, -1);
        glVertex3f(next.x, next.y, 1);
    }
    glEnd();
}

void drawFenceSegment(float length) {
    box(0, 0.65f, 0, length, 0.10f, 0.10f, kTeal);
    box(0, 1.25f, 0, length, 0.12f, 0.12f, kTeal);
    const int posts = std::max(2, static_cast<int>(length / 3.0f));
    for (int post = 0; post <= posts; ++post)
        box(-length / 2 + length * post / posts, 0.65f, 0, 0.09f, 1.3f, 0.09f, kNavy);
}

void fence(float x, float z, float length, float yaw = 0) {
    glPushMatrix();
    glTranslatef(x, 0.05f, z);
    glRotatef(yaw, 0, 1, 0);
    drawFenceSegment(length);
    glPopMatrix();
}

// Boom barrier: the arm is hinged on top of its post and swung open around that hinge.
void drawBarrier(float openAngle) {
    constexpr float kHingeHeight = 1.0f;
    constexpr float kArmLength = 2.2f;
    box(0, kHingeHeight / 2, 0, 0.3f, kHingeHeight, 0.3f, kNavy);  // post
    glPushMatrix();
    glTranslatef(0, kHingeHeight, 0);                                        // T(p): p = hinge on top of the post
    glRotatef(openAngle, 0, 0, 1);                                           // R: raise the arm
    glTranslatef(0, -kHingeHeight, 0);                                       // T(-p)
    box(kArmLength / 2, kHingeHeight, 0, kArmLength, 0.12f, 0.12f, kCoral);  // arm along +x
    glPopMatrix();
}

void enclosure(float halfWidth, float halfDepth, float opening) {
    fence(0, -halfDepth, halfWidth * 2);
    fence(-halfWidth, 0, halfDepth * 2, 90);
    fence(halfWidth, 0, halfDepth * 2, 90);
    const float length = halfWidth - opening / 2;
    fence(-(halfWidth + opening / 2) / 2, halfDepth, length);
    fence((halfWidth + opening / 2) / 2, halfDepth, length);
    // Open boom barrier beside the entrance of every ride.
    glPushMatrix();
    glTranslatef(-opening / 2 + 0.3f, 0, halfDepth);
    drawBarrier(70.0f);
    glPopMatrix();
}
void enclosure(const Enclosure& pen) {
    enclosure(pen.halfWidth, pen.halfDepth, pen.opening);
}

void drawTree() {
    cylinder(0, 0, 0, 0.24f, 2.7f, {0.38f, 0.24f, 0.14f}, 8);
    for (int layer = 0; layer < 2; ++layer) {
        glPushMatrix();
        glTranslatef(0, 2.7f + layer * 1.1f, 0);
        glScalef(1.5f - layer * 0.3f, 1.35f, 1.35f - layer * 0.2f);
        color({0.16f, 0.42f + layer * 0.08f, 0.29f});
        shapes::sphere(1, 6, 4);
        glPopMatrix();
    }
    cylinder(0, 0.01f, 0, 1.7f, 0.2f, kCream);
}

void drawParkLamp() {
    cylinder(0, 0, 0, 0.3f, 0.2f, kNavy, 8);
    cylinder(0, 0.2f, 0, 0.095f, 3.5f, kNavy, 8);
    box(0, 3.7f, 0, 0.8f, 0.12f, 0.8f, kGold);
    box(0, 3.95f, 0, 0.46f, 0.4f, 0.46f, kCream);
    box(0, 4.18f, 0, 0.7f, 0.12f, 0.7f, kNavy);
}

void drawPicnicSet() {  // umbrella, table, two benches
    cylinder(0, 0, 0, 0.1f, 3, kNavy, 8);
    glPushMatrix();
    glTranslatef(0, 3, 0);
    drawCanopy(3.5f, 1.1f, kTeal);
    glPopMatrix();
    cylinder(0, 0, 0, 0.2f, 1.1f, kNavy, 8);
    cylinder(0, 1.1f, 0, 1.25f, 0.12f, kCream);
    for (float side : {-2.2f, 2.2f}) {
        glPushMatrix();
        glTranslatef(side, 0, 0);
        glRotatef(side > 0 ? -90.0f : 90.0f, 0, 1, 0);
        props::bench();
        glPopMatrix();
    }
}

void drawFountain() {
    cylinder(0, 0.06f, 0, 2.2f, 0.32f, kTeal, 24);
    cylinder(0, 0.38f, 0, 1.9f, 0.10f, {0.18f, 0.64f, 0.77f}, 24);
    cylinder(0, 0.48f, 0, 0.28f, 1.2f, kGold);
    glPushMatrix();
    glTranslatef(0, 2.4f, 0);
    glRotatef(25, 0, 0, 1);
    glScalef(0.7f, 1.2f, 0.7f);
    color(kCoral);
    shapes::sphere(0.8f, 10, 6);
    glPopMatrix();
}

// A geometric alphabet keeps signage independent of fonts and textures.
std::array<unsigned, 7> glyph(char letter) {
    switch (letter) {
    case 'A': return {14,17,17,31,17,17,17};
    case 'B': return {30, 17, 17, 30, 17, 17, 30};
    case 'C': return {15,16,16,16,16,16,15};
    case 'D': return {30,17,17,17,17,17,30};
    case 'E': return {31,16,16,30,16,16,31};
    case 'F': return {31,16,16,30,16,16,16};
    case 'G': return {15,16,16,23,17,17,15};
    case 'H': return {17,17,17,31,17,17,17};
    case 'I': return {31,4,4,4,4,4,31};
    case 'K': return {17,18,20,24,20,18,17};
    case 'L': return {16,16,16,16,16,16,31};
    case 'M': return {17,27,21,21,17,17,17};
    case 'N': return {17,25,25,21,19,19,17};
    case 'O': return {14,17,17,17,17,17,14};
    case 'P': return {30,17,17,30,16,16,16};
    case 'R': return {30,17,17,30,20,18,17};
    case 'S': return {15,16,16,14,1,1,30};
    case 'T': return {31,4,4,4,4,4,4};
    case 'U': return {17,17,17,17,17,17,14};
    case 'W': return {17,17,17,21,21,27,17};
    case 'Y': return {17,17,10,4,4,4,4};
    default: return {};
    }
}

void sign(const std::string& text, float x, float y, float z, float width) {
    const float pixel = width / (text.size() * 6 + 2);
    box(x, y, z, width + 0.3f, pixel * 9, 0.25f, kNavy);
    color(kCream);
    glNormal3f(0.0f, 1.0f, 0.0f);
    glBegin(GL_QUADS);
    glNormal3f(0, 0, 1);
    for (std::size_t index = 0; index < text.size(); ++index) {
        const auto rows = glyph(text[index]);
        for (int row = 0; row < 7; ++row)
            for (int column = 0; column < 5; ++column)
                if ((rows[row] >> (4 - column)) & 1U) {
                    const float left = x - width / 2 + pixel * (1 + index * 6 + column);
                    const float bottom = y + pixel * (2.5f - row);
                    const float size = pixel * 0.88f;
                    glVertex3f(left, bottom, z + 0.15f);
                    glVertex3f(left + size, bottom, z + 0.15f);
                    glVertex3f(left + size, bottom + size, z + 0.15f);
                    glVertex3f(left, bottom + size, z + 0.15f);
                }
    }
    glEnd();
}

void drawDirectionPost() {
    constexpr float kTopSignY = 3.55f;
    constexpr float kSignSpacing = 0.85f;
    constexpr std::array<const char*, 4> kAttractionNames{
        "SKY WHEEL", "CORAL RUN", "CAROUSEL", "BUMPER CARS"};
    cylinder(0, 0, 0, 0.14f, 3.95f, kNavy, 8);
    for (std::size_t row = 0; row < kAttractionNames.size(); ++row)
        sign(kAttractionNames[row], 0, kTopSignY - row * kSignSpacing, 0, 5);
}

void drawFlowerBed() {
    box(0, 0.16f, 0, 3, 0.32f, 1.2f, kCream);
    box(0, 0.34f, 0, 2.8f, 0.05f, 1, {0.18f, 0.35f, 0.22f});
    for (int flower = 0; flower < 6; ++flower) {
        const float x = -1.0f + (flower % 3);
        const float z = flower < 3 ? -0.28f : 0.28f;
        box(x, 0.41f, z, 0.26f, 0.08f, 0.26f, flower % 2 ? kCoral : kGold);
    }
}

// Bonus: leaning funhouse tower. A custom shear matrix is applied with glMultMatrixf.
void drawLeaningTower() {
    constexpr float kLean = 0.18f;  // sideways shift in metres per metre of height
    constexpr int kFloors = 8;
    // Column-major 4x4 shear: x' = x + kLean * y  (row 0, column 1 -> m[4]).
    const float shear[16] = {1.0f,  0.0f, 0.0f, 0.0f,   // column 0
                             kLean, 1.0f, 0.0f, 0.0f,   // column 1
                             0.0f,  0.0f, 1.0f, 0.0f,   // column 2
                             0.0f,  0.0f, 0.0f, 1.0f};  // column 3
    box(0, 0.25f, 0, 4.2f, 0.5f, 4.2f, kNavy);          // upright base
    glPushMatrix();
    glTranslatef(0, 0.5f, 0);
    glMultMatrixf(shear);  // everything below leans
    for (int floor = 0; floor < kFloors; ++floor) {
        const float y = 1.0f + floor * 2.0f;
        box(0, y, 0, 3.0f, 2.0f, 3.0f, floor % 2 ? kCoral : kCream);
        box(0, y, 1.55f, 1.2f, 0.9f, 0.12f, kNavy);  // window facing +z
    }
    glPushMatrix();
    glTranslatef(0, 2.0f * kFloors, 0);
    drawCanopy(2.4f, 2.2f, kTeal);  // pyramid cap
    glPopMatrix();
    glPopMatrix();
}

// Bonus: recursive tree. Each branch draws itself, then three children in its own frame.
void drawBranch(int depth, float length, float radius) {
    const glm::vec3 bark{0.38f, 0.24f, 0.14f};
    cylinder(0, 0, 0, radius, length, bark, 6);
    if (depth == 0) {  // leaf blob at the tip
        glPushMatrix();
        glTranslatef(0, length, 0);
        glScalef(1.0f, 0.8f, 1.0f);
        color({0.16f, 0.50f, 0.30f});
        shapes::sphere(0.55f, 6, 4);
        glPopMatrix();
        return;
    }
    for (int child = 0; child < 3; ++child) {
        glPushMatrix();
        glTranslatef(0, length * 0.9f, 0);                   // move to the branch tip
        glRotatef(child * 120.0f + depth * 40.0f, 0, 1, 0);  // spread around the parent axis
        glRotatef(35.0f, 0, 0, 1);                           // tilt away from the parent
        drawBranch(depth - 1, length * 0.72f, radius * 0.65f);
        glPopMatrix();
    }
}

void drawFractalTree() {
    drawBranch(kTreeDepth, 3.4f, 0.22f);
}

// Bonus: surface of revolution. The 2D profile (radius, height) is rotated about the y axis.
void drawTurnedColumn() {
    constexpr int kSlices = 16;
    const std::array<glm::vec2, 11> profile{{{0.0f, 0.0f},
                                             {1.0f, 0.0f},
                                             {1.0f, 0.3f},
                                             {0.55f, 0.6f},
                                             {0.3f, 1.0f},
                                             {0.3f, 3.0f},
                                             {0.7f, 3.3f},
                                             {0.9f, 3.9f},
                                             {0.6f, 4.5f},
                                             {0.15f, 5.0f},
                                             {0.0f, 5.5f}}};
    // Ry(theta) applied to the profile point (r, y, 0).
    auto vertex = [](const glm::vec2& p, float angle) {
        glVertex3f(p.x * std::cos(angle), p.y, -p.x * std::sin(angle));
    };
    color(kGold);
    glBegin(GL_QUADS);
    for (std::size_t i = 0; i + 1 < profile.size(); ++i) {
        const glm::vec2 lower = profile[i], upper = profile[i + 1];
        // Outward normal of the profile segment, in the (radius, height) plane.
        const glm::vec2 n = glm::normalize(glm::vec2(upper.y - lower.y, lower.x - upper.x));
        for (int slice = 0; slice < kSlices; ++slice) {
            const float a0 = 2 * kPi * slice / kSlices;
            const float a1 = 2 * kPi * (slice + 1) / kSlices;
            const float mid = (a0 + a1) * 0.5f;
            glNormal3f(n.x * std::cos(mid), n.y, -n.x * std::sin(mid));
            vertex(lower, a0);  // counter-clockwise seen from outside
            vertex(lower, a1);
            vertex(upper, a1);
            vertex(upper, a0);
        }
    }
    glEnd();
}

void drawCabin(const glm::vec3& tint) {
    box(0, -0.65f, 0, 1.9f, 0.9f, 1.5f, tint);
    box(0, -0.25f, 0, 1.7f, 0.15f, 1.3f, kGold);
    for (float side : {-0.78f, 0.78f})
        for (float depth : {-0.58f, 0.58f})
            box(side, 0.25f, depth, 0.09f, 1.3f, 0.09f, kNavy);
    box(0, -0.06f, -0.3f, 1.4f, 0.22f, 0.45f, kCream);
    glPushMatrix();
    glTranslatef(0, 0.9f, 0);
    glScalef(1, 0.45f, 0.8f);
    drawCanopy(1.3f, 1, tint);
    glPopMatrix();
}

void drawFerrisWheel() {
    constexpr float kDeckHeight = 0.36f;
    box(0, kDeckHeight / 2, 0, 29, kDeckHeight, 12, kCream);
    enclosure(kWheelPen);
    for (float depth : {-2.0f, 2.0f}) {
        for (float side : {-1.0f, 1.0f}) {
            box(side * 7, 0.65f, depth, 2.4f, 0.9f, 2.2f, kNavy);
            beam({side * 7, 1, depth}, {0, kWheelHeight, depth}, 0.65f, kTeal);
            beam({side * 6, 3, depth}, {side * 2, 11, depth}, 0.16f, kGold);
        }
        beam({-6, 3, depth}, {6, 3, depth}, 0.3f, kNavy);
    }
    beam({0, kWheelHeight, -3}, {0, kWheelHeight, 3}, 0.85f, kGold);
    // Level 1: attraction; level 2: axle-relative wheel assembly.
    glPushMatrix();
    glTranslatef(0, kWheelHeight, 0);
    glRotatef(8, 0, 0, 1);
    for (float depth : {-0.75f, 0.75f}) {
        glPushMatrix();
        glTranslatef(0, 0, depth);
        glRotatef(90, 1, 0, 0);
        color(kCream);
        shapes::torus(kWheelRadius, 0.16f, 48, 5);
        color(kCoral);
        shapes::torus(kWheelRadius - 0.55f, 0.09f, 48, 4);
        glPopMatrix();
    }
    for (int cabin = 0; cabin < kCabins; ++cabin) {
        // Level 3: radial spoke frame; twelve inherit the wheel transform.
        glPushMatrix();
        glRotatef(cabin * 360.0f / kCabins, 0, 0, 1);
        for (float depth : {-0.75f, 0.75f})
            beam({0, 0, depth}, {0, kWheelRadius, depth}, 0.13f, kSteel);
        beam({0, kWheelRadius, -0.9f}, {0, kWheelRadius, 0.9f}, 0.18f, kGold);
        // Level 4: cabin pivot; counterrotation keeps the floor horizontal.
        glPushMatrix();
        glTranslatef(0, kWheelRadius, 0);
        glRotatef(-8 - cabin * 360.0f / kCabins, 0, 0, 1);
        beam({0, 0, 0}, {0, -1, 0}, 0.12f, kNavy);
        glTranslatef(0, -1.8f, 0);
        // Level 5: independently modelled cabin details, repeated twelve times.
        drawCabin(cabin % 2 == 0 ? kCoral : kTeal);
        glPopMatrix();
        glPopMatrix();
    }
    color(kGold);
    shapes::sphere(0.9f, 12, 8);
    glPopMatrix();
    constexpr float kSignY = 3.6f;
    constexpr float kSignZ = 3.0f;
    for (float x : {-4.0f, 4.0f})
        cylinder(x, kDeckHeight, kSignZ - 0.18f, 0.14f, kSignY - kDeckHeight, kNavy, 8);
    sign("SKY WHEEL", 0, kSignY, kSignZ, 9);
}

glm::vec3 trackPoint(float phase) {
    const float sine = std::sin(phase);
    const float hill = std::max(0.0f, (0.88f - sine) / 1.88f);
    const float t = std::clamp((sine - kBoardingBlendStart) / kBoardingBlendWidth, 0.0f, 1.0f);
    // Ease the front curve into a straight boarding segment with a continuous tangent.
    const float z = kTrackHalfDepth * (std::min(sine, kBoardingBlendStart) +
                                     kBoardingBlendWidth * t * (1 - 0.5f * t));
    return {kTrackHalfWidth * std::cos(phase), kTrackLowY + 8.5f * std::pow(hill, 1.4f), z};
}

glm::vec3 trackTangent(float phase) {
    constexpr float kSample = 0.001f;
    return glm::normalize(trackPoint(phase + kSample) - trackPoint(phase - kSample));
}

glm::vec3 trackSide(float phase) {
    const glm::vec3 tangent = trackTangent(phase);
    return glm::normalize(glm::vec3(tangent.z, 0, -tangent.x));
}

void drawCoasterStation() {
    box(0, kStationDeckY / 2, kStationCenterZ, 2 * kStationHalfWidth, kStationDeckY, kStationDepth, kCream);
    box(0, kStationDeckY + 0.01f, kStationBackZ + 0.12f, 2 * kStationHalfWidth, 0.02f, 0.12f, kGold);
    for (int step = 0; step < kStationSteps; ++step) {
        const StationTread tread = stationTread(step);
        box(0, tread.height / 2, tread.z, kStationStepWidth, tread.height, kStationStepDepth, kCream);
        box(0, tread.height + 0.01f, tread.z + 0.18f, kStationStepWidth, 0.02f, 0.08f, kTeal);
    }

    constexpr float kRoofBaseY = kStationDeckY + 2.85f;
    constexpr float kRoofHalfDepth = 2.1f;
    for (float side : {-3.85f, 3.85f})
        for (float offset : {-1.35f, 1.35f})
            cylinder(side, kStationDeckY, kStationCenterZ + offset, 0.14f, kRoofBaseY - kStationDeckY, kNavy, 8);
    glPushMatrix();
    glTranslatef(0, kRoofBaseY, kStationCenterZ);
    glScalef(4.5f, 1.4f, kRoofHalfDepth);
    drawPrismRoof();
    glPopMatrix();
    sign("CORAL RUN", 0, kRoofBaseY - 0.1f, kStationCenterZ + kRoofHalfDepth, 6);
}

void drawRollerCoaster() {
    box(0, kCoasterGroundY / 2, 0, 2 * kCoasterPen.halfWidth, kCoasterGroundY,
        2 * kCoasterPen.halfDepth, {0.30f, 0.48f, 0.39f});
    enclosure(kCoasterPen);
    for (int segment = 0; segment < kTrackSegments; ++segment) {
        const float phase = 2 * kPi * segment / kTrackSegments;
        const float next = 2 * kPi * (segment + 1) / kTrackSegments;
        const glm::vec3 point = trackPoint(phase), end = trackPoint(next);
        const glm::vec3 side = trackSide(phase), endSide = trackSide(next);
        for (float rail : {-0.65f, 0.65f})
            beam(point + rail * side, end + rail * endSide, 0.16f, kCoral);
        beam(point - 0.85f * side, point + 0.85f * side, 0.10f, kGold);
        beam(point - glm::vec3(0, 0.5f, 0), end - glm::vec3(0, 0.5f, 0), 0.22f, kNavy);
        if (segment % 3 == 0) {
            // Narrow the support pairs under the boarding straight to clear the deck edge.
            const float supportOffset = std::sin(phase) >= kBoardingBlendEnd ? 0.50f : 1.1f;
            for (float offset : {-supportOffset, supportOffset}) {
                const glm::vec3 top = point + offset * side;
                cylinder(top.x, kCoasterGroundY, top.z, 0.45f, 0.25f, kCream, 8);
                beam({top.x, 0.3f, top.z}, top, 0.23f, kTeal);
            }
            beam({point.x - side.x * supportOffset, 0.3f, point.z - side.z * supportOffset},
                 point + side * supportOffset, 0.12f, kSteel);
        }
    }
    constexpr int kTrainCars = 4;
    constexpr float kCarSpacing = 1.95f;
    for (int car = 0; car < kTrainCars; ++car) {
        const float x = ((kTrainCars - 1) / 2.0f - car) * kCarSpacing;
        const float phase = std::acos(x / kTrackHalfWidth);
        const glm::vec3 position = trackPoint(phase);
        const glm::vec3 tangent = trackTangent(phase);
        glPushMatrix();
        glTranslatef(position.x, position.y, position.z);
        glRotatef(std::atan2(tangent.x, tangent.z) * 180 / kPi, 0, 1, 0);
        glRotatef(-std::asin(tangent.y) * 180 / kPi, 1, 0, 0);
        box(0, 0.4f, 0, 1.25f, 0.65f, 1.65f, car % 2 ? kGold : kCoral);
        box(0, 0.9f, -0.55f, 1.1f, 0.7f, 0.22f, kNavy);
        box(0, 0.82f, 0.3f, 1.25f, 0.08f, 0.1f, kSteel);
        box(0, 0.25f, -0.9f, 0.12f, 0.12f, 0.3f, kSteel);
        for (float side : {-0.7f, 0.7f})
            for (float axle : {-0.5f, 0.5f})
                box(side, 0.1f, axle, 0.18f, 0.3f, 0.3f, kNavy);
        glPopMatrix();
    }
    drawCoasterStation();
}

void drawHorse() {
    box(0, 1.45f, 0, 0.52f, 0.65f, 1.25f, kCream);
    beam({0, 1.5f, 0.35f}, {0, 2.25f, 0.65f}, 0.36f, kCream);
    box(0, 2.25f, 0.8f, 0.34f, 0.36f, 0.58f, kCream);
    box(0, 1.82f, -0.1f, 0.62f, 0.15f, 0.65f, kCoral);
    for (float side : {-0.2f, 0.2f})
        for (float depth : {-0.4f, 0.4f})
            beam({side, 1.3f, depth}, {side, 0.65f, depth + 0.2f}, 0.14f, kCream);
    beam({0, 1.65f, -0.55f}, {0, 1.1f, -0.95f}, 0.13f, kNavy);
    box(0, 2.48f, 0.64f, 0.25f, 0.3f, 0.16f, kGold);
}

void drawCarousel() {
    cylinder(0, 0.04f, 0, 8.4f, 0.26f, kCream, 32);
    cylinder(0, 0.3f, 0, 7, 0.30f, kTeal, 32);
    cylinder(0, 0.6f, 0, 0.85f, 5, kGold);
    for (int horse = 0; horse < 12; ++horse) {
        glPushMatrix();
        glRotatef(horse * 30.0f, 0, 1, 0);
        glTranslatef(5.2f, 0.6f, 0);
        cylinder(0, 0, 0, 0.065f, 4.9f, kGold, 8);
        drawHorse();
        glPopMatrix();
    }
    for (int column = 0; column < 6; ++column) {
        const float phase = column * kPi / 3;
        cylinder(6.4f * std::cos(phase), 0.6f, 6.4f * std::sin(phase), 0.13f, 4.9f, kTeal, 8);
    }
    glPushMatrix();
    glTranslatef(0, 5.5f, 0);
    drawCanopy(7.6f, 2.8f, kCoral);
    glPopMatrix();
    cylinder(0, 8.3f, 0, 0.18f, 0.8f, kGold, 8);
    for (int trim = 0; trim < 12; ++trim) {
        const float phase = trim * kPi / 6;
        box(7.2f * std::cos(phase), 5.4f, 7.2f * std::sin(phase), 0.4f, 0.5f, 0.4f, kGold);
    }
    enclosure(kCarouselPen);
    constexpr float kSignY = 2.9f;
    constexpr float kSignZ = 8.8f;
    for (float x : {-2.7f, 2.7f})
        cylinder(x, 0, kSignZ - 0.18f, 0.14f, kSignY, kNavy, 8);
    sign("CAROUSEL", 0, kSignY, kSignZ, 6);
}

void drawFoodStall(const glm::vec3& accent, const std::string& label) {
    box(0, 1.3f, 0, 4.4f, 2.6f, 3.5f, kCream);
    box(0, 1.7f, 1.78f, 3.6f, 1.1f, 0.08f, kNavy);
    box(0, 1.15f, 2, 4.6f, 0.16f, 0.7f, accent);
    box(0, 0.55f, 1.82f, 4.2f, 1, 0.15f, accent);
    for (int stripe = 0; stripe < 8; ++stripe)
        box(-1.925f + stripe * 0.55f, 2.85f, 1.2f, 0.55f, 0.15f, 2.7f,
            stripe % 2 ? accent : kCream);
    glPushMatrix();
    glTranslatef(0, 2.6f, -0.3f);
    glScalef(2.5f, 1, 2.2f);
    drawPrismRoof();
    glPopMatrix();
    sign(label, 0, 3.3f, 1.95f, 3.8f);
}

void drawEntrance(float gateWidth) {
    const float post = gateWidth * 0.5f + 0.5f;
    for (float side : {-1.0f, 1.0f}) {
        box(side * post, 3.6f, 0, 0.9f, 7.2f, 1.1f, kTeal);
        box(side * post, 0.25f, 0, 1.4f, 0.5f, 1.6f, kNavy);
        cylinder(side * post, 7.2f, 0, 0.65f, 0.2f, kGold);
        // Each leaf rotates around its fixed hinge endpoint, not its centre.
        glPushMatrix();
        const float pivot = side * post;
        glTranslatef(pivot, 0, 0);                 // T(p)
        glRotatef(-side * 82, 0, 1, 0);            // R
        glTranslatef(-pivot, 0, 0);                // T(-p)
        box(pivot - side * 1.1f, 1, 0, 2.2f, 1.5f, 0.12f, kGold);
        box(pivot - side * 1.1f, 1.1f, 0.08f, 1.7f, 0.9f, 0.08f, kTeal);
        glPopMatrix();
    }
    box(0, 7.3f, 0, post * 2 + 1, 0.5f, 1.2f, kCoral);
    sign("AURORA PARK", 0, 8.1f, 0.1f, post * 2 - 1);
}

void drawBumperPavilion() {
    box(0, 0.18f, 0, 16, 0.36f, 13, kTeal);
    box(0, 0.38f, 0, 14.8f, 0.04f, 11.8f, {0.42f, 0.55f, 0.57f});
    for (float side : {-7.4f, 7.4f}) {
        for (float depth : {-5.8f, 0.0f, 5.8f}) {
            cylinder(side, 0.36f, depth, 0.16f, 4.6f, kNavy, 8);
            box(side, 4.6f, depth, 0.5f, 0.5f, 0.5f, kGold);
        }
    }
    box(0, 5, 0, 17, 0.35f, 14, kCream);
    box(0, 5.22f, 0, 17.3f, 0.12f, 14.3f, kCoral);
    for (int stripe = 0; stripe < 6; ++stripe)
        box(-6.5f + stripe * 2.6f, 5.31f, 0, 0.22f, 0.06f, 14, kGold);
    enclosure(kBumperPen);
    for (int car = 0; car < 6; ++car) {
        glPushMatrix();
        glTranslatef(-4.8f + (car % 3) * 4.8f, 0.4f, car < 3 ? -2.7f : 2.5f);
        glRotatef(25 + car * 43.0f, 0, 1, 0);
        box(0, 0.2f, 0, 1.6f, 0.35f, 2.2f, kNavy);
        box(0, 0.55f, 0, 1.4f, 0.5f, 1.8f, car % 2 ? kGold : kCoral);
        box(0, 1.0f, -0.5f, 1.1f, 0.65f, 0.25f, kNavy);
        beam({0, 0.7f, 0.4f}, {0, 1.1f, 0.2f}, 0.09f, kSteel);
        cylinder(0, 0.8f, -0.8f, 0.035f, 3.5f, kSteel, 6);
        glPopMatrix();
    }
    sign("BUMPER CARS", 0, 4.6f, 7.08f, 10);
}

} // namespace

class MyZone : public citylab::Zone {
public:
    void init(citylab::Context& ctx) override {
        const auto& plot = ctx.plot();
        scaleX_ = plot.width / 80.0f;
        scaleZ_ = plot.depth / 100.0f;
        scaleY_ = std::min(1.0f, plot.height / 32.0f);
        wheelScale_ = std::min({1.15f, scaleX_, scaleZ_});
        scenery_ = glGenLists(1);
        if (scenery_ != 0) {
            glNewList(scenery_, GL_COMPILE);
            drawPark(plot);
            glEndList();
        }
        wheel_ = glGenLists(1);
        if (wheel_ != 0) {
            glNewList(wheel_, GL_COMPILE);
            drawFerrisWheel();
            glEndList();
        }

        addEnclosureColliders(ctx, kWheelX, kWheelZ, kWheelPen, wheelScale_);
        addEnclosureColliders(ctx, kCoasterX, kCoasterZ, kCoasterPen);
        addEnclosureColliders(ctx, kCarouselX, kCarouselZ, kCarouselPen);
        addEnclosureColliders(ctx, kBumperX, kBumperZ, kBumperPen);

        // --------------------------------------------------
        // Outer boundary fences
        // --------------------------------------------------
        const float outerFenceHeight = 1.4f * scaleY_;
        addWorldFenceCollider(ctx, 0, -kOuterHalfDepth * scaleZ_, kBackFenceLength / 2 * scaleX_, 0.12f * scaleZ_, 0,
                              outerFenceHeight);
        for (float x : {-kOuterHalfWidth, kOuterHalfWidth})
            addWorldFenceCollider(ctx, x * scaleX_, 0, kOuterHalfDepth * scaleZ_, 0.12f * scaleX_, 90,
                                  outerFenceHeight);
        // Front boundary: two sections; the gap between them is the park entrance
        for (float x : {-kFrontFenceX, kFrontFenceX})
            addWorldFenceCollider(ctx, x * scaleX_, kFrontFenceZ * scaleZ_, kFrontFenceLength / 2 * scaleX_,
                                  0.12f * scaleZ_, 0, outerFenceHeight);

        addBox(ctx, 0, kFountainZ * scaleZ_, 2.2f, 2.2f, 3.4f);                           // fountain
        const float coasterX = kCoasterX * scaleX_, coasterZ = kCoasterZ * scaleZ_;
        addBox(ctx, coasterX, coasterZ + kStationCenterZ, kStationHalfWidth, kStationDepth / 2, kStationDeckY);
        for (int step = 0; step < kStationSteps; ++step) {
            const StationTread tread = stationTread(step);
            addBox(ctx, coasterX, coasterZ + tread.z, kStationStepWidth / 2, kStationStepDepth / 2, tread.height);
        }
        for (int stall = 0; stall < kStalls; ++stall)                                     // food stalls
            addBox(ctx, (kStallX0 + stall * kStallSpacing) * scaleX_, kStallZ * scaleZ_, 2.2f, 1.75f, 3.6f);
        addBox(ctx, kTicketX * scaleX_, (kTicketZ + 0.3f) * scaleZ_, 2.3f, 2.05f, 3.6f);  // ticket stall
        addBox(ctx, kTowerX * scaleX_, kTowerZ * scaleZ_, 2.1f, 2.1f, 3.6f);              // leaning tower base
        addBox(ctx, -kColumnX * scaleX_, kColumnZ * scaleZ_, 1.0f, 1.0f, 3.6f);           // turned column
        addBox(ctx, kColumnX * scaleX_, kColumnZ * scaleZ_, 1.0f, 1.0f, 3.6f);            // turned column
        addBox(ctx, kGardenX * scaleX_, -6.5f * scaleZ_, 0.35f, 0.35f, 3.6f);             // fractal tree trunk
        ctx.log("Aurora Park: four custom attractions, twelve upright cabins, open pedestrian promenades.");
    }

    void draw(const citylab::Context& ctx) const override {
        if (useLists_ && scenery_ != 0)
            glCallList(scenery_);
        else drawPark(ctx.plot());
        glPushMatrix();
        glTranslatef(kWheelX * scaleX_ + (shiftParent_ ? 3.0f : 0.0f), 0, kWheelZ * scaleZ_);
        glScalef(wheelScale_, wheelScale_ * scaleY_, wheelScale_);
        if (useLists_ && wheel_ != 0)
            glCallList(wheel_);
        else drawFerrisWheel();
        glPopMatrix();
        if (showMath_) drawMathExample();
    }

    void onKey(int key) override {
        if (key == 'm') showMath_ = !showMath_;
        if (key == 't') { showMath_ = true; swapOrder_ = !swapOrder_; }
        if (key == 'h') shiftParent_ = !shiftParent_;
        if (key == 'l') useLists_ = !useLists_;
    }

    void reset() override {
        showMath_ = swapOrder_ = shiftParent_ = false;
        useLists_ = true;
    }

private:
    void drawMathExample() const {
        glPushMatrix();
        glTranslatef(-25, 0.8f, 38);  // T(p0)
        if (swapOrder_) glScalef(2, 1, 1.5f);
        glTranslatef(-1, 0, 0);  // T(p)
        glRotatef(20, 0, 0, 1);  // R
        glTranslatef(1, 0, 0);   // T(-p)
        if (!swapOrder_) glScalef(2, 1, 1.5f);
        drawPrismRoof();
        glPopMatrix();
        // Hand-calculated image of the raw vertex (1, 0, 1).
        glPushMatrix();
        glTranslatef(swapOrder_ ? -23.241230f : -23.180922f, swapOrder_ ? 1.484040f : 1.826060f, 39.5f);
        color(kGold);
        shapes::sphere(0.12f, 8, 5);
        glPopMatrix();
    }
    // Adds a fence collider using its actual world-space position and orientation.
    // The fence is represented by a thin box, not by a solid area around the attraction.
    void addWorldFenceCollider(citylab::Context& ctx, float centerX, float centerZ, float halfLength,
                               float halfThickness, float angleDegrees, float height) const {
        const float angle = angleDegrees * kPi / 180.0f;
        const float c = std::abs(std::cos(angle));
        const float s = std::abs(std::sin(angle));

        // Axis-aligned bounding box of the rotated fence segment.
        const float halfX = c * halfLength + s * halfThickness;
        const float halfZ = s * halfLength + c * halfThickness;

        ctx.addCollider({centerX - halfX, 0.0f, centerZ - halfZ}, {centerX + halfX, height, centerZ + halfZ});
    }

    // Draws an object at design position (x, z) and cancels the park's stretch:
    // the position follows the plot size, the shape keeps its real proportions.
    template <typename Draw>
    void at(float x, float z, Draw&& draw) const {
        glPushMatrix();
        glTranslatef(x, 0.0f, z);
        glScalef(1.0f / scaleX_, 1.0f / scaleY_, 1.0f / scaleZ_);
        draw();
        glPopMatrix();
    }

    void addBox(citylab::Context& ctx, float cx, float cz, float halfX, float halfZ, float height) const {
        ctx.addCollider({cx - halfX, 0.0f, cz - halfZ}, {cx + halfX, height, cz + halfZ});
    }

    // The same five fence pieces that enclosure() draws; (x, z) is the design centre of the ride.
    void addEnclosureColliders(citylab::Context& ctx, float x, float z, const Enclosure& pen,
                               float scale = 1.0f) const {
        const float thickness = 0.12f * scale;
        const float height = kFenceHeight * scale;
        const float cx = x * scaleX_, cz = z * scaleZ_;
        const float halfWidth = pen.halfWidth * scale, halfDepth = pen.halfDepth * scale;
        const float gap = pen.opening * scale / 2;
        const float frontHalf = (halfWidth - gap) / 2;
        const float frontCentre = (halfWidth + gap) / 2;
        addBox(ctx, cx, cz - halfDepth, halfWidth, thickness, height);                // back
        addBox(ctx, cx - halfWidth, cz, thickness, halfDepth, height);                // left
        addBox(ctx, cx + halfWidth, cz, thickness, halfDepth, height);                // right
        addBox(ctx, cx - frontCentre, cz + halfDepth, frontHalf, thickness, height);  // front left
        addBox(ctx, cx + frontCentre, cz + halfDepth, frontHalf, thickness, height);  // front right
    }

    void drawPark(const citylab::PlotInfo& plot) const {
        glPushMatrix();
        glScalef(scaleX_, scaleY_, scaleZ_);  // only flat ground, paths and thin fences follow the plot size
        drawGround();
        at(kCoasterX, kCoasterZ, [] { drawRollerCoaster(); });
        at(kCarouselX, kCarouselZ, [] { drawCarousel(); });
        at(kBumperX, kBumperZ, [] { drawBumperPavilion(); });
        at(0, kGateZ, [&] { drawEntrance(plot.gateWidth); });
        drawFacilities();
        drawLandscape();
        glPopMatrix();
    }

    void drawGround() const {
        box(0, -0.10f, 0, 80, 0.2f, 100, {0.27f, 0.44f, 0.33f});
        box(0, 0.015f, 0, 10, 0.03f, 100, kCream);
        box(0, 0.025f, 28, 69, 0.05f, 8, kCream);
        box(0, 0.025f, -17, 69, 0.05f, 7, kCream);
        box(0, 0.025f, -39, 69, 0.05f, 6, kCream);
        for (float side : {-34.0f, 34.0f})
            box(side, 0.025f, -5.5f, 4, 0.05f, 67, kCream);
        box(24, 0.03f, 16, 5, 0.06f, 24, kCream);
        box(24, 0.025f, -24, 4, 0.05f, 30, kCream);
        box(14, 0.025f, 0, 18, 0.05f, 3, kCream);
        box(14, 0.025f, 16, 18, 0.05f, 3, kCream);
        box(-25, 0.025f, 38, 16, 0.05f, 11, kCream);
        box(-24, 0.03f, 25, 5, 0.06f, 6, kCream);
        at(0, kFountainZ, [] {  // fountain plaza: round disks and golden rays
            glPushMatrix();
            glTranslatef(0, 0.06f, 0);
            color({0.77f, 0.69f, 0.55f});
            shapes::disk(11, 40);
            color(kCream);
            glTranslatef(0, 0.015f, 0);
            shapes::disk(9.7f, 40);
            glPopMatrix();
            for (int ray = 0; ray < 12; ++ray) {
                glPushMatrix();
                glTranslatef(0, 0.09f, 0);
                glRotatef(ray * 30.0f, 0, 1, 0);
                box(0, 0, 7.8f, 0.2f, 0.02f, 2.6f, kGold);
                glPopMatrix();
            }
        });
        for (int stripe = 0; stripe < 16; ++stripe)
            box(0, 0.09f, 46 - stripe * 5.5f, 1.2f, 0.025f, 0.22f, kTeal);

    }

    void drawFacilities() const {
        // Back row: six food stalls along the northern path.
        const std::string labels[] = {"ICE", "GAMES", "CAFE", "FOOD", "GIFTS", "TOYS"};
        for (int stall = 0; stall < kStalls; ++stall)
            at(kStallX0 + stall * kStallSpacing, kStallZ,
               [&] { drawFoodStall(stall % 2 ? kTeal : kCoral, labels[stall]); });

        // Ticket plaza (left): benches behind, stall in the middle, planters in front.
        at(kTicketX, kTicketZ, [] { drawFoodStall(kTeal, "TICKETS"); });
        for (float dx : {-4.0f, 0.0f, 4.0f}) at(kTicketX + dx, 34, [] { props::bench(); });
        for (int planter = 0; planter < 4; ++planter) at(kTicketX - 5.1f + planter * 3.4f, 42, [] { drawFlowerBed(); });

        // Picnic area (right) and the direction post beside the promenade.
        for (float x : {17.0f, 27.0f}) at(x, 37, [] { drawPicnicSet(); });
        at(11, 33, [] { drawDirectionPost(); });

        // Centre of the park.
        at(0, kFountainZ, [] { drawFountain(); });
        at(kTowerX, kTowerZ, [] { drawLeaningTower(); });  // bonus: glMultMatrixf shear

        // Gate: one turned column and one flower bed on each side.
        for (float side : {-1.0f, 1.0f}) {
            at(side * kColumnX, kColumnZ, [] { drawTurnedColumn(); });  // bonus: surface of revolution
            at(side * 12.5f, 43.5f, [] { drawFlowerBed(); });
        }
    }

    void drawLandscape() const {
        // Garden east of the promenade: a symmetric pair of trees and beds around the path at z = 0.
        at(kGardenX, -6.5f, [] { drawFractalTree(); });  // bonus: recursive tree
        at(kGardenX, 6.5f, [] { drawTree(); });
        for (float z : {-11.5f, 11.5f}) at(kGardenX, z, [] { drawFlowerBed(); });
        at(16, 19.5f, [] { drawFlowerBed(); });
        at(16, 22.5f, [] { drawTree(); });

        // Flower beds along the northern path, clear of the ride fences.
        for (float x : {-26.0f, -18.0f, 18.0f, 26.0f}) at(x, -35.2f, [] { drawFlowerBed(); });

        // Thin boundary fences may follow the plot size.
        fence(0, -kOuterHalfDepth, kBackFenceLength);
        fence(-kOuterHalfWidth, 0, 2 * kOuterHalfDepth, 90);
        fence(kOuterHalfWidth, 0, 2 * kOuterHalfDepth, 90);
        fence(-kFrontFenceX, kFrontFenceZ, kFrontFenceLength);
        fence(kFrontFenceX, kFrontFenceZ, kFrontFenceLength);

        for (float side : {-1.0f, 1.0f}) {
            // Lamps: a regular row at z = -36, -18, 0, 18, 36.
            for (int slot = -2; slot <= 2; ++slot) at(side * kLampX, slot * kLampSpacing, [] { drawParkLamp(); });
            // Benches with a flower bed behind them, halfway between the lamps (z = -9, 9, 27).
            for (int slot = -1; slot <= 1; ++slot)
                at(side * kBenchX, (slot + 0.5f) * kLampSpacing, [&] {
                    glRotatef(side * -90, 0, 1, 0);
                    props::bench();
                    glTranslatef(0, 0, -1.3f);
                    drawFlowerBed();
                });
            // Edge trees every 11 m; the left side skips the coaster fence (z from -24 to 25).
            for (int slot = -4; slot <= 4; ++slot) {
                const float z = slot * kEdgeTreeSpacing;
                if (side < 0 && z > -24.0f && z < 25.0f) continue;
                at(side * kEdgeTreeX, z, [slot] {
                    const int variant = slot + 4;  // 0..8
                    const float crown = 0.7f + 0.05f * (variant % 4);
                    glRotatef(variant * 47.0f, 0, 1, 0);                   // different heading per tree
                    glScalef(crown, 0.9f + 0.08f * (variant % 3), crown);  // slimmer crown stays inside the fence
                    drawTree();
                });
            }
        }
        // Left lawn: mirror of the east garden
        at(-kGardenX, -6.5f, [] { drawTree(); });
        at(-kGardenX, 6.5f, [] { drawTree(); });
        for (float z : {-11.5f, 11.5f}) at(-kGardenX, z, [] { drawFlowerBed(); });
    }
    GLuint scenery_ = 0;
    GLuint wheel_ = 0;
    float scaleX_ = 1;
    float scaleY_ = 1;
    float scaleZ_ = 1;
    float wheelScale_ = 1;
    bool showMath_ = false;
    bool swapOrder_ = false;
    bool shiftParent_ = false;
    bool useLists_ = true;
};

} // namespace team13

CITYLAB_REGISTER_ZONE(team13::MyZone);
