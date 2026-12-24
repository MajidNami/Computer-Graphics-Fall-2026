// The big tree: roots, trunk, limbs, boughs, twigs and leaf clusters.
//
// Hierarchy:  tree -> limb (x6) -> bough (x3) -> twig (x2) -> leaf cluster
// Every part is defined only in its parent's frame.

#include "BigTree.h"

namespace team02 {

namespace {

// HAND-MADE SHAPE: tapered branch, from radius r0 at y = 0 to r1 at y = len.
// Faces are anticlockwise from outside; the ends are hidden in bark and leaves.
void drawTaper(float r0, float r1, float len, int slices) {
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= slices; ++i) {
        const float a = -2.0f * kPi * i / slices;
        const float c = std::cos(a), s = std::sin(a);
        glNormal3f(c, 0.0f, s);
        glVertex3f(r0 * c, 0.0f, r0 * s);
        glVertex3f(r1 * c, len, r1 * s);
    }
    glEnd();
}

void bark() { glColor3f(kBarkLower.r, kBarkLower.g, kBarkLower.b); }

// A flattened ball of leaves; the last level, so its scale distorts nothing else.
void foliage(float radius, int colour) {
    const Rgb& c = kBigLeafColors[colour % 4];
    glColor3f(c.r, c.g, c.b);
    glPushMatrix();
    glScalef(1.0f, 0.72f, 1.0f);
    shapes::sphere(radius, 5, 3);
    glPopMatrix();
}

// Moves to height y of the current branch, then turns and leans a child there.
void childFrame(float y, float yawDeg, float tiltDeg) {
    glTranslatef(0.0f, y, 0.0f);
    glRotatef(yawDeg, 0.0f, 1.0f, 0.0f);
    glRotatef(tiltDeg, 0.0f, 0.0f, 1.0f);
}

void drawBough(float len, int colour) {
    bark();
    drawTaper(0.16f, 0.06f, len, 5);
    for (int side = -1; side <= 1; side += 2) {          // two twigs
        glPushMatrix();
        childFrame(0.55f * len, 90.0f * side, 50.0f);
        bark();
        drawTaper(0.07f, 0.03f, 0.55f * len, 4);
        glTranslatef(0.0f, 0.55f * len, 0.0f);
        foliage(1.05f, colour + 1);
        glPopMatrix();
    }
    glTranslatef(0.0f, len, 0.0f);
    foliage(1.35f, colour);
}

void drawLimb(int i) {
    const float len = kBigLimbLen - 0.25f * (i % 3);
    bark();
    drawTaper(0.38f, 0.14f, len, 7);
    for (int k = 0; k < 3; ++k) {                        // three boughs
        glPushMatrix();
        childFrame(len * (0.45f + 0.25f * k), 137.5f * k + 40.0f * i, 46.0f - 8.0f * k);
        drawBough(2.9f - 0.4f * k, i + k);
        glPopMatrix();
    }
}

}  // namespace

void drawBigTree(const Layout& layout) {
    glPushMatrix();
    glTranslatef(layout.treeX, 0.0f, layout.treeZ);

    bark();
    for (int i = 0; i < 7; ++i) {                        // roots spreading over the ground
        glPushMatrix();
        glRotatef(i * 360.0f / 7.0f, 0.0f, 1.0f, 0.0f);
        glTranslatef(0.4f, 0.45f, 0.0f);
        glRotatef(-100.0f, 0.0f, 0.0f, 1.0f);
        drawTaper(0.34f, 0.03f, 2.4f + 0.3f * (i % 3), 6);
        glPopMatrix();
    }
    drawTaper(kBigTreeTrunkR0, kBigTreeTrunkR1, kBigTreeTrunkH, kBigTreeSlices);

    for (int i = 0; i < kBigLimbs; ++i) {
        glPushMatrix();
        childFrame(3.8f + 0.42f * i, 137.5f * i, 62.0f - 5.0f * i);
        drawLimb(i);
        glPopMatrix();
    }

    // Leading shoot and the top of the crown.
    glTranslatef(0.0f, kBigTreeTrunkH, 0.0f);
    bark();
    drawTaper(kBigTreeTrunkR1, 0.12f, 5.0f, 7);
    for (int i = 0; i < 5; ++i) {
        glPushMatrix();
        glRotatef(72.0f * i, 0.0f, 1.0f, 0.0f);
        glTranslatef(2.1f, 3.2f + 0.3f * (i % 2), 0.0f);
        foliage(2.1f, i);
        glPopMatrix();
    }
    glTranslatef(0.0f, 5.4f, 0.0f);
    foliage(2.3f, 1);

    glPopMatrix();
}

void addBigTreeCollider(Context& ctx, const Layout& layout) {
    const float c = kBigTreeTrunkR0;
    ctx.addCollider({layout.treeX - c, 0.0f, layout.treeZ - c},
                    {layout.treeX + c, kBigTreeTrunkH, layout.treeZ + c});
}

}  // namespace team02
