#include "Common.h"

namespace team11 {

using namespace citylab;

void applyPose(const Pose& pose) {
    glTranslatef(pose.position.x, pose.position.y, pose.position.z);  // T(position)
    glRotatef(pose.yawDegrees, 0.0f, 1.0f, 0.0f);                     // Ry(yaw)
}

glm::mat4 poseMatrix(const Pose& pose) {
    const glm::mat4 translate = glm::translate(glm::mat4(1.0f), pose.position);
    return glm::rotate(translate, toRadians(pose.yawDegrees), glm::vec3(0.0f, 1.0f, 0.0f));
}

void scaledBox(float cx, float cy, float cz, float w, float h, float d) {
    // Same T * S * unit-cube box as before, emitted directly in one batch so
    // every box avoids a push/translate/scale/pop round trip through the
    // matrix stack while keeping identical vertices, order, normals and UVs.
    const float x = cx - 0.5f * w, X = cx + 0.5f * w;
    const float y = cy - 0.5f * h, Y = cy + 0.5f * h;
    const float z = cz - 0.5f * d, Z = cz + 0.5f * d;
    auto face = [](float nx, float ny, float nz, float ax, float ay, float az, float bx, float by, float bz,
                   float cx2, float cy2, float cz2, float dx, float dy, float dz) {
        glNormal3f(nx, ny, nz);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(ax, ay, az);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(bx, by, bz);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(cx2, cy2, cz2);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(dx, dy, dz);
    };
    glBegin(GL_QUADS);
    face(0.0f, 0.0f, 1.0f, x, y, Z, X, y, Z, X, Y, Z, x, Y, Z);    // +z
    face(0.0f, 0.0f, -1.0f, X, y, z, x, y, z, x, Y, z, X, Y, z);   // -z
    face(1.0f, 0.0f, 0.0f, X, y, Z, X, y, z, X, Y, z, X, Y, Z);    // +x
    face(-1.0f, 0.0f, 0.0f, x, y, z, x, y, Z, x, Y, Z, x, Y, z);   // -x
    face(0.0f, 1.0f, 0.0f, x, Y, Z, X, Y, Z, X, Y, z, x, Y, z);    // +y
    face(0.0f, -1.0f, 0.0f, x, y, z, X, y, z, X, y, Z, x, y, Z);   // -y
    glEnd();
}

void scaledBoxOnBase(float cx, float baseY, float cz, float w, float h, float d) {
    scaledBox(cx, baseY + 0.5f * h, cz, w, h, d);
}

void addColliderBox(Context& ctx, const glm::mat4& frame, const glm::vec3& low, const glm::vec3& high) {
    glm::vec3 lo(1.0e9f), hi(-1.0e9f);
    for (int corner = 0; corner < 8; ++corner) {
        const glm::vec3 local((corner & 1) ? high.x : low.x, (corner & 2) ? high.y : low.y,
                              (corner & 4) ? high.z : low.z);
        const glm::vec3 inPlot = glm::vec3(frame * glm::vec4(local, 1.0f));
        lo = glm::min(lo, inPlot);
        hi = glm::max(hi, inPlot);
    }
    ctx.addCollider(lo, hi);
}

void addPlotCollider(Context& ctx, float x0, float y0, float z0, float x1, float y1, float z1) {
    ctx.addCollider({x0, y0, z0}, {x1, y1, z1});
}

}  // namespace team11
