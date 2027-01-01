
#include "Terminal.h"

#include <citylab/CityLab.h>
#include "ScenePalette.h"
#include <cmath>

constexpr float STATION_BASE_HEIGHT = 7.0f;


namespace team16 {

using namespace citylab;

namespace {
    constexpr float RAIL_HEIGHT = 6.0f; // World height = 8.6
    constexpr float TURN_RADIUS = 5.2f;
    constexpr float TRACK_WIDTH = 0.18f;
    constexpr float TRACK_HEIGHT = 0.18f;

    constexpr float METAL_R = 0.349020f;
    constexpr float METAL_G = 0.400000f;
    constexpr float METAL_B = 0.415686f;

    constexpr float PI = 3.14159265f;
}

Terminal::Terminal(float x, float z, bool lowerStation)
    : x_(x), z_(z), lowerStation_(lowerStation) {
}


// Draw a rectangular box.
void Terminal::drawBox(float x, float y, float z,
                       float width, float height,
                       float depth) const {

    const float w = width / 2.0f;
    const float h = height / 2.0f;
    const float d = depth / 2.0f;

    glBegin(GL_QUADS);

    // Front
    glVertex3f(x-w, y-h, z+d);
    glVertex3f(x+w, y-h, z+d);
    glVertex3f(x+w, y+h, z+d);
    glVertex3f(x-w, y+h, z+d);

    // Back
    glVertex3f(x+w, y-h, z-d);
    glVertex3f(x-w, y-h, z-d);
    glVertex3f(x-w, y+h, z-d);
    glVertex3f(x+w, y+h, z-d);

    // Left
    glVertex3f(x-w, y-h, z-d);
    glVertex3f(x-w, y-h, z+d);
    glVertex3f(x-w, y+h, z+d);
    glVertex3f(x-w, y+h, z-d);

    // Right
    glVertex3f(x+w, y-h, z+d);
    glVertex3f(x+w, y-h, z-d);
    glVertex3f(x+w, y+h, z-d);
    glVertex3f(x+w, y+h, z+d);

    // Top
    glVertex3f(x-w, y+h, z-d);
    glVertex3f(x-w, y+h, z+d);
    glVertex3f(x+w, y+h, z+d);
    glVertex3f(x+w, y+h, z-d);

    // Bottom
    glVertex3f(x-w, y-h, z+d);
    glVertex3f(x-w, y-h, z-d);
    glVertex3f(x+w, y-h, z-d);
    glVertex3f(x+w, y-h, z+d);

    glEnd();
}


// Draw a horizontal beam between two XZ points.
void Terminal::drawHorizontalBeam(
    float x1, float z1,
    float x2, float z2,
    float y, float width,
    float height) const {

    const float dx = x2 - x1;
    const float dz = z2 - z1;

    const float length = std::sqrt(dx * dx + dz * dz);
    const float angle = std::atan2(dx, dz) * 180.0f / PI;

    glPushMatrix();

    glTranslatef((x1 + x2) / 2.0f,
                 y,
                 (z1 + z2) / 2.0f);

    glRotatef(angle, 0.0f, 1.0f, 0.0f);

    drawBox(0.0f, 0.0f, 0.0f,
            width, height, length);

    glPopMatrix();
}


// Two parallel tracks connecting the station entrance to the turn.
void Terminal::drawStraightTracks() const {

    const float entranceZ = lowerStation_ ? -4.4f : 4.4f;
    const float turnZ = 0.0f;

    for (float trackX : {-TURN_RADIUS, TURN_RADIUS}) {

        drawHorizontalBeam(
            trackX, entranceZ,
            trackX, turnZ,
            RAIL_HEIGHT,
            TRACK_WIDTH,
            TRACK_HEIGHT
        );
    }
}


// Curved track connecting the two straight tracks.
void Terminal::drawTurnTrack() const {

    const float turnZ = 0.0f;
    const float direction = lowerStation_ ? 1.0f : -1.0f;

    const int segments = 32;

    for (int i = 0; i < segments; ++i) {

        const float a1 = PI - PI * i / segments;
        const float a2 = PI - PI * (i + 1) / segments;

        const float x1 = TURN_RADIUS * std::cos(a1);
        const float z1 = turnZ +
            direction * TURN_RADIUS * std::sin(a1);

        const float x2 = TURN_RADIUS * std::cos(a2);
        const float z2 = turnZ +
            direction * TURN_RADIUS * std::sin(a2);

        drawHorizontalBeam(
            x1, z1, x2, z2,
            RAIL_HEIGHT,
            TRACK_WIDTH,
            TRACK_HEIGHT
        );
    }
}


// Horizontal circular bullwheel.
void Terminal::drawBullwheel() const {

    const float turnZ = 0.0f;

    const float outerRadius = TURN_RADIUS + 0.35f;
    const float innerRadius = TURN_RADIUS - 0.35f;
    const float halfHeight = 0.14f;

    const int segments = 40;

    // Top and bottom surfaces of the annular wheel.
    for (int side = 0; side < 2; ++side) {

        const float y = RAIL_HEIGHT +
            (side == 0 ? halfHeight : -halfHeight);

        glBegin(GL_QUAD_STRIP);

        for (int i = 0; i <= segments; ++i) {

            const float angle = 2.0f * PI * i / segments;

            const float c = std::cos(angle);
            const float s = std::sin(angle);

            glVertex3f(outerRadius * c, y,
                       turnZ + outerRadius * s);

            glVertex3f(innerRadius * c, y,
                       turnZ + innerRadius * s);
        }

        glEnd();
    }

    // Outer and inner vertical edges.
    for (float radius : {outerRadius, innerRadius}) {

        glBegin(GL_QUAD_STRIP);

        for (int i = 0; i <= segments; ++i) {

            const float angle = 2.0f * PI * i / segments;

            const float x = radius * std::cos(angle);
            const float z = turnZ + radius * std::sin(angle);

            glVertex3f(x, RAIL_HEIGHT - halfHeight, z);
            glVertex3f(x, RAIL_HEIGHT + halfHeight, z);
        }

        glEnd();
    }

    // Central vertical axle
drawBox(
    0.0f,
    RAIL_HEIGHT + 0.35f,
    turnZ,
    0.55f,
    0.7f,
    0.55f
);
}


void Terminal::drawSupportFrame() const {

    const float turnZ = 0.0f;

    // One central support column
    drawBox(
        0.0f,
        (0.5f + RAIL_HEIGHT) / 2.0f,
        turnZ,
        0.75f,
        RAIL_HEIGHT - 0.5f,
        0.75f
    );
}


// Draw the complete terminal mechanism.
void Terminal::draw(float stationX, float stationZ) const {

    glPushMatrix();

    // Parent transform: Station position
    glTranslatef(stationX, 0.0f, stationZ);

    // Child transform: Terminal local position
    glTranslatef(x_, STATION_BASE_HEIGHT + 0.01f, z_);

    glColor3f(METAL_R, METAL_G, METAL_B);

    drawSupportFrame();
    drawStraightTracks();
    drawTurnTrack();
    drawBullwheel();

    glPopMatrix();
}

} // namespace team16
