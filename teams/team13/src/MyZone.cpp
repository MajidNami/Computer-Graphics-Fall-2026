#include <citylab/CityLab.h>

#include <algorithm>
#include <cmath>
#include <string>

namespace team13 {
namespace {
using namespace citylab;
constexpr float kPi = 3.141592654f;
constexpr int kCabins = 12;
constexpr int kTrackSegments = 96;
constexpr float kWheelRadius = 11.5f;
constexpr float kWheelHeight = 15.5f;
const glm::vec3 kNavy{0.07f, 0.17f, 0.25f};
const glm::vec3 kTeal{0.04f, 0.61f, 0.62f};
const glm::vec3 kCoral{0.94f, 0.29f, 0.22f};
const glm::vec3 kGold{1.0f, 0.72f, 0.23f};
const glm::vec3 kCream{0.96f, 0.91f, 0.77f};
const glm::vec3 kSteel{0.60f, 0.73f, 0.75f};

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
        const float middle = (first + next) * 0.5f;
        const float normalLength = std::sqrt(height * height + radius * radius);
        color(panel % 2 == 0 ? accent : kCream);
        glNormal3f(height * std::cos(middle) / normalLength, radius / normalLength,
                   height * std::sin(middle) / normalLength);
        glVertex3f(0, height, 0);
        glVertex3f(radius * std::cos(next), 0, radius * std::sin(next));
        glVertex3f(radius * std::cos(first), 0, radius * std::sin(first));
        color(kCream);
        glNormal3f(0, -1, 0);
        glVertex3f(0, 0, 0);
        glVertex3f(radius * std::cos(first), 0, radius * std::sin(first));
        glVertex3f(radius * std::cos(next), 0, radius * std::sin(next));
    }
    glEnd();
}

// Handmade closed triangular prism; ridge runs along Z.
void drawPrismRoof() {
    glNormal3f(0.0f, 1.0f, 0.0f);
    color(kCoral);
    glBegin(GL_TRIANGLES);
    glNormal3f(0, 0, 1);
    glVertex3f(-1, 0, 1); glVertex3f(1, 0, 1); glVertex3f(0, 1, 1);
    glNormal3f(0, 0, -1);
    glVertex3f(1, 0, -1); glVertex3f(-1, 0, -1); glVertex3f(0, 1, -1);
    glEnd();
    glBegin(GL_QUADS);
    glNormal3f(-0.707107f, 0.707107f, 0);
    glVertex3f(-1, 0, -1); glVertex3f(-1, 0, 1); glVertex3f(0, 1, 1); glVertex3f(0, 1, -1);
    glNormal3f(0.707107f, 0.707107f, 0);
    glVertex3f(1, 0, 1); glVertex3f(1, 0, -1); glVertex3f(0, 1, -1); glVertex3f(0, 1, 1);
    glNormal3f(0, -1, 0);
    glVertex3f(-1, 0, -1); glVertex3f(1, 0, -1); glVertex3f(1, 0, 1); glVertex3f(-1, 0, 1);
    glEnd();
}

void drawFenceSegment(float length) {
    box(0, 0.65f, 0, length, 0.10f, 0.10f, kTeal);
    box(0, 1.25f, 0, length, 0.12f, 0.12f, kTeal);
    const int posts = std::max(2, static_cast<int>(length / 0.8f));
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

void enclosure(float halfWidth, float halfDepth, float opening) {
    fence(0, -halfDepth, halfWidth * 2);
    fence(-halfWidth, 0, halfDepth * 2, 90);
    fence(halfWidth, 0, halfDepth * 2, 90);
    const float length = halfWidth - opening / 2;
    fence(-(halfWidth + opening / 2) / 2, halfDepth, length);
    fence((halfWidth + opening / 2) / 2, halfDepth, length);
}

void drawTree() {
    cylinder(0, 0, 0, 0.24f, 2.7f, {0.38f, 0.24f, 0.14f}, 8);
    for (int layer = 0; layer < 2; ++layer) {
        glPushMatrix();
        glTranslatef(0, 2.7f + layer * 1.1f, 0);
        glScalef(1.5f - layer * 0.3f, 1.35f, 1.35f - layer * 0.2f);
        color({0.16f, 0.42f + layer * 0.08f, 0.29f});
        shapes::sphere(1, 8, 5);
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
unsigned long long glyph(char letter) {
    switch (letter) {
    case 'A': return 0x0E8C7F631ULL;
    case 'C': return 0x0F842108FULL;
    case 'D': return 0x1E8C6313EULL;
    case 'E': return 0x1F843A11FULL;
    case 'F': return 0x1F843A108ULL;
    case 'G': return 0x0F85E318FULL;
    case 'H': return 0x118C7F631ULL;
    case 'I': return 0x1F210849FULL;
    case 'K': return 0x119532531ULL;
    case 'L': return 0x10842101FULL;
    case 'M': return 0x11DD6B631ULL;
    case 'N': return 0x11CD6B731ULL;
    case 'O': return 0x0E8C6314EULL;
    case 'P': return 0x1E8C7A108ULL;
    case 'R': return 0x1E8C7A531ULL;
    case 'S': return 0x0F82083E0ULL;
    case 'T': return 0x1F2108421ULL;
    case 'U': return 0x118C6314EULL;
    case 'W': return 0x118C6BBAFULL;
    case 'Y': return 0x118A88421ULL;
    default: return 0;
    }
}

void sign(const std::string& text, float x, float y, float z, float width) {
    const float pixel = width / (text.size() * 6 + 2);
    box(x, y, z, width + 0.3f, pixel * 9, 0.25f, kNavy);
    for (std::size_t index = 0; index < text.size(); ++index) {
        const auto bits = glyph(text[index]);
        for (int row = 0; row < 7; ++row)
            for (int column = 0; column < 5; ++column)
                if ((bits >> ((6 - row) * 5 + 4 - column)) & 1ULL)
                    box(x - width / 2 + pixel * (2 + index * 6 + column),
                        y + pixel * (3 - row), z + 0.15f,
                        pixel * 0.85f, pixel * 0.85f, 0.05f, kCream);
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
    return {10.2f * std::cos(phase),
            4.5f + 3 * std::sin(phase) + 1.2f * std::sin(2 * phase),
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
        if (segment % 4 == 0) {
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
        const float phase = -0.65f + car * 0.105f;
        const glm::vec3 position = trackPoint(phase);
        const glm::vec3 tangent = glm::normalize(trackPoint(phase + 0.001f) - position);
        glPushMatrix();
        glTranslatef(position.x, position.y, position.z);
        glRotatef(std::atan2(tangent.x, tangent.z) * 180 / kPi, 0, 1, 0);
        glRotatef(-std::asin(tangent.y) * 180 / kPi, 1, 0, 0);
        box(0, 0.4f, 0, 1.25f, 0.65f, 1.65f, car % 2 ? kGold : kCoral);
        box(0, 0.9f, -0.55f, 1.1f, 0.7f, 0.22f, kNavy);
        box(0, 0.82f, 0.3f, 1.25f, 0.08f, 0.1f, kSteel);
        for (float side : {-0.7f, 0.7f})
            for (float axle : {-0.5f, 0.5f})
                box(side, 0.1f, axle, 0.18f, 0.3f, 0.3f, kNavy);
        glPopMatrix();
    }
    box(0, 0.18f, 18.5f, 7, 0.36f, 5, kCream);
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
    const float post = std::max(5.5f, gateWidth * 0.5f + 0.5f);
    for (float side : {-1.0f, 1.0f}) {
        box(side * post, 2.8f, 0, 0.9f, 5.6f, 1.1f, kTeal);
        box(side * post, 0.25f, 0, 1.4f, 0.5f, 1.6f, kNavy);
        cylinder(side * post, 5.6f, 0, 0.65f, 0.2f, kGold);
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
    box(0, 5.7f, 0, post * 2 + 1, 0.5f, 1.2f, kCoral);
    sign("AURORA PARK", 0, 6.5f, 0.1f, post * 2 - 1);
}

} // namespace

class MyZone : public citylab::Zone {
public:
    void init(citylab::Context& ctx) override {
        const auto& plot = ctx.plot();
        scaleX_ = plot.width / 80.0f;
        scaleZ_ = plot.depth / 100.0f;
        scaleY_ = std::min(1.0f, plot.height / 32.0f);
        scenery_ = glGenLists(1);
        if (scenery_ != 0) {
            glNewList(scenery_, GL_COMPILE);
            drawPark(plot);
            glEndList();
        }
        addCollider(ctx, {-15, 0, -35}, {15, 28, -23});
        addCollider(ctx, {-36.5f, 0, -19.5f}, {-11.5f, 10, 20.5f});
        addCollider(ctx, {15.6f, 0, -8.4f}, {32.4f, 9.5f, 8.4f});
        for (int stall = 0; stall < 6; ++stall) {
            const float x = -30 + stall * 12.0f;
            addCollider(ctx, {x - 2.2f, 0, -46.75f}, {x + 2.2f, 3.6f, -43.25f});
        }
        addCollider(ctx, {-16.2f, 0, 37.25f}, {-11.8f, 3.6f, 40.75f});
        ctx.log("Aurora Park: three custom rides, twelve upright cabins, open pedestrian promenades.");
    }

    void draw(const citylab::Context& ctx) const override {
        if (scenery_ != 0) glCallList(scenery_);
        else drawPark(ctx.plot());
    }

private:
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
        glTranslatef(0, 0, -29);
        drawFerrisWheel();
        glPopMatrix();
        glPushMatrix();
        glTranslatef(-24, 0, 0.5f);
        drawRollerCoaster();
        glPopMatrix();
        glPushMatrix();
        glTranslatef(24, 0, 0);
        glRotatef(-12, 0, 1, 0);
        drawCarousel();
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
    }

    void drawLandscape() const {
        fence(0, -48.5f, 76);
        fence(-38.5f, 0, 97, 90);
        fence(38.5f, 0, 97, 90);
        fence(-22, 48, 32);
        fence(22, 48, 32);
        for (float side : {-1.0f, 1.0f}) {
            for (float depth : {-32.0f, -10.0f, 10.0f, 35.0f, 44.0f}) {
                glPushMatrix();
                glTranslatef(side * 36.7f, 0, depth);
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
                props::flowerBed();
                glPopMatrix();
            }
            for (float x : {14.0f, 22.0f, 30.0f}) {
                glPushMatrix();
                glTranslatef(side * x, 0, -35.2f);
                props::flowerBed();
                glPopMatrix();
            }
        }
        for (int bed = 0; bed < 6; ++bed) {
            glPushMatrix();
            glTranslatef(-29 + bed * 11.5f, 0, 32.7f);
            props::flowerBed();
            glPopMatrix();
        }
    }

    GLuint scenery_ = 0;
    float scaleX_ = 1;
    float scaleY_ = 1;
    float scaleZ_ = 1;
};

} // namespace team13

CITYLAB_REGISTER_ZONE(team13::MyZone);
