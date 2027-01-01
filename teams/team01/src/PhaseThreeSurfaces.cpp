#include "PhaseThree.h"

namespace team01::night {
namespace {

using mesh::box;
using mesh::Color;
using mesh::pi;

struct Vertex {
    glm::vec3 point;
    glm::vec3 normal;
    glm::vec2 uv;
};

constexpr std::array<glm::vec2, profileCount> profile{{
    {.35f, 0.f}, {.35f,.12f}, {.26f,.23f}, {.18f,.43f},
    {.138f,1.18f}, {.17f,1.64f}, {.26f,1.73f}, {.25f,1.88f},
}};

// Columns span the two edges of the walk. The middle row is shared,
// and row 4 = 2*row 3 - row 2 componentwise for a C1 seam.
constexpr float heights[7][4] = {
    {4.95f,4.12f,3.98f,5.08f}, {4.68f,3.88f,3.76f,4.90f},
    {4.37f,3.70f,3.74f,4.67f}, {4.28f,3.59f,3.83f,4.52f},
    {4.19f,3.48f,3.92f,4.37f}, {4.52f,3.78f,4.05f,4.62f},
    {5.12f,4.16f,4.38f,5.37f},
};
constexpr int profileRings = (profileCount - 1) * revolutionSubdivisions;
constexpr float shell = .105f;

void submit(const Vertex& v) {
    glNormal3fv(&v.normal.x);
    glTexCoord2fv(&v.uv.x);
    glVertex3fv(&v.point.x);
}

std::array<float, 4> bernstein(float t) {
    const float s = 1.f - t;
    return {s*s*s,3.f*t*s*s,3.f*t*t*s,t*t*t};
}

std::array<float, 4> derivative(float t) {
    const float s = 1.f - t;
    return {-3.f*s*s,3.f*s*s-6.f*t*s,6.f*t*s-3.f*t*t,3.f*t*t};
}

Vertex patch(int part, float u, float v) {
    const auto bu = bernstein(u), bv = bernstein(v);
    const auto du = derivative(u), dv = derivative(v);
    const float patchWidth = 2.f * canopyHalfWidth;
    float height = 0, slopeU = 0, slopeV = 0;
    for (unsigned j = 0; j < 4; ++j) {
        for (unsigned i = 0; i < 4; ++i) {
            const float p = heights[3 * part + j][i];
            height += bu[i] * bv[j] * p;
            slopeU += du[i] * bv[j] * p;
            slopeV += bu[i] * dv[j] * p;
        }
    }
    const auto n = glm::normalize(glm::cross(glm::vec3(0,slopeV,canopyHalfDepth),
                                              glm::vec3(patchWidth,slopeU,0)));
    return {{-canopyHalfWidth + u * patchWidth,height,
             (v + part - 1.f) * canopyHalfDepth}, n, {u, (part + v) * .5f}};
}

glm::vec2 profileTangent(int index) {
    if (index == 0) return profile[1] - profile[0];
    if (index == profileCount - 1) return profile[index] - profile[index - 1];

    // Harmonic mean of monotone one-sided differences. A sign change gets a
    // horizontal or vertical tangent, so the profile cannot overshoot either ordinate.
    const auto before = profile[index] - profile[index-1], after = profile[index+1] - profile[index];
    const auto slope = [](float a, float b) { return a*b > 0 ? 2*a*b/(a+b) : 0.f; };
    return {slope(before.x, after.x), slope(before.y, after.y)};
}

Vertex revolution(int ring, int slice) {
    const float t = static_cast<float>(ring) / revolutionSubdivisions;
    const int i = std::min(static_cast<int>(t), profileCount-2);
    const float v = t - i, vv = v*v, vvv = vv*v;
    const auto m0 = profileTangent(i), m1 = profileTangent(i+1);
    const auto p0 = profile[i], p1 = profile[i+1];
    const auto p = (2*vvv-3*vv+1)*p0 + (vvv-2*vv+v)*m0 +
                   (-2*vvv+3*vv)*p1 + (vvv-vv)*m1;
    const auto tangent = (6*vv-6*v)*p0 + (3*vv-4*v+1)*m0 +
                         (-6*vv+6*v)*p1 + (3*vv-2*v)*m1;
    const float angle = 2*pi*static_cast<float>(slice % revolutionSlices)/revolutionSlices;
    const float x = std::sin(angle), z = std::cos(angle);
    const auto n = glm::normalize(glm::vec3(tangent.y*x, -tangent.x, tangent.y*z));
    return {{p.x*x,p.y,p.x*z}, n, {3.f*slice/revolutionSlices, p.y/.85f}};
}

void flatTriangle(Vertex a, Vertex b, Vertex c) {
    const auto n = mesh::faceNormal(a.point,b.point,c.point);
    a.normal = b.normal = c.normal = n;
    submit(a);
    submit(b);
    submit(c);
}

void face(glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d) {
    const auto n = glm::normalize(glm::cross(b-a,c-a));
    glNormal3fv(&n.x);
    for (const auto& p : {a,b,c,d}) glVertex3fv(&p.x);
}

void turnLantern(const glm::vec3& place, GLuint texture, bool flat) {
    glPushMatrix();
    glTranslatef(place.x, place.y, place.z);
    setMaterial(bronzeMetal);
    if (texture) {
        glBindTexture(GL_TEXTURE_2D, texture);
        glEnable(GL_TEXTURE_2D);
    }
    std::array<Vertex,(profileRings+1)*(revolutionSlices+1)> vertices{};
    const auto at = [&](int row, int x) -> Vertex& { return vertices[row * (revolutionSlices+1)+x]; };
    for (int ring = 0; ring <= profileRings; ++ring)
        for (int angle = 0; angle <= revolutionSlices; ++angle)
            at(ring, angle) = revolution(ring, angle);

    for (int ring = 0; ring < profileRings; ++ring) {
        if (flat) {
            glBegin(GL_TRIANGLES);
            for (int angle = 0; angle < revolutionSlices; ++angle) {
                const auto& a = at(ring,angle); const auto& b = at(ring,angle+1);
                const auto& c = at(ring+1,angle+1); const auto& d = at(ring+1,angle);
                flatTriangle(a,b,c);
                flatTriangle(a,c,d);
            }
            glEnd();
        } else {
            glBegin(GL_TRIANGLE_STRIP);
            for (int angle = 0; angle <= revolutionSlices; ++angle) {
                submit(at(ring+1,angle));
                submit(at(ring,angle));
            }
            glEnd();
        }
    }
    glDisable(GL_TEXTURE_2D);
    glPushMatrix();
    glTranslatef(0,profile.back().y,0);
    citylab::shapes::disk(profile.back().x,revolutionSlices);
    glPopMatrix();
    mesh::box(0,.082f,0,.70f,.16f,.70f);
    glPopMatrix();
}

void canopy(const glm::vec3& place, GLuint texture, bool flat) {
    glPushMatrix();
    glTranslatef(place.x, place.y, place.z);
    setMaterial(bronzeMetal);
    if (texture) {
        glBindTexture(GL_TEXTURE_2D, texture);
        glEnable(GL_TEXTURE_2D);
    }
    for (int part = 0; part < 2; ++part) {
        std::array<Vertex,(patchGrid+1)*(patchGrid+1)> vertices{};
        const auto at = [&](int col, int row) -> Vertex& { return vertices[row * (patchGrid+1)+col]; };
        for (int row = 0; row <= patchGrid; ++row)
            for (int col = 0; col <= patchGrid; ++col)
                at(col,row) = patch(part, float(col)/patchGrid, float(row)/patchGrid);

        if (flat) {
            glBegin(GL_TRIANGLES);
            for (int row = 0; row < patchGrid; ++row) {
                for (int col = 0; col < patchGrid; ++col) {
                    const auto a = at(col,row), b = at(col,row+1);
                    const auto c = at(col+1,row+1), d = at(col+1,row);
                    flatTriangle(a,b,c);
                    flatTriangle(a,c,d);
                }
            }
            glEnd();
        } else {
            for (int col = 0; col < patchGrid; ++col) {
                glBegin(GL_TRIANGLE_STRIP);
                for (int row = 0; row <= patchGrid; ++row) {
                    submit(at(col+1,row));
                    submit(at(col,row));
                }
                glEnd();
            }
        }

        // Reverse the normals and winding on the visitor-facing underside.
        for (auto& vertex : vertices) {
            vertex.point.y -= shell;
            vertex.normal = -vertex.normal;
        }
        if (flat) {
            glBegin(GL_TRIANGLES);
            for (int row = 0; row < patchGrid; ++row) {
                for (int col = 0; col < patchGrid; ++col) {
                    const auto a = at(col,row), b = at(col+1,row);
                    const auto c = at(col+1,row+1), d = at(col,row+1);
                    flatTriangle(a,b,c);
                    flatTriangle(a,c,d);
                }
            }
            glEnd();
        } else {
            for (int row = 0; row < patchGrid; ++row) {
                glBegin(GL_TRIANGLE_STRIP);
                for (int col = 0; col <= patchGrid; ++col) {
                    submit(at(col,row+1));
                    submit(at(col,row));
                }
                glEnd();
            }
        }
    }
    glDisable(GL_TEXTURE_2D);
    setMaterial(enamel);
    const glm::vec3 down{0,-shell,0};
    glBegin(GL_QUADS);
    for (int part = 0; part < 2; ++part) {
        for (int i = 0; i < patchGrid; ++i) {
            const float a = float(i)/patchGrid, b = float(i+1)/patchGrid;
            auto left = patch(part,0,a).point, leftNext = patch(part,0,b).point;
            auto right = patch(part,1,a).point, rightNext = patch(part,1,b).point;
            face(left,left+down,leftNext+down,leftNext);
            face(rightNext,rightNext+down,right+down,right);
            const float v = part == 0 ? 0.f : 1.f;
            const auto front = patch(part,a,v).point, frontNext = patch(part,b,v).point;
            if (part == 0) face(frontNext,frontNext+down,front+down,front);
            else face(front,front+down,frontNext+down,frontNext);
        }
    }
    glEnd();

    for (float side : {-1.f,1.f}) {
        for (float z : {-2.6f,2.6f}) {
            setMaterial(stone);
            box(side*2.83f,.11f,z,.48f,.22f,.48f);
            setMaterial(enamel);
            const float y = patch(z < 0 ? 0 : 1, side < 0 ? .044f : .956f,
                                  z < 0 ? .2f : .8f).point.y - .04f;
            box(side*2.83f,(y+.18f)*.5f,z,.16f,y-.18f,.19f);
            setMaterial(bronzeMetal);
            box(side*2.83f,.48f,z,.19f,.17f,.22f);
        }
    }
    glPopMatrix();
}

glm::vec3 specimenOrigin(const PlotLayout& p) {
    return {-11.25f, .04f, p.halfDepth - 15.05f};
}

void materialSpecimen(const PlotLayout& p, GLuint texture) {
    const auto base = specimenOrigin(p);
    glPushMatrix();
    glTranslatef(base.x,base.y,base.z);
    setMaterial(stone);
    box(0,.20f,0,3.05f,.40f,.69f);
    setMaterial(walnut);
    if (texture) {
        glBindTexture(GL_TEXTURE_2D, texture);
        glEnable(GL_TEXTURE_2D);
    }
    glPushMatrix();
    glTranslatef(0,.57f,0);
    citylab::shapes::box(3.00f,.35f,.66f,1.25f);
    glPopMatrix();
    glDisable(GL_TEXTURE_2D);
    for (float dx : {-1.f,0.f,1.f}) {
        setMaterial(dx < 0 ? stone : dx == 0 ? walnut : bronzeMetal);
        glPushMatrix();
        glTranslatef(dx,1.12f,0);
        citylab::shapes::sphere(.358f,12,7);
        glPopMatrix();
    }
    setMaterial(enamel);
    for (float x : {-1.49f,1.49f}) box(x,1.09f,0,.07f,.66f,.70f);
    glPopMatrix();
}

void normalLine(Vertex v, float scale) {
    const auto end = v.point + v.normal * scale;
    glVertex3fv(&v.point.x);
    glVertex3fv(&end.x);
}

void marker(glm::vec3 pos) {
    glPushMatrix();
    glTranslatef(pos.x,pos.y,pos.z);
    glColor3f(1,.70f,.23f);
    citylab::shapes::sphere(.135f,8,5);
    glPopMatrix();
}

}  // namespace

void drawApproach(const PlotLayout& p, const Textures& textures, bool flat) {
    glPushAttrib(GL_LIGHTING_BIT | GL_TEXTURE_BIT | GL_ENABLE_BIT | GL_CURRENT_BIT);
    glEnable(GL_CULL_FACE);
    canopy(canopyOrigin(p), textures[Pattern::Canopy], flat);
    const auto base = lanternOrigin(p);
    turnLantern(base, textures[Pattern::Bronze], flat);
    // Opposite light: a glazed steel stem carries the cool side of the entrance.
    setMaterial(enamel);
    box(-base.x, .93f, base.z, .34f,1.84f,.34f);
    setMaterial(stone);
    box(-base.x, .16f, base.z, .56f,.29f,.56f);
    materialSpecimen(p, textures[Pattern::Walnut]);
    glPopAttrib();
}

void addApproachColliders(citylab::Context& ctx, const PlotLayout& p) {
    const auto canopy = canopyOrigin(p);
    for (float x : {-2.83f,2.83f})
        for (float z : {-2.6f,2.6f})
            mesh::collider(ctx, canopy.x+x,canopy.z+z,.48f,.48f,4.5f);
    const auto light = lanternOrigin(p), pedestal = specimenOrigin(p);
    for (float x : {light.x,-light.x})
        mesh::collider(ctx,x,light.z,.70f,.70f,lanternHeight);
    mesh::collider(ctx,pedestal.x,pedestal.z,3.08f,.75f,1.44f);
    addWayfindingColliders(ctx,p);
}

void drawCanopyLighting(const PlotLayout& p, float dusk) {
    const auto origin = canopyOrigin(p);
    glPushAttrib(GL_LIGHTING_BIT | GL_CURRENT_BIT);
    setMaterial(luminous,dusk * .78f);
    glPushMatrix();
    glTranslatef(origin.x,origin.y,origin.z);
    for (int part = 0; part < 2; ++part) {
        for (float u : {.035f,.965f}) {
            glBegin(GL_QUAD_STRIP);
            for (int i = 0; i <= 16; ++i) {
                for (float x : {u+.008f,u-.008f}) {
                    auto v = patch(part,x,float(i)/16);
                    v.point.y -= shell + .026f;
                    v.normal = -v.normal;
                    submit(v);
                }
            }
            glEnd();
        }
    }
    glPopMatrix();
    glPopAttrib();
}

void drawGlass(const PlotLayout& p, float dusk) {
    const auto base = specimenOrigin(p);
    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_CURRENT_BIT);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glDisable(GL_LIGHTING);
    glColor4f(.29f,.64f,.76f,.19f + .06f*dusk);
    const float x = base.x, y = base.y+.756f, z = base.z + .355f;
    glBegin(GL_QUADS);
    face({x-1.49f,y,z},{x+1.49f,y,z},{x+1.49f,y+.67f,z},{x-1.49f,y+.67f,z});
    glEnd();
    glColor4f(.62f,.85f,.88f,.38f);
    glBegin(GL_LINES);
    glVertex3f(x-1.45f,y+.652f,z+.003f); glVertex3f(x+1.45f,y+.652f,z+.003f);
    glVertex3f(x-1.45f,y+.03f,z+.003f); glVertex3f(x+1.45f,y+.03f,z+.003f);
    glEnd();
    glPopAttrib();
}

void drawSurfaceGuides(const PlotLayout& p, const Diagnostics& demo) {
    if (!demo.normals && !demo.markers) return;
    glPushAttrib(GL_LIGHTING_BIT | GL_CURRENT_BIT | GL_LINE_BIT);
    glDisable(GL_LIGHTING);
    glLineWidth(1.7f);
    for (int part = 0; part < 2; ++part) {
        glPushMatrix();
        const auto origin = canopyOrigin(p);
        glTranslatef(origin.x,origin.y,origin.z);
        if (demo.normals) {
            glColor3f(.22f,.94f,1.f);
            glBegin(GL_LINES);
            for (int j = 0; j <= patchGrid; j += 2)
                for (int i = 0; i <= patchGrid; i += 2) {
                    auto v = patch(part,float(i)/patchGrid,float(j)/patchGrid);
                    normalLine(v,.32f);
                    v.point.y -= shell;
                    v.normal = -v.normal;
                    normalLine(v,.27f);
                }
            glEnd();
        }
        if (demo.markers && part == 0) marker(patch(0,.5f,.5f).point);
        glPopMatrix();
    }
    if (demo.normals) {
        glPushMatrix();
        const auto place = lanternOrigin(p);
        glTranslatef(place.x,place.y,place.z);
        glColor3f(.26f,.94f,1.f);
        glBegin(GL_LINES);
        for (int row = 0; row <= profileRings; row += 2)
            for (int col = 0; col < revolutionSlices; col += 3)
                normalLine(revolution(row,col),.18f);
        glEnd();
        glPopMatrix();
    }
    glPopAttrib();
}

}  // namespace team01::night
