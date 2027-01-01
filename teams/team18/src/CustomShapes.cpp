#include "CustomShapes.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace team18 {
namespace {

constexpr float kTwoPi = 6.28318530717958647692f;
constexpr float kCreaseCosThreshold = 0.7431448f;  // cos(42 deg): sharp edges stay unsmoothed

struct Vec3 {
    float x;
    float y;
    float z;
};

Vec3 cross(const Vec3& a, const Vec3& b) {
    return {a.y * b.z - a.z * b.y,
            a.z * b.x - a.x * b.z,
            a.x * b.y - a.y * b.x};
}

Vec3 normalizeVec(const Vec3& v) {
    const float len = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    if (len > 1e-7f) {
        return {v.x / len, v.y / len, v.z / len};
    }
    return {0.0f, 1.0f, 0.0f};
}

// Computes unit outward face normal from 3 CCW-ordered vertices: normalize((p1 - p0) x (p2 - p0)).
Vec3 computeFaceNormal(const float p0[3], const float p1[3], const float p2[3]) {
    const Vec3 e1{p1[0] - p0[0], p1[1] - p0[1], p1[2] - p0[2]};
    const Vec3 e2{p2[0] - p0[0], p2[1] - p0[1], p2[2] - p0[2]};
    return normalizeVec(cross(e1, e2));
}

void emitNormalLine(const float p[3], const Vec3& n, float len) {
    glVertex3f(p[0], p[1], p[2]);
    glVertex3f(p[0] + n.x * len, p[1] + n.y * len, p[2] + n.z * len);
}

void emitQuadWithCrossNormal(const float p0[3], const float p1[3], const float p2[3], const float p3[3],
                             const float uv0[2], const float uv1[2], const float uv2[2], const float uv3[2],
                             bool emitNormals, float normalLen) {
    const Vec3 n = computeFaceNormal(p0, p1, p3);
    if (emitNormals) {
        const float center[3] = {
            0.25f * (p0[0] + p1[0] + p2[0] + p3[0]),
            0.25f * (p0[1] + p1[1] + p2[1] + p3[1]),
            0.25f * (p0[2] + p1[2] + p2[2] + p3[2]),
        };
        emitNormalLine(center, n, normalLen);
        return;
    }
    glNormal3f(n.x, n.y, n.z);
    glTexCoord2f(uv0[0], uv0[1]); glVertex3fv(p0);
    glTexCoord2f(uv1[0], uv1[1]); glVertex3fv(p1);
    glTexCoord2f(uv2[0], uv2[1]); glVertex3fv(p2);
    glTexCoord2f(uv3[0], uv3[1]); glVertex3fv(p3);
}

void applyRy(float angleRad, float r, float y, float out[3]) {
    const float c = std::cos(angleRad);
    const float s = std::sin(angleRad);
    // Explicit 3x3 Ry(theta) rotation matrix applied to (r, y, 0)^T
    const float ry[3][3] = {
        { c,   0.0f, s },
        { 0.0f, 1.0f, 0.0f },
        {-s,   0.0f, c },
    };
    out[0] = ry[0][0] * r + ry[0][1] * y;
    out[1] = ry[1][0] * r + ry[1][1] * y;
    out[2] = ry[2][0] * r + ry[2][1] * y;
}

float bernstein3(int i, float t) {
    const float u = 1.0f - t;
    switch (i) {
    case 0: return u * u * u;
    case 1: return 3.0f * u * u * t;
    case 2: return 3.0f * u * t * t;
    default: return t * t * t;
    }
}

float bernstein3Deriv(int i, float t) {
    const float u = 1.0f - t;
    switch (i) {
    case 0: return -3.0f * u * u;
    case 1: return 3.0f * u * u - 6.0f * u * t;
    case 2: return 6.0f * u * t - 3.0f * t * t;
    default: return 3.0f * t * t;
    }
}

}  // namespace

void drawWaveCanopySegment(float width, float depth, float thickness, int numWaves,
                           float uvPerMeter, bool emitNormals, float normalLen) {
    const int segments = (numWaves < 1 ? 1 : numWaves) * 2;
    const float halfW = width * 0.5f;
    const float halfD = depth * 0.5f;
    const float halfT = thickness * 0.5f;
    const float amplitude = thickness * 0.95f;
    const float s = (uvPerMeter > 0.0f) ? uvPerMeter : 0.35f;

    auto waveY = [segments, numWaves, amplitude](int idx) -> float {
        const float t = static_cast<float>(idx) / static_cast<float>(segments);
        return amplitude * std::sin(kTwoPi * static_cast<float>(numWaves) * t);
    };

    glBegin(emitNormals ? GL_LINES : GL_QUADS);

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

        const float u0 = (x0 + halfW) * s;
        const float u1 = (x1 + halfW) * s;
        const float vd = depth * s;
        const float vt = thickness * s;

        // Top surface (CCW from +y)
        const float top0[3] = {x0, yt0, halfD};
        const float top1[3] = {x1, yt1, halfD};
        const float top2[3] = {x1, yt1, -halfD};
        const float top3[3] = {x0, yt0, -halfD};
        const float uvTop[4][2] = {{u0, 0.0f}, {u1, 0.0f}, {u1, vd}, {u0, vd}};
        emitQuadWithCrossNormal(top0, top1, top2, top3, uvTop[0], uvTop[1], uvTop[2], uvTop[3],
                                emitNormals, normalLen);

        // Bottom surface (CCW from -y)
        const float bot0[3] = {x0, yb0, -halfD};
        const float bot1[3] = {x1, yb1, -halfD};
        const float bot2[3] = {x1, yb1, halfD};
        const float bot3[3] = {x0, yb0, halfD};
        const float uvBot[4][2] = {{u0, 0.0f}, {u1, 0.0f}, {u1, vd}, {u0, vd}};
        emitQuadWithCrossNormal(bot0, bot1, bot2, bot3, uvBot[0], uvBot[1], uvBot[2], uvBot[3],
                                emitNormals, normalLen);

        // Front rim at +z (CCW from +z)
        const float f0[3] = {x0, yb0, halfD};
        const float f1[3] = {x1, yb1, halfD};
        const float f2[3] = {x1, yt1, halfD};
        const float f3[3] = {x0, yt0, halfD};
        const float uvRim[4][2] = {{u0, 0.0f}, {u1, 0.0f}, {u1, vt}, {u0, vt}};
        emitQuadWithCrossNormal(f0, f1, f2, f3, uvRim[0], uvRim[1], uvRim[2], uvRim[3],
                                emitNormals, normalLen);

        // Back rim at -z (CCW from -z)
        const float b0[3] = {x1, yb1, -halfD};
        const float b1[3] = {x0, yb0, -halfD};
        const float b2[3] = {x0, yt0, -halfD};
        const float b3[3] = {x1, yt1, -halfD};
        emitQuadWithCrossNormal(b0, b1, b2, b3, uvRim[0], uvRim[1], uvRim[2], uvRim[3],
                                emitNormals, normalLen);
    }

    // Left end cap at x = -halfW (CCW from -x)
    const float yStart = waveY(0);
    const float l0[3] = {-halfW, yStart - halfT, -halfD};
    const float l1[3] = {-halfW, yStart - halfT, halfD};
    const float l2[3] = {-halfW, yStart + halfT, halfD};
    const float l3[3] = {-halfW, yStart + halfT, -halfD};
    const float uvCap[4][2] = {{0.0f, 0.0f}, {depth * s, 0.0f}, {depth * s, thickness * s}, {0.0f, thickness * s}};
    emitQuadWithCrossNormal(l0, l1, l2, l3, uvCap[0], uvCap[1], uvCap[2], uvCap[3], emitNormals, normalLen);

    // Right end cap at x = +halfW (CCW from +x)
    const float yEnd = waveY(segments);
    const float r0[3] = {halfW, yEnd - halfT, halfD};
    const float r1[3] = {halfW, yEnd - halfT, -halfD};
    const float r2[3] = {halfW, yEnd + halfT, -halfD};
    const float r3[3] = {halfW, yEnd + halfT, halfD};
    emitQuadWithCrossNormal(r0, r1, r2, r3, uvCap[0], uvCap[1], uvCap[2], uvCap[3], emitNormals, normalLen);

    glEnd();
}

void drawAccessRamp(float width, float height, float depth,
                    float uvPerMeter, bool emitNormals, float normalLen) {
    const float xL = -width * 0.5f;
    const float xR = width * 0.5f;
    const float zFront = depth * 0.5f;
    const float zBack = -depth * 0.5f;
    const float zLand = zBack + depth * 0.2f;
    const float s = (uvPerMeter > 0.0f) ? uvPerMeter : 0.45f;
    const float slopeLen = std::hypot(zFront - zLand, height);

    glBegin(emitNormals ? GL_LINES : GL_QUADS);

    // 1. Bottom face (y = 0, CCW from -y)
    const float bot0[3] = {xL, 0.0f, zBack};
    const float bot1[3] = {xR, 0.0f, zBack};
    const float bot2[3] = {xR, 0.0f, zFront};
    const float bot3[3] = {xL, 0.0f, zFront};
    const float uvBot[4][2] = {{0.0f, 0.0f}, {width * s, 0.0f}, {width * s, depth * s}, {0.0f, depth * s}};
    emitQuadWithCrossNormal(bot0, bot1, bot2, bot3, uvBot[0], uvBot[1], uvBot[2], uvBot[3], emitNormals, normalLen);

    // 2. Back vertical face (z = zBack, CCW from -z)
    const float back0[3] = {xR, 0.0f, zBack};
    const float back1[3] = {xL, 0.0f, zBack};
    const float back2[3] = {xL, height, zBack};
    const float back3[3] = {xR, height, zBack};
    const float uvBack[4][2] = {{0.0f, 0.0f}, {width * s, 0.0f}, {width * s, height * s}, {0.0f, height * s}};
    emitQuadWithCrossNormal(back0, back1, back2, back3, uvBack[0], uvBack[1], uvBack[2], uvBack[3],
                            emitNormals, normalLen);

    // 3. Top flat landing (y = height, CCW from +y)
    const float top0[3] = {xL, height, zLand};
    const float top1[3] = {xR, height, zLand};
    const float top2[3] = {xR, height, zBack};
    const float top3[3] = {xL, height, zBack};
    const float landD = (zLand - zBack) * s;
    const float uvTop[4][2] = {{0.0f, 0.0f}, {width * s, 0.0f}, {width * s, landD}, {0.0f, landD}};
    emitQuadWithCrossNormal(top0, top1, top2, top3, uvTop[0], uvTop[1], uvTop[2], uvTop[3], emitNormals, normalLen);

    // 4. Sloped surface (CCW from outward slope normal)
    const float slp0[3] = {xL, 0.0f, zFront};
    const float slp1[3] = {xR, 0.0f, zFront};
    const float slp2[3] = {xR, height, zLand};
    const float slp3[3] = {xL, height, zLand};
    const float uvSlp[4][2] = {{0.0f, 0.0f}, {width * s, 0.0f}, {width * s, slopeLen * s}, {0.0f, slopeLen * s}};
    emitQuadWithCrossNormal(slp0, slp1, slp2, slp3, uvSlp[0], uvSlp[1], uvSlp[2], uvSlp[3], emitNormals, normalLen);

    // 5. Left side trapezoidal face (CCW from -x)
    const float left0[3] = {xL, 0.0f, zBack};
    const float left1[3] = {xL, 0.0f, zFront};
    const float left2[3] = {xL, height, zLand};
    const float left3[3] = {xL, height, zBack};
    const float uvLeft[4][2] = {{0.0f, 0.0f}, {depth * s, 0.0f}, {landD, height * s}, {0.0f, height * s}};
    emitQuadWithCrossNormal(left0, left1, left2, left3, uvLeft[0], uvLeft[1], uvLeft[2], uvLeft[3],
                            emitNormals, normalLen);

    // 6. Right side trapezoidal face (CCW from +x)
    const float right0[3] = {xR, 0.0f, zFront};
    const float right1[3] = {xR, 0.0f, zBack};
    const float right2[3] = {xR, height, zBack};
    const float right3[3] = {xR, height, zLand};
    const float uvRight[4][2] = {{0.0f, 0.0f}, {depth * s, 0.0f}, {depth * s, height * s}, {(depth - (zLand - zBack)) * s, height * s}};
    emitQuadWithCrossNormal(right0, right1, right2, right3, uvRight[0], uvRight[1], uvRight[2], uvRight[3],
                            emitNormals, normalLen);

    glEnd();
}

void drawRoadArrow(float shaftWidth, float shaftLength, float headWidth, float headLength,
                   bool emitNormals, float normalLen) {
    const float hs = shaftWidth * 0.5f;
    const float hh = headWidth * 0.5f;
    const float totalLen = shaftLength + headLength;
    const float zTail = totalLen * 0.5f;
    const float zNeck = zTail - shaftLength;
    const float zTip = -totalLen * 0.5f;

    const float q0[3] = {-hs, 0.0f, zTail};
    const float q1[3] = {hs, 0.0f, zTail};
    const float q2[3] = {hs, 0.0f, zNeck};
    const float q3[3] = {-hs, 0.0f, zNeck};
    const Vec3 nShaft = computeFaceNormal(q0, q1, q3);

    const float t0[3] = {-hh, 0.0f, zNeck};
    const float t1[3] = {hh, 0.0f, zNeck};
    const float t2[3] = {0.0f, 0.0f, zTip};
    const Vec3 nHead = computeFaceNormal(t0, t1, t2);

    if (emitNormals) {
        glBegin(GL_LINES);
        const float cShaft[3] = {0.0f, 0.0f, 0.5f * (zTail + zNeck)};
        const float cHead[3] = {0.0f, 0.0f, (zNeck + zNeck + zTip) / 3.0f};
        emitNormalLine(cShaft, nShaft, normalLen);
        emitNormalLine(cHead, nHead, normalLen);
        glEnd();
        return;
    }

    glBegin(GL_QUADS);
    glNormal3f(nShaft.x, nShaft.y, nShaft.z);
    glVertex3fv(q0);
    glVertex3fv(q1);
    glVertex3fv(q2);
    glVertex3fv(q3);
    glEnd();

    glBegin(GL_TRIANGLES);
    glNormal3f(nHead.x, nHead.y, nHead.z);
    glVertex3fv(t0);
    glVertex3fv(t1);
    glVertex3fv(t2);
    glEnd();
}

void drawSurfaceOfRevolution(const ProfilePoint* profile, int count, int slices,
                             float texURepeat, float texVRepeat,
                             const float (*ringColors)[3],
                             bool emitNormals, float normalLen) {
    if (!profile || count < 2 || slices < 3) {
        return;
    }

    // 1. Cumulative profile arc length for distortion-free V texture coordinates.
    std::vector<float> arcV(static_cast<std::size_t>(count), 0.0f);
    for (int i = 1; i < count; ++i) {
        const float dr = profile[i].r - profile[i - 1].r;
        const float dy = profile[i].y - profile[i - 1].y;
        arcV[static_cast<std::size_t>(i)] = arcV[static_cast<std::size_t>(i - 1)] + std::hypot(dr, dy);
    }
    const float totalArc = (arcV.back() > 1e-6f) ? arcV.back() : 1.0f;

    // 2. Compute per-segment outward 2D profile normals (dr, dy) -> (dy, -dr) normalized.
    const int segCount = count - 1;
    std::vector<float> segNr(static_cast<std::size_t>(segCount), 0.0f);
    std::vector<float> segNy(static_cast<std::size_t>(segCount), 1.0f);
    for (int i = 0; i < segCount; ++i) {
        const float dr = profile[i + 1].r - profile[i].r;
        const float dy = profile[i + 1].y - profile[i].y;
        const float len = std::hypot(dr, dy);
        if (len > 1e-6f) {
            segNr[static_cast<std::size_t>(i)] = dy / len;
            segNy[static_cast<std::size_t>(i)] = -dr / len;
        }
    }

    // Helper: returns smooth vertex normal at vertex idx for segment segIdx, preserving sharp creases.
    auto profileVertexNormal = [&](int segIdx, int vertIdx, float& outNr, float& outNy) {
        float nr = segNr[static_cast<std::size_t>(segIdx)];
        float ny = segNy[static_cast<std::size_t>(segIdx)];
        const int neighborSeg = (vertIdx == segIdx) ? (segIdx - 1) : (segIdx + 1);
        if (neighborSeg >= 0 && neighborSeg < segCount) {
            const float onr = segNr[static_cast<std::size_t>(neighborSeg)];
            const float ony = segNy[static_cast<std::size_t>(neighborSeg)];
            const float dot = nr * onr + ny * ony;
            if (dot >= kCreaseCosThreshold) {
                const float sx = nr + onr;
                const float sy = ny + ony;
                const float sl = std::hypot(sx, sy);
                if (sl > 1e-6f) {
                    nr = sx / sl;
                    ny = sy / sl;
                }
            }
        }
        outNr = nr;
        outNy = ny;
    };

    if (emitNormals) {
        glBegin(GL_LINES);
    }

    for (int i = 0; i < segCount; ++i) {
        const ProfilePoint& a = profile[i];
        const ProfilePoint& b = profile[i + 1];
        const float dr = b.r - a.r;
        const float dy = b.y - a.y;
        if (std::hypot(dr, dy) < 1e-6f) {
            continue;
        }

        if (!emitNormals && ringColors) {
            glColor3f(ringColors[i][0], ringColors[i][1], ringColors[i][2]);
        }

        const float v0 = texVRepeat * (arcV[static_cast<std::size_t>(i)] / totalArc);
        const float v1 = texVRepeat * (arcV[static_cast<std::size_t>(i + 1)] / totalArc);

        const bool aIsPole = (a.r <= 1e-5f);
        const bool bIsPole = (b.r <= 1e-5f);
        if (aIsPole && bIsPole) {
            continue;
        }

        float nrA = 0.0f, nyA = 0.0f, nrB = 0.0f, nyB = 0.0f;
        profileVertexNormal(i, i, nrA, nyA);
        profileVertexNormal(i, i + 1, nrB, nyB);

        if (aIsPole) {
            // Bottom-pole fan (CCW outward when viewed from below)
            const float poleNy = (segNy[static_cast<std::size_t>(i)] <= 0.0f) ? -1.0f : 1.0f;
            if (!emitNormals) glBegin(GL_TRIANGLES);
            for (int j = 0; j < slices; ++j) {
                const float a0 = kTwoPi * static_cast<float>(j) / static_cast<float>(slices);
                const float a1 = kTwoPi * static_cast<float>(j + 1) / static_cast<float>(slices);
                const float u0 = texURepeat * static_cast<float>(j) / static_cast<float>(slices);
                const float u1 = texURepeat * static_cast<float>(j + 1) / static_cast<float>(slices);
                float p1[3], p2[3], n1[3], n2[3];
                applyRy(a1, b.r, b.y, p1);
                applyRy(a0, b.r, b.y, p2);
                applyRy(a1, nrB, nyB, n1);
                applyRy(a0, nrB, nyB, n2);
                if (emitNormals) {
                    const float pole[3] = {0.0f, a.y, 0.0f};
                    if (j == 0) emitNormalLine(pole, {0.0f, poleNy, 0.0f}, normalLen);
                    emitNormalLine(p2, {n2[0], n2[1], n2[2]}, normalLen);
                } else {
                    glNormal3f(0.0f, poleNy, 0.0f); glTexCoord2f(0.5f * (u0 + u1), v0); glVertex3f(0.0f, a.y, 0.0f);
                    glNormal3f(n1[0], n1[1], n1[2]); glTexCoord2f(u1, v1); glVertex3fv(p1);
                    glNormal3f(n2[0], n2[1], n2[2]); glTexCoord2f(u0, v1); glVertex3fv(p2);
                }
            }
            if (!emitNormals) glEnd();
        } else if (bIsPole) {
            // Top-pole cap fan (CCW outward when viewed from above)
            const float poleNy = (segNy[static_cast<std::size_t>(i)] >= 0.0f) ? 1.0f : -1.0f;
            if (!emitNormals) glBegin(GL_TRIANGLES);
            for (int j = 0; j < slices; ++j) {
                const float a0 = kTwoPi * static_cast<float>(j) / static_cast<float>(slices);
                const float a1 = kTwoPi * static_cast<float>(j + 1) / static_cast<float>(slices);
                const float u0 = texURepeat * static_cast<float>(j) / static_cast<float>(slices);
                const float u1 = texURepeat * static_cast<float>(j + 1) / static_cast<float>(slices);
                float pA[3], pB[3], nA[3], nB[3];
                applyRy(a0, a.r, a.y, pA);
                applyRy(a1, a.r, a.y, pB);
                applyRy(a0, nrA, nyA, nA);
                applyRy(a1, nrA, nyA, nB);
                if (emitNormals) {
                    const float pole[3] = {0.0f, b.y, 0.0f};
                    if (j == 0) emitNormalLine(pole, {0.0f, poleNy, 0.0f}, normalLen);
                    emitNormalLine(pA, {nA[0], nA[1], nA[2]}, normalLen);
                } else {
                    glNormal3f(0.0f, poleNy, 0.0f); glTexCoord2f(0.5f * (u0 + u1), v1); glVertex3f(0.0f, b.y, 0.0f);
                    glNormal3f(nA[0], nA[1], nA[2]); glTexCoord2f(u0, v0); glVertex3fv(pA);
                    glNormal3f(nB[0], nB[1], nB[2]); glTexCoord2f(u1, v0); glVertex3fv(pB);
                }
            }
            if (!emitNormals) glEnd();
        } else {
            // Closed side ring with seamless seam wrap (j = slices uses angle 2*pi == 0)
            if (!emitNormals) glBegin(GL_QUADS);
            for (int j = 0; j < slices; ++j) {
                const float a0 = kTwoPi * static_cast<float>(j) / static_cast<float>(slices);
                const float a1 = kTwoPi * static_cast<float>((j + 1) % slices) / static_cast<float>(slices);
                const float u0 = texURepeat * static_cast<float>(j) / static_cast<float>(slices);
                const float u1 = texURepeat * static_cast<float>(j + 1) / static_cast<float>(slices);
                float p00[3], p01[3], p11[3], p10[3];
                float nA0[3], nA1[3], nB0[3], nB1[3];
                applyRy(a0, a.r, a.y, p00);
                applyRy(a1, a.r, a.y, p01);
                applyRy(a1, b.r, b.y, p11);
                applyRy(a0, b.r, b.y, p10);
                applyRy(a0, nrA, nyA, nA0);
                applyRy(a1, nrA, nyA, nA1);
                applyRy(a0, nrB, nyB, nB0);
                applyRy(a1, nrB, nyB, nB1);

                if (emitNormals) {
                    emitNormalLine(p00, {nA0[0], nA0[1], nA0[2]}, normalLen);
                } else {
                    glNormal3f(nA0[0], nA0[1], nA0[2]); glTexCoord2f(u0, v0); glVertex3fv(p00);
                    glNormal3f(nA1[0], nA1[1], nA1[2]); glTexCoord2f(u1, v0); glVertex3fv(p01);
                    glNormal3f(nB1[0], nB1[1], nB1[2]); glTexCoord2f(u1, v1); glVertex3fv(p11);
                    glNormal3f(nB0[0], nB0[1], nB0[2]); glTexCoord2f(u0, v1); glVertex3fv(p10);
                }
            }
            if (!emitNormals) glEnd();
        }
    }

    if (emitNormals) {
        glEnd();
    }
}

void drawLatheWaterTank(float scale, bool emitNormals, float normalLen) {
    // Closed 10-point 2D profile (r, y) from bottom center to top center, 20 angular slices (>= 16).
    // Seamless wrap, sharp bottom/collar edges preserved, smooth dome/body transitions.
    // Vertex count: 20 bottom tris (60) + 7 * 20 side quads (560) + 20 top tris (60) = 680 submitted (960 tris-equiv).
    static constexpr ProfilePoint kProfile[10] = {
        {0.00f, 0.00f}, {0.62f, 0.00f}, {0.54f, 0.25f},
        {0.72f, 0.40f}, {0.74f, 1.45f}, {0.62f, 1.75f},
        {0.38f, 1.92f}, {0.20f, 2.02f}, {0.22f, 2.15f}, {0.00f, 2.18f},
    };
    static constexpr float kRingColors[9][3] = {
        {0.22f, 0.25f, 0.29f},  // 0->1 bottom cap (dark steel)
        {0.22f, 0.25f, 0.29f},  // 1->2 base skirt (dark steel)
        {0.92f, 0.48f, 0.14f},  // 2->3 lower accent band (orange)
        {0.14f, 0.45f, 0.72f},  // 3->4 cylindrical tank body (transit blue)
        {0.14f, 0.45f, 0.72f},  // 4->5 shoulder curve (transit blue)
        {0.14f, 0.45f, 0.72f},  // 5->6 upper dome (transit blue)
        {0.92f, 0.48f, 0.14f},  // 6->7 upper accent band (orange)
        {0.22f, 0.25f, 0.29f},  // 7->8 hatch collar (dark steel)
        {0.22f, 0.25f, 0.29f},  // 8->9 top hatch cap (dark steel)
    };
    constexpr int kSlices = 20;

    glPushMatrix();
    glScalef(scale, scale, scale);
    drawSurfaceOfRevolution(kProfile, 10, kSlices, 3.0f, 2.0f, kRingColors, emitNormals, normalLen);
    glPopMatrix();
}

void drawFountainSculptedCenter(bool emitNormals, float normalLen) {
    // Ground-level architectural Surface of Revolution for the East Arrival Plaza Fountain.
    // 13-point fluted stone profile from base y = 0.18 m to finial base y = 1.38 m; 24 angular slices (>= 16).
    // Seamless wrap with smooth curved normals along the baluster stem and flared catch bowl.
    static constexpr ProfilePoint kProfile[13] = {
        {0.00f, 0.18f},
        {0.52f, 0.18f},
        {0.48f, 0.30f},
        {0.34f, 0.40f},
        {0.24f, 0.52f},
        {0.28f, 0.68f},
        {0.21f, 0.84f},
        {0.38f, 0.96f},
        {0.66f, 1.08f},
        {0.70f, 1.16f},
        {0.58f, 1.17f},
        {0.16f, 1.24f},
        {0.00f, 1.38f},
    };
    static constexpr float kRingColors[12][3] = {
        {0.78f, 0.77f, 0.74f},  // base bottom cap
        {0.76f, 0.75f, 0.72f},  // plinth rise
        {0.82f, 0.81f, 0.78f},  // lower molding
        {0.84f, 0.83f, 0.80f},  // concave waist
        {0.86f, 0.85f, 0.82f},  // stem bulge start
        {0.82f, 0.81f, 0.78f},  // stem neck
        {0.84f, 0.83f, 0.80f},  // bowl underside curve
        {0.88f, 0.87f, 0.84f},  // bowl flare
        {0.14f, 0.45f, 0.72f},  // transit blue rim band
        {0.86f, 0.86f, 0.84f},  // top bowl coping lip
        {0.56f, 0.72f, 0.80f},  // wet inner bowl slope
        {0.22f, 0.25f, 0.29f},  // dark finial collar
    };
    constexpr int kSlices = 24;

    drawSurfaceOfRevolution(kProfile, 13, kSlices, 4.0f, 2.0f, kRingColors, emitNormals, normalLen);
}

void drawSmoothIcoSphere(float radius) {
    constexpr float kA = 0.5257311121191336060f;
    constexpr float kB = 0.8506508083520399322f;
    static constexpr float kVerts[12][3] = {
        {-kA,  kB,  0.0f}, { kA,  kB,  0.0f}, {-kA, -kB,  0.0f}, { kA, -kB,  0.0f},
        { 0.0f, -kA,  kB}, { 0.0f,  kA,  kB}, { 0.0f, -kA, -kB}, { 0.0f,  kA, -kB},
        { kB,  0.0f, -kA}, { kB,  0.0f,  kA}, {-kB,  0.0f, -kA}, {-kB,  0.0f,  kA},
    };
    static constexpr int kFaces[20][3] = {
        {0, 11, 5}, {0, 5, 1},  {0, 1, 7},   {0, 7, 10}, {0, 10, 11},
        {1, 5, 9},  {5, 11, 4}, {11, 10, 2}, {10, 7, 6}, {7, 1, 8},
        {3, 9, 4},  {3, 4, 2},  {3, 2, 6},   {3, 6, 8},  {3, 8, 9},
        {4, 9, 5},  {2, 4, 11}, {6, 2, 10},  {8, 6, 7},  {9, 8, 1},
    };
    glBegin(GL_TRIANGLES);
    for (const auto& f : kFaces) {
        for (int c = 0; c < 3; ++c) {
            const float* n = kVerts[f[c]];
            glNormal3fv(n);
            glVertex3f(radius * n[0], radius * n[1], radius * n[2]);
        }
    }
    glEnd();
}

void drawSmoothLowPolySphere(float radius) {
    constexpr float kY = 1.0f / 3.0f;
    constexpr float kR = 0.9428090415820634f;       // sqrt(8) / 3
    constexpr float kHalfR = 0.4714045207910317f;   // kR * cos(60 deg)
    constexpr float kSin60R = 0.8164965809277260f;  // kR * sin(60 deg)

    static constexpr float kVerts[8][3] = {
        {   0.0f,  1.0f,      0.0f},
        {     kR,    kY,      0.0f},
        {-kHalfR,    kY, -kSin60R},
        {-kHalfR,    kY,  kSin60R},
        { kHalfR,   -kY, -kSin60R},
        {    -kR,   -kY,      0.0f},
        { kHalfR,   -kY,  kSin60R},
        {   0.0f, -1.0f,      0.0f},
    };
    static constexpr int kFaces[12][3] = {
        {0, 1, 2}, {0, 2, 3}, {0, 3, 1},
        {1, 4, 2}, {4, 5, 2}, {2, 5, 3},
        {5, 6, 3}, {3, 6, 1}, {6, 4, 1},
        {7, 5, 4}, {7, 6, 5}, {7, 4, 6},
    };
    glBegin(GL_TRIANGLES);
    for (const auto& f : kFaces) {
        for (int c = 0; c < 3; ++c) {
            const float* n = kVerts[f[c]];
            glNormal3fv(n);
            glVertex3f(radius * n[0], radius * n[1], radius * n[2]);
        }
    }
    glEnd();
}

// ---------------------------------------------------------------------------
// Bicubic Bezier Surface Patch & C1-Continuous Dual-Patch Welcome Canopy
// ---------------------------------------------------------------------------

glm::vec3 evalBicubicBezier(const BezierPatchControlNet& net, float u, float v) {
    u = std::clamp(u, 0.0f, 1.0f);
    v = std::clamp(v, 0.0f, 1.0f);
    glm::vec3 p{0.0f, 0.0f, 0.0f};
    for (int i = 0; i < 4; ++i) {
        const float bu = bernstein3(i, u);
        for (int j = 0; j < 4; ++j) {
            p += (bu * bernstein3(j, v)) * net[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)];
        }
    }
    return p;
}

glm::vec3 evalBicubicBezierDu(const BezierPatchControlNet& net, float u, float v) {
    u = std::clamp(u, 0.0f, 1.0f);
    v = std::clamp(v, 0.0f, 1.0f);
    glm::vec3 du{0.0f, 0.0f, 0.0f};
    for (int i = 0; i < 4; ++i) {
        const float dbu = bernstein3Deriv(i, u);
        for (int j = 0; j < 4; ++j) {
            du += (dbu * bernstein3(j, v)) * net[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)];
        }
    }
    return du;
}

glm::vec3 evalBicubicBezierDv(const BezierPatchControlNet& net, float u, float v) {
    u = std::clamp(u, 0.0f, 1.0f);
    v = std::clamp(v, 0.0f, 1.0f);
    glm::vec3 dv{0.0f, 0.0f, 0.0f};
    for (int i = 0; i < 4; ++i) {
        const float bu = bernstein3(i, u);
        for (int j = 0; j < 4; ++j) {
            dv += (bu * bernstein3Deriv(j, v)) * net[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)];
        }
    }
    return dv;
}

glm::vec3 evalBicubicBezierNormal(const BezierPatchControlNet& net, float u, float v) {
    // u runs left-to-right (+X), v runs rear-to-front (+Z).
    // Sv x Su points upward (+Y) on the canopy top surface.
    const glm::vec3 su = evalBicubicBezierDu(net, u, v);
    const glm::vec3 sv = evalBicubicBezierDv(net, u, v);
    const Vec3 n = normalizeVec(cross({sv.x, sv.y, sv.z}, {su.x, su.y, su.z}));
    return {n.x, n.y, n.z};
}

std::array<BezierPatchControlNet, 2> getWelcomeCanopyPatches() {
    // Non-planar gull-wing wave canopy centered on origin in local space.
    // Patch A (left wing):  x in [-5.40, 0.00], z in [-2.35, +2.35]
    // Patch B (right wing): x in [ 0.00, +5.40], z in [-2.35, +2.35]
    // Shared edge at x = 0.00 (Patch A u = 1 meets Patch B u = 0).
    // Exact C1 continuity enforced analytically:
    //   B[0][j] = A[3][j]
    //   B[1][j] = 2 * A[3][j] - A[2][j]
    // Note: i=2 and i=3 have a deliberate graceful arch slope (non-zero dy) AND
    // curvature in v (z) so both wings form a sculpted sweeping architectural vault.
    BezierPatchControlNet a{{
        // i = 0 (outer left pier edge, x = -5.40)
        {{{-5.40f, -0.35f, -2.35f}, {-5.40f, 0.12f, -0.78f}, {-5.40f, 0.18f, 0.78f}, {-5.40f, -0.25f, 2.35f}}},
        // i = 1 (mid-left rising wing, x = -3.60)
        {{{-3.60f,  0.48f, -2.35f}, {-3.60f, 1.05f, -0.78f}, {-3.60f, 1.12f, 0.78f}, {-3.60f,  0.56f, 2.35f}}},
        // i = 2 (approaching central crest, x = -1.80)
        {{{-1.80f,  0.34f, -2.35f}, {-1.80f, 0.78f, -0.78f}, {-1.80f, 0.84f, 0.78f}, {-1.80f,  0.42f, 2.35f}}},
        // i = 3 (shared seam edge, x = 0.00)
        {{{ 0.00f,  0.52f, -2.35f}, { 0.00f, 0.94f, -0.78f}, { 0.00f, 1.00f, 0.78f}, { 0.00f,  0.60f, 2.35f}}},
    }};

    BezierPatchControlNet b{};
    for (std::size_t j = 0; j < 4; ++j) {
        // C0 positional match along shared edge: B[0][j] = A[3][j]
        b[0][j] = a[3][j];
        // C1 derivative match along shared edge: B[1][j] - B[0][j] = A[3][j] - A[2][j]
        b[1][j] = 2.0f * a[3][j] - a[2][j];
    }
    // Outer right wing sweeps smoothly upward and then curves gracefully back down onto right piers.
    b[2] = {{{3.60f,  0.96f, -2.35f}, {3.60f, 1.48f, -0.78f}, {3.60f, 1.54f, 0.78f}, {3.60f,  1.04f, 2.35f}}};
    b[3] = {{{5.40f, -0.20f, -2.35f}, {5.40f, 0.28f, -0.78f}, {5.40f, 0.34f, 0.78f}, {5.40f, -0.10f, 2.35f}}};

    return {{a, b}};
}

std::array<SurfaceC1Sample, 11> verifyWelcomeCanopyC1(float tolerance) {
    const auto patches = getWelcomeCanopyPatches();
    const auto& a = patches[0];
    const auto& b = patches[1];
    std::array<SurfaceC1Sample, 11> results{};
    for (std::size_t k = 0; k < 11; ++k) {
        const float v = static_cast<float>(k) / 10.0f;
        const glm::vec3 pa = evalBicubicBezier(a, 1.0f, v);
        const glm::vec3 pb = evalBicubicBezier(b, 0.0f, v);
        const glm::vec3 sua = evalBicubicBezierDu(a, 1.0f, v);
        const glm::vec3 subVec = evalBicubicBezierDu(b, 0.0f, v);
        const glm::vec3 sva = evalBicubicBezierDv(a, 1.0f, v);
        const glm::vec3 svb = evalBicubicBezierDv(b, 0.0f, v);
        const glm::vec3 na = evalBicubicBezierNormal(a, 1.0f, v);
        const glm::vec3 nb = evalBicubicBezierNormal(b, 0.0f, v);

        SurfaceC1Sample s;
        s.v = v;
        s.posDiff = glm::length(pa - pb);
        s.suDiff = glm::length(sua - subVec);
        s.svDiff = glm::length(sva - svb);
        s.normalDot = glm::dot(na, nb);
        s.passed = (s.posDiff <= tolerance) && (s.suDiff <= tolerance) &&
                   (s.svDiff <= tolerance) && (s.normalDot >= 1.0f - tolerance);
        results[k] = s;
    }
    return results;
}

void drawBicubicBezierPatch(const BezierPatchControlNet& net, int uSegs, int vSegs,
                            float thickness, bool skipMinU, bool skipMaxU,
                            bool emitNormals, float normalLen) {
    const int nu = std::max(1, uSegs);
    const int nv = std::max(1, vSegs);
    const float halfT = 0.5f * thickness;
    const int stride = nv + 1;

    std::vector<glm::vec3> topPos(static_cast<std::size_t>((nu + 1) * stride));
    std::vector<glm::vec3> botPos(static_cast<std::size_t>((nu + 1) * stride));
    std::vector<glm::vec3> surfN(static_cast<std::size_t>((nu + 1) * stride));

    for (int i = 0; i <= nu; ++i) {
        const float u = static_cast<float>(i) / static_cast<float>(nu);
        for (int j = 0; j <= nv; ++j) {
            const float v = static_cast<float>(j) / static_cast<float>(nv);
            const std::size_t idx = static_cast<std::size_t>(i * stride + j);
            const glm::vec3 p = evalBicubicBezier(net, u, v);
            const glm::vec3 n = evalBicubicBezierNormal(net, u, v);
            surfN[idx] = n;
            topPos[idx] = p + halfT * n;
            botPos[idx] = p - halfT * n;
        }
    }

    if (emitNormals) {
        glBegin(GL_LINES);
        for (int i = 0; i <= nu; i += 2) {
            for (int j = 0; j <= nv; j += 2) {
                const std::size_t idx = static_cast<std::size_t>(i * stride + j);
                const glm::vec3& pt = topPos[idx];
                const glm::vec3& pb = botPos[idx];
                const glm::vec3& n = surfN[idx];
                const float tp[3] = {pt.x, pt.y, pt.z};
                const float bp[3] = {pb.x, pb.y, pb.z};
                emitNormalLine(tp, {n.x, n.y, n.z}, normalLen);
                emitNormalLine(bp, {-n.x, -n.y, -n.z}, normalLen * 0.65f);
            }
        }
        glEnd();
        return;
    }

    glBegin(GL_QUADS);
    // 1. Top surface (CCW looking down from +Y: (i,j) -> (i,j+1) -> (i+1,j+1) -> (i+1,j))
    for (int i = 0; i < nu; ++i) {
        const float u0 = static_cast<float>(i) / static_cast<float>(nu);
        const float u1 = static_cast<float>(i + 1) / static_cast<float>(nu);
        for (int j = 0; j < nv; ++j) {
            const float v0 = static_cast<float>(j) / static_cast<float>(nv);
            const float v1 = static_cast<float>(j + 1) / static_cast<float>(nv);
            const std::size_t i00 = static_cast<std::size_t>(i * stride + j);
            const std::size_t i01 = static_cast<std::size_t>(i * stride + (j + 1));
            const std::size_t i11 = static_cast<std::size_t>((i + 1) * stride + (j + 1));
            const std::size_t i10 = static_cast<std::size_t>((i + 1) * stride + j);

            glNormal3f(surfN[i00].x, surfN[i00].y, surfN[i00].z);
            glTexCoord2f(u0 * 2.0f, v0 * 1.5f);
            glVertex3f(topPos[i00].x, topPos[i00].y, topPos[i00].z);

            glNormal3f(surfN[i01].x, surfN[i01].y, surfN[i01].z);
            glTexCoord2f(u0 * 2.0f, v1 * 1.5f);
            glVertex3f(topPos[i01].x, topPos[i01].y, topPos[i01].z);

            glNormal3f(surfN[i11].x, surfN[i11].y, surfN[i11].z);
            glTexCoord2f(u1 * 2.0f, v1 * 1.5f);
            glVertex3f(topPos[i11].x, topPos[i11].y, topPos[i11].z);

            glNormal3f(surfN[i10].x, surfN[i10].y, surfN[i10].z);
            glTexCoord2f(u1 * 2.0f, v0 * 1.5f);
            glVertex3f(topPos[i10].x, topPos[i10].y, topPos[i10].z);
        }
    }

    // 2. Bottom surface (reversed winding, negated smooth vertex normals)
    for (int i = 0; i < nu; ++i) {
        const float u0 = static_cast<float>(i) / static_cast<float>(nu);
        const float u1 = static_cast<float>(i + 1) / static_cast<float>(nu);
        for (int j = 0; j < nv; ++j) {
            const float v0 = static_cast<float>(j) / static_cast<float>(nv);
            const float v1 = static_cast<float>(j + 1) / static_cast<float>(nv);
            const std::size_t i00 = static_cast<std::size_t>(i * stride + j);
            const std::size_t i01 = static_cast<std::size_t>(i * stride + (j + 1));
            const std::size_t i11 = static_cast<std::size_t>((i + 1) * stride + (j + 1));
            const std::size_t i10 = static_cast<std::size_t>((i + 1) * stride + j);

            glNormal3f(-surfN[i00].x, -surfN[i00].y, -surfN[i00].z);
            glTexCoord2f(u0 * 2.0f, v0 * 1.5f);
            glVertex3f(botPos[i00].x, botPos[i00].y, botPos[i00].z);

            glNormal3f(-surfN[i10].x, -surfN[i10].y, -surfN[i10].z);
            glTexCoord2f(u1 * 2.0f, v0 * 1.5f);
            glVertex3f(botPos[i10].x, botPos[i10].y, botPos[i10].z);

            glNormal3f(-surfN[i11].x, -surfN[i11].y, -surfN[i11].z);
            glTexCoord2f(u1 * 2.0f, v1 * 1.5f);
            glVertex3f(botPos[i11].x, botPos[i11].y, botPos[i11].z);

            glNormal3f(-surfN[i01].x, -surfN[i01].y, -surfN[i01].z);
            glTexCoord2f(u0 * 2.0f, v1 * 1.5f);
            glVertex3f(botPos[i01].x, botPos[i01].y, botPos[i01].z);
        }
    }

    // 3. Stitched outer fascia edges with crisp cross-product flat normals (no crack at shared seam!)
    auto emitEdgeQuad = [&](const glm::vec3& a, const glm::vec3& b, const glm::vec3& c, const glm::vec3& d,
                            float u0, float u1) {
        const float p0[3] = {a.x, a.y, a.z};
        const float p1[3] = {b.x, b.y, b.z};
        const float p2[3] = {c.x, c.y, c.z};
        const float p3[3] = {d.x, d.y, d.z};
        const float uv0[2] = {u0, 0.0f}, uv1[2] = {u1, 0.0f}, uv2[2] = {u1, 0.25f}, uv3[2] = {u0, 0.25f};
        emitQuadWithCrossNormal(p0, p1, p2, p3, uv0, uv1, uv2, uv3, false, 0.0f);
    };

    // Rear fascia (v = 0, facing -Z)
    for (int i = 0; i < nu; ++i) {
        const std::size_t k0 = static_cast<std::size_t>(i * stride);
        const std::size_t k1 = static_cast<std::size_t>((i + 1) * stride);
        emitEdgeQuad(botPos[k1], botPos[k0], topPos[k0], topPos[k1],
                     static_cast<float>(i) / static_cast<float>(nu),
                     static_cast<float>(i + 1) / static_cast<float>(nu));
    }
    // Front fascia (v = 1, facing +Z)
    for (int i = 0; i < nu; ++i) {
        const std::size_t k0 = static_cast<std::size_t>(i * stride + nv);
        const std::size_t k1 = static_cast<std::size_t>((i + 1) * stride + nv);
        emitEdgeQuad(botPos[k0], botPos[k1], topPos[k1], topPos[k0],
                     static_cast<float>(i) / static_cast<float>(nu),
                     static_cast<float>(i + 1) / static_cast<float>(nu));
    }
    // Left fascia (u = 0, facing -X)
    if (!skipMinU) {
        for (int j = 0; j < nv; ++j) {
            const std::size_t k0 = static_cast<std::size_t>(j);
            const std::size_t k1 = static_cast<std::size_t>(j + 1);
            emitEdgeQuad(botPos[k0], botPos[k1], topPos[k1], topPos[k0],
                         static_cast<float>(j) / static_cast<float>(nv),
                         static_cast<float>(j + 1) / static_cast<float>(nv));
        }
    }
    // Right fascia (u = 1, facing +X)
    if (!skipMaxU) {
        for (int j = 0; j < nv; ++j) {
            const std::size_t k0 = static_cast<std::size_t>(nu * stride + j);
            const std::size_t k1 = static_cast<std::size_t>(nu * stride + j + 1);
            emitEdgeQuad(botPos[k1], botPos[k0], topPos[k0], topPos[k1],
                         static_cast<float>(j) / static_cast<float>(nv),
                         static_cast<float>(j + 1) / static_cast<float>(nv));
        }
    }
    glEnd();
}

void drawDualC1BezierCanopy(float thickness, bool emitNormals, float normalLen) {
    constexpr int kUSegs = 16;  // >= 10 required
    constexpr int kVSegs = 12;  // >= 10 required
    const auto patches = getWelcomeCanopyPatches();
    drawBicubicBezierPatch(patches[0], kUSegs, kVSegs, thickness, false, true, emitNormals, normalLen);
    drawBicubicBezierPatch(patches[1], kUSegs, kVSegs, thickness, true, false, emitNormals, normalLen);
}

}  // namespace team18
