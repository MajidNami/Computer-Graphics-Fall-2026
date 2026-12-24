#include "Station.h"
#include "stations/ElevatorLayout.h"
#include <citylab/CityLab.h>
#include "ScenePalette.h"
#include <algorithm>
#include <cmath>
#include "cable_car/Terminal.h"

constexpr float STATION_BASE_HEIGHT = 7.0f;
constexpr float ELEVATOR_CABIN_HEIGHT = 2.5f;
constexpr float ELEVATOR_SHAFT_CLEARANCE = 0.5f;

constexpr float FRAME_R = 0.203922f;
constexpr float FRAME_G = 0.239216f;
constexpr float FRAME_B = 0.250980f;

constexpr float ELEVATOR_TOP_HEIGHT =
    STATION_BASE_HEIGHT + ELEVATOR_CABIN_HEIGHT
    + ELEVATOR_SHAFT_CLEARANCE;

    constexpr float METAL_R = 0.349020f;
    constexpr float METAL_G = 0.400000f;
    constexpr float METAL_B = 0.415686f;

namespace team16 {

using namespace citylab;

Station::Station(float x, float z)
    : x_(x), z_(z) {
}

void Station::draw(bool animateEntranceElevator) const {
    drawPlatform();
    drawColumns();
    drawWalls();
    drawRoof();
    drawSupportStructure();
    drawEmergencyStairs();
    drawElevators(animateEntranceElevator);

    // Shift each terminal inward so its turnaround stays on the station floor
    // and clears the fully covered exterior wall.
    const bool lowerStation = z_ > 0.0f;
    const float terminalOffsetZ = lowerStation ? -2.0f : 2.0f;
    Terminal terminal(0.0f, terminalOffsetZ, lowerStation);
    terminal.draw(x_, z_);
}

void drawBox(float x, float y, float z,
             float width, float height, float depth) {

    float w = width / 2.0f;
    float h = height / 2.0f;
    float d = depth / 2.0f;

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

namespace {
// Elevator boxes use per-face normals so moving and fixed cars receive the
// same lighting even when drawn after different scene geometry.
void drawElevatorBox(float x, float y, float z, float w, float h, float d) {
    glPushMatrix();
    glTranslatef(x, y, z);
    shapes::box(w, h, d);
    glPopMatrix();
}

constexpr int STAIR_STEPS = 40;
constexpr float STAIR_X = -11.0f;
constexpr float STAIR_TOP_Z = -3.15f;
constexpr float STAIR_BOTTOM_Z = 7.65f;
constexpr float STAIR_RISE = 7.5f / STAIR_STEPS;
constexpr float STAIR_RUN = (STAIR_BOTTOM_Z - STAIR_TOP_Z) / STAIR_STEPS;
}

void Station::drawEmergencyStairs() const {
    const float direction = z_ < 0.0f ? -1.0f : 1.0f;
    glPushMatrix();
    glTranslatef(x_, 0.0f, z_);

    // The treads rise toward the landing at the left side of the platform.
    palette::apply(palette::stone);
    for (int i = 0; i < STAIR_STEPS; ++i) {
        const float z = direction * (STAIR_BOTTOM_Z - (i + 0.5f) * STAIR_RUN);
        const float top = (i + 1) * STAIR_RISE;
        drawBox(STAIR_X, top - 0.06f, z, 1.8f, 0.12f, STAIR_RUN);
    }
    drawBox(-10.95f, 7.40f, direction * -4.15f, 1.9f, 0.20f, 2.0f);

    // Sloping rails and stringers run between the two landings.
    auto slope = [direction](float x, float y1, float z1, float y2, float z2,
                    float width, float height) {
        z1 *= direction;
        z2 *= direction;
        const float dy = y1 - y2;
        const float dz = z2 - z1;
        glPushMatrix();
        glTranslatef(x, (y1 + y2) / 2.0f, (z1 + z2) / 2.0f);
        glRotatef(std::atan2(dy, dz) * 180.0f / 3.14159265f, 1, 0, 0);
        drawBox(0, 0, 0, width, height, std::sqrt(dy * dy + dz * dz));
        glPopMatrix();
    };
    palette::apply(palette::charcoal);
    for (float x : {-11.85f, -10.15f}) {
        slope(x, 7.30f, STAIR_TOP_Z, -0.20f, STAIR_BOTTOM_Z, 0.14f, 0.22f);
        slope(x, 8.55f, STAIR_TOP_Z, 1.05f, STAIR_BOTTOM_Z, 0.09f, 0.09f);
        slope(x, 8.02f, STAIR_TOP_Z, 0.52f, STAIR_BOTTOM_Z, 0.06f, 0.06f);
        for (int i = 0; i <= STAIR_STEPS; i += 4) {
            const float z = direction * (STAIR_BOTTOM_Z - i * STAIR_RUN);
            const float y = i * STAIR_RISE;
            drawBox(x, y + 0.525f, z, 0.08f, 1.05f, 0.08f);
        }
    }
    drawBox(-11.85f, 8.55f, direction * -4.15f, 0.09f, 0.09f, 2.0f);
    drawBox(-11.85f, 8.02f, direction * -4.15f, 0.06f, 0.06f, 2.0f);
    drawBox(-10.95f, 8.55f, direction * -5.12f, 1.9f, 0.09f, 0.09f);
    drawBox(-10.95f, 8.02f, direction * -5.12f, 1.9f, 0.06f, 0.06f);
    for (float x : {-11.85f, -10.05f})
        drawBox(x, 8.025f, direction * -5.12f, 0.08f, 1.05f, 0.08f);
    glPopMatrix();
}

void Station::addEmergencyStairColliders(citylab::Context& ctx) const {
    const float direction = z_ < 0.0f ? -1.0f : 1.0f;
    auto box = [&](float x, float y, float z, float w, float h, float d) {
        const glm::vec3 center(x_ + x, y, z_ + direction * z);
        const glm::vec3 half(w / 2.0f, h / 2.0f, d / 2.0f);
        ctx.addCollider(center - half, center + half);
    };
    // Two visual treads per collision step keep the rise at 0.375 m.
    constexpr int collisionSteps = STAIR_STEPS / 2;
    for (int i = 0; i < collisionSteps; ++i) {
        const float z = STAIR_BOTTOM_Z - (float(i)+0.5f)*2.0f*STAIR_RUN;
        const float top = float((i+1)*2) * STAIR_RISE;
        box(STAIR_X, top - 0.06f, z, 1.8f, 0.12f, 2.0f*STAIR_RUN);
    }
    // Approximate each railing with four sections.
    constexpr int railSections = 4;
    for (int i = 0; i < railSections; ++i) {
        const float run = (STAIR_BOTTOM_Z - STAIR_TOP_Z) / railSections;
        const float z = STAIR_BOTTOM_Z - (float(i)+0.5f)*run;
        const float top = 7.5f * float(i+1) / railSections + 1.05f;
        for (float x : {-11.85f, -10.15f})
            box(x, top/2.0f, z, 0.12f, top, run);
    }
    box(-10.95f, 7.40f, -4.15f, 1.9f, 0.20f, 2.0f);
    box(-11.85f, 8.02f, -4.15f, 0.12f, 1.05f, 2.0f);
    box(-10.95f, 8.02f, -5.12f, 1.9f, 1.05f, 0.12f);
}

void Station::drawSupportStructure() const {

    glPushMatrix();
    glTranslatef(x_, 0.0f, z_);

glColor3f(FRAME_R, FRAME_G, FRAME_B);

    // Six vertical support columns
    const float supportX[] = {-9.2f, 9.2f};
    const float supportZ[] = {-5.8f, 0.0f, 5.8f};

    for (float px : supportX) {
        for (float pz : supportZ) {

            drawBox(
                px,
                STATION_BASE_HEIGHT / 2.0f,
                pz,
                0.55f,
                STATION_BASE_HEIGHT,
                0.55f
            );
        }
    }

    // Beams under the platform - front and back
for (float pz : {-5.8f, 5.8f}) {
    drawBox(0.0f, STATION_BASE_HEIGHT, pz,
            19.0f, 0.5f, 0.55f);
}

// Beams under the platform - left and right
for (float px : {-9.2f, 9.2f}) {
    drawBox(px, STATION_BASE_HEIGHT, 0.0f,
            0.55f, 0.5f, 11.6f);
}

    glPopMatrix();
}

void Station::drawElevators(bool animateEntranceElevator) const {

    const bool lowerStation = (z_ > 0.0f);

    const float elevatorX[] = {-7.2f, 7.2f};
    const float elevatorZ = lowerStation ? elevatorLayout::shaftDistance : -elevatorLayout::shaftDistance;
    const float bridgeOffsetZ = lowerStation ? -elevatorLayout::bridgeOffset : elevatorLayout::bridgeOffset;

    const float shaftWidth = 2.5f;
    const float shaftDepth = 2.5f;
    const float shaftHeight = ELEVATOR_TOP_HEIGHT;

    const float hw = shaftWidth / 2.0f;
    const float hd = shaftDepth / 2.0f;

    // LEVEL 1: Station coordinate system
    glPushMatrix();
    glTranslatef(x_, 0.0f, z_);

    for (float ex : elevatorX) {

        // LEVEL 2: Independent elevator coordinate system
        glPushMatrix();
        glTranslatef(ex, 0.0f, elevatorZ);

        // =========================================
        // LEVEL 3 - GROUP 1: ACCESS BRIDGE
        // =========================================

        glPushMatrix();
        glTranslatef(0.0f, 0.0f, bridgeOffsetZ);

        const float bridgeWidth = 2.5f;
        const float bridgeDepth = elevatorLayout::bridgeDepth;

        const float bridgeFloorTop =
            STATION_BASE_HEIGHT + 0.22f + 0.275f;

        const float bridgeRoofY =
            ELEVATOR_TOP_HEIGHT - 0.12f;

        const float bridgeWallHeight =
            bridgeRoofY - bridgeFloorTop;

        const float bridgeWallCenterY =
            (bridgeRoofY + bridgeFloorTop) / 2.0f;

        // Bridge floor
        palette::apply(palette::stone);

        drawElevatorBox(
            0.0f,
            STATION_BASE_HEIGHT + 0.22f,
            0.0f,
            bridgeWidth,
            0.55f,
            bridgeDepth
        );

        // Glass walls and roof
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);

        palette::apply(palette::glass, 0.30f);

        drawElevatorBox(
            -1.18f, bridgeWallCenterY, 0.0f,
            0.06f, bridgeWallHeight, bridgeDepth
        );

        drawElevatorBox(
            1.18f, bridgeWallCenterY, 0.0f,
            0.06f, bridgeWallHeight, bridgeDepth
        );

        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);

        palette::apply(palette::charcoal);

        drawElevatorBox(
            0.0f, bridgeRoofY, 0.0f,
            bridgeWidth, 0.08f, bridgeDepth
        );

        // Four vertical corner posts
        for (float dx : {-1.18f, 1.18f}) {
            for (float dz : {-(bridgeDepth / 2.0f - 0.05f), bridgeDepth / 2.0f - 0.05f}) {

                drawElevatorBox(
                    dx,
                    bridgeWallCenterY,
                    dz,
                    0.13f,
                    bridgeWallHeight,
                    0.13f
                );
            }
        }

        glPopMatrix();


        // =========================================
        // LEVEL 3 - GROUP 2: UPPER GLASS WALL
        // Keep this transition wall at the lower station only. The upper
        // elevator now uses the station's rear wall portals.
        // =========================================

        // =========================================
        // LEVEL 3 - GROUP 2: UPPER GLASS WALL
        // Keep this transition wall at the lower station only. The upper
        // elevator now uses the station's rear wall portals.
        // =========================================

        if (lowerStation) {
        glPushMatrix();
        glTranslatef(0.0f, 0.0f, elevatorLayout::stationWall - elevatorLayout::shaftDistance);

        const float upperWallBottom = ELEVATOR_TOP_HEIGHT;
        const float upperWallTop = STATION_BASE_HEIGHT + 5.5f;

        const float upperWallHeight =
            upperWallTop - upperWallBottom;

        const float upperWallCenterY =
            (upperWallBottom + upperWallTop) / 2.0f;

        const float wallFrameThickness = 0.12f;
        const float wallFrameDepth = 0.14f;

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);

        palette::apply(palette::glass, 0.30f);

        drawElevatorBox(
            0.0f, upperWallCenterY, 0.0f,
            bridgeWidth, upperWallHeight, 0.06f
        );

        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);

        palette::apply(palette::charcoal);

        drawElevatorBox(
            -bridgeWidth / 2.0f,
            upperWallCenterY, 0.0f,
            wallFrameThickness, upperWallHeight,
            wallFrameDepth
        );

        drawElevatorBox(
            bridgeWidth / 2.0f,
            upperWallCenterY, 0.0f,
            wallFrameThickness, upperWallHeight,
            wallFrameDepth
        );

        drawElevatorBox(
            0.0f, upperWallBottom, 0.0f,
            bridgeWidth, wallFrameThickness, wallFrameDepth
        );

        drawElevatorBox(
            0.0f, upperWallTop, 0.0f,
            bridgeWidth, wallFrameThickness, wallFrameDepth
        );

        glPopMatrix();
        }

        // =========================================
        // LEVEL 3 - GROUP 3: ELEVATOR SHAFT
        // =========================================

        glPushMatrix();
        glTranslatef(0.0f, 0.0f, 0.0f);

        // Glass shaft
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);

        palette::apply(palette::glass, 0.30f);

        glBegin(GL_QUADS);

        // Front glass
        glNormal3f(0.0f, 0.0f, 1.0f);
        glVertex3f(-hw, 0.0f, hd);
        glVertex3f(hw, 0.0f, hd);
        glVertex3f(hw, shaftHeight, hd);
        glVertex3f(-hw, shaftHeight, hd);

        // Back glass: central opening
        glNormal3f(0.0f, 0.0f, -1.0f);
        glVertex3f(-hw, 0.0f, -hd);
        glVertex3f(-0.9f, 0.0f, -hd);
        glVertex3f(-0.9f, shaftHeight, -hd);
        glVertex3f(-hw, shaftHeight, -hd);

        glVertex3f(0.9f, 0.0f, -hd);
        glVertex3f(hw, 0.0f, -hd);
        glVertex3f(hw, shaftHeight, -hd);
        glVertex3f(0.9f, shaftHeight, -hd);

        // Left glass
        glNormal3f(-1.0f, 0.0f, 0.0f);
        glVertex3f(-hw, 0.0f, -hd);
        glVertex3f(-hw, 0.0f, hd);
        glVertex3f(-hw, shaftHeight, hd);
        glVertex3f(-hw, shaftHeight, -hd);

        // Right glass
        glNormal3f(1.0f, 0.0f, 0.0f);
        glVertex3f(hw, 0.0f, hd);
        glVertex3f(hw, 0.0f, -hd);
        glVertex3f(hw, shaftHeight, -hd);
        glVertex3f(hw, shaftHeight, hd);

        glEnd();

        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);

        // Horizontal orange beams
        palette::apply(palette::charcoal);

        const float horizontalLevels[] = {2.0f, 5.0f, 8.0f};

        for (float y : horizontalLevels) {

            for (float dz : {-hd, hd}) {
                drawElevatorBox(
                    0.0f, y, dz,
                    shaftWidth, 0.12f, 0.12f
                );
            }

            for (float dx : {-hw, hw}) {
                drawElevatorBox(
                    dx, y, 0.0f,
                    0.12f, 0.12f, shaftDepth
                );
            }
        }

        // Four vertical shaft frame columns
        for (float dx : {-hw, hw}) {
            for (float dz : {-hd, hd}) {

                drawElevatorBox(
                    dx,
                    shaftHeight / 2.0f,
                    dz,
                    0.15f,
                    shaftHeight,
                    0.15f
                );
            }
        }

        // Shaft top frame
        drawElevatorBox(
            0.0f,
            ELEVATOR_TOP_HEIGHT,
            0.0f,
            shaftWidth + 0.15f,
            0.15f,
            shaftDepth + 0.15f
        );

        glPopMatrix();


        const bool drawCarAndDoors = !(animateEntranceElevator
            && lowerStation && ex < 0.0f);
        if (drawCarAndDoors) {
        // =========================================
        // LEVEL 3 - GROUP 4: ELEVATOR CABIN
        // =========================================

        glPushMatrix();
        glTranslatef(0.0f, STATION_BASE_HEIGHT, 0.0f);

        glColor3f(METAL_R, METAL_G, METAL_B);

        // Cabin floor
        drawElevatorBox(
            0.0f, 0.06f, 0.0f,
            2.15f, 0.12f, 2.15f
        );

        // Cabin ceiling
        drawElevatorBox(
            0.0f, ELEVATOR_CABIN_HEIGHT - 0.06f, 0.0f,
            1.9f, 0.12f, 1.9f
        );

        // Cabin vertical frames
        for (float dx : {-1.0f, 1.0f}) {
            for (float dz : {-1.0f, 1.0f}) {

                drawElevatorBox(
                    dx,
                    ELEVATOR_CABIN_HEIGHT / 2.0f,
                    dz,
                    0.09f,
                    ELEVATOR_CABIN_HEIGHT - 0.12f,
                    0.09f
                );
            }
        }

        glPopMatrix();


        // =========================================
        // LEVEL 3 - GROUP 5: ENTRANCE DOORS
        // =========================================

        glPushMatrix();
        glTranslatef(0.0f, 0.0f, 0.0f);

        const float doorWidth = 0.9f;
        const float doorHeight = 2.2f;
        const float doorThickness = 0.05f;
        const float doorY = doorHeight / 2.0f;

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);

        palette::apply(palette::glass, 0.45f);

        const float entranceDoorZ = lowerStation ? hd : -hd;
        drawElevatorBox(
            -doorWidth / 2.0f, doorY, entranceDoorZ,
            doorWidth, doorHeight, doorThickness
        );
        drawElevatorBox(
            doorWidth / 2.0f, doorY, entranceDoorZ,
            doorWidth, doorHeight, doorThickness
        );

        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);

        // Orange door frames
        palette::apply(palette::charcoal);

        const float entranceDoorFrameZ = lowerStation ? hd : -hd;
        drawElevatorBox(-0.95f, doorY, entranceDoorFrameZ,
                0.10f, doorHeight, 0.10f);
        drawElevatorBox(0.95f, doorY, entranceDoorFrameZ,
                0.10f, doorHeight, 0.10f);
        drawElevatorBox(0.0f, doorHeight, entranceDoorFrameZ,
                2.0f, 0.10f, 0.10f);

        glPopMatrix();


        // =========================================
        // LEVEL 3 - GROUP 6: STATION-SIDE CABIN DOORS
        // =========================================

        glPushMatrix();
        glTranslatef(0.0f, STATION_BASE_HEIGHT, 0.0f);

        const float upperDoorWidth = 0.9f;
        const float upperDoorHeight = 2.2f;
        const float upperDoorY = upperDoorHeight / 2.0f;
        const float upperDoorZ = lowerStation ? -hd : hd;

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);

        palette::apply(palette::glass, 0.45f);

        drawElevatorBox(
            -upperDoorWidth / 2.0f,
            upperDoorY,
            upperDoorZ,
            upperDoorWidth,
            upperDoorHeight,
            0.05f
        );

        drawElevatorBox(
            upperDoorWidth / 2.0f,
            upperDoorY,
            upperDoorZ,
            upperDoorWidth,
            upperDoorHeight,
            0.05f
        );

        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);

        palette::apply(palette::charcoal);

        drawElevatorBox(
            -0.95f, upperDoorY, upperDoorZ,
            0.10f, upperDoorHeight, 0.10f
        );

        drawElevatorBox(
            0.95f, upperDoorY, upperDoorZ,
            0.10f, upperDoorHeight, 0.10f
        );

        drawElevatorBox(
            0.0f,
            upperDoorHeight,
            upperDoorZ,
            2.0f, 0.10f, 0.10f
        );

        glPopMatrix();

        }

        // End of this elevator's coordinate system
        glPopMatrix();
    }

    // End of station coordinate system
    glPopMatrix();
}

void Station::drawEntranceElevator(float carFloorY,
                                   float groundStructureDoor,
                                   float groundCabinDoor,
                                   float platformStructureDoor,
                                   float platformCabinDoor) const {
    if (z_ <= 0.0f) return;
    constexpr float elevatorX = -7.2f;
    constexpr float elevatorZ = elevatorLayout::shaftDistance;
    constexpr float halfDepth = 1.25f;
    const float groundSideZ = elevatorZ + halfDepth;
    const float platformSideZ = elevatorZ - halfDepth;

    const auto drawLeaves = [](float z, float y, float opening) {
        const float shift = 0.42f * std::clamp(opening, 0.0f, 1.0f);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        palette::apply(palette::glass, 0.45f);
        for (float side : {-1.0f, 1.0f}) {
            drawElevatorBox(side * (0.45f + shift), y, z,
                    0.9f, 2.2f, 0.05f);
        }
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
        glColor3f(FRAME_R, FRAME_G, FRAME_B);
        drawElevatorBox(-0.95f, y, z, 0.10f, 2.2f, 0.10f);
        drawElevatorBox(0.95f, y, z, 0.10f, 2.2f, 0.10f);
        drawElevatorBox(0.0f, y + 1.1f, z, 2.0f, 0.10f, 0.10f);
    };

    glPushMatrix();
    glTranslatef(x_ + elevatorX, 0.0f, z_ + elevatorZ);
    glColor3f(METAL_R, METAL_G, METAL_B);
    drawElevatorBox(0.0f, carFloorY + 0.06f, 0.0f, 2.15f, 0.12f, 2.15f);
    drawElevatorBox(0.0f, carFloorY + ELEVATOR_CABIN_HEIGHT - 0.06f, 0.0f, 1.9f, 0.12f, 1.9f);
    glColor3f(METAL_R, METAL_G, METAL_B);
    for (float dx : {-1.0f, 1.0f}) {
        for (float dz : {-1.0f, 1.0f}) {
            drawElevatorBox(dx, carFloorY + ELEVATOR_CABIN_HEIGHT / 2.0f, dz,
                    0.09f, ELEVATOR_CABIN_HEIGHT - 0.24f, 0.09f);
        }
    }
    // Keep the car doors inside the shaft doors so their glass does not overlap.
    constexpr float cabinDoorZ = 1.075f;
    drawLeaves(cabinDoorZ, carFloorY + 1.1f, groundCabinDoor);
    drawLeaves(-cabinDoorZ, carFloorY + 1.1f, platformCabinDoor);
    glPopMatrix();

    // The landing doors are fixed to the shaft at ground and station levels.
    glPushMatrix();
    glTranslatef(x_ + elevatorX, 0.0f, z_);
    drawLeaves(groundSideZ, 1.1f, groundStructureDoor);
    drawLeaves(platformSideZ, 8.1f, platformStructureDoor);
    glPopMatrix();
}

void Station::drawPlatform() const {

    glPushMatrix();
    glTranslatef(x_, STATION_BASE_HEIGHT + 0.25f, z_);
    palette::apply(palette::stone);

    glBegin(GL_QUADS);

    // Top
    glNormal3f(0.0f, 1.0f, 0.0f);

    glVertex3f(-10.0f, 0.25f, -6.5f);
    glVertex3f( 10.0f, 0.25f, -6.5f);
    glVertex3f( 10.0f, 0.25f,  6.5f);
    glVertex3f(-10.0f, 0.25f,  6.5f);

    // Front
    glVertex3f(-10.0f, -0.25f, 6.5f);
    glVertex3f( 10.0f, -0.25f, 6.5f);
    glVertex3f( 10.0f,  0.25f, 6.5f);
    glVertex3f(-10.0f,  0.25f, 6.5f);

    glEnd();

    glPopMatrix();
}



void Station::drawColumns() const {

    const float positionsX[] = {-9.2f, 9.2f};
    const float positionsZ[] = {-5.7f, 5.7f};

    palette::apply(palette::ivory);

    for (float px : positionsX) {
        for (float pz : positionsZ) {

            glPushMatrix();

            glTranslatef(x_ + px, STATION_BASE_HEIGHT + 3.25f, z_ + pz);

            glBegin(GL_QUADS);

            float w = 0.25f;
            float h = 2.75f;
            float d = 0.25f;

            // Front
            glVertex3f(-w, -h, d);
            glVertex3f(w, -h, d);
            glVertex3f(w, h, d);
            glVertex3f(-w, h, d);

            // Back
            glVertex3f(w, -h, -d);
            glVertex3f(-w, -h, -d);
            glVertex3f(-w, h, -d);
            glVertex3f(w, h, -d);

            // Left
            glVertex3f(-w, -h, -d);
            glVertex3f(-w, -h, d);
            glVertex3f(-w, h, d);
            glVertex3f(-w, h, -d);

            // Right
            glVertex3f(w, -h, d);
            glVertex3f(w, -h, -d);
            glVertex3f(w, h, -d);
            glVertex3f(w, h, d);

            // Top
            glVertex3f(-w, h, -d);
            glVertex3f(-w, h, d);
            glVertex3f(w, h, d);
            glVertex3f(w, h, -d);

            // Bottom
            glVertex3f(-w, -h, d);
            glVertex3f(-w, -h, -d);
            glVertex3f(w, -h, -d);
            glVertex3f(w, -h, d);

            glEnd();

            glPopMatrix();
        }
    }
}





void Station::drawWalls() const {

    // =============================================
    // 1. DIMENSIONS
    // =============================================

    const float leftX  = -8.9f;
    const float rightX =  8.9f;

    const float bottomY = 0.5f;
    const float topY    = 5.5f;

    const float frontZ =  5.4f;
    const float backZ  = -5.4f;

    // Elevator centers and dimensions
    const float elevatorInner = 5.95f;
    const float elevatorOuter = 8.45f;

    // Identify upper station
    const bool isUpperStation = (z_ < 0.0f);

    // Glass appearance
    const float glassR = 0.560784f;
    const float glassG = 0.725490f;
    const float glassB = 0.749020f;
    const float glassA = 0.30f;

    // Charcoal frame appearance
    const float frameR = 0.203922f;
    const float frameG = 0.239216f;
    const float frameB = 0.250980f;

    glPushMatrix();
    glTranslatef(x_, STATION_BASE_HEIGHT, z_);

    // =============================================
    // 2. GLASS PANEL HELPERS
    // =============================================

    auto glassFrontBack = [](float x1, float x2,
                             float y1, float y2,
                             float z) {

        glVertex3f(x1, y1, z);
        glVertex3f(x2, y1, z);
        glVertex3f(x2, y2, z);
        glVertex3f(x1, y2, z);
    };

    auto glassSide = [](float x,
                        float z1, float z2,
                        float y1, float y2) {

        glVertex3f(x, y1, z1);
        glVertex3f(x, y1, z2);
        glVertex3f(x, y2, z2);
        glVertex3f(x, y2, z1);
    };

    // =============================================
    // 3. GLASS WALLS
    // =============================================

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);

    glColor4f(glassR, glassG, glassB, glassA);

    glBegin(GL_QUADS);

    // ---------------------------------------------
    // LEFT SIDE WALL
    // ---------------------------------------------

    // The emergency landing opens onto the platform through this doorway.
    const float stairOpeningZ = isUpperStation ? 4.15f : -4.15f;
    glassSide(leftX, backZ, stairOpeningZ - 1.0f, bottomY, topY);
    glassSide(leftX, stairOpeningZ + 1.0f, frontZ, bottomY, topY);
    glassSide(leftX, stairOpeningZ - 1.0f, stairOpeningZ + 1.0f, 2.90f, topY);

    // ---------------------------------------------
    // RIGHT SIDE WALL
    // ---------------------------------------------

    glassSide(
        rightX,
        backZ, frontZ,
        bottomY, topY
    );

    // ---------------------------------------------
    // FRONT WALL
    // The upper station's front passage is fully open.
    // The lower station keeps its covered central panel.
    // ---------------------------------------------

    if (!isUpperStation) {
        glassFrontBack(leftX, -elevatorOuter, bottomY, topY, frontZ);
        glassFrontBack(-elevatorInner, elevatorInner,
                       bottomY, topY, frontZ);
        glassFrontBack(elevatorOuter, rightX, bottomY, topY, frontZ);
    }

    // ---------------------------------------------
    // BACK WALL
    // ---------------------------------------------

    if (isUpperStation) {
        // Keep the upper back wall, with two low openings for the elevator bridges.
        const float portalTop = 2.38f;
        glassFrontBack(leftX, rightX, portalTop, topY, backZ);
        glassFrontBack(leftX, -elevatorOuter,
                       bottomY, portalTop, backZ);
        glassFrontBack(-elevatorInner, elevatorInner,
                       bottomY, portalTop, backZ);
        glassFrontBack(elevatorOuter, rightX,
                       bottomY, portalTop, backZ);
    }

    glEnd();

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    // =============================================
    // 4. FRAME HELPERS
    // =============================================

    auto verticalFrame = [](float x, float y1,
                            float y2, float z) {

        const float t = 0.09f;

        glVertex3f(x - t / 2, y1, z);
        glVertex3f(x + t / 2, y1, z);
        glVertex3f(x + t / 2, y2, z);
        glVertex3f(x - t / 2, y2, z);
    };

    auto horizontalFrame = [](float x1, float x2,
                              float y, float z) {

        const float t = 0.10f;

        glVertex3f(x1, y, z);
        glVertex3f(x2, y, z);
        glVertex3f(x2, y + t, z);
        glVertex3f(x1, y + t, z);
    };

    // =============================================
    // 5. ORANGE-RED METAL FRAMES
    // =============================================

    glColor3f(frameR, frameG, frameB);

    glBegin(GL_QUADS);

    // ---------------------------------------------
    // SIDE WALL VERTICAL FRAMES
    // ---------------------------------------------

    for (int i = 0; i <= 4; ++i) {

        const float z = backZ + i * 2.7f;

        // Left side
        glVertex3f(leftX - 0.045f, bottomY, z - 0.045f);
        glVertex3f(leftX + 0.045f, bottomY, z - 0.045f);
        glVertex3f(leftX + 0.045f, topY, z - 0.045f);
        glVertex3f(leftX - 0.045f, topY, z - 0.045f);

        // Right side
        glVertex3f(rightX - 0.045f, bottomY, z + 0.045f);
        glVertex3f(rightX + 0.045f, bottomY, z + 0.045f);
        glVertex3f(rightX + 0.045f, topY, z + 0.045f);
        glVertex3f(rightX - 0.045f, topY, z + 0.045f);
    }

    // ---------------------------------------------
    // SIDE WALL HORIZONTAL FRAMES
    // ---------------------------------------------

    for (float y : {0.55f, 5.45f}) {

        // Left side
        glVertex3f(leftX - 0.045f, y, backZ);
        glVertex3f(leftX + 0.045f, y, backZ);
        glVertex3f(leftX + 0.045f, y + 0.10f, backZ);
        glVertex3f(leftX - 0.045f, y + 0.10f, backZ);

        glVertex3f(leftX - 0.045f, y, frontZ);
        glVertex3f(leftX + 0.045f, y, frontZ);
        glVertex3f(leftX + 0.045f, y + 0.10f, frontZ);
        glVertex3f(leftX - 0.045f, y + 0.10f, frontZ);

        // Right side
        glVertex3f(rightX - 0.045f, y, backZ);
        glVertex3f(rightX + 0.045f, y, backZ);
        glVertex3f(rightX + 0.045f, y + 0.10f, backZ);
        glVertex3f(rightX - 0.045f, y + 0.10f, backZ);

        glVertex3f(rightX - 0.045f, y, frontZ);
        glVertex3f(rightX + 0.045f, y, frontZ);
        glVertex3f(rightX + 0.045f, y + 0.10f, frontZ);
        glVertex3f(rightX - 0.045f, y + 0.10f, frontZ);
    }

    
    // =============================================
    // 6. FRONT WALL FRAMES
    // The upper station front is open with no glass or framing.
    // =============================================

    if (!isUpperStation) {
    // Outer panel boundaries
    verticalFrame(leftX, bottomY, topY, frontZ);
    verticalFrame(-elevatorOuter, bottomY, topY, frontZ);
    verticalFrame(-elevatorInner, bottomY, topY, frontZ);
    verticalFrame(elevatorInner, bottomY, topY, frontZ);
    verticalFrame(elevatorOuter, bottomY, topY, frontZ);
    verticalFrame(rightX, bottomY, topY, frontZ);

    // Left narrow panel horizontal frames
    horizontalFrame(leftX, -elevatorOuter,
                    0.55f, frontZ);

    horizontalFrame(leftX, -elevatorOuter,
                    5.45f, frontZ);

    // Central panel:
    // Only the lower station has glass between elevators.
    if (!isUpperStation) {

        const int centralSegments = 5;

        const float centralWidth =
            (2.0f * elevatorInner) / centralSegments;

        // Equally spaced vertical frames
        for (int i = 1; i < centralSegments; ++i) {

            const float x =
                -elevatorInner + i * centralWidth;

            verticalFrame(x, bottomY, topY, frontZ);
        }

        // Top and bottom horizontal frames
        horizontalFrame(-elevatorInner, elevatorInner,
                        0.55f, frontZ);

        horizontalFrame(-elevatorInner, elevatorInner,
                        5.45f, frontZ);
    }

    // Right narrow panel horizontal frames
    horizontalFrame(elevatorOuter, rightX,
                    0.55f, frontZ);

    horizontalFrame(elevatorOuter, rightX,
                    5.45f, frontZ);
    }

    // =============================================
    // 7. BACK WALL FRAMES
    // =============================================

    if (isUpperStation) {
        const float portalTop = 2.38f;

        for (float x : {leftX, -elevatorOuter, -elevatorInner,
                        elevatorInner, elevatorOuter, rightX}) {
            verticalFrame(x, bottomY, topY, backZ);
        }

        // Bottom sill and top lintel framing leave both bridge entrances clear.
        horizontalFrame(leftX, -elevatorOuter, 0.55f, backZ);
        horizontalFrame(-elevatorInner, elevatorInner, 0.55f, backZ);
        horizontalFrame(elevatorOuter, rightX, 0.55f, backZ);
        horizontalFrame(-elevatorOuter, -elevatorInner, portalTop, backZ);
        horizontalFrame(elevatorInner, elevatorOuter, portalTop, backZ);
        horizontalFrame(leftX, rightX, 5.45f, backZ);
    }

    glEnd();

    // Frame the opening from the emergency landing.
    palette::apply(palette::charcoal);
    for (float z : {stairOpeningZ - 1.0f, stairOpeningZ + 1.0f})
        drawBox(leftX, 1.70f, z, 0.14f, 2.40f, 0.12f);
    drawBox(leftX, 2.90f, stairOpeningZ, 0.14f, 0.12f, 2.12f);

    glPopMatrix();
}




void Station::drawRoof() const {

    glPushMatrix();
    glTranslatef(x_, STATION_BASE_HEIGHT, z_);

    // =================================
    // 1. CURVED ORANGE ROOF SURFACE
    // =================================

    const float halfWidth = 10.2f;
    const float halfDepth = 6.4f;

    // The roof only curves along x, so it needs no subdivision along z.
    const int widthSegments = 20;
    const int depthSegments = 1;

    // Curved roof profile
    auto roofHeight = [](float x) {
    const float t = x / 10.2f;
    return 6.0f + 1.0f * (1.0f - t * t);
};

    // Solid forest-green roof
    palette::apply(palette::forest);

    glBegin(GL_QUADS);

    for (int i = 0; i < widthSegments; ++i) {

        float x0 = -halfWidth +
            (2.0f * halfWidth * i / widthSegments);

        float x1 = -halfWidth +
            (2.0f * halfWidth * (i + 1) / widthSegments);

        float y0 = roofHeight(x0);
        float y1 = roofHeight(x1);

        for (int j = 0; j < depthSegments; ++j) {

            float z0 = -halfDepth +
                (2.0f * halfDepth * j / depthSegments);

            float z1 = -halfDepth +
                (2.0f * halfDepth * (j + 1) / depthSegments);

            glVertex3f(x0, y0, z0);
            glVertex3f(x1, y1, z0);
            glVertex3f(x1, y1, z1);
            glVertex3f(x0, y0, z1);
        }
    }

    glEnd();

    // =================================
    // 2. DARK GRAY LONGITUDINAL LINES
    // Parallel to cable car direction
    // =================================

    palette::apply(palette::darkGreen);

    const float linePositions[] = {
        -8.4f, -5.6f, -2.8f,
         0.0f,
         2.8f, 5.6f, 8.4f
    };

    const float lineWidth = 0.10f;
    const float lineOffset = 0.025f;

    for (float lineX : linePositions) {

        float leftX = lineX - lineWidth / 2.0f;
        float rightX = lineX + lineWidth / 2.0f;

        glBegin(GL_QUADS);

        for (int j = 0; j < depthSegments; ++j) {

            float z0 = -halfDepth +
                (2.0f * halfDepth * j / depthSegments);

            float z1 = -halfDepth +
                (2.0f * halfDepth * (j + 1) / depthSegments);

            glVertex3f(
                leftX,
                roofHeight(leftX) + lineOffset,
                z0
            );

            glVertex3f(
                rightX,
                roofHeight(rightX) + lineOffset,
                z0
            );

            glVertex3f(
                rightX,
                roofHeight(rightX) + lineOffset,
                z1
            );

            glVertex3f(
                leftX,
                roofHeight(leftX) + lineOffset,
                z1
            );
        }

        glEnd();
    }

    // =================================
    // 3. ORANGE TRANSVERSE SUPPORT RIBS
    // =================================

    palette::apply(palette::forest);

    const float ribPositions[] = {
        -5.5f, -2.75f, 0.0f, 2.75f, 5.5f
    };

    for (float ribZ : ribPositions) {

        glBegin(GL_QUAD_STRIP);

        for (int i = 0; i <= widthSegments; ++i) {

            float x = -halfWidth +
                (2.0f * halfWidth * i / widthSegments);

            float y = roofHeight(x) + 0.015f;

            glVertex3f(x, y, ribZ - 0.055f);
            glVertex3f(x, y, ribZ + 0.055f);
        }

        glEnd();
    }

    glPopMatrix();
}


} // namespace team16
