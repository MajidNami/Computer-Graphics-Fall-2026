
#include "Cable.h"

#include <citylab/CityLab.h>
#include "ScenePalette.h"
#include <cmath>

namespace team16 {

using namespace citylab;

namespace {

constexpr float LOWER_STATION_Z = 21.0f;
constexpr float UPPER_STATION_Z = -33.0f;

constexpr float TOWER_1_Z = 4.0f;
constexpr float TOWER_2_Z = -16.0f;

// Cable distance from the center of the station.
constexpr float CABLE_X_OFFSET = 5.2f;

// Cable heights in world coordinates.
constexpr float TERMINAL_CABLE_HEIGHT = 13.25f;
constexpr float TOWER_CABLE_HEIGHT = 15.65f;

constexpr int CABLE_SEGMENTS = 48;

constexpr float CABLE_R = 0.203922f;
constexpr float CABLE_G = 0.239216f;
constexpr float CABLE_B = 0.250980f;

constexpr float PI = 3.14159265f;

// Draw the semicircular cable section around a terminal.
// direction = +1: lower station, arc extends toward +Z.
// direction = -1: upper station, arc extends toward -Z.
void drawTurnaround(float stationZ, float direction) {

    glBegin(GL_LINE_STRIP);

    for (int i = 0; i <= CABLE_SEGMENTS; ++i) {

        const float t =
            static_cast<float>(i) / CABLE_SEGMENTS;

        // Travel from the left cable to the right cable.
        const float angle = PI * (1.0f - t);

        const float x =
            CABLE_X_OFFSET * std::cos(angle);

        const float z =
            stationZ +
            direction * CABLE_X_OFFSET * std::sin(angle);

        glVertex3f(x, TERMINAL_CABLE_HEIGHT, z);
    }

    glEnd();
}

}

Cable::Cable() = default;


void Cable::drawSpan(
    float x,
    float z1,
    float y1,
    float z2,
    float y2,
    float sag
) const {

    // Quadratic Bezier control point.
    const float controlZ = (z1 + z2) * 0.5f;
    const float controlY = (y1 + y2) * 0.5f - 2.0f * sag;

    glBegin(GL_LINE_STRIP);

    for (int i = 0; i <= CABLE_SEGMENTS; ++i) {

        const float t =
            static_cast<float>(i) / CABLE_SEGMENTS;

        const float oneMinusT = 1.0f - t;

        const float z =
            oneMinusT * oneMinusT * z1 +
            2.0f * oneMinusT * t * controlZ +
            t * t * z2;

        const float y =
            oneMinusT * oneMinusT * y1 +
            2.0f * oneMinusT * t * controlY +
            t * t * y2;

        glVertex3f(x, y, z);
    }

    glEnd();
}


void Cable::drawCableLine(float x) const {

    // Lower station -> Tower 1
    drawSpan(
        x,
        LOWER_STATION_Z,
        TERMINAL_CABLE_HEIGHT,
        TOWER_1_Z,
        TOWER_CABLE_HEIGHT,
        0.25f
    );

    // Tower 1 -> Tower 2
    drawSpan(
        x,
        TOWER_1_Z,
        TOWER_CABLE_HEIGHT,
        TOWER_2_Z,
        TOWER_CABLE_HEIGHT,
        0.40f
    );

    // Tower 2 -> Upper station
    drawSpan(
        x,
        TOWER_2_Z,
        TOWER_CABLE_HEIGHT,
        UPPER_STATION_Z,
        TERMINAL_CABLE_HEIGHT,
        0.25f
    );
}


void Cable::draw() const {

    glDisable(GL_LIGHTING);

    glColor3f(CABLE_R, CABLE_G, CABLE_B);
    glLineWidth(3.0f);

    // Two straight cable lines.
    drawCableLine(-CABLE_X_OFFSET);
    drawCableLine(CABLE_X_OFFSET);

    // Lower terminal: connect the two cable lines
    // with a semicircle extending toward +Z.
    drawTurnaround(LOWER_STATION_Z, 1.0f);

    // Upper terminal: connect the two cable lines
    // with a semicircle extending toward -Z.
    drawTurnaround(UPPER_STATION_Z, -1.0f);

    glLineWidth(1.0f);

    glEnable(GL_LIGHTING);
}

}
