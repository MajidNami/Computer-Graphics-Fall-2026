// Cafe: building, counter items, aquarium and their animations.

#include "Cafe.h"
#include "Helpers.h"
#include "HandMade.h"
#include "Doors.h"

namespace team02 {

namespace {

void drawCafePaintings(const GLuint* paintings);
void drawCafeShell();
void drawCafeFront();
void drawCafeAwning();
void drawCafeCounter();
void drawCafeDecor();
void drawCafeSeating();

// Cafe table: origin on the ground.
void drawCafeTable() {
    glColor3f(0.28f, 0.30f, 0.34f);
    shapes::cylinder(0.13f, 0.88f, 6, false);       // pedestal
    shapes::cylinder(0.65f, 0.12f, 6, false); // base (only its rim and top show)
    glPushMatrix();
    glTranslatef(0.0f, 0.12f, 0.0f);
    shapes::disk(0.65f, 6);
    glPopMatrix();

    glColor3f(0.83f, 0.80f, 0.73f);
    glPushMatrix();
    glTranslatef(0.0f, 0.88f, 0.0f);
    shapes::cylinder(0.85f, 0.12f, 8);        // top
    glPopMatrix();
}

// Cafe chair: origin on the ground, front faces +z.
void drawCafeChair() {
    glColor3f(0.27f, 0.30f, 0.35f);
    for (int x = -1; x <= 1; x += 2) {
        for (int z = -1; z <= 1; z += 2) {
            glPushMatrix();
            glTranslatef(x * 0.27f, 0.0f, z * 0.27f);
            shapes::cylinder(0.035f, 0.72f, 4, false);
            glPopMatrix();
        }
    }

    glColor3f(0.12f, 0.22f, 0.34f);
    boxAt(0.0f, 0.76f, 0.0f, 0.72f, 0.13f, 0.72f);         // seat

    glColor3f(0.75f, 0.72f, 0.66f);
    boxAt(0.0f, 1.20f, -0.32f, 0.72f, 0.78f, 0.12f);       // back
}

// Espresso machine, front faces +z.
void drawCoffeeMachine() {
    glColor3f(0.70f, 0.72f, 0.76f);
    boxAt(0.0f, 0.04f, 0.0f, 0.80f, 0.08f, 0.60f);       // drip tray
    boxAt(0.0f, 0.68f, 0.0f, 0.80f, 0.24f, 0.60f);       // top head
    glColor3f(0.55f, 0.10f, 0.10f);
    boxAt(0.0f, 0.32f, -0.19f, 0.80f, 0.48f, 0.22f);     // back body

    glColor3f(0.12f, 0.12f, 0.14f);
    boxAt(0.0f, 0.085f, 0.08f, 0.60f, 0.01f, 0.36f);     // grille
    boxAt(0.0f, 0.51f, 0.08f, 0.20f, 0.10f, 0.20f);      // group head
    boxAt(0.0f, 0.44f, 0.08f, 0.05f, 0.05f, 0.05f);      // spout
    for (int side = -1; side <= 1; side += 2) {          // knobs
        boxAt(side * 0.24f, 0.68f, 0.32f, 0.09f, 0.09f, 0.04f);
    }
    glColor3f(0.20f, 0.90f, 0.35f);
    boxAt(0.0f, 0.68f, 0.31f, 0.05f, 0.05f, 0.02f);      // power light

    glColor3f(0.96f, 0.96f, 0.94f);                      // cup under the spout
    glPushMatrix();
    glTranslatef(0.0f, 0.09f, 0.08f);
    shapes::cylinder(0.08f, 0.14f, 10);
    glColor3f(0.30f, 0.17f, 0.08f);
    glTranslatef(0.0f, 0.142f, 0.0f);
    shapes::disk(0.065f, 10);                            // coffee
    glPopMatrix();
}

// Coffee cup on its saucer: origin under the saucer, handle towards +x.
void drawCup() {
    glPushMatrix();
    glScalef(1.3f, 1.3f, 1.3f);                           // readable from the doorway side

    glColor3f(0.08f, 0.16f, 0.30f);                       // navy saucer on the pale counter
    glPushMatrix();
    glTranslatef(0.0f, 0.006f, 0.0f);
    shapes::disk(0.13f, 8);
    glPopMatrix();

    glColor3f(0.96f, 0.96f, 0.94f);
    shapes::cylinder(0.075f, 0.13f, 8, false);
    glPushMatrix();
    glTranslatef(0.085f, 0.076f, 0.0f);
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);                   // stand the ring up
    shapes::torus(0.035f, 0.011f, 5, 3);                  // handle
    glPopMatrix();

    glColor3f(0.30f, 0.17f, 0.08f);
    glTranslatef(0.0f, 0.12f, 0.0f);
    shapes::disk(0.072f, 6);                              // coffee
    glPopMatrix();
}

// Metal base, cap and the two pools of wax.
void drawLavaLampBody() {
    glColor3f(0.62f, 0.64f, 0.70f);
    shapes::cylinder(0.22f, 0.10f, 14);
    shapes::cylinder(0.17f, kLavaBaseH, 14);
    glPushMatrix();
    glTranslatef(0.0f, kLavaBaseH + kLavaGlassH, 0.0f);
    shapes::cylinder(0.17f, 0.06f, 14);
    shapes::cone(0.12f, 0.18f, 14);
    glPopMatrix();

    glDisable(GL_LIGHTING);                               // glowing wax
    glColor3f(1.0f, 0.38f, 0.12f);
    for (float y : {kLavaBaseH + 0.03f, kLavaBaseH + kLavaGlassH - 0.02f}) {
        glPushMatrix();
        glTranslatef(0.0f, y, 0.0f);
        glScalef(1.0f, 0.45f, 1.0f);
        shapes::sphere(0.13f, 8, 3);
        glPopMatrix();
    }
    glEnable(GL_LIGHTING);
}

// Bubbles rise from the lower pool into the upper one. They are smallest at
// both ends (hidden in the wax), so restarting at the bottom is not visible.
void drawLavaBubbles(float time) {
    glDisable(GL_LIGHTING);
    glColor3f(1.0f, 0.50f, 0.15f);
    for (int i = 0; i < kLavaBubbles; ++i) {
        const float f = std::fmod(time / kLavaRiseSec + static_cast<float>(i) / kLavaBubbles,
                                  1.0f);
        const float size = 0.4f + 0.6f * std::sin(kPi * f);
        const float wobble = 2.0f * kPi * f + i * 2.4f;

        glPushMatrix();
        glTranslatef(0.05f * std::sin(wobble),
                     kLavaBaseH + 0.04f + f * (kLavaGlassH - 0.08f),
                     0.05f * std::cos(wobble));
        shapes::sphere(kLavaBubbleR * size * (i % 2 == 0 ? 1.0f : 0.75f), 6, 3);
        glPopMatrix();
    }
    glEnable(GL_LIGHTING);
}

// Cabinet, gravel, plants, rocks and the tank frame (all fixed).
void drawAquariumStatic() {
    const float floorY = kTankStandH;

    glColor3f(0.20f, 0.15f, 0.12f);
    boxAt(0.0f, kTankStandH * 0.5f, 0.0f, kTankW, kTankStandH, kTankL);
    glColor3f(0.76f, 0.66f, 0.45f);
    boxAt(0.0f, floorY + 0.05f, 0.0f, kTankW - 0.06f, 0.09f, kTankL - 0.06f);

    glColor3f(0.15f, 0.58f, 0.28f);                       // water plants
    for (int i = 0; i < 7; ++i) {
        glPushMatrix();
        glTranslatef(-0.24f + 0.05f * (i % 3), floorY + 0.09f, -0.90f + i * 0.30f);
        shapes::cone(0.05f, 0.30f + 0.10f * (i % 3), 6);
        glPopMatrix();
    }
    glColor3f(0.45f, 0.44f, 0.42f);                       // rocks
    for (int i = -1; i <= 1; i += 2) {
        glPushMatrix();
        glTranslatef(0.10f, floorY + 0.12f, i * 0.55f);
        glScalef(1.0f, 0.6f, 1.4f);
        shapes::sphere(0.12f, 6, 4);
        glPopMatrix();
    }

    glColor3f(0.10f, 0.11f, 0.13f);                       // corner posts and top rim
    const float topY = floorY + kTankH;
    for (int x = -1; x <= 1; x += 2) {
        boxAt(x * kTankW * 0.5f, topY, 0.0f, 0.05f, 0.06f, kTankL + 0.05f);
        boxAt(0.0f, topY, x * kTankL * 0.5f, kTankW + 0.05f, 0.06f, 0.05f);
        for (int z = -1; z <= 1; z += 2) {
            boxAt(x * kTankW * 0.5f, floorY + kTankH * 0.5f, z * kTankL * 0.5f,
                  0.04f, kTankH, 0.04f);
        }
    }
}

// One fish, head towards +z. tailDeg swings the tail about its joint.
void drawFish(const Rgb& color, float tailDeg) {
    glColor3f(color.r, color.g, color.b);
    glPushMatrix();
    glScalef(0.045f, 0.075f, 0.13f);
    shapes::sphere(1.0f, 8, 5);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0.0f, 0.0f, -0.11f);                     // tail joint
    glRotatef(tailDeg, 0.0f, 1.0f, 0.0f);
    glNormal3f(1.0f, 0.0f, 0.0f);
    glBegin(GL_TRIANGLES);
    glVertex3f(0.0f,  0.00f,  0.00f);
    glVertex3f(0.0f, -0.07f, -0.10f);
    glVertex3f(0.0f,  0.07f, -0.10f);
    glEnd();
    glPopMatrix();

    glColor3f(0.05f, 0.05f, 0.06f);
    for (int side = -1; side <= 1; side += 2) {
        boxAt(side * 0.04f, 0.015f, 0.07f, 0.012f, 0.022f, 0.022f);
    }
}

// Each fish swims a long thin loop: mostly left and right, with a smooth turn
// at each end. It always faces its direction of travel.
void drawSwimmingFish(float time) {
    int i = 0;
    for (const FishSpec& f : kFish) {
        const float a = 2.0f * kPi * time / f.periodSec + f.phaseRad;
        const float dx =  kFishTurnHalf * std::cos(a);    // derivative of x
        const float dz = -kFishSwimHalf * std::sin(a);    // derivative of z

        glPushMatrix();
        glTranslatef(f.x + kFishTurnHalf * std::sin(a),
                     kTankStandH + f.y,
                     kFishSwimHalf * std::cos(a));
        glRotatef(std::atan2(dx, dz) / kDegToRad, 0.0f, 1.0f, 0.0f);
        glScalef(f.scale, f.scale, f.scale);
        drawFish(f.color, kTailWagDeg * std::sin(2.0f * kPi * kTailWagHz * time + i));
        glPopMatrix();
        ++i;
    }
}

// A framed picture. Origin at its centre, faces +z.
void drawPainting(GLuint texture, float w, float h) {
    const float f = 0.14f;                           // frame width
    glColor3f(0.55f, 0.40f, 0.14f);
    for (int side = -1; side <= 1; side += 2) {
        boxAt(0.0f, side * (h + f) * 0.5f, 0.0f, w + 2.0f * f, f, 0.12f);
        boxAt(side * (w + f) * 0.5f, 0.0f, 0.0f, f, h, 0.12f);
    }
    drawPictureQuad(texture, w, h, 0.02f, {0.45f, 0.45f, 0.50f});
}

// One framed-picture shape, placed from data (kPaintings).
void drawCafePaintings(const GLuint* paintings) {
    for (int i = 0; i < kPaintingCount; ++i) {
        const PaintingSpec& p = kPaintings[i];
        glPushMatrix();
        glTranslatef(p.x, p.y, p.z);
        glRotatef(p.yawDeg, 0.0f, 1.0f, 0.0f);
        drawPainting(paintings[i], p.w, p.h);
        glPopMatrix();
    }
}

// Slab, walls, front piers and beam, roof.
void drawCafeShell() {
    glColor3f(0.34f, 0.36f, 0.40f);
    boxAt(0.0f, kCafeSlab * 0.5f, 0.0f,
          kCafeWidth + 0.4f, kCafeSlab, kCafeDepth + 0.4f);

    glColor3f(0.83f, 0.82f, 0.77f);
    // Back wall and the two side walls.
    boxAt(0.0f, kCafeWallMidY, -kCafeWallZ, kCafeWidth, kCafeWallH, kCafeWallT);
    for (int side = -1; side <= 1; side += 2) {
        boxAt(side * kCafeWallX, kCafeWallMidY, 0.0f,
              kCafeWallT, kCafeWallH, kCafeDepth);
        // Front pier at each corner.
        boxAt(side * (kCafeHalfW - kCafePierW * 0.5f), kCafeWallMidY, kCafeWallZ,
              kCafePierW, kCafeWallH, kCafeWallT);
    }
    // Beam above the windows and door.
    boxAt(0.0f, kCafeWallTop - kCafeBeamH * 0.5f, kCafeWallZ,
          kCafeWidth, kCafeBeamH, kCafeWallT);

    // Roof slab.
    glColor3f(0.30f, 0.33f, 0.38f);
    boxAt(0.0f, kCafeWallTop + 0.175f, 0.0f,
          kCafeWidth + 0.5f, 0.35f, kCafeDepth + 0.5f);
}

// Front: sills, windows, transom, side windows, doors and steps.
void drawCafeFront() {
    const float doorHalf = kCafeDoorW * 0.5f;
    const float sillW    = kCafeHalfW - kCafePierW - doorHalf;   // 5 m
    const float sillX    = doorHalf + sillW * 0.5f;
    const float sillH    = kCafeSillTop - kCafeSlab;
    const float glassH   = kCafeBeamBottom - kCafeSillTop;
    const float glassMidY = kCafeSillTop + glassH * 0.5f;

    // Low walls under the windows, one each side of the door.
    glColor3f(0.83f, 0.82f, 0.77f);
    for (int side = -1; side <= 1; side += 2) {
        boxAt(side * sillX, kCafeSlab + sillH * 0.5f, kCafeWallZ,
              sillW, sillH, kCafeWallT);
    }

    // Blue glass: front windows, transom above the door, side windows.
    glColor3f(0.18f, 0.38f, 0.56f);
    for (int side = -1; side <= 1; side += 2) {
        boxAt(side * sillX, glassMidY, kCafeWallZ, sillW, glassH, 0.08f);
        boxAt(side * (kCafeHalfW + 0.04f), 2.8f, 0.0f, 0.08f, 2.5f, 8.0f);
    }
    const float transomBottom = kCafeSlab + kCafeDoorH;
    const float transomH      = kCafeBeamBottom - transomBottom;
    boxAt(0.0f, transomBottom + transomH * 0.5f, kCafeWallZ,
          kCafeDoorW, transomH, 0.08f);

    // Glass doors, hinged on their outer edges.
    glColor3f(0.30f, 0.55f, 0.72f);
    glPushMatrix();
    glTranslatef(0.0f, kCafeSlab, kCafeWallZ);
    drawDoorLeaves(kCafeDoorW, kCafeDoorH, kCafeDoorOpenDeg);
    glPopMatrix();

    // Two steps going down away from the door.
    glColor3f(0.56f, 0.57f, 0.59f);
    boxAt(0.0f, 0.12f, kCafeHalfD + 0.65f, 4.5f, 0.24f, 1.0f);
    boxAt(0.0f, 0.06f, kCafeHalfD + 1.35f, 4.5f, 0.12f, 0.7f);
}

// Striped awning on two posts.
void drawCafeAwning() {
    const float stripeW = kCafeAwningWidth / kCafeAwningStripes;
    const float awningZ = kCafeHalfD + kCafeAwningDepth * 0.5f - 0.25f;

    for (int i = 0; i < kCafeAwningStripes; ++i) {
        if (i % 2 == 0) glColor3f(0.08f, 0.16f, 0.30f);   // navy
        else            glColor3f(0.91f, 0.86f, 0.74f);   // cream
        boxAt(-kCafeAwningWidth * 0.5f + stripeW * (i + 0.5f),
              kCafeBeamBottom, awningZ, stripeW, 0.16f, kCafeAwningDepth);
    }

    // Posts reach the ground and end under the awning.
    const float postH = kCafeBeamBottom - 0.08f;
    glColor3f(0.45f, 0.48f, 0.53f);
    for (int side = -1; side <= 1; side += 2) {
        boxAt(side * kCafeAwningPostX, postH * 0.5f, kCafeAwningPostZ,
              0.12f, postH, 0.12f);
    }
}

void drawCafeCounter() {
    glColor3f(0.27f, 0.20f, 0.16f);
    boxAt(0.0f, kCafeSlab + 0.55f, kCafeCounterZ, kCafeCounterWidth, 1.1f, 1.2f);

    glColor3f(0.78f, 0.76f, 0.70f);
    boxAt(0.0f, 1.50f, kCafeCounterZ,
          kCafeCounterTopWidth, 0.16f, kCafeCounterTopDepth);
}

// Fixed parts of the counter items and the aquarium (in the display list).
void drawCafeDecor() {
    glPushMatrix();
    glTranslatef(kCoffeeMachineX, kCounterTopY, kCafeCounterZ);
    drawCoffeeMachine();
    glPopMatrix();

    for (const CupSpec& c : kCups) {                     // one cup, placed from data
        glPushMatrix();
        glTranslatef(c.x, kCounterTopY, kCafeCounterZ + c.z);
        glRotatef(c.yawDeg, 0.0f, 1.0f, 0.0f);
        drawCup();
        glPopMatrix();
    }

    glPushMatrix();
    glTranslatef(kLavaLampX, kCounterTopY, kCafeCounterZ);
    drawLavaLampBody();
    glPopMatrix();

    glPushMatrix();
    glTranslatef(kTankX, kCafeSlab, kTankZ);
    drawAquariumStatic();
    glPopMatrix();
}

// A table with a chair on each side along z.
void drawTableSet() {
    drawCafeTable();
    for (int side = -1; side <= 1; side += 2) {
        glPushMatrix();
        glTranslatef(0.0f, 0.0f, side * kCafeChairOffsetZ);
        glRotatef(side < 0 ? 0.0f : 180.0f, 0.0f, 1.0f, 0.0f);
        drawCafeChair();
        glPopMatrix();
    }
}

// One table set, placed from data (kCafeTables).
void drawCafeSeating() {
    for (const TableSpec& t : kCafeTables) {
        glPushMatrix();
        glTranslatef(t.dx, t.y, t.dz);
        drawTableSet();
        glPopMatrix();
    }
    for (const TableSpec& t : kTerraceTables) {          // same set, outdoors
        glPushMatrix();
        glTranslatef(t.dx, t.y, t.dz);
        drawTableSet();
        glPopMatrix();
    }
}

}  // namespace

void drawCafe(const Layout& layout, const GLuint* paintings) {
    glPushMatrix();
    glTranslatef(layout.cafeX, 0.0f, layout.cafeZ);
    glRotatef(kFaceGateDeg, 0.0f, 1.0f, 0.0f);   // entrance towards the gate (+z)

    drawCafeShell();
    drawCafeFront();
    drawCafeAwning();
    drawCafeCounter();
    drawCafeDecor();
    drawLedStrip(0.0f, kCafeWallTop - 0.17f, kCafeLedZ, kCafeCounterWidth);
    drawCafeSeating();
    drawCafePaintings(paintings);

    glPopMatrix();
}

// Moving parts, drawn every frame. Solid things first, then the glass and
// water so that the bubbles and fish show through them.
void drawCafeAnimations(const Layout& layout, float time) {
    glPushMatrix();
    glTranslatef(layout.cafeX, 0.0f, layout.cafeZ);
    glRotatef(kFaceGateDeg, 0.0f, 1.0f, 0.0f);   // entrance towards the gate (+z)

    glPushMatrix();
    glTranslatef(kLavaLampX, kCounterTopY, kCafeCounterZ);
    drawLavaBubbles(time);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(kTankX, kCafeSlab, kTankZ);
    drawSwimmingFish(time);
    glPopMatrix();

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);

    glColor4f(0.60f, 0.35f, 0.85f, 0.28f);             // lamp glass
    glPushMatrix();
    glTranslatef(kLavaLampX, kCounterTopY + kLavaBaseH, kCafeCounterZ);
    shapes::cylinder(kLavaGlassR, kLavaGlassH, 14, false);
    glPopMatrix();

    glColor4f(0.35f, 0.70f, 0.95f, 0.22f);             // aquarium water
    boxAt(kTankX, kTankBaseY + 0.10f + (kTankH - 0.18f) * 0.5f, kTankZ,
          kTankW - 0.06f, kTankH - 0.18f, kTankL - 0.06f);

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glPopMatrix();
}

void addCafeColliders(Context& ctx, const Layout& layout) {
    // Computed in the cafe's own frame, then placed and scaled by `add`.
    const float cx = 0.0f;
    const float cz = 0.0f;
    const auto add = [&](const glm::vec3& lo, const glm::vec3& hi) {
        addScaledCollider(ctx, layout.cafeX, layout.cafeZ, 1.0f, kFaceGateDeg, lo, hi);
    };
    const float top = kCafeWallTop;

    // Back wall.
    add({cx - kCafeHalfW, 0.0f, cz - kCafeHalfD},
                    {cx + kCafeHalfW, top, cz - kCafeHalfD + kCafeWallT});

    const float doorHalf = kCafeDoorW * 0.5f;
    for (int side = -1; side <= 1; side += 2) {
        // Side wall.
        const float wallInner = kCafeHalfW - kCafeWallT;
        const float x0 = cx + (side < 0 ? -kCafeHalfW : wallInner);
        add({x0, 0.0f, cz - kCafeHalfD},
                        {x0 + kCafeWallT, top, cz + kCafeHalfD});

        // Front pier and the low wall under the windows (door gap between).
        const float frontZ0 = cz + kCafeHalfD - kCafeWallT;
        const float frontZ1 = cz + kCafeHalfD;
        const float pierInner = kCafeHalfW - kCafePierW;
        const float a = side < 0 ? -kCafeHalfW : pierInner;
        const float b = side < 0 ? -pierInner  : kCafeHalfW;
        add({cx + a, 0.0f, frontZ0}, {cx + b, top, frontZ1});

        const float sa = side < 0 ? -pierInner : doorHalf;
        const float sb = side < 0 ? -doorHalf  : pierInner;
        add({cx + sa, 0.0f, frontZ0}, {cx + sb, kCafeSillTop, frontZ1});

        // Awning post.
        const float px = cx + side * kCafeAwningPostX;
        add({px - 0.1f, 0.0f, cz + kCafeAwningPostZ - 0.1f},
                        {px + 0.1f, kCafeBeamBottom, cz + kCafeAwningPostZ + 0.1f});
    }

    // Floor slab and door steps, so the visitor stands on them.
    add({cx - kCafeHalfW - 0.2f, 0.0f, cz - kCafeHalfD - 0.2f},
                    {cx + kCafeHalfW + 0.2f, kCafeSlab, cz + kCafeHalfD + 0.2f});
    add({cx - 2.25f, 0.0f, cz + kCafeHalfD + 0.15f},
                    {cx + 2.25f, 0.24f, cz + kCafeHalfD + 1.15f});

    // Terrace tables with their chairs.
    for (const TableSpec& t : kTerraceTables) {
        const float reach = kCafeChairOffsetZ + 0.4f;
        add({t.dx - 0.85f, 0.0f, t.dz - reach}, {t.dx + 0.85f, 1.0f, t.dz + reach});
    }

    // Counter.
    add({cx - kCafeCounterTopWidth * 0.5f, kCafeSlab,
                     cz + kCafeCounterZ - kCafeCounterTopDepth * 0.5f},
                    {cx + kCafeCounterTopWidth * 0.5f, 1.6f,
                     cz + kCafeCounterZ + kCafeCounterTopDepth * 0.5f});
}

void drawGardenTables(const Layout& layout) {
    for (const GardenTable& t : kGardenTables) {
        glPushMatrix();
        glTranslatef(layout.treeX + t.dx, kPlazaY, layout.treeZ + t.dz);
        drawTableSet();
        glPopMatrix();
    }
}

void addGardenTableColliders(Context& ctx, const Layout& layout) {
    for (const GardenTable& t : kGardenTables) {
        const float x = layout.treeX + t.dx;
        const float z = layout.treeZ + t.dz;
        ctx.addCollider({x - 0.85f, 0.0f, z - 0.85f}, {x + 0.85f, 1.0f, z + 0.85f});
    }
}

void addAquariumCollider(Context& ctx, const Layout& layout) {
    const auto add = [&](const glm::vec3& lo, const glm::vec3& hi) {
        addScaledCollider(ctx, layout.cafeX, layout.cafeZ, 1.0f, kFaceGateDeg, lo, hi);
    };
    const float x = kTankX;
    const float z = kTankZ;
    add({x - kTankW * 0.5f, 0.0f, z - kTankL * 0.5f},
                    {x + kTankW * 0.5f, kTankBaseY + kTankH, z + kTankL * 0.5f});
}

}  // namespace team02
