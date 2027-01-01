#include <citylab/Shapes.h>
#include "Materials.h"
#include "Textures.h"
#include "Pitch.h"

#include <algorithm>
#include <cmath>
#include <glm/gtc/constants.hpp>

namespace team12 {
namespace {

constexpr float markingY = 0.035f;
constexpr glm::vec3 white{0.97f, 0.97f, 0.94f};
constexpr float dugoutHalfLength = 7.4f;
constexpr float dugoutOffset = 9.6f;
constexpr float technicalHalfLength = dugoutHalfLength + 0.45f;

void rectangle(Mesh& mesh, float xMin, float xMax, float zMin, float zMax, float y) {
    addQuad(mesh, {xMin, y, zMax}, {xMax, y, zMax}, {xMax, y, zMin}, {xMin, y, zMin});
}

void crossField(Mesh& mesh, float x, float zMin, float zMax) {
    rectangle(mesh, x - pitchLineWidth * 0.5f, x + pitchLineWidth * 0.5f, zMin, zMax, markingY);
}

void alongField(Mesh& mesh, float z, float xMin, float xMax) {
    rectangle(mesh, xMin, xMax, z - pitchLineWidth * 0.5f, z + pitchLineWidth * 0.5f, markingY);
}

void markTechnicalAreas(Mesh& mesh, float touchline, float scale) {
    constexpr float dash = 0.46f;
    constexpr float spacing = 0.78f;
    const float front = touchline - 0.95f * scale;
    for (const float sign : {-1.0f, 1.0f}) {
        const float center = sign * dugoutOffset;
        const float edge = technicalHalfLength;
        for (float x = -edge; x < edge; x += spacing) {
            alongField(mesh, front, (center + x) * scale,
                       (center + std::min(x + dash, edge)) * scale);
        }
        for (const float side : {-edge, edge}) {
            for (float depth = 0.0f; depth < 2.1f; depth += spacing) {
                crossField(mesh, (center + side) * scale, front - (depth + dash) * scale,
                           front - depth * scale);
            }
        }
    }
}

void goalBar(glm::vec3 origin, float height, bool crossbar = false) {
    if (showingNormals()) {
        drawFaceNormal(origin, {0,0,1});
        return;
    }
    const ScopedMatrix frame;
    const ScopedMaterial finish{semiGloss};
    glTranslatef(origin.x,origin.y,origin.z);
    if (crossbar) glRotatef(90,1,0,0);
    glColor3fv(&white.x);
    citylab::shapes::cylinder(goalPostWidth*.5f,height,8,false);
}

void drawDugout(GLuint cushions) {
    constexpr float h = dugoutHalfLength;
    constexpr glm::vec3 frame{0.16f, 0.18f, 0.21f};
    constexpr glm::vec3 canopy{0.37f, 0.41f, 0.46f};
    constexpr glm::vec3 red{0.71f, 0.035f, 0.09f};
    constexpr glm::vec3 coachRed{0.89f, 0.08f, 0.15f};
    drawBox({0.0f, 0.06f, -0.82f}, {2.0f * h, 0.12f, 2.12f}, {0.31f, 0.32f, 0.33f});
    drawBox({0.0f, 0.83f, -1.82f}, {2.0f * h, 1.42f, 0.14f}, frame);

    // An open front keeps the seats and the coaches' view of the field clear.
    constexpr glm::vec2 profile[] = {{0.34f, 1.99f}, {0.04f, 2.14f}, {-1.25f, 2.14f},
                                     {-1.66f, 1.98f}, {-1.89f, 1.54f}};
    Mesh shell;
    for (int i = 0; i < 4; ++i) {
        const auto a = profile[i];
        const auto b = profile[i + 1];
        addQuad(shell, {-h,a.y,a.x}, {h,a.y,a.x}, {h,b.y,b.x}, {-h,b.y,b.x});
        addQuad(shell, {-h,b.y - 0.07f,b.x}, {h,b.y - 0.07f,b.x},
                {h,a.y - 0.07f,a.x}, {-h,a.y - 0.07f,a.x});
        addQuad(shell, {-h,a.y,a.x}, {-h,b.y,b.x}, {-h,b.y-.07f,b.x}, {-h,a.y-.07f,a.x});
        addQuad(shell, {h,b.y,b.x}, {h,a.y,a.x}, {h,a.y-.07f,a.x}, {h,b.y-.07f,b.x});
    }
    const auto nose = profile[0], tail = profile[4];
    addQuad(shell, {h,nose.y,nose.x}, {-h,nose.y,nose.x}, {-h,nose.y-.07f,nose.x}, {h,nose.y-.07f,nose.x});
    addQuad(shell, {-h,tail.y,tail.x}, {h,tail.y,tail.x}, {h,tail.y-.07f,tail.x}, {-h,tail.y-.07f,tail.x});
    { const ScopedMaterial finish{semiGloss}; drawMesh(shell, canopy); }
    drawBox({0.0f, 1.96f, 0.32f}, {2.0f * h, 0.12f, 0.10f}, frame);
    for (const float side : {-h + 0.06f, h - 0.06f}) {
        drawBox({side, 1.02f, 0.17f}, {0.12f, 1.80f, 0.12f}, frame);
        drawBox({side, 0.58f, -0.82f}, {0.12f, 0.92f, 1.80f}, canopy);
    }

    drawBox({0,.30f,-1.08f},{2*h-.62f,.33f,.36f},frame);
    const auto seat = [&](float left, float right, float backHeight, glm::vec3 paint) {
        drawTexturedBox({(left+right)*.5f,.50f,-.97f},{right-left,.12f,.48f},paint,cushions,.52f,paint);
        drawTexturedBox({(left+right)*.5f,.53f+backHeight*.5f,-1.18f},{right-left,backHeight,.14f},
                        paint,cushions,.52f,paint);
    };
    seat(-h+.31f,-.27f,.57f,red);
    seat(-.25f,.25f,.69f,coachRed);
    seat(.27f,h-.31f,.57f,red);
}

void arc(Mesh& mesh, glm::vec2 center, float radius, float start, float end, int segments) {
    for (int i = 0; i < segments; ++i) {
        const float a = start + (end - start) * i / segments;
        const float b = start + (end - start) * (i + 1) / segments;
        const auto vertex = [&](float r, float angle) {
            const auto p = center + ovalPoint(glm::vec2{r}, angle);
            return glm::vec3{p.x, markingY, p.y};
        };
        addQuad(mesh, vertex(radius + pitchLineWidth * 0.5f, a), vertex(radius - pitchLineWidth * 0.5f, a),
                vertex(radius - pitchLineWidth * 0.5f, b), vertex(radius + pitchLineWidth * 0.5f, b));
    }
}

void spot(Mesh& mesh, glm::vec2 center) {
    constexpr int segments = 12;
    constexpr float radius = 0.17f;
    for (int i = 0; i < segments; ++i) {
        const auto a = center + ovalPoint(glm::vec2{radius}, glm::two_pi<float>() * i / segments);
        const auto b = center + ovalPoint(glm::vec2{radius}, glm::two_pi<float>() * (i + 1) / segments);
        addTriangle(mesh, {center.x, markingY, center.y}, {b.x, markingY, b.y}, {a.x, markingY, a.y});
    }
}

void markBox(Mesh& mesh, float goalX, float depth, float halfWidth) {
    const float inside = goalX - std::copysign(depth, goalX);
    crossField(mesh, inside, -halfWidth, halfWidth);
    for (const float z : {-halfWidth, halfWidth}) {
        alongField(mesh, z, std::min(inside, goalX), std::max(inside, goalX));
    }
}

void netPanel(std::vector<glm::vec3>& lines, glm::vec3 a, glm::vec3 b,
              glm::vec3 c, glm::vec3 d, int across, int down, int spans = 1, float sag = 0.0f) {
    const auto addLine = [&](glm::vec3 start, glm::vec3 end) {
        for (int i = 0; i < spans; ++i) {
            const auto sample = [&](int j) {
                const float t = static_cast<float>(j) / spans;
                auto p = glm::mix(start,end,t);
                p.y = std::max(0.0f, p.y - sag * 4*t*(1-t));
                return p;
            };
            lines.push_back(sample(i));
            lines.push_back(sample(i+1));
        }
    };
    for (int i = 0; i <= across; ++i) {
        const float t = static_cast<float>(i) / across;
        addLine(glm::mix(a, b, t), glm::mix(d, c, t));
    }
    // The adjacent panels share the perimeter. Keep only the interior transverse runs.
    for (int i = 1; i < down; ++i) {
        const float t = static_cast<float>(i) / down;
        addLine(glm::mix(a, d, t), glm::mix(b, c, t));
    }
}

void buildNet(PitchScene& scene) {
    const float z = scene.goalWidth * 0.5f;
    const float y = scene.goalHeight;
    const float rear = scene.rearDepth;
    const float upper = rear * 0.43f;

    netPanel(scene.netLines, {0,y,-z}, {0,y,z}, {upper,y,z}, {upper,y,-z}, 16, 4);
    netPanel(scene.rearNetLines, {upper,y,-z}, {upper,y,z}, {rear,0,z}, {rear,0,-z}, 16, 7, 2, .075f);
    netPanel(scene.responsiveRearNetLines, {upper,y,-z}, {upper,y,z}, {rear,0,z}, {rear,0,-z},
             16, 7, 3, .075f);
    for (const float side : {-z, z}) {
        netPanel(scene.netLines, {0,y,side}, {upper,y,side}, {rear,0,side}, {0,0,side}, 7, 7);
    }
}

void drawNetLines(const std::vector<glm::vec3>& lines) {
    glColor3f(0.78f, 0.81f, 0.84f);
    glNormal3f(0.0f, 1.0f, 0.0f);
    glBegin(GL_LINES);
    for (const auto& vertex : lines) glVertex3f(vertex.x, vertex.y, vertex.z);
    glEnd();
}

void drawGoal(const PitchScene& scene) {
    const float z = scene.goalWidth * 0.5f;
    const float y = scene.goalHeight;
    const float rear = scene.rearDepth;
    const float upper = rear * 0.43f;
    for (const float side : {-z, z}) {
        goalBar({0,0,side},y);
        drawBox({rear-.04f, .038f, side}, {.19f,.076f,.17f}, {.36f,.37f,.39f});
        drawBox({rear * 0.5f,0.045f,side}, {rear,0.09f,0.08f}, white);
        drawBox({upper * 0.5f,y,side}, {upper,0.065f,0.065f}, white);
        const ScopedMatrix strut;
        glTranslatef((rear + upper) * 0.5f, y * 0.5f, side);
        glRotatef(-glm::degrees(std::atan2(y, rear - upper)), 0.0f, 0.0f, 1.0f);
        drawBox({}, {std::hypot(y, rear - upper),0.065f,0.065f}, white);
    }
    goalBar({0,y,-z-goalPostWidth*.5f},scene.goalWidth+goalPostWidth,true);
    if (!showingNormals()) {
        glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
        glDisable(GL_LIGHTING);
        glColor3f(.64f,.67f,.71f);
        glBegin(GL_LINES);
        for (float side : {-z,z}) {
            glVertex3f(upper,y,side);
            glVertex3f(rear+.10f,.055f,side);
        }
        glEnd();
        glPopAttrib();
    }
    drawBox({rear,0.045f,0.0f}, {0.08f,0.09f,scene.goalWidth}, white);

    drawNetLines(scene.netLines);
}

}  // namespace

PitchScene makePitch(const StadiumLayout& layout) {
    PitchScene scene{};
    const float x = layout.pitch.size.x * 0.5f;
    const float z = layout.pitch.size.y * 0.5f;
    const float scale = std::min(x / 35.0f, z / 18.0f);
    scene.halfLength = x;
    scene.goalWidth = std::min(5.8f * scale, layout.goalClearance.y - goalPostWidth);
    scene.goalHeight = 2.15f * scale;
    scene.rearDepth = layout.goalClearance.x * 0.80f;

    constexpr int stripes = 10;
    for (int i = 0; i < stripes; ++i) {
        const float left = -x + 2.0f * x * i / stripes;
        addGrid(scene.grass[i % 2], {left, 0, z}, {2.0f * x / stripes, 0, 0}, {0, 0, -2.0f * z},
                2.5f, {left / 4.0f, -z / 4.0f}, {2.0f * x / stripes / 4.0f, z / 2.0f});
    }
    for (float end : {-1.f,1.f}) {
        const float left = end < 0 ? -x : x-3.6f*scale;
        const float depth = 6.0f * scale;
        addGrid(scene.goalWear,{left,.006f,depth},{3.6f*scale,0,0},{0,0,-2*depth},
                2.6f,{left/4.f,-depth/4.f},{.9f*scale,.5f*depth});
    }
    // Continue the turf under the goal stays, inside the shared clearance envelope.
    const auto runoff = [&](float left, float right, float bottom, float top) {
        addGrid(scene.runoff, {left,0,top}, {right-left,0,0}, {0,0,bottom-top},
                3.0f, {left/4.0f,-top/4.0f}, {(right-left)/4.0f,(top-bottom)/4.0f});
    };
    const float endRunoff = layout.goalClearance.x * 0.88f;
    runoff(-x - endRunoff, -x, -z, z);
    runoff(x, x + endRunoff, -z, z);
    runoff(-x, x, -z - layout.sidelineClearance, -z);
    runoff(-x, x, z, z + layout.sidelineClearance);
    for (const float sign : {-1.0f, 1.0f}) {
        const float center = sign * dugoutOffset;
        runoff((center - technicalHalfLength - 0.15f) * scale,
                  (center + technicalHalfLength + 0.15f) * scale,
                  -z - layout.sidelineClearance - 1.4f * scale, -z - layout.sidelineClearance);
    }
    auto& marks = scene.markings;
    for (const float side : {-z, z}) alongField(marks, side, -x, x);
    for (const float line : {-x, 0.0f, x}) crossField(marks, line, -z, z);
    markTechnicalAreas(marks, -z, scale);

    constexpr float quarter = glm::half_pi<float>();
    const float radius = 5.9f * scale;
    arc(marks, {0,0}, radius, 0.0f, glm::two_pi<float>(), 48);
    spot(marks, {0,0});
    const float penaltyDepth = 10.8f * scale;
    const float spotDepth = 7.2f * scale;
    const float spread = std::acos((penaltyDepth - spotDepth) / radius);
    for (const float sign : {-1.0f, 1.0f}) {
        const float goalLine = sign * x;
        const float spotX = sign * (x - spotDepth);
        markBox(marks, goalLine, penaltyDepth, 12.0f * scale);
        markBox(marks, goalLine, 3.6f * scale, 6.0f * scale);
        spot(marks, {spotX,0});
        const float intoField = sign > 0.0f ? glm::pi<float>() : 0.0f;
        arc(marks, {spotX,0}, radius, intoField - spread, intoField + spread, 20);
    }
    arc(marks, {-x,-z}, 0.72f * scale, 0.0f, quarter, 8);
    arc(marks, { x,-z}, 0.72f * scale, quarter, 2.0f * quarter, 8);
    arc(marks, { x, z}, 0.72f * scale, 2.0f * quarter, 3.0f * quarter, 8);
    arc(marks, {-x, z}, 0.72f * scale, 3.0f * quarter, 4.0f * quarter, 8);
    buildNet(scene);
    return scene;
}

glm::vec3 pitchPointInStadium(const StadiumLayout& layout, glm::vec3 point) {
    const float yaw = glm::radians(layout.pitchYawDegrees);
    const float cosine = std::cos(yaw);
    const float sine = std::sin(yaw);
    return {layout.pitch.center.x + cosine * point.x + sine * point.z,
            previewMarkingHeight + point.y,
            layout.pitch.center.y - sine * point.x + cosine * point.z};
}

void applyPitchTransform(const StadiumLayout& layout) {
    glTranslatef(layout.pitch.center.x, previewMarkingHeight, layout.pitch.center.y);
    glRotatef(layout.pitchYawDegrees, 0.0f, 1.0f, 0.0f);
}

void drawPitch(const StadiumLayout& layout, const PitchScene& scene, GLuint turf, GLuint cushions) {
    const ScopedMatrix pitchFrame;
    applyPitchTransform(layout);
    drawTexturedMesh(scene.runoff, {0.13f, 0.34f, 0.16f}, turf, {.87f,.88f,.87f});
    drawTexturedMesh(scene.grass[0], {0.15f, 0.44f, 0.19f}, turf);
    drawTexturedMesh(scene.grass[1], {0.11f, 0.37f, 0.15f}, turf, {0.82f, 0.85f, 0.82f});
    drawTexturedMesh(scene.goalWear, {.21f,.38f,.18f}, turf, {1.03f,.85f,.78f});
    drawMesh(scene.markings, white);
    const float scale = std::min(scene.halfLength / 35.0f, layout.pitch.size.y / 36.0f);
    const float dugoutZ = -layout.pitch.size.y * 0.5f - layout.sidelineClearance - 1.1f * scale;
    drawBox({0,.56f,dugoutZ-.55f*scale},{1.35f*scale,.09f,.65f*scale},{.22f,.24f,.26f});
    for (float side : {-1.f,1.f})
        drawBox({side*.50f*scale,.29f,dugoutZ-.55f*scale},{.06f,.55f,.49f},palette::steel);
    drawBox({0,.76f,dugoutZ-.59f*scale},{.47f,.28f,.07f},{.15f,.48f,.23f});
    for (const float sign : {-1.0f, 1.0f}) {
        const ScopedMatrix dugoutFrame;
        glTranslatef(sign * dugoutOffset * scale, 0.0f, dugoutZ);
        glScalef(scale, scale, scale);
        drawDugout(cushions);
    }
    for (const float sign : {-1.0f, 1.0f}) {
        const ScopedMatrix goalFrame;
        glTranslatef(sign * scene.halfLength, 0.0f, 0.0f);
        glRotatef(sign < 0.0f ? 180.0f : 0.0f, 0.0f, 1.0f, 0.0f);
        drawGoal(scene);
    }
}

void drawResponsiveGoalNet(const PitchScene& scene, float side, float deflection) {
    const ScopedMatrix goalFrame;
    glTranslatef(side * scene.halfLength, 0.0f, 0.0f);
    glRotatef(side < 0.0f ? 180.0f : 0.0f, 0.0f, 1.0f, 0.0f);
    if (deflection == 0.0f) {
        drawNetLines(scene.rearNetLines);
        return;
    }

    glColor3f(0.78f, 0.81f, 0.84f);
    glNormal3f(0.0f, 1.0f, 0.0f);
    glBegin(GL_LINES);
    for (const auto& vertex : scene.responsiveRearNetLines) {
        // The envelope is zero along the seams with the stays, floor and roof net.
        const float u = 2.0f * vertex.z / scene.goalWidth;
        const float v = vertex.y / scene.goalHeight;
        const float envelope = (1.0f - u * u) * 4.0f * v * (1.0f - v);
        glVertex3f(vertex.x + deflection * envelope, vertex.y, vertex.z);
    }
    glEnd();
}

}  // namespace team12
