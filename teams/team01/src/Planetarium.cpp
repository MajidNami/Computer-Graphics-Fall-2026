#include "CampusGeometry.h"
#include "Constellations.h"
#include "Plot.h"
#include "PhaseThree.h"
#include "Flight.h"
#include "PlanetariumDetails.h"

namespace team01 {
namespace {

using namespace mesh;

constexpr float theaterZ = -2.8f;
constexpr float shellRadius = 13.2f;
constexpr float domeSpring = 6.25f;
constexpr float domeRise = 10.5f;
constexpr float floorY = 0.12f;
constexpr float lobbyBack = 8.15f;
constexpr float lobbyFront = PlotLayout::planetariumHalfDepth;
constexpr float lobbyHalfWidth = 7.0f;
constexpr float lobbyRoof = 4.65f;
constexpr float doorHalfWidth = 2.15f;
constexpr ArcWall theaterWall{shellRadius, 12.77f, 0.275f, 0.0f, domeSpring, 36};

void domeVertex(float azimuth, float elevation, float radius, float rise, float sign) {
    const float x = std::sin(azimuth) * std::cos(elevation);
    const float y = std::sin(elevation);
    const float z = std::cos(azimuth) * std::cos(elevation);
    const auto n = sign * glm::normalize(glm::vec3(x/radius,y/rise,z/radius));
    glNormal3fv(&n.x);
    glVertex3f(x * radius, domeSpring + y * rise, z * radius);
}

constexpr int domeBays = 36;
constexpr int domeBands = 8;
constexpr float innerDomeRadius = 12.88f;

void drawDomeSkin(bool interior) {
    const float radius = interior ? innerDomeRadius : shellRadius;
    const float rise = interior ? domeRise - .30f : domeRise;
    const float sign = interior ? -1.f : 1.f;
    for (int bay = 0; bay < domeBays; ++bay) {
        const float left = 2*pi*bay/domeBays, right = 2*pi*(bay+1)/domeBays;
        const float a = interior ? right : left, b = interior ? left : right;
        if (interior) glColor3f(.10f,.15f,.24f);
        else glColor3f(.22f,.32f,bay%3 == 0 ? .44f : .39f);
        glBegin(GL_QUAD_STRIP);
        for (int band = 0; band <= domeBands; ++band) {
            const float altitude = .5f*pi*band/domeBands;
            domeVertex(a,altitude,radius,rise,sign);
            domeVertex(b,altitude,radius,rise,sign);
        }
        glEnd();
    }
}

void drawDome() {
    drawDomeSkin(false);
    tint(navy);
    glBegin(GL_QUADS);
    glNormal3f(0, -1, 0);
    for (int bay = 0; bay < domeBays; ++bay) {
        const float a = 2*pi*bay/domeBays, b = 2*pi*(bay+1)/domeBays;
        glVertex3f(shellRadius*std::sin(a),domeSpring,shellRadius*std::cos(a));
        glVertex3f(innerDomeRadius*std::sin(a),domeSpring,innerDomeRadius*std::cos(a));
        glVertex3f(innerDomeRadius*std::sin(b),domeSpring,innerDomeRadius*std::cos(b));
        glVertex3f(shellRadius*std::sin(b),domeSpring,shellRadius*std::cos(b));
    }
    glEnd();
}

constexpr glm::vec3 shadeAnchor{4.72f, 3.03f, 16.37f};
constexpr glm::vec3 shadeHinge{0.0f, 0.55f, 0.0f};
constexpr glm::vec3 shadeVertex{1.31f, -0.55f, 0.065f};
constexpr float shadeAngle = -30.0f;

void drawShadePanel() {
    // Chamfered corners give this solid eight side faces and two end faces.
    constexpr glm::vec2 outline[] = {
        {1.31f, -0.55f}, {1.46f, -0.40f}, {1.46f, 0.40f}, {1.31f, 0.55f},
        {-1.31f, 0.55f}, {-1.46f, 0.40f}, {-1.46f, -0.40f}, {-1.31f, -0.55f},
    };
    constexpr int corners = sizeof(outline) / sizeof(outline[0]);
    constexpr float halfDepth = shadeVertex.z;
    for (const int side : {1, -1}) {
        tint(side == 1 ? teal : navy);
        glBegin(GL_TRIANGLE_FAN);
        glNormal3f(0.0f, 0.0f, static_cast<float>(side));
        glVertex3f(0.0f, 0.0f, side * halfDepth);
        for (int i = 0; i <= corners; ++i) {
            const auto v = outline[(corners + side * i) % corners];
            glVertex3f(v.x, v.y, side * halfDepth);
        }
        glEnd();
    }
    tint(bronze);
    glBegin(GL_QUADS);
    for (int i = 0; i < corners; ++i) {
        const auto a = outline[i], b = outline[(i + 1) % corners];
        const auto n = glm::normalize(glm::vec2(b.y-a.y,a.x-b.x));
        glNormal3f(n.x,n.y,0);
        glVertex3f(a.x, a.y, halfDepth);
        glVertex3f(a.x, a.y, -halfDepth);
        glVertex3f(b.x, b.y, -halfDepth);
        glVertex3f(b.x, b.y, halfDepth);
    }
    glEnd();
}

void drawLobby() {
    // Ticket counter and the opposite display bank leave the central aisle open.
    tint(navy);
    box(-4.65f, 0.66f, 12.62f, 2.85f, 1.08f, 1.17f);
    box(4.65f, 0.55f, 12.02f, 2.38f, 0.86f, 0.74f);
    tint(limestone);
    box(-4.65f, 1.24f, 12.62f, 3.0f, 0.10f, 1.30f);
    tint(bronze);
    box(4.65f, 1.02f, 12.02f, 2.5f, 0.09f, 0.86f);
    tint(teal);
    box(4.65f, 1.22f, 12.02f, 1.98f, 0.32f, 0.62f);

    tint(bronze);
    for (const float x : {3.55f, 5.89f}) {
        box(x, shadeAnchor.y + shadeHinge.y, 16.17f, 0.12f, 0.12f, 0.55f);
    }
}

void drawShade(const TransformDemo& demo) {
    glPushMatrix();
    glTranslatef(shadeAnchor.x, shadeAnchor.y, shadeAnchor.z);
    if (demo.swappedOrder) {
        glRotatef(shadeAngle, 1.0f, 0.0f, 0.0f);  // R before T(p)
        glTranslatef(shadeHinge.x, shadeHinge.y, shadeHinge.z);
    } else {
        glTranslatef(shadeHinge.x, shadeHinge.y, shadeHinge.z);  // T(p)
        glRotatef(shadeAngle, 1.0f, 0.0f, 0.0f);                // R
    }
    glTranslatef(-shadeHinge.x, -shadeHinge.y, -shadeHinge.z);  // T(-p)
    drawShadePanel();
    glPopMatrix();

    if (demo.showVertex) {
        // The hand-calculated plot-relative vertex before adding the building origin.
        glPushMatrix();
        glTranslatef(6.03f, 2.659872f, 16.976292f);
        glColor3f(1.0f, 0.33f, 0.12f);
        citylab::shapes::sphere(0.15f, 12, 8);
        glPopMatrix();
    }
}

constexpr int seatingRows = 4;
constexpr float firstRowZ = -5.7f;
constexpr float rowDepth = 2.55f;
constexpr float stepRise = 0.18f;

float rowZ(int row) { return firstRowZ + rowDepth * row; }
float rowHeight(int row) { return floorY + stepRise * row; }

void drawSeat() {
    tint(navy);
    box(0.0f, 0.21f, 0.03f, 0.67f, 0.42f, 0.49f);
    glColor3f(0.25f, 0.35f, 0.47f);
    box(0.0f, 0.47f, 0.0f, 0.91f, 0.14f, 0.77f);
    box(0.0f, 0.80f, 0.38f, 0.91f, 0.67f, 0.16f);
}

void drawTheater() {
    tint(navy);
    box(0.0f, 0.18f, -9.05f, 11.6f, 0.36f, 2.15f);
    tint(bronze);
    box(0.0f, 0.36f, -7.94f, 11.6f, 0.045f, 0.08f);
    for (int row = 0; row < seatingRows; ++row) {
        tint(navy);
        const float y = rowHeight(row);
        const float z = rowZ(row);
        box(0.0f, y * 0.5f, z, 15.4f, y, rowDepth);
        tint(bronze);
        box(0.0f, y + 0.014f, z - rowDepth * 0.5f + 0.10f, 15.4f, 0.028f, 0.08f);
        for (const float side : {-1.0f, 1.0f}) {
            // Recessed aisle markers pick out each change of level in the dark.
            glPushAttrib(GL_LIGHTING_BIT);
            glDisable(GL_LIGHTING);
            glColor3f(.66f,.49f,.24f);
            box(side*1.12f, y+.018f, z-rowDepth*.5f+.18f, .36f,.023f,.055f);
            glPopAttrib();
            for (int seat = 0; seat < 5; ++seat) {
                glPushMatrix();
                glTranslatef(side * (2.17f + 1.11f * seat), y, z + 0.15f);
                glRotatef(side * (3.0f + seat * 1.7f), 0.0f, 1.0f, 0.0f);
                glScalef(0.99f + (row % 2) * 0.05f, 1.0f, 0.91f);
                drawSeat();
                glPopMatrix();
            }
        }
    }

    // Steps from the lobby approach rise toward the highest seating row.
    const float lastRowEdge = rowZ(seatingRows - 1) + rowDepth * 0.5f;
    tint(navy);
    for (int step = 0; step < seatingRows - 1; ++step) {
        const float y = rowHeight(seatingRows - 2 - step);
        box(0.0f, y * 0.5f, lastRowEdge + 0.46f * (step + 0.5f), 2.70f, y, 0.46f);
    }

    tint(limestone);
    box(-5.1f, 0.56f, 5.45f, 1.06f, 1.12f, 0.93f);
    tint(navy);
    box(-5.1f, 1.36f, 5.39f, 0.86f, 0.48f, 0.95f);
    tint(teal);
    box(-5.1f, 1.38f, 4.88f, 0.48f, 0.26f, 0.13f);
}

void addTheaterColliders(citylab::Context& ctx, float x, float z) {
    for (int row = 0; row < seatingRows; ++row) {
        collider(ctx, x, z + rowZ(row), 15.4f, rowDepth, rowHeight(row));
        for (const float side : {-1.0f, 1.0f}) {
            collider(ctx, x + side * 4.39f, z + rowZ(row) + 0.30f,
                     5.34f, 0.98f, rowHeight(row) + 1.14f, rowHeight(row));
        }
    }
    const float lastRowEdge = rowZ(seatingRows - 1) + rowDepth * 0.5f;
    for (int step = 0; step < seatingRows - 1; ++step) {
        collider(ctx, x, z + lastRowEdge + 0.46f * (step + 0.5f), 2.70f, 0.46f,
                 rowHeight(seatingRows - 2 - step));
    }
    collider(ctx, x - 5.1f, z + 5.45f, 1.06f, 0.93f, 1.61f);
}

float skyY(float x, float z) {
    constexpr float innerRadius = 12.88f;
    return domeSpring + (domeRise - 0.30f) *
        std::sqrt(1.0f - (x * x + z * z) / (innerRadius * innerRadius)) - 0.29f;
}

void starVertex(float x, float z, float offset) {
    const float y = skyY(x,z);
    constexpr float radius = 12.88f, rise = domeRise - .30f;
    const auto n = -glm::normalize(glm::vec3(x/(radius*radius),(y+.29f-domeSpring)/(rise*rise),
                                              z/(radius*radius)));
    glNormal3fv(&n.x);
    glVertex3f(x,y-offset,z);
}

void drawCeilingStar(float x, float z, float size) {
    glBegin(GL_QUADS);
    starVertex(x-size,z,.02f);
    starVertex(x,z-size,.02f);
    starVertex(x+size,z,.02f);
    starVertex(x,z+size,.02f);
    glEnd();
}

void drawStarCeiling() {
    constexpr glm::vec2 centers[] = {{-4.9f, -4.4f}, {4.65f, -3.50f},
                                     {-4.20f, 4.25f}, {4.30f, 4.35f}};
    glPushAttrib(GL_LIGHTING_BIT);
    glDisable(GL_LIGHTING);

    for (int star = 0; star < 175; ++star) {
        const float angle = 2.399963f * star;
        const float radius = 11.95f * std::sqrt((star + 0.5f) / 175.0f);
        const float brightness = 0.39f + 0.067f * (star % 7);
        glColor3f(brightness * 0.82f, brightness * 0.94f, brightness);
        drawCeilingStar(radius * std::cos(angle), radius * std::sin(angle),
                        0.025f + 0.013f * (star % 5));
    }

    for (std::size_t group = 0; group + 1 < constellations.size(); ++group) {
        const auto& pattern = constellations[group];
        const auto position = [&](int star) { return centers[group] + 2.45f * pattern.stars[star]; };
        glColor3f(0.29f, 0.51f, 0.68f);
        glBegin(GL_QUADS);
        for (int i = 0; i < pattern.linkCount; ++i) {
            const auto a = position(pattern.links[i].x);
            const auto b = position(pattern.links[i].y);
            const auto edge = b - a;
            const auto n = glm::normalize(glm::vec2{edge.y, -edge.x}) * 0.028f;
            for (const auto v : {a - n, a + n, b + n, b - n}) {
                starVertex(v.x,v.y,0.f);
            }
        }
        glEnd();
        glColor3f(0.88f, 0.94f, 1.0f);
        for (int i = 0; i < pattern.count; ++i) {
            const auto star = position(i);
            drawCeilingStar(star.x, star.y, i % 3 == 0 ? 0.13f : 0.089f);
        }
    }
    glPopAttrib();
}

void drawLobbyShell() {
    constexpr float middle = (lobbyFront + lobbyBack) * 0.5f;
    constexpr float depth = lobbyFront - lobbyBack;
    tint(limestone);
    box(0.0f, floorY * 0.5f, middle, 14.6f, floorY, depth);
    for (const float side : {-1.0f, 1.0f}) {
        box(side * lobbyHalfWidth, 2.28f, middle, 0.35f, 4.56f, depth);
        box(side * 4.65f, 2.28f, lobbyFront - 0.21f, 5.0f, 4.56f, 0.42f);
        tint(navy);
        box(side * 4.72f, 2.32f, lobbyFront + 0.015f, 3.25f, 2.12f, 0.06f);
        tint(teal);
        box(side * 4.72f, 2.32f, lobbyFront + 0.055f, 2.94f, 1.84f, 0.06f);
        tint(bronze);
        box(side * 4.72f, 2.32f, lobbyFront + 0.095f, 0.075f, 1.95f, 0.06f);
        tint(limestone);
    }
    tint(navy);
    box(0.0f, lobbyRoof, middle, 14.85f, 0.55f, depth + 0.5f);
    tint(bronze);
    box(0.0f, lobbyRoof + 0.07f, lobbyFront + 0.27f, 14.9f, 0.075f, 0.08f);
    tint(limestone);
    box(0.0f, 3.93f, lobbyFront - 0.20f, 4.3f, 1.25f, 0.42f);
}

}  // namespace

void drawPlanetarium() {
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, theaterZ);
    tint(navy);
    disk(0.0f, floorY - 0.02f, 0.0f, shellRadius, 48);
    tint(limestone);
    theaterWall.draw();
    // Close the upper part of the theater entrance, above the lobby roof.
    const float openingHalfWidth = theaterWall.outer * std::sin(theaterWall.gap);
    const float lintelZ = (theaterWall.outer + theaterWall.inner) * 0.5f * std::cos(theaterWall.gap);
    constexpr float lintelBottom = 4.55f;
    box(0.0f, (domeSpring + lintelBottom) * 0.5f, lintelZ,
        2.0f * openingHalfWidth, domeSpring - lintelBottom, 0.44f);
    tint(bronze);
    ring(13.18f, 13.28f, domeSpring - 0.09f);
    drawDome();
    glPopMatrix();
    drawLobbyShell();
    drawLobby();
    planetarium_detail::drawEntranceSign(lobbyFront);
}

void drawPlanetariumNormals() {
    glBegin(GL_LINES);
    for (int i = 0; i < 12; ++i) {
        const float a = 2*pi*i/12;
        for (int j = 1; j <= 4; ++j) {
            const float b = .5f*pi*j/5;
            const glm::vec3 radial{std::sin(a)*std::cos(b),std::sin(b),std::cos(a)*std::cos(b)};
            const glm::vec3 p{shellRadius*radial.x,domeSpring+domeRise*radial.y,theaterZ+shellRadius*radial.z};
            const auto n = glm::normalize(radial/glm::vec3(shellRadius,domeRise,shellRadius));
            mesh::normalLine(p,n,.68f);
        }
    }
    glEnd();
}

float planetariumAisleHeight(float localZ) {
    const float z = localZ - theaterZ;
    const float rowStart = firstRowZ - rowDepth * .5f;
    const float rowEnd = rowStart + rowDepth * seatingRows;
    if (z >= rowStart && z < rowEnd)
        return rowHeight(static_cast<int>((z - rowStart) / rowDepth));
    if (z >= rowEnd && z < rowEnd + .46f * (seatingRows - 1))
        return rowHeight(seatingRows - 2 - static_cast<int>((z - rowEnd) / .46f));
    return localZ <= lobbyFront ? floorY : .08f;
}

bool insidePlanetariumTheater(const glm::vec3& eye) {
    return eye.y >= 0.f && eye.y < domeSpring && eye.z < lobbyBack &&
           std::hypot(eye.x, eye.z - theaterZ) < theaterWall.inner;
}

bool canSeePlanetariumInterior(const glm::vec3& eye) {
    if (eye.z > lobbyFront + 24.f) return false;
    if (eye.z < lobbyFront - .6f)
        return std::abs(eye.x) <= shellRadius + 1.0f && eye.z >= theaterZ - shellRadius - 1.0f;

    // From outside, the line of sight has to pass through both entrances.
    const float theaterEntranceZ = theaterZ + theaterWall.inner * std::cos(theaterWall.gap);
    const float theaterOpening = theaterWall.inner * std::sin(theaterWall.gap);
    const float outside = std::max(0.f, eye.z - lobbyFront);
    const float lateral = doorHalfWidth + outside * (doorHalfWidth + theaterOpening) /
                                         (lobbyFront - theaterEntranceZ);
    return std::abs(eye.x) <= lateral + .65f;
}

void drawTheaterInterior() {
    glPushMatrix();
    glTranslatef(0, 0, theaterZ);
    glPushAttrib(GL_LIGHTING_BIT | GL_ENABLE_BIT);
    glEnable(GL_CULL_FACE);
    night::setLegacyFinish({.29f,.36f,.44f},12);
    drawDomeSkin(true);
    glPopAttrib();
    drawTheater();
    planetarium_detail::drawAcousticRing();
    drawStarCeiling();
    glPopMatrix();
}

void drawTheaterShow(const Flight& f, GLuint head) {
    planetarium_detail::drawAurora(f.time);
    glPushMatrix();
    glTranslatef(0,0,theaterZ);
    planetarium_detail::drawProjector(f.tilt(), head);
    const auto& swan=constellations.back();
    auto position=[&](int i){ return glm::vec2{4.3f,4.35f}+2.45f*swan.stars[i]; };
    glPushAttrib(GL_LIGHTING_BIT);
    glDisable(GL_LIGHTING);
    float fade=1-eased((f.time-20)/4);
    for(int i=0;i<swan.count;++i) {
        auto p=position(i);
        float onset=4+3*(1+swan.stars[i].x);
        float light=fade*eased((f.time-onset)/.65f);
        glColor3f(.18f+.8f*light,.24f+.65f*light,.32f+.55f*light);
        drawCeilingStar(p.x,p.y,.055f+.09f*light);
    }
    // Thin curved ribbons keep their width in metres from every seat.
    for (int i=0; i<swan.linkCount; ++i) {
        const float amount=eased((f.time-10-i*.55f)/1.4f);
        if(amount<=0 || fade<=0) continue;
        const auto start=position(swan.links[i].x);
        const auto end=position(swan.links[i].y);
        const auto axis=glm::normalize(end-start);
        const glm::vec2 halfWidth=glm::vec2(-axis.y,axis.x)*(.022f*fade);
        glColor3f(.24f+.55f*fade,.28f+.47f*fade,.36f+.22f*fade);
        glBegin(GL_QUAD_STRIP);
        for(int j=0;j<=4;++j) {
            const auto center=glm::mix(start,end,amount*j/4.f);
            for(auto q:{center-halfWidth,center+halfWidth})
                starVertex(q.x,q.y,.065f);
        }
        glEnd();
    }
    // A short optical bloom marks only the instant when the scan finds a star.
    glPushAttrib(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_ENABLE_BIT);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE);
    glDisable(GL_CULL_FACE);
    glDepthMask(GL_FALSE);
    for(int i=0;i<swan.count;++i) {
        const float age=f.time-(4+3*(1+swan.stars[i].x));
        if(age<=0 || age>=1.6f) continue;
        const float pulse=std::sin(pi*age/1.6f);
        const auto c=position(i);
        glBegin(GL_TRIANGLE_FAN);
        glColor4f(.5f,.86f,1,.65f*pulse);
        starVertex(c.x,c.y,.10f);
        glColor4f(.22f,.62f,.88f,0);
        for(int j=0;j<=16;++j) {
            const float angle=2*pi*j/16;
            const auto q=c+(.18f+.36f*pulse)*glm::vec2(std::cos(angle),std::sin(angle));
            starVertex(q.x,q.y,.10f);
        }
        glEnd();
    }
    glPopAttrib();
    if(f.time>=4 && f.time<=10) {
        float x=4.3f+2.45f*((f.time-4)/3-1);
        float strength=eased((f.time-4)/.4f)*eased((10-f.time)/.4f);
        glColor3f(.16f*strength,.65f*strength,.70f*strength);
        glBegin(GL_LINE_STRIP);
        for(int i=0;i<=12;++i) {
            float z=1.6f+i*.45f;
            glVertex3f(x,skyY(x,z)-.06f,z);
        }
        glEnd();
    }
    glPopAttrib();
    glPopMatrix();
}

void drawPlanetariumShade(const TransformDemo& demo) { drawShade(demo); }

void addPlanetariumColliders(citylab::Context& ctx, const PlotLayout& layout) {
    const float x = layout.planetariumX, z = layout.planetariumZ;
    theaterWall.addColliders(ctx, x, z + theaterZ);
    addTheaterColliders(ctx, x, z + theaterZ);
    collider(ctx, x, z + theaterZ - 9.05f, 11.6f, 2.15f, planetarium_detail::stageHeight);
    collider(ctx, x, z + theaterZ + planetarium_detail::projectorZ,
             1.45f, 1.45f, 2.4f, planetarium_detail::stageHeight);
    collider(ctx, x - 4.65f, z + 12.62f, 3.0f, 1.30f, 1.29f);
    collider(ctx, x + 4.65f, z + 12.02f, 2.5f, 0.86f, 1.38f);
    for (const float side : {-1.0f, 1.0f}) {
        collider(ctx, x + side * lobbyHalfWidth, z + (lobbyFront + lobbyBack) * 0.5f,
                 0.35f, lobbyFront - lobbyBack, 4.56f);
        collider(ctx, x + side * (doorHalfWidth + 2.50f), z + lobbyFront - 0.21f,
                 5.0f, 0.42f, 4.56f);
    }
}

}  // namespace team01
