
#include "Tower.h"

#include <citylab/CityLab.h>
#include "ScenePalette.h"
#include <cmath>

namespace team16 {

using namespace citylab;

namespace {
    constexpr float TOWER_HEIGHT = 13.2f;

    // Station floor color
    constexpr float METAL_R = 0.349020f;
    constexpr float METAL_G = 0.400000f;
    constexpr float METAL_B = 0.415686f;

    void drawUnitCube() {
    // Front face
    glBegin(GL_QUADS);
    glNormal3f(0.0f, 0.0f, 1.0f);
    glVertex3f(-0.5f, -0.5f,  0.5f);
    glVertex3f( 0.5f, -0.5f,  0.5f);
    glVertex3f( 0.5f,  0.5f,  0.5f);
    glVertex3f(-0.5f,  0.5f,  0.5f);
    glEnd();

    // Back face
    glBegin(GL_QUADS);
    glNormal3f(0.0f, 0.0f, -1.0f);
    glVertex3f( 0.5f, -0.5f, -0.5f);
    glVertex3f(-0.5f, -0.5f, -0.5f);
    glVertex3f(-0.5f,  0.5f, -0.5f);
    glVertex3f( 0.5f,  0.5f, -0.5f);
    glEnd();

    // Right face
    glBegin(GL_QUADS);
    glNormal3f(1.0f, 0.0f, 0.0f);
    glVertex3f(0.5f, -0.5f,  0.5f);
    glVertex3f(0.5f, -0.5f, -0.5f);
    glVertex3f(0.5f,  0.5f, -0.5f);
    glVertex3f(0.5f,  0.5f,  0.5f);
    glEnd();

    // Left face
    glBegin(GL_QUADS);
    glNormal3f(-1.0f, 0.0f, 0.0f);
    glVertex3f(-0.5f, -0.5f, -0.5f);
    glVertex3f(-0.5f, -0.5f,  0.5f);
    glVertex3f(-0.5f,  0.5f,  0.5f);
    glVertex3f(-0.5f,  0.5f, -0.5f);
    glEnd();

    // Top face
    glBegin(GL_QUADS);
    glNormal3f(0.0f, 1.0f, 0.0f);
    glVertex3f(-0.5f, 0.5f,  0.5f);
    glVertex3f( 0.5f, 0.5f,  0.5f);
    glVertex3f( 0.5f, 0.5f, -0.5f);
    glVertex3f(-0.5f, 0.5f, -0.5f);
    glEnd();

    // Bottom face
    glBegin(GL_QUADS);
    glNormal3f(0.0f, -1.0f, 0.0f);
    glVertex3f(-0.5f, -0.5f, -0.5f);
    glVertex3f( 0.5f, -0.5f, -0.5f);
    glVertex3f( 0.5f, -0.5f,  0.5f);
    glVertex3f(-0.5f, -0.5f,  0.5f);
    glEnd();
}
}

Tower::Tower(float x, float z)
    : x_(x), z_(z) {
}


// Draw a rectangular metal beam between two points.
void Tower::drawBeam(float x1, float y1, float z1,
                     float x2, float y2, float z2,
                     float width, float depth) const {

    const float dx = x2 - x1;
    const float dy = y2 - y1;
    const float dz = z2 - z1;

    const float length =
        std::sqrt(dx * dx + dy * dy + dz * dz);

    if (length < 0.001f)
        return;

    const float horizontalLength =
        std::sqrt(dx * dx + dz * dz);

    const float yaw =
        std::atan2(-dz, dx) * 180.0f / 3.14159265f;

    const float pitch =
        std::atan2(dy, horizontalLength)
        * 180.0f / 3.14159265f;

    const float centerX = (x1 + x2) / 2.0f + x_;
    const float centerY = (y1 + y2) / 2.0f;
    const float centerZ = (z1 + z2) / 2.0f + z_;

    glPushMatrix();

    // Position the beam at its midpoint
    glTranslatef(centerX, centerY, centerZ);

    // Align the local X axis with the beam direction
    glRotatef(yaw, 0.0f, 1.0f, 0.0f);
    glRotatef(pitch, 0.0f, 0.0f, 1.0f);

    // Scale the unit cube into a rectangular beam
    glScalef(length, width, depth);

    drawUnitCube();

    glPopMatrix();
}


// Main inclined legs
void Tower::drawLegs() const {

    const float baseX = 1.35f;
    const float topX = 0.75f;

    const float baseZ = 1.0f;
    const float topZ = 0.65f;

    for (int sideX : {-1, 1}) {
        for (int sideZ : {-1, 1}) {

            drawBeam(
                sideX * baseX, 0.15f, sideZ * baseZ,
                sideX * topX, TOWER_HEIGHT, sideZ * topZ,
                0.35f, 0.35f
            );
        }
    }
}


// Diagonal structural bracing
void Tower::drawBracing() const {

    for (int sideZ : {-1, 1}) {

        const float frontZ = sideZ * 0.88f;

        // Lower X bracing
        drawBeam(-1.15f, 4.2f, frontZ,
                  1.15f, 7.8f, frontZ,
                  0.22f, 0.22f);

        drawBeam(1.15f, 4.2f, frontZ,
                -1.15f, 7.8f, frontZ,
                 0.22f, 0.22f);

        // Upper X bracing
        const float upperZ = sideZ * 0.78f;

        drawBeam(-0.95f, 9.0f, upperZ,
                  0.95f, 12.6f, upperZ,
                  0.22f, 0.22f);

        drawBeam(0.95f, 9.0f, upperZ,
                -0.95f, 12.6f, upperZ,
                 0.22f, 0.22f);
    }
}

// Horizontal cross members
void Tower::drawCrossMembers() const {

    for (float y : {4.0f, 8.0f, 12.0f})  {

        const float t = y / TOWER_HEIGHT;

        const float currentX =
            1.35f + (0.75f - 1.35f) * t;

        const float currentZ =
            1.0f + (0.65f - 1.0f) * t;

        // Front and back
        drawBeam(-currentX, y, -currentZ,
                  currentX, y, -currentZ,
                  0.25f, 0.25f);

        drawBeam(-currentX, y, currentZ,
                  currentX, y, currentZ,
                  0.25f, 0.25f);

        // Left and right
        drawBeam(-currentX, y, -currentZ,
                 -currentX, y, currentZ,
                  0.25f, 0.25f);

        drawBeam(currentX, y, -currentZ,
                 currentX, y, currentZ,
                  0.25f, 0.25f);
    }
}


// Upper structure for future pulley installation
void Tower::drawTopStructure() const {

    //  lower transverse beam
    drawBeam(
        -1.5f, 13.2f, 0.0f,
         1.5f, 13.2f, 0.0f,
         0.45f, 0.55f
    );

// Vertical support posts
for (int sideX : {-1, 1}) {

    drawBeam(
        sideX * 1.5f, 13.2f, 0.0f,
        sideX * 1.5f, 15.8f, 0.0f,
        0.3f, 0.3f
    );
}

    // Upper beam for cable support
// Shorter upper beam for cable support
drawBeam(
    -5.2f, 15.8f, 0.0f,
     5.2f, 15.8f, 0.0f,
     0.3f, 0.4f
);
}

// Draw complete tower
void Tower::draw() const {

    glColor3f(METAL_R, METAL_G, METAL_B);

    drawLegs();
    drawBracing();
    drawCrossMembers();
    drawTopStructure();
}

} // namespace team16
