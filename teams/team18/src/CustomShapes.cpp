#include "CustomShapes.h"

#include <cmath>

#include <citylab/CityLab.h>

namespace team18 {
namespace {

constexpr float kTwoPi = 6.28318530717958647692f;

void emitNormalized(float nx, float ny, float nz) {
    const float len = std::sqrt(nx * nx + ny * ny + nz * nz);
    if (len > 1e-6f) {
        glNormal3f(nx / len, ny / len, nz / len);
    }
}

void emitQuad(const float p0[3], const float p1[3], const float p2[3], const float p3[3]) {
    glVertex3fv(p0);
    glVertex3fv(p1);
    glVertex3fv(p2);
    glVertex3fv(p3);
}

}  // namespace

void drawWaveCanopySegment(float width, float depth, float thickness, int numWaves) {
    const int segments = (numWaves < 1 ? 1 : numWaves) * 2;
    const float halfW = width * 0.5f;
    const float halfD = depth * 0.5f;
    const float halfT = thickness * 0.5f;
    const float amplitude = thickness * 0.95f;

    auto waveY = [segments, numWaves, amplitude](int idx) -> float {
        const float t = static_cast<float>(idx) / static_cast<float>(segments);
        return amplitude * std::sin(kTwoPi * static_cast<float>(numWaves) * t);
    };

    // Required baseline normal before glBegin for custom shapes.
    glNormal3f(0.0f, 1.0f, 0.0f);
    glBegin(GL_QUADS);

    for (int i = 0; i < segments; ++i) {
        const float t0 = static_cast<float>(i) / static_cast<float>(segments);
        const float t1 = static_cast<float>(i + 1) / static_cast<float>(segments);
        const float x0 = -halfW + width * t0;
        const float x1 = -halfW + width * t1;
        const float yc0 = waveY(i);
        const float yc1 = waveY(i + 1);
        const float yt0 = yc0 + halfT;
        const float yt1 = yc1 + halfT;
        const float yb0 = yc0 - halfT;
        const float yb1 = yc1 - halfT;
        const float dx = x1 - x0;
        const float dy = yt1 - yt0;

        // Top surface (CCW from +y)
        emitNormalized(-dy, dx, 0.0f);
        const float top0[3] = {x0, yt0, halfD};
        const float top1[3] = {x1, yt1, halfD};
        const float top2[3] = {x1, yt1, -halfD};
        const float top3[3] = {x0, yt0, -halfD};
        emitQuad(top0, top1, top2, top3);

        // Bottom surface (CCW from -y)
        emitNormalized(dy, -dx, 0.0f);
        const float bot0[3] = {x0, yb0, -halfD};
        const float bot1[3] = {x1, yb1, -halfD};
        const float bot2[3] = {x1, yb1, halfD};
        const float bot3[3] = {x0, yb0, halfD};
        emitQuad(bot0, bot1, bot2, bot3);

        // Front rim at +z (CCW from +z)
        glNormal3f(0.0f, 0.0f, 1.0f);
        const float f0[3] = {x0, yb0, halfD};
        const float f1[3] = {x1, yb1, halfD};
        const float f2[3] = {x1, yt1, halfD};
        const float f3[3] = {x0, yt0, halfD};
        emitQuad(f0, f1, f2, f3);

        // Back rim at -z (CCW from -z)
        glNormal3f(0.0f, 0.0f, -1.0f);
        const float b0[3] = {x1, yb1, -halfD};
        const float b1[3] = {x0, yb0, -halfD};
        const float b2[3] = {x0, yt0, -halfD};
        const float b3[3] = {x1, yt1, -halfD};
        emitQuad(b0, b1, b2, b3);
    }

    // Left end cap at x = -halfW (CCW from -x)
    const float yStart = waveY(0);
    glNormal3f(-1.0f, 0.0f, 0.0f);
    const float l0[3] = {-halfW, yStart - halfT, -halfD};
    const float l1[3] = {-halfW, yStart - halfT, halfD};
    const float l2[3] = {-halfW, yStart + halfT, halfD};
    const float l3[3] = {-halfW, yStart + halfT, -halfD};
    emitQuad(l0, l1, l2, l3);

    // Right end cap at x = +halfW (CCW from +x)
    const float yEnd = waveY(segments);
    glNormal3f(1.0f, 0.0f, 0.0f);
    const float r0[3] = {halfW, yEnd - halfT, halfD};
    const float r1[3] = {halfW, yEnd - halfT, -halfD};
    const float r2[3] = {halfW, yEnd + halfT, -halfD};
    const float r3[3] = {halfW, yEnd + halfT, halfD};
    emitQuad(r0, r1, r2, r3);

    glEnd();
}

void drawAccessRamp(float width, float height, float depth) {
    const float xL = -width * 0.5f;
    const float xR = width * 0.5f;
    const float zFront = depth * 0.5f;
    const float zBack = -depth * 0.5f;
    const float zLand = zBack + depth * 0.2f;
    const float slopeRun = zFront - zLand;

    // Required baseline normal before glBegin for custom shapes.
    glNormal3f(0.0f, 1.0f, 0.0f);
    glBegin(GL_QUADS);

    // 1. Bottom face (y = 0, CCW from -y)
    glNormal3f(0.0f, -1.0f, 0.0f);
    const float bot0[3] = {xL, 0.0f, zBack};
    const float bot1[3] = {xR, 0.0f, zBack};
    const float bot2[3] = {xR, 0.0f, zFront};
    const float bot3[3] = {xL, 0.0f, zFront};
    emitQuad(bot0, bot1, bot2, bot3);

    // 2. Back vertical face (z = zBack, CCW from -z)
    glNormal3f(0.0f, 0.0f, -1.0f);
    const float back0[3] = {xR, 0.0f, zBack};
    const float back1[3] = {xL, 0.0f, zBack};
    const float back2[3] = {xL, height, zBack};
    const float back3[3] = {xR, height, zBack};
    emitQuad(back0, back1, back2, back3);

    // 3. Top flat landing (y = height, CCW from +y)
    glNormal3f(0.0f, 1.0f, 0.0f);
    const float top0[3] = {xL, height, zLand};
    const float top1[3] = {xR, height, zLand};
    const float top2[3] = {xR, height, zBack};
    const float top3[3] = {xL, height, zBack};
    emitQuad(top0, top1, top2, top3);

    // 4. Sloped surface (CCW from outward slope normal)
    emitNormalized(0.0f, slopeRun, height);
    const float slp0[3] = {xL, 0.0f, zFront};
    const float slp1[3] = {xR, 0.0f, zFront};
    const float slp2[3] = {xR, height, zLand};
    const float slp3[3] = {xL, height, zLand};
    emitQuad(slp0, slp1, slp2, slp3);

    // 5. Left side trapezoidal face (CCW from -x)
    glNormal3f(-1.0f, 0.0f, 0.0f);
    const float left0[3] = {xL, 0.0f, zBack};
    const float left1[3] = {xL, 0.0f, zFront};
    const float left2[3] = {xL, height, zLand};
    const float left3[3] = {xL, height, zBack};
    emitQuad(left0, left1, left2, left3);

    // 6. Right side trapezoidal face (CCW from +x)
    glNormal3f(1.0f, 0.0f, 0.0f);
    const float right0[3] = {xR, 0.0f, zFront};
    const float right1[3] = {xR, 0.0f, zBack};
    const float right2[3] = {xR, height, zBack};
    const float right3[3] = {xR, height, zLand};
    emitQuad(right0, right1, right2, right3);

    glEnd();
}

void drawRoadArrow(float shaftWidth, float shaftLength, float headWidth, float headLength) {
    const float hs = shaftWidth * 0.5f;
    const float hh = headWidth * 0.5f;
    const float totalLen = shaftLength + headLength;
    const float zTail = totalLen * 0.5f;
    const float zNeck = zTail - shaftLength;
    const float zTip = -totalLen * 0.5f;

    glNormal3f(0.0f, 1.0f, 0.0f);
    glBegin(GL_QUADS);
    glVertex3f(-hs, 0.0f, zTail);
    glVertex3f(hs, 0.0f, zTail);
    glVertex3f(hs, 0.0f, zNeck);
    glVertex3f(-hs, 0.0f, zNeck);
    glEnd();

    glBegin(GL_TRIANGLES);
    glVertex3f(-hh, 0.0f, zNeck);
    glVertex3f(hh, 0.0f, zNeck);
    glVertex3f(0.0f, 0.0f, zTip);
    glEnd();
}

}  // namespace team18
