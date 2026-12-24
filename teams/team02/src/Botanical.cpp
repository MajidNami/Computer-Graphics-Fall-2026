// Botanical hall on the museum upper floor: plants, beds, fountain, signs, glass house.

#include "Botanical.h"
#include "Museum.h"
#include "Helpers.h"
#include "HandMade.h"

namespace team02 {

namespace {

void drawBotanicalSigns(const GLuint* signTextures);
void drawGlassHouseFrame();

// `count` leaves spread evenly round the y axis, each lifted by liftDeg.
void drawLeafCrown(int count, float length, float width, float liftDeg) {
    for (int i = 0; i < count; ++i) {
        glPushMatrix();
        glRotatef(i * 360.0f / count, 0.0f, 1.0f, 0.0f);
        glRotatef(liftDeg + (i % 2) * 14.0f, 0.0f, 0.0f, 1.0f);
        drawLeaf(length, width);
        glPopMatrix();
    }
}

// Saguaro: trunk with two elbow arms.
void drawSaguaro() {
    glColor3f(0.24f, 0.50f, 0.28f);
    shapes::cylinder(0.22f, 2.2f, 8, false);
    glPushMatrix();
    glTranslatef(0.0f, 2.2f, 0.0f);
    shapes::sphere(0.22f, 8, 4);
    glPopMatrix();
    for (int side = -1; side <= 1; side += 2) {
        const float y = (side < 0) ? 0.9f : 1.3f;
        boxAt(side * 0.34f, y, 0.0f, 0.42f, 0.22f, 0.22f);
        glPushMatrix();
        glTranslatef(side * 0.52f, y - 0.1f, 0.0f);
        shapes::cylinder(0.13f, 0.8f, 6);
        glPopMatrix();
    }
}

// Barrel cactus with a flower on top.
void drawBarrelCactus() {
    glColor3f(0.36f, 0.56f, 0.24f);
    glPushMatrix();
    glTranslatef(0.0f, 0.3f, 0.0f);
    glScalef(1.0f, 0.9f, 1.0f);
    shapes::sphere(0.36f, 10, 5);
    glPopMatrix();
    glColor3f(0.95f, 0.45f, 0.35f);
    glPushMatrix();
    glTranslatef(0.0f, 0.6f, 0.0f);
    shapes::cone(0.14f, 0.16f, 6);
    glPopMatrix();
}

void drawBananaTree() {
    glColor3f(0.45f, 0.52f, 0.22f);
    shapes::cylinder(0.14f, 1.9f, 7, false);
    glPushMatrix();
    glTranslatef(0.0f, 1.8f, 0.0f);
    glColor3f(0.22f, 0.62f, 0.22f);
    drawLeafCrown(7, 1.7f, 0.65f, 25.0f);
    glColor3f(0.95f, 0.82f, 0.20f);                  // bunch of bananas
    for (int i = 0; i < 5; ++i) {
        glPushMatrix();
        glRotatef(i * 72.0f, 0.0f, 1.0f, 0.0f);
        glTranslatef(0.2f, -0.35f, 0.0f);
        glRotatef(25.0f, 0.0f, 0.0f, 1.0f);
        shapes::box(0.08f, 0.34f, 0.08f);
        glPopMatrix();
    }
    glPopMatrix();
}

// Coconut palm: a trunk of short pieces, each leaning in the frame of the one
// below, so it curves; fronds and coconuts at the top.
void drawCoconutPalm() {
    glPushMatrix();
    for (int i = 0; i < 6; ++i) {
        glColor3f(0.52f - 0.06f * (i % 2), 0.38f, 0.22f);
        shapes::cylinder(0.17f - 0.012f * i, 0.62f, 7, false);
        glTranslatef(0.0f, 0.60f, 0.0f);
        glRotatef(3.0f, 0.0f, 0.0f, 1.0f);
    }
    glColor3f(0.16f, 0.52f, 0.20f);
    drawLeafCrown(9, 1.8f, 0.42f, 18.0f);
    glColor3f(0.36f, 0.24f, 0.12f);
    for (int i = 0; i < 3; ++i) {
        glPushMatrix();
        glRotatef(i * 120.0f, 0.0f, 1.0f, 0.0f);
        glTranslatef(0.18f, -0.14f, 0.0f);
        shapes::sphere(0.15f, 5, 3);
        glPopMatrix();
    }
    glPopMatrix();
}

void drawFlower(const Rgb& petal) {
    glColor3f(0.20f, 0.50f, 0.20f);
    shapes::cylinder(0.02f, 0.55f, 4, false);
    glPushMatrix();
    glTranslatef(0.0f, 0.15f, 0.0f);
    drawLeafCrown(2, 0.24f, 0.14f, 25.0f);
    glTranslatef(0.0f, 0.40f, 0.0f);
    glColor3f(petal.r, petal.g, petal.b);
    drawLeafCrown(6, 0.22f, 0.15f, 12.0f);
    glColor3f(0.98f, 0.82f, 0.15f);
    shapes::cone(0.07f, 0.07f, 5, false);
    glPopMatrix();
}

// Venus flytrap: stalks, each ending in two open jaws with teeth.
void drawFlytrap() {
    for (int i = 0; i < 4; ++i) {
        glPushMatrix();
        glRotatef(i * 90.0f + 20.0f, 0.0f, 1.0f, 0.0f);
        glRotatef(-32.0f, 0.0f, 0.0f, 1.0f);         // stalk leans outwards (+x)
        glColor3f(0.30f, 0.58f, 0.18f);
        shapes::cylinder(0.03f, 0.55f, 4, false);
        glTranslatef(0.0f, 0.55f, 0.0f);
        for (int side = -1; side <= 1; side += 2) {  // jaws hinged at the base
            glPushMatrix();
            glRotatef(side * 38.0f, 0.0f, 0.0f, 1.0f);
            glColor3f(0.78f, 0.14f, 0.22f);
            boxAt(0.0f, 0.15f, 0.0f, 0.06f, 0.30f, 0.34f);
            glColor3f(0.85f, 0.95f, 0.60f);                  // tooth row, one bar
            glBegin(GL_QUADS);
            glNormal3f(1.0f, 0.0f, 0.0f);
            glVertex3f(0.0f, 0.28f,  0.11f);  glVertex3f(0.0f, 0.28f, -0.11f);
            glVertex3f(0.0f, 0.40f, -0.11f);  glVertex3f(0.0f, 0.40f,  0.11f);
            glEnd();
            glPopMatrix();
        }
        glPopMatrix();
    }
}

// Pitcher plant: tall tubes with a red rim and a lid.
void drawPitcherPlant() {
    for (int i = 0; i < 3; ++i) {
        const float h = 0.55f + 0.2f * i;
        glPushMatrix();
        glRotatef(i * 120.0f, 0.0f, 1.0f, 0.0f);
        glTranslatef(0.22f, 0.0f, 0.0f);
        glRotatef(-10.0f, 0.0f, 0.0f, 1.0f);
        glColor3f(0.45f, 0.62f, 0.20f);
        shapes::cylinder(0.11f, h, 8, false);
        glTranslatef(0.0f, h, 0.0f);
        glColor3f(0.70f, 0.12f, 0.16f);
        shapes::torus(0.12f, 0.03f, 8, 3);
        glTranslatef(0.14f, 0.14f, 0.0f);
        glRotatef(40.0f, 0.0f, 0.0f, 1.0f);          // lid
        shapes::box(0.30f, 0.04f, 0.24f);
        glPopMatrix();
    }
}

// One planter with its plants. Origin: floor centre of the bed.
// Plants stand in rows (kFamilyStyles) and are kept inside the soil, so the
// bed looks like a dense exhibit rather than a few scattered plants.
void drawBed(const BedSpec& bed) {
    glColor3f(0.58f, 0.55f, 0.50f);                  // stone kerb
    boxAt(0.0f, kBedH * 0.5f, 0.0f, bed.w, kBedH, bed.d);
    if (bed.plant == Plant::Cactus) glColor3f(0.84f, 0.72f, 0.46f);   // sand
    else                            glColor3f(0.30f, 0.21f, 0.13f);   // soil
    flatAt(0.0f, kBedH + 0.01f, 0.0f, bed.w - 0.24f, bed.d - 0.24f);

    const Rgb petals[] = {{0.92f, 0.20f, 0.30f}, {0.98f, 0.55f, 0.75f},
                          {0.62f, 0.35f, 0.90f}, {0.98f, 0.98f, 0.95f}};
    const FamilyStyle& style = kFamilyStyles[static_cast<int>(bed.plant)];
    const float usableW = bed.w - 2.0f * style.edgeX;
    const float usableD = bed.d - 2.0f * kBedEdgeZ;
    const float aisleDir = (bed.z < 0.0f) ? 1.0f : -1.0f;   // towards z = 0

    const int perRow = std::max(1, static_cast<int>(usableW / style.spacing) + 1);
    const float step = (perRow > 1) ? usableW / (perRow - 1) : 0.0f;

    int index = 0;
    for (int row = 0; row < style.rows; ++row) {
        const bool offsetRow = (row % 2 == 1) && perRow > 1;   // staggered rows
        const int inRow = offsetRow ? perRow - 1 : perRow;
        const float z = -usableD * 0.5f + (row + 0.5f) * usableD / style.rows
                        + (style.rows == 1 ? aisleDir * style.aisleShift : 0.0f);
        for (int k = 0; k < inRow; ++k, ++index) {
            const float x = -usableW * 0.5f + (k + (offsetRow ? 0.5f : 0.0f)) * step;
            glPushMatrix();
            glTranslatef(x, kBedH, z);
            // Cacti and palms keep their arms / lean along the bed; the rest turn freely.
            const bool alongBed = (bed.plant == Plant::Cactus || bed.plant == Plant::Tropical);
            glRotatef(alongBed ? 180.0f * (index % 2) + 17.0f * ((index % 3) - 1)
                               : index * 67.0f, 0.0f, 1.0f, 0.0f);
            const float scale = 0.85f + 0.1f * (index % 3);
            glScalef(scale, scale, scale);
            switch (bed.plant) {
            case Plant::Cactus:
                if (index % 2 == 0) drawSaguaro(); else drawBarrelCactus();
                break;
            case Plant::Tropical:
                if (index % 2 == 0) drawCoconutPalm(); else drawBananaTree();
                break;
            case Plant::Flower:
                drawFlower(petals[index % 4]);
                break;
            case Plant::Carnivorous:
                if (index % 2 == 0) drawFlytrap(); else drawPitcherPlant();
                break;
            }
            glPopMatrix();
        }
    }
}

// Round fountain: basin, bowl and nozzle. The spray is FountainWater (particles).
void drawFountain() {
    glColor3f(0.78f, 0.76f, 0.72f);
    shapes::cylinder(kFountainR, 0.45f, 24, false);
    glPushMatrix();
    glTranslatef(0.0f, 0.45f, 0.0f);
    shapes::torus(kFountainR - 0.05f, 0.10f, 24, 4);          // rim
    glColor3f(0.20f, 0.55f, 0.80f);
    glTranslatef(0.0f, -0.03f, 0.0f);
    shapes::disk(kFountainR - 0.08f, 24);                      // water
    glPopMatrix();

    glColor3f(0.82f, 0.80f, 0.76f);
    shapes::cylinder(0.22f, 1.5f, 10, false);
    glPushMatrix();
    glTranslatef(0.0f, 1.2f, 0.0f);
    shapes::cylinder(0.8f, 0.15f, 16);
    glColor3f(0.30f, 0.65f, 0.88f);
    glTranslatef(0.0f, 0.16f, 0.0f);
    shapes::disk(0.74f, 16);
    glTranslatef(0.0f, 0.2f, 0.0f);
    shapes::sphere(0.14f, 8, 5);
    glPopMatrix();

    // The water jets are particles now: see Fountain.cpp (nozzle at kFountainNozzleY).
}

// Picture sign on two legs. Origin on the floor, centre of the sign, faces +z.
// The board hangs from its bottom edge at legH and leans back by tiltDeg
// (a rotation about x), so low labels can be read from above.
void drawImageSign(GLuint texture, float w, float h, float legH, float tiltDeg) {
    glColor3f(0.30f, 0.28f, 0.26f);
    for (int side = -1; side <= 1; side += 2) {
        boxAt(side * (w * 0.5f - 0.08f), legH * 0.5f, 0.0f, 0.05f, legH, 0.05f);
    }
    glPushMatrix();
    glTranslatef(0.0f, legH, 0.0f);
    glRotatef(-tiltDeg, 1.0f, 0.0f, 0.0f);
    glColor3f(0.22f, 0.22f, 0.25f);
    boxAt(0.0f, h * 0.5f, 0.0f, w + 0.10f, h + 0.10f, 0.06f);        // backing / frame
    glTranslatef(0.0f, h * 0.5f, 0.0f);
    drawPictureQuad(texture, w, h, 0.035f, {0.80f, 0.82f, 0.78f});   // placeholder panel
    glPopMatrix();
}

// Picture signs on the upper floor (frame: floor of the botanical hall).
// A low label beside every bed, and upright panels in the open floor space.
void drawBotanicalSigns(const GLuint* signTextures) {
    for (const BedSpec& bed : kBeds) {
        if (!hasBedSign(bed)) continue;
        const SignPose p = bedSignPose(bed);
        glPushMatrix();
        glTranslatef(p.x, 0.0f, p.z);
        glRotatef(p.yawDeg, 0.0f, 1.0f, 0.0f);
        drawImageSign(signTextures[static_cast<int>(bed.plant)],
                      kBedSignW, kBedSignH, kBedSignLegH, kBedSignTiltDeg);
        glPopMatrix();
    }
    for (const InfoSignSpec& s : kInfoSigns) {
        glPushMatrix();
        glTranslatef(s.x, 0.0f, s.z);
        glRotatef(s.yawDeg, 0.0f, 1.0f, 0.0f);
        drawImageSign(signTextures[s.image], kInfoSignW, kInfoSignH, kInfoSignLegH, 0.0f);
        glPopMatrix();
    }
}

// White steel: posts, sill and eave beams, curved ribs and purlins.
void drawGlassHouseFrame() {
    const float length = 2.0f * kMuseumHalfL;
    glColor3f(0.92f, 0.94f, 0.96f);

    for (int side = -1; side <= 1; side += 2) {
        for (float y : {0.06f, kGlassWallH}) {
            boxAt(0.0f, y, side * kMuseumWallZ, length, 0.14f, 0.18f);
            boxAt(side * kMuseumWallX, y, 0.0f, 0.18f, 0.14f, 2.0f * kVaultR);
        }
        for (int i = 0; i <= 10; ++i) {              // posts, long walls
            boxAt(-kMuseumWallX + i * 2.0f * kMuseumWallX / 10.0f,
                  kGlassWallH * 0.5f, side * kMuseumWallZ, 0.12f, kGlassWallH, 0.12f);
        }
        for (int i = 1; i < 5; ++i) {                // posts, end walls
            const float z = -kVaultR + i * 2.0f * kVaultR / 5.0f;
            const float h = kGlassWallH + std::sqrt(kVaultR * kVaultR - z * z);
            boxAt(side * kMuseumWallX, h * 0.5f, z, 0.12f, h, 0.12f);
        }
    }

    glPushMatrix();
    glTranslatef(0.0f, kGlassWallH, 0.0f);
    const float chord = 2.0f * kVaultR * std::sin(0.5f * kPi / kVaultSegments);
    const float mid = kVaultR * std::cos(0.5f * kPi / kVaultSegments);
    for (int i = 0; i < kVaultRibs; ++i) {
        const float x = -kMuseumWallX + i * 2.0f * kMuseumWallX / (kVaultRibs - 1);
        for (int k = 0; k < kVaultSegments; ++k) {
            glPushMatrix();
            glTranslatef(x, 0.0f, 0.0f);
            glRotatef(-90.0f + (k + 0.5f) * 180.0f / kVaultSegments, 1.0f, 0.0f, 0.0f);
            boxAt(0.0f, mid, 0.0f, 0.14f, 0.14f, chord);
            glPopMatrix();
        }
    }
    for (int k = 2; k < kVaultSegments; k += 2) {    // purlins along the roof
        const float a = kPi * k / kVaultSegments;
        boxAt(0.0f, kVaultR * std::sin(a), kVaultR * std::cos(a),
              2.0f * kMuseumWallX, 0.08f, 0.08f);
    }
    glPopMatrix();
}

}  // namespace

// Botanical museum. Level 2: the upper-floor frame; beds, fountain, rails
// and the glass-house frame are placed inside it.
void drawBotanicalHall(const GLuint* signTextures) {
    glPushMatrix();
    glTranslatef(0.0f, kMuseumFloor2, 0.0f);

    for (const BedSpec& bed : kBeds) {
        glPushMatrix();
        glTranslatef(bed.x, 0.0f, bed.z);
        drawBed(bed);
        glPopMatrix();
    }

    drawFountain();
    drawBotanicalSigns(signTextures);

    glColor3f(0.25f, 0.27f, 0.32f);                 // stair guard rail
    for (const RailSpec& r : kRails) {
        boxAt(r.x, kRailH, r.z, 2.0f * r.hx, 0.08f, 2.0f * r.hz);
        const bool alongX = r.hx > r.hz;
        const float half = alongX ? r.hx : r.hz;
        for (int k = -1; k <= 1; ++k) {
            boxAt(r.x + (alongX ? k * half : 0.0f), kRailH * 0.5f,
                  r.z + (alongX ? 0.0f : k * half), 0.07f, kRailH, 0.07f);
        }
    }

    drawGlassHouseFrame();
    glPopMatrix();
}

// See-through walls and roof, blended and without writing depth.
void drawUpperGlass() {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glColor4f(0.65f, 0.85f, 1.0f, 0.16f);

    const float x = kMuseumWallX;
    const float z = kMuseumWallZ;
    const float y0 = kMuseumFloor2;
    // Left, back and right walls as one strip.
    const float corners[4][2] = {{-x, z}, {-x, -z}, {x, -z}, {x, z}};
    glNormal3f(0.0f, 1.0f, 0.0f);
    glBegin(GL_QUAD_STRIP);
    for (const auto& c : corners) {
        glVertex3f(c[0], y0, c[1]);
        glVertex3f(c[0], kEaveY, c[1]);
    }
    glEnd();

    // Front wall: glass either side of the roof door and above it; the doorway itself is open.
    const float doorL = kRoofDoorX - 0.5f * kRoofDoorW;
    const float doorR = kRoofDoorX + 0.5f * kRoofDoorW;
    const float doorTop = y0 + kRoofDoorH;
    glBegin(GL_QUADS);
    glVertex3f(doorR, y0, z);  glVertex3f(x, y0, z);       glVertex3f(x, kEaveY, z);       glVertex3f(doorR, kEaveY, z);
    glVertex3f(-x, y0, z);     glVertex3f(doorL, y0, z);   glVertex3f(doorL, kEaveY, z);   glVertex3f(-x, kEaveY, z);
    glVertex3f(doorL, doorTop, z); glVertex3f(doorR, doorTop, z); glVertex3f(doorR, kEaveY, z); glVertex3f(doorL, kEaveY, z);
    glEnd();

    glPushMatrix();
    glTranslatef(0.0f, kEaveY, 0.0f);
    drawVaultGlass(x, kVaultR);
    glPopMatrix();

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

// Upper floor: slab, landing, rails, front wall over the door, beds, fountain.
void addBotanicalColliders(Context& ctx, const Layout& layout) {
    const float y = kMuseumFloor2;
    const float hx0 = kStairX - kStairHoleHalf;
    const float hx1 = kStairX + kStairHoleHalf;
    const float hz  = kStairHoleHalf;
    const float sideZ = 0.5f * (hz + kMuseumHalfD);
    const float sideD = 0.5f * (kMuseumHalfD - hz);

    // The floor: four boxes round the stair opening.
    addMuseumBox(ctx, layout, 0.5f * (hx0 - kMuseumHalfL), 0.0f,
                 0.5f * (hx0 + kMuseumHalfL), kMuseumHalfD, 0.0f, y, kMuseumCeil1);
    addMuseumBox(ctx, layout, 0.5f * (hx1 + kMuseumHalfL), 0.0f,
                 0.5f * (kMuseumHalfL - hx1), kMuseumHalfD, 0.0f, y, kMuseumCeil1);
    for (int side = -1; side <= 1; side += 2) {
        addMuseumBox(ctx, layout, kStairX, side * sideZ, kStairHoleHalf, sideD,
                     0.0f, y, kMuseumCeil1);
    }
    addMuseumBox(ctx, layout, (kLandingX0 + kLandingX1) * 0.5f, (kLandingZ0 + kLandingZ1) * 0.5f,
                 (kLandingX1 - kLandingX0) * 0.5f, (kLandingZ1 - kLandingZ0) * 0.5f,
                 0.0f, y, y - 0.15f);

    for (const RailSpec& r : kRails) {
        addMuseumBox(ctx, layout, r.x, r.z, r.hx, r.hz, 0.0f, y + kRailH, y);
    }
    // Above the ground-floor doorway the glass wall must be solid too.
    addMuseumBox(ctx, layout, 0.0f, kMuseumWallZ, kMuseumDoorW * 0.5f, kMuseumWallT * 0.5f,
                 0.0f, kEaveY, y);
    for (const BedSpec& b : kBeds) {
        addMuseumBox(ctx, layout, b.x, b.z, b.w * 0.5f, b.d * 0.5f, 0.0f, y + 1.2f, y);
    }
    // Picture signs: bed labels and free-standing panels.
    for (const BedSpec& b : kBeds) {
        if (!hasBedSign(b)) continue;
        const SignPose p = bedSignPose(b);
        addMuseumBox(ctx, layout, p.x, p.z, kBedSignW * 0.5f, 0.2f, p.yawDeg,
                     y + kBedSignLegH + kBedSignH * 0.8f, y);
    }
    for (const InfoSignSpec& s : kInfoSigns) {
        addMuseumBox(ctx, layout, s.x, s.z, kInfoSignW * 0.5f, 0.15f, s.yawDeg,
                     y + kInfoSignLegH + kInfoSignH, y);
    }
    // Two crossed boxes follow the round basin.
    addMuseumBox(ctx, layout, 0.0f, 0.0f, kFountainR, kFountainR * 0.6f, 0.0f, y + 1.2f, y);
    addMuseumBox(ctx, layout, 0.0f, 0.0f, kFountainR * 0.6f, kFountainR, 0.0f, y + 1.2f, y);
}

}  // namespace team02
