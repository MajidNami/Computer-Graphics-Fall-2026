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
                    glVertex3f(left, bottom, z + 0.13f);
                    glVertex3f(left + size, bottom, z + 0.13f);
                    glVertex3f(left + size, bottom + size, z + 0.13f);
                    glVertex3f(left, bottom + size, z + 0.13f);
                }
    }
    glEnd();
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
    box(0, 0.18f, 0, 29, 0.36f, 12, kCream);
    enclosure(14.5f, 6, 4);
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
    sign("SKY WHEEL", 0, 3.6f, 3, 9);
}

glm::vec3 trackPoint(float phase) {
    const float hill = std::max(0.0f, (0.88f - std::sin(phase)) / 1.88f);
    return {10.2f * std::cos(phase),
            1.15f + 8.5f * std::pow(hill, 1.4f),
            20 * std::sin(phase)};
}

glm::vec3 trackSide(float phase) {
    return glm::normalize(glm::vec3(20 * std::cos(phase), 0, 10.2f * std::sin(phase)));
}

void drawRollerCoaster() {
    box(0, 0.04f, 0, 25, 0.08f, 45, {0.30f, 0.48f, 0.39f});
    enclosure(12.5f, 22.5f, 5);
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
            for (float offset : {-1.1f, 1.1f}) {
                const glm::vec3 top = point + offset * side;
                cylinder(top.x, 0.08f, top.z, 0.45f, 0.25f, kCream, 8);
                beam({top.x, 0.3f, top.z}, top, 0.23f, kTeal);
            }
            beam({point.x - side.x * 1.1f, 0.3f, point.z - side.z * 1.1f},
                 point + side * 1.1f, 0.12f, kSteel);
        }
    }
    for (int car = 0; car < 4; ++car) {
        const float phase = 1.28f + car * 0.18f;
        const glm::vec3 position = trackPoint(phase);
        const glm::vec3 tangent = glm::normalize(trackPoint(phase + 0.001f) - position);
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
    box(0, 0.45f, 18.5f, 7, 0.9f, 5, kCream);
    box(0, 0.15f, 21.3f, 4, 0.3f, 0.6f, kCream);
    box(0, 0.3f, 20.8f, 4, 0.6f, 0.4f, kCream);
    for (float side : {-3.0f, 3.0f})
        for (float depth : {16.5f, 20.5f})
            cylinder(side, 0.36f, depth, 0.14f, 3.5f, kNavy, 8);
    glPushMatrix();
    glTranslatef(0, 3.86f, 18.5f);
    glScalef(3.8f, 1.4f, 2.8f);
    drawPrismRoof();
    glPopMatrix();
    sign("CORAL RUN", 0, 3.4f, 21.4f, 6);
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
    enclosure(9, 9, 4);
    sign("CAROUSEL", 0, 2.9f, 8.8f, 6);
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
    enclosure(7.6f, 6, 4);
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
    sign("BUMPER CARS", 0, 4.4f, 7.2f, 10);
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
        carouselScale_ = std::min({1.4f, scaleX_, scaleZ_});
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

        // --------------------------------------------------
        // Ferris Wheel enclosure
        // --------------------------------------------------

        const float wheelHeight = 1.4f * wheelScale_ * scaleY_;
        const float wheelThickness = 0.12f * wheelScale_;

        auto addWheelFence = [&](float x, float z, float length, bool vertical) {
            const float centerX = x * wheelScale_;
            const float centerZ = kWheelZ * scaleZ_ + z * wheelScale_;

            addWorldFenceCollider(ctx, centerX, centerZ, length * 0.5f * wheelScale_, wheelThickness,
                                  vertical ? 90.0f : 0.0f, wheelHeight);
        };

        // Back fence
        addWheelFence(0, -6, 29, false);

        // Left and right fences
        addWheelFence(-14.5f, 0, 12, true);
        addWheelFence(14.5f, 0, 12, true);

        // Front fence: leave the 4 m entrance open
        addWheelFence(-8.25f, 6, 12.5f, false);
        addWheelFence(8.25f, 6, 12.5f, false);

        // --------------------------------------------------
        // Roller Coaster enclosure
        // --------------------------------------------------

        const float coasterHeight = 1.4f * scaleY_;

        auto addCoasterFence = [&](float x, float z, float length, bool vertical) {
            const float centerX = (kCoasterX + x) * scaleX_;
            const float centerZ = (kCoasterZ + z) * scaleZ_;

            addWorldFenceCollider(ctx, centerX, centerZ, vertical ? length * 0.5f * scaleZ_ : length * 0.5f * scaleX_,
                                  vertical ? 0.12f * scaleX_ : 0.12f * scaleZ_, vertical ? 90.0f : 0.0f, coasterHeight);
        };

        // Back fence
        addCoasterFence(0, -22.5f, 25, false);

        // Left and right fences
        addCoasterFence(-12.5f, 0, 45, true);
        addCoasterFence(12.5f, 0, 45, true);

        // Front fence: leave the 5 m entrance open
        addCoasterFence(-7.5f, 22.5f, 10, false);
        addCoasterFence(7.5f, 22.5f, 10, false);

        // --------------------------------------------------
        // Carousel enclosure
        // --------------------------------------------------

        const float carouselHeight = 1.4f * scaleY_;
        const float carouselThickness = 0.12f * carouselScale_;

        auto addCarouselFence = [&](float x, float z, float length, bool vertical) {
            const float centerX = (kCarouselX * scaleX_) + x * carouselScale_;
            const float centerZ = (kCarouselZ * scaleZ_) + z * carouselScale_;

            addWorldFenceCollider(ctx, centerX, centerZ, length * 0.5f * carouselScale_, carouselThickness,
                                  vertical ? 90.0f : 0.0f, carouselHeight);
        };

        // Back fence
        addCarouselFence(0, -9, 18, false);

        // Left and right fences
        addCarouselFence(-9, 0, 18, true);
        addCarouselFence(9, 0, 18, true);

        // Front fence: leave the 4 m entrance open
        addCarouselFence(-5.5f, 9, 7, false);
        addCarouselFence(5.5f, 9, 7, false);

        // --------------------------------------------------
        // Bumper Cars enclosure
        // --------------------------------------------------

        const float bumperHeight = 1.4f * scaleY_;

        auto addBumperFence = [&](float x, float z, float length, bool vertical) {
            const float centerX = (kBumperX + x) * scaleX_;
            const float centerZ = (kBumperZ + z) * scaleZ_;

            addWorldFenceCollider(ctx, centerX, centerZ, vertical ? length * 0.5f * scaleZ_ : length * 0.5f * scaleX_,
                                  vertical ? 0.12f * scaleX_ : 0.12f * scaleZ_, vertical ? 90.0f : 0.0f, bumperHeight);
        };

        // Back fence
        addBumperFence(0, -6, 15.2f, false);

        // Left and right fences
        addBumperFence(-7.6f, 0, 12, true);
        addBumperFence(7.6f, 0, 12, true);

        // Front fence: leave the 4 m entrance open
        addBumperFence(-4.8f, 6, 5.6f, false);
        addBumperFence(4.8f, 6, 5.6f, false);

        // --------------------------------------------------
        // Outer boundary fences
        // --------------------------------------------------

        const float outerFenceHeight = 1.4f * scaleY_;

        // Back boundary
        addWorldFenceCollider(ctx, 0, -48.5f * scaleZ_, 38.0f * scaleX_, 0.12f * scaleZ_, 0, outerFenceHeight);

        // Left and right boundaries
        for (float x : {-38.5f, 38.5f}) {
            addWorldFenceCollider(ctx, x * scaleX_, 0, 48.5f * scaleZ_, 0.12f * scaleX_, 90, outerFenceHeight);
        }

        // Front boundary: two separate sections with a 12 m opening
        for (float x : {-22.0f, 22.0f}) {
            addWorldFenceCollider(ctx, x * scaleX_, 48.0f * scaleZ_, 16.0f * scaleX_, 0.12f * scaleZ_, 0,
                                  outerFenceHeight);
        }
     
        // Fountain
        addCollider(ctx, {-2.2f, 0, 16.8f}, {2.2f, 3.4f, 21.2f});

        // Roller coaster ticket booth
        addCollider(ctx, {-27.5f, 0, 16.0f}, {-20.5f, 3.6f, 22.0f});
        // Six food stalls
        for (int stall = 0; stall < 6; ++stall) {
            const float x = -30 + stall * 12.0f;
            addCollider(ctx, {x - 2.2f, 0, -46.75f}, {x + 2.2f, 3.6f, -43.25f});
        }
        // Ticket facility
        addCollider(ctx, {-16.3f, 0, 37.1f}, {-11.7f, 3.6f, 41.4f});
        ctx.log("Aurora Park: three custom rides, twelve upright cabins, open pedestrian promenades.");
    }

    void draw(const citylab::Context& ctx) const override {
        if (scenery_ != 0) glCallList(scenery_);
        else drawPark(ctx.plot());
        glPushMatrix();
        glTranslatef(kWheelX * scaleX_ + (shiftParent_ ? 3.0f : 0.0f), 0, kWheelZ * scaleZ_);
        glScalef(wheelScale_, wheelScale_ * scaleY_, wheelScale_);
        if (wheel_ != 0) glCallList(wheel_);
        else drawFerrisWheel();
        glPopMatrix();
        if (showMath_) drawMathExample();
    }

    void onKey(int key) override {
        if (key == 'm') showMath_ = !showMath_;
        if (key == 't') { showMath_ = true; swapOrder_ = !swapOrder_; }
        if (key == 'h') shiftParent_ = !shiftParent_;
    }

    void reset() override { showMath_ = swapOrder_ = shiftParent_ = false; }

private:
    void drawMathExample() const {
        glPushMatrix();
        glScalef(scaleX_, scaleY_, scaleZ_);
        glTranslatef(-25, 0.8f, 38);
        if (swapOrder_) glScalef(2, 1, 1.5f);
        glTranslatef(-1, 0, 0);                    // T(p)
        glRotatef(20, 0, 0, 1);                   // R
        glTranslatef(1, 0, 0);                    // T(-p)
        if (!swapOrder_) glScalef(2, 1, 1.5f);
        drawPrismRoof();
        glPopMatrix();
        // Independently hand-calculated image of the raw vertex (1, 0, 1).
        glPushMatrix();
        glTranslatef((swapOrder_ ? -23.241230f : -23.180922f) * scaleX_,
                     (swapOrder_ ? 1.484040f : 1.826060f) * scaleY_, 39.5f * scaleZ_);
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

    void addCollider(citylab::Context& ctx, glm::vec3 minimum, glm::vec3 maximum) const {
        const glm::vec3 scale(scaleX_, scaleY_, scaleZ_);
        ctx.addCollider(minimum * scale, maximum * scale);
    }

    void drawPark(const citylab::PlotInfo& plot) const {
        glPushMatrix();
        // Design coordinates map dynamically to the assigned plot dimensions.
        glScalef(scaleX_, scaleY_, scaleZ_);
        drawGround();
        glPushMatrix();
        glTranslatef(kCoasterX, 0, kCoasterZ);
        drawRollerCoaster();
        glPopMatrix();
        glPushMatrix();
        glTranslatef(kCarouselX, 0, kCarouselZ);
        glScalef(carouselScale_ / scaleX_, 1, carouselScale_ / scaleZ_);
        drawCarousel();
        glPopMatrix();
        glPushMatrix();
        glTranslatef(kBumperX, 0, kBumperZ);
        drawBumperPavilion();
        glPopMatrix();
        glPushMatrix();
        glTranslatef(0, 0, 45);
        drawEntrance(plot.gateWidth / scaleX_);
        glPopMatrix();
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
        glPushMatrix();
        glTranslatef(0, 0.06f, 19);
        color({0.77f, 0.69f, 0.55f});
        shapes::disk(11, 40);
        color(kCream);
        glTranslatef(0, 0.015f, 0);
        shapes::disk(9.7f, 40);
        glPopMatrix();
        for (int stripe = 0; stripe < 16; ++stripe)
            box(0, 0.09f, 46 - stripe * 5.5f, 1.2f, 0.025f, 0.22f, kTeal);
        for (int ray = 0; ray < 12; ++ray) {
            glPushMatrix();
            glTranslatef(0, 0.09f, 19);
            glRotatef(ray * 30.0f, 0, 1, 0);
            box(0, 0, 7.8f, 0.2f, 0.02f, 2.6f, kGold);
            glPopMatrix();
        }
    }

    void drawFacilities() const {
        const std::string labels[] = {"ICE", "GAMES", "CAFE", "FOOD", "GIFTS", "GAMES"};
        for (int stall = 0; stall < 6; ++stall) {
            glPushMatrix();
            glTranslatef(-30 + stall * 12.0f, 0, -45);
            drawFoodStall(stall % 2 ? kTeal : kCoral, labels[stall]);
            glPopMatrix();
        }
        glPushMatrix();
        glTranslatef(-14, 0, 39);
        drawFoodStall(kTeal, "TICKETS");
        glPopMatrix();
        for (float x : {17.0f, 27.0f}) {
            glPushMatrix();
            glTranslatef(x, 0, 37);
            cylinder(0, 0, 0, 0.1f, 3, kNavy, 8);
            glTranslatef(0, 3, 0);
            drawCanopy(3.5f, 1.1f, kTeal);
            glPopMatrix();
            cylinder(x, 0, 37, 0.2f, 1.1f, kNavy, 8);
            cylinder(x, 1.1f, 37, 1.25f, 0.12f, kCream);
            for (float side : {-2.2f, 2.2f}) {
                glPushMatrix();
                glTranslatef(x + side, 0, 37);
                glRotatef(side > 0 ? -90.0f : 90.0f, 0, 1, 0);
                props::bench();
                glPopMatrix();
            }
        }
        cylinder(0, 0.06f, 19, 2.2f, 0.32f, kTeal, 24);
        cylinder(0, 0.38f, 19, 1.9f, 0.10f, {0.18f, 0.64f, 0.77f}, 24);
        cylinder(0, 0.48f, 19, 0.28f, 1.2f, kGold);
        glPushMatrix();
        glTranslatef(0, 2.4f, 19);
        glRotatef(25, 0, 0, 1);
        glScalef(0.7f, 1.2f, 0.7f);
        color(kCoral);
        shapes::sphere(0.8f, 10, 6);
        glPopMatrix();
        cylinder(7, 0, 33, 0.14f, 3.4f, kNavy, 8);
        sign("SKY WHEEL", 7, 3.2f, 33, 5);
        sign("CORAL RUN", 7, 2.35f, 33, 5);
        sign("CAROUSEL", 7, 1.5f, 33, 5);
        for (int planter = 0; planter < 5; ++planter) {
            glPushMatrix();
            glTranslatef(-30 + planter * 2.6f, 0, 42);
            drawFlowerBed();
            glPopMatrix();
        }
        for (float x : {-30.0f, -24.0f, -18.0f}) {
            glPushMatrix();
            glTranslatef(x, 0, 35);
            props::bench();
            glPopMatrix();
        }
    }

    void drawLandscape() const {
        const std::array<glm::vec2, 3> gardenTrees{{{14, 5}, {14, -7}, {17, 22}}};
        for (const auto& position : gardenTrees) {
            glPushMatrix();
            glTranslatef(position.x, 0, position.y);
            glRotatef(position.y * 5, 0, 1, 0);
            drawTree();
            glPopMatrix();
        }
        const std::array<glm::vec2, 4> gardenBeds{{{18, 18}, {12, 8}, {12, -8}, {20, 22}}};
        for (const auto& position : gardenBeds) {
            glPushMatrix();
            glTranslatef(position.x, 0, position.y);
            glRotatef(30, 0, 1, 0);
            drawFlowerBed();
            glPopMatrix();
        }
        fence(0, -48.5f, 76);
        fence(-38.5f, 0, 97, 90);
        fence(38.5f, 0, 97, 90);
        fence(-22, 48, 32);
        fence(22, 48, 32);
        for (float side : {-1.0f, 1.0f}) {
            for (float depth : {-32.0f, -10.0f, 10.0f, 35.0f, 44.0f}) {
                glPushMatrix();
                glTranslatef(side * 36.7f, 0, depth);
                glRotatef(depth * 3, 0, 1, 0);
                glScalef(1, depth > 30 ? 1.12f : 0.95f, 1);
                drawTree();
                glPopMatrix();
            }
            for (float depth : {-38.0f, -17.0f, 4.0f, 30.0f, 42.0f}) {
                glPushMatrix();
                glTranslatef(side * 6.3f, 0, depth);
                drawParkLamp();
                glPopMatrix();
            }
            for (float depth : {-9.0f, 3.0f, 29.0f}) {
                glPushMatrix();
                glTranslatef(side * 8, 0, depth);
                glRotatef(side * -90, 0, 1, 0);
                props::bench();
                glTranslatef(0, 0, -1.3f);
                drawFlowerBed();
                glPopMatrix();
            }
            for (float x : {14.0f, 22.0f, 30.0f}) {
                glPushMatrix();
                glTranslatef(side * x, 0, -35.2f);
                drawFlowerBed();
                glPopMatrix();
            }
        }
        for (int bed = 0; bed < 6; ++bed) {
            glPushMatrix();
            glTranslatef(-29 + bed * 11.5f, 0, 32.7f);
            drawFlowerBed();
            glPopMatrix();
        }
    }

    GLuint scenery_ = 0;
    GLuint wheel_ = 0;
    float scaleX_ = 1;
    float scaleY_ = 1;
    float scaleZ_ = 1;
    float wheelScale_ = 1;
    float carouselScale_ = 1;
    bool showMath_ = false;
    bool swapOrder_ = false;
    bool shiftParent_ = false;
};

} // namespace team13

CITYLAB_REGISTER_ZONE(team13::MyZone);
