#include "Drawing.h"
#include <citylab/CityLab.h>

#include <cmath>

namespace team03::drawing {

namespace {

constexpr float Pi = 3.14159265358979323846f;

struct BoxQuad {
    BoxFace face;
    Vec3 normal;
    Vec3 corners[4];
};

constexpr float H = 0.5f;
constexpr BoxQuad UnitBoxQuads[] = {
    {BoxFront,  { 0,  0,  1}, {{-H, -H,  H}, { H, -H,  H}, { H,  H,  H}, {-H,  H,  H}}},
    {BoxBack,   { 0,  0, -1}, {{ H, -H, -H}, {-H, -H, -H}, {-H,  H, -H}, { H,  H, -H}}},
    {BoxRight,  { 1,  0,  0}, {{ H, -H,  H}, { H, -H, -H}, { H,  H, -H}, { H,  H,  H}}},
    {BoxLeft,   {-1,  0,  0}, {{-H, -H, -H}, {-H, -H,  H}, {-H,  H,  H}, {-H,  H, -H}}},
    {BoxTop,    { 0,  1,  0}, {{-H,  H,  H}, { H,  H,  H}, { H,  H, -H}, {-H,  H, -H}}},
    {BoxBottom, { 0, -1,  0}, {{-H, -H, -H}, { H, -H, -H}, { H, -H,  H}, {-H, -H,  H}}},
};

struct BoxBounds {
    float lower[3];
    float upper[3];
};

BoxBounds boundsOf(const Transform& transform) {
    const auto& p = transform.position;
    const auto& s = transform.scale;
    return {{p.x - s.x * H, p.y - s.y * H, p.z - s.z * H},
            {p.x + s.x * H, p.y + s.y * H, p.z + s.z * H}};
}

void sphereVertex(float radius, int slice, int slices, int stack, int stacks) {
    const float azimuth = 2.0f * Pi * (static_cast<float>(slice) / slices);
    const float latitude = Pi * (static_cast<float>(stack) / stacks - 0.5f);
    const float ring = std::cos(latitude);
    const float x = ring * std::cos(azimuth);
    const float y = std::sin(latitude);
    const float z = -ring * std::sin(azimuth);
    glNormal3f(x, y, z);
    glVertex3f(radius * x, radius * y, radius * z);
}

}  // namespace

void setColor(const Color& color) {
    glColor3f(color.r, color.g, color.b);
}

void applyTransform(const Transform& transform) {
    glTranslatef(transform.position.x, transform.position.y, transform.position.z);

    glRotatef(transform.rotationAngle, transform.rotationAxis.x, transform.rotationAxis.y, transform.rotationAxis.z);

    glScalef(transform.scale.x, transform.scale.y, transform.scale.z);
}

void drawBox(const Transform& transform, const Color& color, unsigned coveredFaces) {
    glPushMatrix();

    setColor(color);
    applyTransform(transform);

    if (coveredFaces == 0) {
        citylab::shapes::box(1.0f, 1.0f, 1.0f);
    } else {
        glBegin(GL_QUADS);
        for (const auto& quad : UnitBoxQuads) {
            if ((coveredFaces & quad.face) == 0) {
                glNormal3f(quad.normal.x, quad.normal.y, quad.normal.z);
                for (const auto& point : quad.corners) {
                    glVertex3f(point.x, point.y, point.z);
                }
            }
        }
        glEnd();
    }

    glPopMatrix();
}

unsigned boxFacesCoveredBy(const Transform& box, const Transform& neighbor) {
    if (box.rotationAngle != 0.0f || neighbor.rotationAngle != 0.0f) {
        return 0;
    }

    // Allow rounding when reconstructing the edges of blocks that share a joint.
    constexpr float EdgeTolerance = 0.00001f;
    constexpr BoxFace LowerFaces[] = {BoxLeft, BoxBottom, BoxBack};
    constexpr BoxFace UpperFaces[] = {BoxRight, BoxTop, BoxFront};

    const BoxBounds own = boundsOf(box);
    const BoxBounds other = boundsOf(neighbor);
    unsigned covered = 0;
    for (int axis = 0; axis < 3; ++axis) {
        const int u = (axis + 1) % 3;
        const int v = (axis + 2) % 3;
        if (other.lower[u] > own.lower[u] + EdgeTolerance || other.upper[u] < own.upper[u] - EdgeTolerance ||
            other.lower[v] > own.lower[v] + EdgeTolerance || other.upper[v] < own.upper[v] - EdgeTolerance) {
            continue;
        }

        // A coplanar exterior face is still visible. The neighbor must extend outward.
        if (other.lower[axis] < own.lower[axis] - EdgeTolerance &&
            other.upper[axis] >= own.lower[axis] - EdgeTolerance) {
            covered |= LowerFaces[axis];
        }
        if (other.upper[axis] > own.upper[axis] + EdgeTolerance &&
            other.lower[axis] <= own.upper[axis] + EdgeTolerance) {
            covered |= UpperFaces[axis];
        }
    }
    return covered;
}

void drawSphere(float radius, int slices, int stacks) {
    // Keep the latitude rings and use one triangle per sector at each pole.
    glBegin(GL_TRIANGLE_FAN);
    glNormal3f(0.0f, -1.0f, 0.0f);
    glVertex3f(0.0f, -radius, 0.0f);
    for (int slice = slices; slice >= 0; --slice) {
        sphereVertex(radius, slice, slices, 1, stacks);
    }
    glEnd();

    for (int stack = 1; stack < stacks - 1; ++stack) {
        glBegin(GL_QUAD_STRIP);
        for (int slice = 0; slice <= slices; ++slice) {
            sphereVertex(radius, slice, slices, stack + 1, stacks);
            sphereVertex(radius, slice, slices, stack, stacks);
        }
        glEnd();
    }

    glBegin(GL_TRIANGLE_FAN);
    glNormal3f(0.0f, 1.0f, 0.0f);
    glVertex3f(0.0f, radius, 0.0f);
    for (int slice = 0; slice <= slices; ++slice) {
        sphereVertex(radius, slice, slices, stacks - 1, stacks);
    }
    glEnd();
}

}  // namespace team03::drawing
