// The atom sculpture: static landmark and its orbiting electrons.

#include "Atom.h"
#include "Helpers.h"

namespace team02 {

namespace {

// Frame of orbital plane i: origin at the nucleus, the orbit lies in its xz-plane.
void applyOrbitFrame(int i) {
    glRotatef(i * kOrbitSpacingDeg, 0.0f, 1.0f, 0.0f);   // turn the orbital plane
    glRotatef(kOrbitTiltDeg, 1.0f, 0.0f, 0.0f);          // tilt it
}

// One orbital ring. It never moves; its electron is drawn by class Electrons.
void drawOrbitRing(int i) {
    glPushMatrix();
    applyOrbitFrame(i);
    glColor3f(0.78f, 0.81f, 0.85f);
    shapes::torus(kOrbitRadius, 0.07f, 28, 4);
    glPopMatrix();
}

}  // namespace

void drawAtomLandmark(const Layout& layout) {
    glPushMatrix();
    glTranslatef(layout.atomX, 0.0f, layout.atomZ);
    glScalef(kAtomScale, kAtomScale, kAtomScale);     // one uniform scale for the whole sculpture

    // Pedestal.
    glColor3f(0.32f, 0.35f, 0.39f);
    boxAt(0.0f, 0.25f, 0.0f, 3.2f, 0.5f, 3.2f);

    // Central support, standing on the pedestal.
    glTranslatef(0.0f, 0.5f, 0.0f);
    glColor3f(0.76f, 0.79f, 0.83f);
    shapes::cylinder(0.22f, 7.0f, 12);

    // Nucleus at the top of the support.
    glTranslatef(0.0f, 7.0f, 0.0f);
    glColor3f(0.83f, 0.85f, 0.88f);
    shapes::sphere(1.15f, 14, 8);

    // Three orbital rings, 120 degrees apart.
    for (int i = 0; i < kElectronCount; ++i) {
        drawOrbitRing(i);
    }

    glPopMatrix();
}

void addAtomCollider(Context& ctx, const Layout& layout) {
    const float h = kAtomColliderHalf * kAtomScale;
    ctx.addCollider({layout.atomX - h, 0.0f, layout.atomZ - h},
                    {layout.atomX + h, 8.0f * kAtomScale, layout.atomZ + h});
}

// ---- Electrons ----

void Electrons::reset() {
    for (int i = 0; i < kElectronCount; ++i) angleDeg_[i] = kElectronStartDeg[i];
}

void Electrons::update(float dt) {
    for (int i = 0; i < kElectronCount; ++i) {
        // angle += angular speed * elapsed time: same speed at any frame rate.
        angleDeg_[i] = std::fmod(angleDeg_[i] + kElectronSpeedDeg[i] * dt, 360.0f);
    }
}

void Electrons::draw(float atomX, float atomZ) const {
    for (int i = 0; i < kElectronCount; ++i) {
        glPushMatrix();
        glTranslatef(atomX, kNucleusY * kAtomScale, atomZ);  // to the nucleus
        glScalef(kAtomScale, kAtomScale, kAtomScale);       // same scale as the sculpture
        applyOrbitFrame(i);                                 // same frame as ring i
        glRotatef(angleDeg_[i], 0.0f, 1.0f, 0.0f);          // go round the nucleus
        glTranslatef(kOrbitRadius, 0.0f, 0.0f);             // out to the ring
        glColor3f(0.20f, 0.70f, 0.95f);
        shapes::sphere(kElectronRadius, 10, 6);
        glPopMatrix();
    }
}

}  // namespace team02
