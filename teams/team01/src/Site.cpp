#include "Plot.h"
#include "ObservatoryVisit.h"
#include "CampusGeometry.h"
#include "PhaseThree.h"

#include <array>
#include <cmath>

namespace team01 {
namespace {

using namespace citylab;

constexpr float grassY = 0.0f;
constexpr float curbY = 0.025f;
constexpr float pavingY = 0.04f;
constexpr float junctionHalfDepth = 2.1f;
constexpr float wallHeight = 0.95f;
constexpr float wallThickness = 0.50f;
constexpr float pi = 3.14159265358979323846f;
constexpr float gardenX = -20.0f;
constexpr float gardenSetback = 14.5f;
constexpr float gardenHalfWidth = 12.0f;
constexpr float gardenHalfDepth = 8.0f;
constexpr float gardenPathHalfWidth = 1.8f;
constexpr float sculptureX = gardenX + 2.75f;
constexpr float sculptureScale = 3.0f;
constexpr float sculptureCenterY = 2.55f;
constexpr float sculptureBaseRadius = 1.26f;
constexpr float sculptureBaseHeight = 0.28f;
constexpr float sculpturePlinthHeight = 0.38f;
constexpr float fountainX = gardenX - 8.30f;
constexpr float fountainSetback = gardenSetback - 0.2f;
constexpr float fountainRadius = 2.65f;
constexpr float fountainRimY = 0.68f;
constexpr float waterY = 0.51f;

struct WallSection {
    float left;
    float right;
    float back;
    float front;
};

std::array<WallSection, 5> boundarySections(const PlotLayout& layout) {
    constexpr float setback = 0.30f;
    const float x = layout.halfWidth - setback;
    const float z = layout.halfDepth - setback;
    const float gate = layout.gateWidth * 0.5f + setback;
    return {{{-x, x, -z, -z + wallThickness},
             {-x, -x + wallThickness, -z + wallThickness, z - wallThickness},
             {x - wallThickness, x, -z + wallThickness, z - wallThickness},
             {-x, -gate, z - wallThickness, z},
             {gate, x, z - wallThickness, z}}};
}

void drawBoundary(const PlotLayout& layout) {
    for (const auto& section : boundarySections(layout)) {
        const float width = section.right - section.left;
        const float depth = section.front - section.back;
        glPushMatrix();
        glTranslatef((section.left + section.right) * 0.5f, 0.0f,
                     (section.back + section.front) * 0.5f);
        glTranslatef(0.0f, 0.40f, 0.0f);
        glColor3f(0.62f, 0.66f, 0.69f);
        shapes::box(width, 0.80f, depth);
        glTranslatef(0.0f, 0.475f, 0.0f);
        glColor3f(0.23f, 0.29f, 0.36f);
        shapes::box(width, 0.15f, depth);
        glPopMatrix();
    }
}

void surface(float x, float y, float z, float width, float depth) {
    glPushMatrix();
    glTranslatef(x, y, z);
    shapes::plane(width, depth);
    glPopMatrix();
}

void paving(GLuint texture, float left, float right, float back, float front, float cell = 5.5f) {
    constexpr float border = .16f;
    glColor3f(.32f,.37f,.40f);
    surface((left+right)*.5f, curbY,(back+front)*.5f,right-left,front-back);
    glPushAttrib(GL_LIGHTING_BIT | GL_TEXTURE_BIT | GL_ENABLE_BIT | GL_CURRENT_BIT);
    night::setMaterial(night::stone);
    night::texturedWalk(texture, left+border,right-border,back,front,cell);
    glPopAttrib();
}

void drawPathLight(float x, float z, float yaw) {
    glPushMatrix();
    glTranslatef(x, grassY, z);
    glRotatef(yaw, 0.0f, 1.0f, 0.0f);
    glColor3f(0.18f, 0.22f, 0.29f);
    shapes::cylinder(0.27f, 0.14f, 10);
    shapes::cylinder(0.09f, 1.15f, 10);
    glTranslatef(0.0f, 1.15f, 0.0f);
    glColor3f(0.93f, 0.83f, 0.56f);
    shapes::box(0.30f, 0.18f, 0.24f);
    glTranslatef(0.0f, 0.11f, 0.035f);
    glColor3f(0.18f, 0.22f, 0.29f);
    shapes::box(0.39f, 0.10f, 0.37f);
    glPopMatrix();
}

struct Planet {
    float orbit;
    float initialAngle;
    float radius;
    double periodDays;
    std::array<float, 3> color;
};

// Mean orbital periods in Earth days, NASA NSSDC Planetary Fact Sheet.
constexpr std::array<Planet, 8> planets{{
    {0.76f, 160.0f, 0.10f,    88.0, {0.65f, 0.61f, 0.54f}},  // Mercury
    {1.01f,  35.0f, 0.15f,   224.7, {0.91f, 0.68f, 0.36f}},  // Venus
    {1.27f, 225.0f, 0.16f,   365.2, {0.23f, 0.55f, 0.88f}},  // Earth
    {1.54f, 105.0f, 0.12f,   687.0, {0.82f, 0.33f, 0.21f}},  // Mars
    {1.85f, 325.0f, 0.25f,  4331.0, {0.83f, 0.57f, 0.41f}},  // Jupiter
    {2.19f, 195.0f, 0.20f, 10747.0, {0.87f, 0.75f, 0.51f}},  // Saturn
    {2.53f,  70.0f, 0.16f, 30589.0, {0.44f, 0.78f, 0.78f}},  // Uranus
    {2.86f, 275.0f, 0.16f, 59800.0, {0.28f, 0.42f, 0.80f}},  // Neptune
}};
constexpr double earthYearSeconds = 10.0;
constexpr double earthYearDays = planets[2].periodDays;
constexpr std::size_t saturnIndex = 5;
// Adjacent planets must clear each other even when their angles coincide.
constexpr float planetClearanceScale = 0.73f;

void placeSolarSystem(float z) {
    glTranslatef(sculptureX, pavingY, z);
    glScalef(sculptureScale, sculptureScale, sculptureScale);
}

void placeOrbitPlane() {
    glTranslatef(0.0f, sculptureCenterY, 0.0f);
    glRotatef(32.0f, 1.0f, 0.0f, 0.0f);
}

void drawSolarSystemSculpture(float z, bool distant) {
    glPushMatrix();
    placeSolarSystem(z);
    glColor3f(0.28f, 0.34f, 0.41f);
    shapes::cylinder(sculptureBaseRadius, sculptureBaseHeight);
    glPushMatrix();
    glTranslatef(0.0f, sculptureBaseHeight, 0.0f);
    glColor3f(0.62f, 0.66f, 0.69f);
    shapes::cylinder(1.12f, sculpturePlinthHeight);
    glColor3f(0.29f, 0.35f, 0.42f);
    shapes::cylinder(0.14f, sculptureCenterY - sculptureBaseHeight, 12);

    glPopMatrix();
    placeOrbitPlane();
    glColor3f(0.52f, 0.43f, 0.28f);
    for (const float angle : {0.0f, 120.0f, 240.0f}) {
        glPushMatrix();
        glRotatef(angle, 0.0f, 1.0f, 0.0f);
        glRotatef(90.0f, 0.0f, 0.0f, 1.0f);
        shapes::cylinder(0.03f, planets.back().orbit, 8);
        glPopMatrix();
    }

    glColor3f(0.73f, 0.62f, 0.43f);
    for (const auto& planet : planets) {
        shapes::torus(planet.orbit, 0.035f, 24, distant ? 3 : 4);
    }
    glPopMatrix();
}

void drawFountainJet() {
    constexpr int segments = 7;
    constexpr int sides = 4;
    constexpr float reach = 2.04f;
    constexpr float startY = 1.15f;
    constexpr float rise = 1.05f;
    constexpr float radius = 0.046f;

    for (int side = 0; side < sides; ++side) {
        glBegin(GL_QUAD_STRIP);
        for (int segment = 0; segment <= segments; ++segment) {
            const float t = static_cast<float>(segment) / segments;
            const float x = 0.11f + reach * t;
            const float y = (1.0f - t) * startY + t * waterY + 4.0f * rise * t * (1.0f - t);
            const float slope = waterY - startY + 4.0f * rise * (1.0f - 2.0f * t);
            const float length = std::hypot(reach, slope);
            for (const int edge : {side, side + 1}) {
                const float angle = 2.0f * pi * edge / sides;
                const float nx = -slope * std::cos(angle) / length;
                const float ny = reach * std::cos(angle) / length;
                const float nz = std::sin(angle);
                glNormal3f(nx, ny, nz);
                glVertex3f(x + radius * nx, y + radius * ny, radius * nz);
            }
        }
        glEnd();
    }
}

void drawFountain(float z) {
    glPushMatrix();
    glTranslatef(fountainX, pavingY, z);
    glColor3f(0.37f, 0.45f, 0.49f);
    shapes::cylinder(fountainRadius, 0.15f, 40);
    glTranslatef(0.0f, 0.15f, 0.0f);
    glColor3f(0.60f, 0.66f, 0.68f);
    shapes::cylinder(2.54f, fountainRimY - 0.15f, 40, false);
    glTranslatef(0.0f, waterY - 0.15f, 0.0f);
    glColor3f(0.12f, 0.52f, 0.66f);
    shapes::disk(2.49f, 40);
    glColor3f(0.43f, 0.77f, 0.84f);
    for (const float radius : {0.8f, 1.42f, 2.35f}) {
        mesh::ring(radius - .022f, radius + .022f, .013f, 24);
    }
    glColor3f(0.40f, 0.48f, 0.51f);
    shapes::cylinder(0.29f, 0.59f, 16);
    glTranslatef(0.0f, fountainRimY - waterY, 0.0f);
    glColor3f(0.75f, 0.79f, 0.78f);
    shapes::torus(2.49f, 0.15f, 36, 5);
    glTranslatef(0.0f, 0.43f, 0.0f);
    glColor3f(0.63f, 0.48f, 0.27f);
    shapes::cylinder(0.23f, 0.09f, 16);
    glTranslatef(0.0f, -1.11f, 0.0f);

    for (int jet = 0; jet < 6; ++jet) {
        glPushMatrix();
        glRotatef(15.0f + 60.0f * jet, 0.0f, 1.0f, 0.0f);
        glColor3f(0.55f, 0.83f, 0.92f);
        drawFountainJet();
        glTranslatef(2.15f, waterY, 0.0f);
        glColor3f(0.76f, 0.91f, 0.95f);
        mesh::ring(.137f, .183f, .014f, 12);
        glPopMatrix();
    }
    glPopMatrix();
}

void drawShrub(float x, float z, bool distant) {
    glPushMatrix();
    glTranslatef(x, 0.43f, z);
    glColor3f(0.19f, 0.37f, 0.16f);
    shapes::sphere(0.52f, distant ? 6 : 9, distant ? 3 : 5);
    glTranslatef(-0.30f, -0.12f, 0.13f);
    glColor3f(0.25f, 0.46f, 0.20f);
    shapes::sphere(0.34f, distant ? 6 : 8, distant ? 3 : 4);
    glTranslatef(0.63f, 0.04f, -0.04f);
    glColor3f(0.29f, 0.49f, 0.21f);
    shapes::sphere(0.39f, distant ? 6 : 8, distant ? 3 : 4);
    glPopMatrix();
}

void drawFlower(float x, float z, float height, const std::array<float, 3>& color, bool distant) {
    glPushMatrix();
    glTranslatef(x, curbY, z);
    glColor3f(0.24f, 0.43f, 0.17f);
    shapes::cylinder(0.025f, height, distant ? 3 : 5, false);
    glTranslatef(0.0f, height, 0.0f);
    glColor3fv(color.data());
    const int petalEdges = distant ? 6 : 10;
    const auto petal = [petalEdges](int i) {
        const float a = 2*pi*i/petalEdges;
        const float radius = i % 2 == 0 ? .18f : .09f;
        return glm::vec3(radius*std::cos(a),.035f,-radius*std::sin(a));
    };
    glBegin(GL_TRIANGLES);
    for (int i = 0; i < petalEdges; ++i) {
        const auto a = petal(i), b = petal(i+1);
        const auto n = mesh::faceNormal({},a,b);
        glNormal3fv(&n.x);
        glVertex3f(0,0,0);
        glVertex3fv(&a.x);
        glVertex3fv(&b.x);
    }
    glEnd();
    glTranslatef(0.0f, 0.04f, 0.0f);
    glColor3f(0.98f, 0.72f, 0.19f);
    shapes::disk(0.065f, distant ? 4 : 8);
    glPopMatrix();
}

void drawFlowerBed(float x, float z, float width, int flowerCount, bool distant) {
    constexpr std::array<std::array<float, 3>, 3> colors{{
        {0.92f, 0.34f, 0.49f}, {0.61f, 0.42f, 0.83f}, {1.0f, 0.87f, 0.46f},
    }};
    glColor3f(0.43f, 0.47f, 0.47f);
    surface(x, pavingY + 0.02f, z, width, 1.62f);
    glColor3f(0.29f, 0.23f, 0.17f);
    surface(x, pavingY + 0.03f, z, width - 0.20f, 1.42f);
    drawShrub(x - width * 0.5f + 0.88f, z,distant);
    drawShrub(x + width * 0.5f - 0.88f, z,distant);
    const float flowerWidth = width - 3.4f;
    for (int i = 0; i < flowerCount; ++i) {
        const float fraction = (static_cast<float>(i) + 0.5f) / flowerCount;
        const float flowerX = x + (fraction - 0.5f) * flowerWidth;
        drawFlower(flowerX, z - 0.38f + (i % 5) * 0.19f, 0.29f + (i % 4) * 0.055f,
                   colors[(i / 2) % colors.size()],distant);
    }
}

void drawEntranceGarden(GLuint texture, const PlotLayout& layout, float entryHalfWidth, bool distant) {
    const float gateZ = layout.halfDepth;
    const float gardenZ = gateZ - gardenSetback;
    paving(texture, gardenX - gardenHalfWidth, gardenX + gardenHalfWidth,
           gardenZ - gardenHalfDepth, gardenZ + gardenHalfDepth, 1.7f);
    paving(texture, gardenX + gardenHalfWidth, -entryHalfWidth,
           gardenZ - gardenPathHalfWidth, gardenZ + gardenPathHalfWidth);
    drawSolarSystemSculpture(gardenZ,distant);
    drawFountain(gateZ - fountainSetback);
    constexpr float bedOffsetZ = gardenHalfDepth - 1.05f;
    drawFlowerBed(gardenX - 5.0f, gardenZ - bedOffsetZ, 9.6f, 24,distant);
    drawFlowerBed(fountainX, gardenZ + bedOffsetZ, 6.7f, 14,distant);
}

void drawCampusPaths(GLuint texture, const PlotLayout& layout, float entryHalfWidth,
                     float junctionBack, float junctionFront, float branchHalfWidth) {
    constexpr float sidePathHalfWidth = 1.25f;
    const float west = -layout.halfWidth + 3.0f;
    const float east = layout.halfWidth - 3.0f;
    const float rearBack = layout.pavilionZ + 3.05f;
    const float rearFront = layout.pavilionZ + 5.75f;
    const float gardenZ = layout.halfDepth - gardenSetback;

    // Central promenade, then the return paths around both buildings.
    paving(texture, -entryHalfWidth, entryHalfWidth, rearFront, junctionBack);
    paving(texture, west - sidePathHalfWidth, east + sidePathHalfWidth, rearBack, rearFront);
    for (const float x : {west, east}) {
        paving(texture, x - sidePathHalfWidth, x + sidePathHalfWidth, rearFront, junctionBack);
    }
    paving(texture, west - sidePathHalfWidth, layout.observatoryX - branchHalfWidth, junctionBack, junctionFront);
    paving(texture, layout.planetariumX + branchHalfWidth, east + sidePathHalfWidth, junctionBack, junctionFront);

    // Link the front courtyards back into the side walks.
    paving(texture, west - sidePathHalfWidth, west + sidePathHalfWidth, junctionFront, gardenZ - gardenPathHalfWidth);
    paving(texture, west - sidePathHalfWidth, gardenX - gardenHalfWidth,
           gardenZ - gardenPathHalfWidth, gardenZ + gardenPathHalfWidth);
    paving(texture, east - sidePathHalfWidth, east + sidePathHalfWidth, junctionFront,
           layout.courtZ - gardenPathHalfWidth);
    paving(texture, entryHalfWidth, layout.courtX - PlotLayout::courtHalfWidth,
           layout.courtZ - gardenPathHalfWidth, layout.courtZ + gardenPathHalfWidth);
    paving(texture, layout.courtX + PlotLayout::courtHalfWidth, east + sidePathHalfWidth,
           layout.courtZ - gardenPathHalfWidth, layout.courtZ + gardenPathHalfWidth);

    paving(texture, layout.sundialX - 1.12f, layout.sundialX + 1.12f, junctionFront, gardenZ - gardenHalfDepth);
    for (const float x : {layout.observatoryX - 7.1f, layout.observatoryX + 4.5f}) {
        paving(texture, x - 1.12f, x + 1.12f, layout.pavilionZ + 1.78f, rearBack);
    }
}

enum OrreryPart { Sun, PlanetSphere, Ring };
static_assert(Ring + 1 == orbitingPlanetMeshCount);

void drawOrreryMesh(OrreryPart part) {
    switch (part) {
    case Sun: shapes::sphere(.52f,16,10); break;
    case PlanetSphere: shapes::sphere(1.f,8,5); break;
    case Ring: shapes::torus(.28f*planetClearanceScale,.032f*planetClearanceScale,20,4); break;
    }
}

}  // namespace

GLuint cacheOrbitingPlanetMeshes() {
    const auto lists = glGenLists(orbitingPlanetMeshCount);
    if (!lists) return 0;
    for (const auto part : {Sun,PlanetSphere,Ring}) {
        glNewList(lists + part,GL_COMPILE);
        drawOrreryMesh(part);
        glEndList();
    }
    return lists;
}

void drawOrbitingPlanets(const PlotLayout& layout, double elapsedSeconds, float dusk, GLuint meshes) {
    const auto draw = [meshes](OrreryPart part) {
        if (meshes) glCallList(meshes + part);
        else drawOrreryMesh(part);
    };
    glPushMatrix();
    placeSolarSystem(layout.halfDepth - gardenSetback);
    placeOrbitPlane();
    glPushAttrib(GL_LIGHTING_BIT | GL_CURRENT_BIT);
    constexpr night::Material solar{{.56f,.31f,.071f},{.99f,.67f,.16f},{.15f,.12f,.05f},
                                     {.86f,.36f,.044f},9};
    night::setMaterial(solar,dusk*.69f);
    draw(Sun);
    glPopAttrib();

    for (std::size_t i = 0; i < planets.size(); ++i) {
        const auto& planet = planets[i];
        const double periodSeconds = earthYearSeconds * planet.periodDays / earthYearDays;
        const double phase = std::fmod(elapsedSeconds, periodSeconds) / periodSeconds;
        const float angle = planet.initialAngle + static_cast<float>(360.0 * phase);
        glPushMatrix();
        glRotatef(angle, 0.0f, 1.0f, 0.0f);
        glTranslatef(planet.orbit, 0.0f, 0.0f);
        glColor3fv(planet.color.data());
        glPushMatrix();
        const float radius = planet.radius * planetClearanceScale;
        glScalef(radius,radius,radius);
        draw(PlanetSphere);
        glPopMatrix();
        if (i == saturnIndex) {
            // The ring moves with Saturn and tilts away from adjacent tracks.
            glRotatef(65.0f, 0.0f, 0.0f, 1.0f);
            glColor3f(0.78f, 0.68f, 0.49f);
            draw(Ring);
        }
        glPopMatrix();
    }
    glPopMatrix();
}

void addSiteColliders(citylab::Context& ctx, const PlotLayout& layout) {
    for (const auto& section : boundarySections(layout)) {
        ctx.addCollider({section.left, 0.0f, section.back},
                        {section.right, wallHeight, section.front});
    }

    const float sculptureZ = layout.halfDepth - gardenSetback;
    constexpr float baseRadius = sculptureScale * sculptureBaseRadius;
    constexpr float pedestalTop =
        pavingY + sculptureScale * (sculptureBaseHeight + sculpturePlinthHeight);
    // The rings hang above walking height; the pedestal occupies the ground.
    ctx.addCollider({sculptureX - baseRadius, grassY, sculptureZ - baseRadius},
                    {sculptureX + baseRadius, pedestalTop, sculptureZ + baseRadius});

    const float fountainZ = layout.halfDepth - fountainSetback;
    ctx.addCollider({fountainX - fountainRadius, grassY, fountainZ - fountainRadius},
                    {fountainX + fountainRadius, pavingY + fountainRimY + 0.15f,
                     fountainZ + fountainRadius});
}

void drawSite(const PlotLayout& layout, GLuint texture, bool distant) {
    constexpr float junctionFront = PlotLayout::junctionZ + junctionHalfDepth;
    constexpr float junctionBack = PlotLayout::junctionZ - junctionHalfDepth;
    const float entryHalfWidth = layout.gateWidth * 0.24f;
    paving(texture, -entryHalfWidth, entryHalfWidth, junctionFront, layout.halfDepth, 1.4f);
    constexpr float branchHalfWidth = 1.8f;
    paving(texture, layout.observatoryX - branchHalfWidth, layout.planetariumX + branchHalfWidth,
           junctionBack, junctionFront);

    paving(texture, layout.observatoryX - branchHalfWidth, layout.observatoryX + branchHalfWidth,
           layout.observatoryZ + observatory::receptionFront, junctionBack);
    paving(texture, layout.planetariumX - 3.35f, layout.planetariumX + 3.35f,
           layout.planetariumZ + PlotLayout::planetariumHalfDepth, junctionBack, .74f);

    drawCampusPaths(texture, layout, entryHalfWidth, junctionBack, junctionFront, branchHalfWidth);
    drawBoundary(layout);
    drawEntranceGarden(texture, layout, entryHalfWidth,distant);

    for (const float side : {-1.0f, 1.0f}) {
        for (int i = 1; i <= 3; ++i) {
            const float plazaZ = side < 0.0f ? layout.halfDepth - gardenSetback : layout.courtZ;
            const float z = i == 2 ? plazaZ + gardenPathHalfWidth + 0.7f
                : junctionFront + (layout.halfDepth - junctionFront) * (0.25f * i);
            drawPathLight(side * (entryHalfWidth + 0.7f), z, side * 90.0f);
        }
    }

    constexpr int grassStripes = 16;
    const float stripeWidth = 2.0f * layout.halfWidth / grassStripes;
    for (int i = 0; i < grassStripes; ++i) {
        const float shade = i % 2 == 0 ? 0.0f : 0.011f;
        glColor3f(0.235f + shade, 0.382f + shade, 0.24f + shade);
        surface(-layout.halfWidth + (static_cast<float>(i) + 0.5f) * stripeWidth,
                grassY, 0.0f, stripeWidth, 2.0f * layout.halfDepth);
    }
}

}  // namespace team01
