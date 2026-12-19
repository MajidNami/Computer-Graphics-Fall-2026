
#include "Cabin.h"

#include <citylab/CityLab.h>
#include "ScenePalette.h"

namespace team16 {

using namespace citylab;

namespace {

constexpr float ORANGE_R = 0.831373f;
constexpr float ORANGE_G = 0.419608f;
constexpr float ORANGE_B = 0.235294f;

// Draw a rectangular box centered at x, y, z.
void drawBox(float x, float y, float z,
             float width, float height, float depth) {

    const float x1 = x - width / 2.0f;
    const float x2 = x + width / 2.0f;

    const float y1 = y - height / 2.0f;
    const float y2 = y + height / 2.0f;

    const float z1 = z - depth / 2.0f;
    const float z2 = z + depth / 2.0f;

    glBegin(GL_QUADS);

    // Front
    glNormal3f(0, 0, 1);
    glVertex3f(x1, y1, z2);
    glVertex3f(x2, y1, z2);
    glVertex3f(x2, y2, z2);
    glVertex3f(x1, y2, z2);

    // Back
    glNormal3f(0, 0, -1);
    glVertex3f(x2, y1, z1);
    glVertex3f(x1, y1, z1);
    glVertex3f(x1, y2, z1);
    glVertex3f(x2, y2, z1);

    // Left
    glNormal3f(-1, 0, 0);
    glVertex3f(x1, y1, z1);
    glVertex3f(x1, y1, z2);
    glVertex3f(x1, y2, z2);
    glVertex3f(x1, y2, z1);

    // Right
    glNormal3f(1, 0, 0);
    glVertex3f(x2, y1, z2);
    glVertex3f(x2, y1, z1);
    glVertex3f(x2, y2, z1);
    glVertex3f(x2, y2, z2);

    // Top
    glNormal3f(0, 1, 0);
    glVertex3f(x1, y2, z1);
    glVertex3f(x1, y2, z2);
    glVertex3f(x2, y2, z2);
    glVertex3f(x2, y2, z1);

    // Bottom
    glNormal3f(0, -1, 0);
    glVertex3f(x1, y1, z2);
    glVertex3f(x1, y1, z1);
    glVertex3f(x2, y1, z1);
    glVertex3f(x2, y1, z2);

    glEnd();
}

void setOrange() {
    glColor3f(ORANGE_R, ORANGE_G, ORANGE_B);
}

}


Cabin::Cabin(float x, float z, float cableHeight, float yawDegrees,
             float doorOpen, bool occupied)
    : x_(x), z_(z), cableHeight_(cableHeight), yawDegrees_(yawDegrees),
      doorOpen_(doorOpen), occupied_(occupied) {
}


void Cabin::draw() const {

    // Cabin dimensions
    constexpr float WIDTH  = 3.4f;
    constexpr float DEPTH  = 2.4f;

    // Roof is 2 meters below the cable.
    const float cabinCenterY = cableHeight_ - 3.3f;

    glPushMatrix();

    glTranslatef(x_, cabinCenterY, z_);
    glRotatef(yawDegrees_, 0.0f, 1.0f, 0.0f);

    // =============================================
    // 1. LOWER BODY
    // =============================================

    setOrange();

    drawBox(
        0.0f, -1.02f, 0.0f,
        WIDTH, 0.56f, DEPTH
    );

    // =============================================
    // 2. ROOF
    // =============================================

    drawBox(
        0.0f, 1.18f, 0.0f,
        WIDTH, 0.24f, DEPTH
    );

    // =============================================
    // 3. GLASS WINDOWS
    // =============================================

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);

    palette::apply(palette::glass, 0.58f);

    // Front and rear windows leave a central doorway for the sliding leaves.
    for (float side : {-1.0f, 1.0f}) {
        drawBox(side * 1.12f, 0.05f, 1.17f, 0.78f, 1.70f, 0.045f);
        drawBox(side * 1.12f, 0.05f, -1.17f, 0.78f, 1.70f, 0.045f);
    }

    // Left side window
    drawBox(
        -1.67f, 0.05f, 0.0f,
        0.045f, 1.70f, 2.02f
    );

    // Right side window
    drawBox(
        1.67f, 0.05f, 0.0f,
        0.045f, 1.70f, 2.02f
    );

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    // Two translucent leaves slide apart at either terminal. The same opening
    // is visible from both sides of the cabin.
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    palette::apply(palette::glass, 0.58f);
    const float leafCenter = 0.43f + 0.43f * doorOpen_;
    for (float side : {-1.0f, 1.0f}) {
        drawBox(side * leafCenter, 0.05f, 1.17f, 0.82f, 1.70f, 0.045f);
        drawBox(side * leafCenter, 0.05f, -1.17f, 0.82f, 1.70f, 0.045f);
    }
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    if (occupied_) {
        glColor3f(0.18f, 0.25f, 0.48f);
        // The floor is at local Y = -0.74, the top of the lower body.
        constexpr float floorY = -1.02f + 0.56f / 2.0f;
        drawBox(0.0f, floorY + 0.42f, 0.0f, 0.36f, 0.84f, 0.26f);
        glColor3f(0.82f, 0.61f, 0.43f);
        drawBox(0.0f, floorY + 1.0f, 0.0f, 0.30f, 0.30f, 0.30f);
    }

    // =============================================
    // 4. ORANGE WINDOW FRAMES
    // =============================================

    setOrange();

    // Four corner pillars
    for (float px : {-1.58f, 1.58f}) {
        for (float pz : {-1.08f, 1.08f}) {

            drawBox(
                px, 0.05f, pz,
                0.16f, 1.95f, 0.16f
            );
        }
    }

    // Front and back horizontal frames
    for (float pz : {-1.08f, 1.08f}) {

        drawBox(
            0.0f, 0.91f, pz,
            WIDTH, 0.14f, 0.14f
        );

        drawBox(
            0.0f, -0.80f, pz,
            WIDTH, 0.14f, 0.14f
        );
    }

    // Side horizontal frames
    for (float px : {-1.58f, 1.58f}) {

        drawBox(
            px, 0.91f, 0.0f,
            0.14f, 0.14f, DEPTH
        );

        drawBox(
            px, -0.80f, 0.0f,
            0.14f, 0.14f, DEPTH
        );
    }

    // =============================================
    // 5. TOP SUSPENSION ARM
    // =============================================

    // Main orange vertical support
    drawBox(
        0.0f, 2.25f, 0.0f,
        0.18f, 1.90f, 0.18f
    );

    // Upper connection bracket
    glColor3f(0.20f, 0.21f, 0.22f);

    drawBox(
        0.0f, 3.22f, 0.0f,
        0.70f, 0.20f, 1.25f
    );

    // Roller assemblies
    for (float rz : {-0.42f, 0.42f}) {

        drawBox(
            0.0f, 3.34f, rz,
            0.48f, 0.32f, 0.25f
        );
    }

    // Orange support around the grip
    setOrange();

    drawBox(
        0.0f, 2.85f, 0.0f,
        0.42f, 0.18f, 0.42f
    );

    glPopMatrix();
}

}
