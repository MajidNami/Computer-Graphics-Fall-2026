// Small drawing helpers shared by every module.

#include "Helpers.h"

namespace team02 {

// A box centred at (x, y, z).
void boxAt(float x, float y, float z, float w, float h, float d) {
    glPushMatrix();
    glTranslatef(x, y, z);
    shapes::box(w, h, d);
    glPopMatrix();
}

// An upright rectangle facing +z, centred at (x, y, z). 4 vertices instead of
// a box's 24, for panels whose other faces can never be seen.
void frontQuadAt(float x, float y, float z, float w, float h) {
    glBegin(GL_QUADS);
    glNormal3f(0.0f, 0.0f, 1.0f);
    glVertex3f(x - w * 0.5f, y - h * 0.5f, z);
    glVertex3f(x + w * 0.5f, y - h * 0.5f, z);
    glVertex3f(x + w * 0.5f, y + h * 0.5f, z);
    glVertex3f(x - w * 0.5f, y + h * 0.5f, z);
    glEnd();
}

// A flat rectangle on the ground, centred at (x, z).
void flatAt(float x, float y, float z, float w, float d) {
    glPushMatrix();
    glTranslatef(x, y, z);
    shapes::plane(w, d);
    glPopMatrix();
}

// Rotate about the point p (given in the current local frame): T(p) * R * T(-p).
void rotateAboutPoint(float angleDeg, float ax, float ay, float az,
                      float px, float py, float pz) {
    glTranslatef(px, py, pz);                // T(p)
    glRotatef(angleDeg, ax, ay, az);         // R
    glTranslatef(-px, -py, -pz);             // T(-p)
}

// Warm unlit LED strip.
void drawLedStrip(float x, float y, float z, float length) {
    glDisable(GL_LIGHTING);
    glColor3f(1.0f, 0.76f, 0.38f);
    boxAt(x, y, z, length, 0.06f, 0.06f);
    glEnable(GL_LIGHTING);
}

// Ease in and out: slow at u = 0 and u = 1, fastest at u = 0.5.
float easeInOutSine(float u) {
    return 0.5f - 0.5f * std::cos(kPi * u);
}

// A textured rectangle centred on the origin, facing +z, at depth z.
// texture 0 = loading failed: the fallback colour is drawn instead.
void drawPictureQuad(GLuint texture, float w, float h, float z, const Rgb& fallback) {
    if (texture != 0) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texture);
        glColor3f(1.0f, 1.0f, 1.0f);
    } else {
        glColor3f(fallback.r, fallback.g, fallback.b);
    }
    glNormal3f(0.0f, 0.0f, 1.0f);
    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-w * 0.5f, -h * 0.5f, z);
    glTexCoord2f(1.0f, 0.0f); glVertex3f( w * 0.5f, -h * 0.5f, z);
    glTexCoord2f(1.0f, 1.0f); glVertex3f( w * 0.5f,  h * 0.5f, z);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-w * 0.5f,  h * 0.5f, z);
    glEnd();
    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);
}

}  // namespace team02
