#include "Textures.h"
#include "Lighting.h"
#include "Materials.h"
#include "Facilities.h"

#include <array>
#include <utility>
#include <algorithm>
#include <cmath>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <citylab/Shapes.h>

#include "Geometry.h"
#include "Plaza.h"
#include "Landscape.h"
#include "Roof.h"

namespace team12 {
namespace {

constexpr float officeHeight = 3.35f;
using namespace plazaPalette;

constexpr glm::vec3 windowGlass{0.20f, 0.34f, 0.42f};
constexpr std::array<glm::vec2, 2> parkingLampOffsets{{{-9.55f,7.66f},{10.65f,-8.25f}}};
constexpr glm::vec3 glassHighlight{0.38f, 0.54f, 0.60f};
constexpr std::array<float, 2> billboardPostOffsets{-1.75f, 1.75f};
constexpr glm::vec3 billboardPostSize{0.19f, 2.64f, 0.24f};

struct SolidBox {
    glm::vec3 center;
    glm::vec3 size;
    glm::vec3 color;
};

constexpr std::array<SolidBox, 10> shopObstacles{{
    {{0, 1.95f, -4.85f}, {16, 3.70f, 0.30f}, palette::facadeWhite},
    {{-7.85f, 1.95f, 0}, {0.30f, 3.70f, 9.40f}, palette::facadeWhite},
    {{7.85f, 1.95f, 0}, {0.30f, 3.70f, 9.40f}, palette::facadeWhite},
    {{-4.65f, 1.95f, 4.42f}, {6.70f, 3.70f, 0.25f}, palette::steel},
    {{4.65f, 1.95f, 4.42f}, {6.70f, 3.70f, 0.25f}, palette::steel},
    {{4.65f, 0.66f, -2.90f}, {3.8f, 1.08f, 0.87f}, deepRed},
    {{-3.1f, 0.54f, 0.40f}, {2.35f, 0.84f, 1.14f}, graphite},
    {{3.1f, 0.54f, 0.40f}, {2.35f, 0.84f, 1.14f}, graphite},
    {{-6.3f, 0.62f, -1.15f}, {1.12f, 1.0f, 2.45f}, graphite},
    {{6.57f, 1.12f, 1.95f}, {1.55f, 2.0f, 0.85f}, graphite},
}};

constexpr std::array<SolidBox, 8> operationsObstacles{{
    {{0, 1.97f, -3.84f}, {12, 3.70f, 0.32f}, palette::facadeWhite},
    {{-5.84f, 1.97f, 0}, {0.32f, 3.70f, 7.36f}, palette::facadeWhite},
    {{5.84f, 1.97f, 0}, {0.32f, 3.70f, 7.36f}, palette::facadeWhite},
    {{-5.575f, 1.97f, 3.84f}, {0.85f, 3.70f, 0.32f}, palette::facadeWhite},
    {{-1.325f, 1.97f, 3.84f}, {3.25f, 3.70f, 0.32f}, palette::facadeWhite},
    {{5.40f, 1.97f, 3.84f}, {1.20f, 3.70f, 0.32f}, palette::facadeWhite},
    {{-1.75f, .56f, -1.65f}, {3.50f, .88f, .92f}, graphite},
    {{-.55f, 1.22f, -3.20f}, {1.55f, 2.20f, .74f}, graphite},
}};

constexpr SolidBox broadcastVan{{2.55f,1.08f,.08f},{2.23f,1.92f,5.03f},palette::facadeWhite};
using VanPane = std::array<glm::vec3,4>;

// Glass and frame share these corners in van-local coordinates.
constexpr std::array<VanPane,3> vanPanes{{
    {{{-.91f,1.12f,1.68f},{.91f,1.12f,1.68f},{.85f,1.94f,1.03f},{-.85f,1.94f,1.03f}}},
    {{{.99f,1.12f,1.68f},{.99f,1.12f,-.20f},{.91f,1.94f,-.20f},{.91f,1.94f,1.03f}}},
    {{{-.99f,1.12f,-.20f},{-.99f,1.12f,1.68f},{-.91f,1.94f,1.03f},{-.91f,1.94f,-.20f}}},
}};

void placeOperations(const Footprint& operations) {
    glTranslatef(operations.center.x,0,operations.center.y);
    const float scale = operations.size.x/operationsCenterSize.x;
    glScalef(scale,scale,scale);
}

constexpr glm::vec3 operationsDoorPivot{-5.12f, 0.0f, 3.78f};
constexpr float operationsDoorAngle = 65.0f;
constexpr float operationsDoorWidth = 1.84f;

void drawBuildingWall(const SolidBox& wall, float scale, GLuint texture, float frontSpacing = 100.0f) {
    const auto lo = wall.center - wall.size * 0.5f;
    const auto hi = wall.center + wall.size * 0.5f;
    const glm::vec3 vertical{0, wall.size.y, 0};
    const glm::vec3 acrossX{wall.size.x, 0, 0};
    const glm::vec3 acrossZ{0, 0, wall.size.z};
    const float spacing = 100.0f;
    const float repeats = scale / 3.0f;
    const glm::vec2 wallUV = glm::vec2{wall.size.x, wall.size.y} * repeats;
    StripMesh mesh{StripTopology::Quads};
    addGrid(mesh, {lo.x, lo.y, hi.z}, acrossX, vertical, frontSpacing, {}, wallUV);
    addGrid(mesh, {hi.x, lo.y, lo.z}, -acrossX, vertical, spacing, {}, wallUV);
    const glm::vec2 sideUV{wall.size.z * repeats, wall.size.y * repeats};
    addGrid(mesh, lo, acrossZ, vertical, spacing, {}, sideUV);
    addGrid(mesh, {hi.x, lo.y, hi.z}, -acrossZ, vertical, spacing, {}, sideUV);
    const glm::vec3 normal{0,1,0};
    mesh.vertices.insert(mesh.vertices.end(),{{{lo.x,hi.y,hi.z},normal},{hi,normal},
                          {{lo.x,hi.y,lo.z},normal},{{hi.x,hi.y,lo.z},normal}});
    mesh.endStrip();
    drawTexturedMesh(mesh, wall.color, texture);
}

void drawSheetRoof(glm::vec3 center, glm::vec3 size, float scale, GLuint texture) {
    drawBox(center, size, palette::steel);
    const auto corner = center + size * glm::vec3{-0.5f, 0.5f, 0.5f} + glm::vec3{0, 0.003f, 0};
    StripMesh sheets{StripTopology::Quads};
    addGrid(sheets, corner, {size.x, 0, 0}, {0, 0, -size.z}, 2.0f / scale, {},
            glm::vec2{size.x, size.z} * (scale / 2.0f));
    drawTexturedMesh(sheets, palette::steel, texture);
}

void addBoxCollider(citylab::Context& ctx, glm::vec3 origin, float scale, const SolidBox& box) {
    ctx.addCollider(origin + (box.center - box.size * 0.5f) * scale,
                    origin + (box.center + box.size * 0.5f) * scale);
}

void drawSignFace(glm::vec3 position, glm::vec2 size, float yawDegrees, GLuint texture) {
    if (showingNormals() || texture == 0) return;

    const ScopedMatrix sign;
    glTranslatef(position.x, position.y, position.z);
    glRotatef(yawDegrees, 0.0f, 1.0f, 0.0f);
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    glPushAttrib(GL_ENABLE_BIT | GL_TEXTURE_BIT | GL_CURRENT_BIT);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, texture);
    glColor3f(1.0f, 1.0f, 1.0f);
    citylab::shapes::plane(size.x, size.y);
    glPopAttrib();
}

void drawVerticalPanel(glm::vec3 center, float width, float height, glm::vec3 color);

// Recessed-looking clerestory bands on the three secondary elevations.
void drawClerestories(float halfWidth, float halfDepth, float height,
                      bool ticketOffice = false, bool litPanes = false) {
    for (int side : {-1,1,2}) {
        const ScopedMatrix wall;
        glRotatef(90.f*side,0,1,0);
        const float span = side == 2 ? halfWidth : (ticketOffice ? 1.46f : halfDepth);
        const float z = side == 2 ? halfDepth : halfWidth;
        const int bays = ticketOffice && side==2 ? 4 : std::max(2,int(span));
        const float pitch = (2*span-.64f)/bays;
        if (!litPanes && !(ticketOffice && side == 2)) {
            drawVerticalPanel({0,height,z+.012f},pitch*bays,.96f,graphite);
            drawVerticalPanel({0,height-.53f,z+.014f},pitch*bays,.10f,deepRed);
        }
        for (int i=0; i<bays; ++i) {
            const float x = pitch*(i+.5f-.5f*bays);
            const bool rearTicketBay = ticketOffice && side == 2;
            if (rearTicketBay && std::abs(x) < pitch * .5f + .55f) continue;
            if (litPanes) {
                drawVerticalPanel({x,height,z+.027f},pitch-.12f,.78f,{.09f,.07f,.05f});
                continue;
            }
            if (rearTicketBay) drawVerticalPanel({x,height,z+.012f},pitch,.96f,graphite);
            {
                const ScopedMaterial finish{polished};
                drawVerticalPanel({x,height,z+.023f},pitch-.10f,.80f,windowGlass);
            }
            drawVerticalPanel({x,height+.31f,z+.031f},pitch-.10f,.08f,glassHighlight);
        }
    }
}

void drawTicketOffice(const Footprint& office, GLuint sign, GLuint wood, GLuint concrete) {
    const ScopedMatrix booth;
    glTranslatef(office.center.x, 0.0f, office.center.y);
    glRotatef(ticketOfficeYaw, 0.0f, 1.0f, 0.0f);
    const float scale = office.size.x / ticketOfficeSize.x;
    glScalef(scale, scale, scale);

    drawClerestories(2.6f,1.70f,2.02f,true);
    drawBox({0,0.09f,0}, {5.2f,0.18f,3.4f}, palette::concrete);
    drawTexturedBox({0,1.58f,-1.59f}, {5.2f,2.80f,0.22f}, palette::facadeWhite, concrete, 3.f);
    for (const float x : {-2.49f, 2.49f}) {
        drawTexturedBox({x,1.58f,-0.01f}, {0.22f,2.80f,2.94f}, palette::facadeWhite, concrete, 3.f);
    }

    // Break the storefront wall at the two recessed sales windows.
    drawBox({0,0.58f,1.58f}, {5.2f,0.80f,0.24f}, palette::facadeRed);
    drawBox({0,2.55f,1.58f}, {5.2f,0.86f,0.24f}, palette::facadeRed);
    for (const float x : {-2.43f, 0.0f, 2.43f}) {
        drawBox({x,1.55f,1.58f}, {0.34f,1.14f,0.24f}, palette::facadeRed);
    }
    for (const float x : {-1.215f, 1.215f}) {
        drawBox({x,1.55f,1.56f}, {2.12f,1.12f,0.075f}, metal);
        {
            const ScopedMaterial finish{polished};
            drawBox({x,1.58f,1.605f}, {1.94f,.95f,.025f}, windowGlass);
        }
        drawBox({x-.49f,1.87f,1.621f}, {.77f,.04f,.012f}, glassHighlight);
        drawWayfinding(sign, x < 0 ? Wayfinding::TicketOne : Wayfinding::TicketTwo,
                       {x,2.24f,1.72f}, 1.44f,.24f);
        drawTexturedBox({x,0.99f,1.69f}, {2.13f,0.12f,0.42f}, palette::facadeWhite, wood, 1.6f);
        const ScopedMaterial finish{polished};
        drawBox({x,1.066f,1.76f},{.42f,.032f,.24f},{.43f,.49f,.54f});
    }
    drawBox({0,1.29f,-1.72f}, {1.17f,2.22f,0.10f}, palette::steel);
    drawBox({0,1.26f,-1.78f}, {1.00f,2.10f,0.04f}, palette::facadeRed);
    drawBox({0.36f,1.12f,-1.82f}, {0.14f,0.05f,0.07f}, palette::facadeWhite);

    Mesh canopy;
    addWedge(canopy, {{{-2.78f,-1.7f},{2.78f,-1.7f},{2.63f,2.63f},{-2.63f,2.63f}}},
             3.04f,3.28f);
    drawMesh(canopy, graphite);
    drawBox({0,3.16f,2.63f}, {5.24f,.22f,.11f}, deepRed);
    drawBox({0,3.018f,2.32f}, {4.87f,.045f,.095f}, white);
    drawWayfinding(sign, Wayfinding::TicketOffice, {0,2.72f,1.717f}, 3.45f,.40f);
    {
        const ScopedMatrix streetSign;
        glTranslatef(-2.62f,2.76f,0);
        glRotatef(-90,0,1,0);
        drawWayfinding(sign, Wayfinding::TicketOffice, {}, 2.95f,.40f);
    }
    for (float x : {-2.15f,0.0f,2.15f}) {
        for (float z : {2.0f,3.35f}) {
            drawBox({x,.53f,z},{.09f,.82f,.09f},metal);
        }
        drawBox({x,.83f,2.675f},{.052f,.10f,1.35f},deepRed);
    }

}

void drawEntranceBillboard(const Footprint& billboard, GLuint texture) {
    constexpr float panelY = 3.62f;
    constexpr float panelWidth = 5.4f;
    constexpr float imageAspect = 893.0f / 531.0f;
    constexpr glm::vec2 panelSize{panelWidth, panelWidth / imageAspect};

    const ScopedMatrix frame;
    glTranslatef(billboard.center.x, 0.0f, billboard.center.y);
    const float scale = billboard.size.x / entranceBillboardSize.x;
    glScalef(scale, scale, scale);
    for (const float x : billboardPostOffsets) {
        drawBox({x,0.11f,0}, {0.58f,0.22f,entranceBillboardSize.y}, palette::concrete);
        drawBox({x,0.22f + billboardPostSize.y * 0.5f,0}, billboardPostSize, palette::steel);
    }
    drawBox({0,panelY,0}, {entranceBillboardSize.x,panelSize.y + 0.20f,0.22f}, palette::steel);
    drawBox({0,panelY,0.11f}, {panelSize.x,panelSize.y,0.02f}, palette::facadeRed);
    drawSignFace({0,panelY,0.122f}, panelSize, 0.0f, texture);
}

void drawJersey(float x, float y, glm::vec3 fabric, glm::vec3 trim, float z = 4.73f) {
    const ScopedMatrix jersey;
    glTranslatef(x, y, z);
    Mesh cloth;
    const auto panel = [&](glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d) {
        const glm::vec3 thickness{0,0,.035f};
        addQuad(cloth,a,b,c,d);
        addQuad(cloth,d-thickness,c-thickness,b-thickness,a-thickness);
        std::array<glm::vec3,4> edge{{a,b,c,d}};
        for (int i=0;i<4;++i) {
            const auto p = edge[i], q = edge[(i+1)%4];
            addQuad(cloth,q,p,p-thickness,q-thickness);
        }
    };
    panel({-.35f,-.56f,0}, {.35f,-.56f,0}, {.35f,.56f,0}, {-.35f,.56f,0});
    panel({-.66f,.15f,0}, {-.35f,.24f,0}, {-.35f,.56f,0}, {-.74f,.39f,0});
    panel({.35f,.24f,0}, {.66f,.15f,0}, {.74f,.39f,0}, {.35f,.56f,0});
    glPushAttrib(GL_POLYGON_BIT | GL_ENABLE_BIT);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    drawMesh(cloth, fabric);
    glPopAttrib();
    drawBox({0, 0.13f, 0.012f}, {0.70f, 0.09f, 0.015f}, trim);
    drawBox({-0.18f, 0.34f, 0.012f}, {0.10f, 0.10f, 0.015f}, trim);
    Mesh hanger;
    addTriangle(hanger, {0, .40f, .02f}, {.15f, .56f, .02f}, {-.15f, .56f, .02f});
    drawMesh(hanger, palette::steel);
}

void drawShopBall(float x, float y, float z) {
    const ScopedMatrix ball;
    glTranslatef(x,y,z);
    static const auto panels = [] {
        constexpr float golden = 1.618034f;
        constexpr float unit = .0894f;
        constexpr glm::vec3 vertices[]{
            {0,-1,-golden},{0,-1,golden},{0,1,-golden},{0,1,golden},
            {-1,-golden,0},{-1,golden,0},{1,-golden,0},{1,golden,0},
            {-golden,0,-1},{golden,0,-1},{-golden,0,1},{golden,0,1}
        };
        const auto adjacent = [&](int i,int j) {
            const auto d = vertices[i]-vertices[j];
            return std::abs(glm::dot(d,d)-4.0f) < .001f;
        };
        Mesh light, dark;
        for (int i = 0; i < 12; ++i) {
            for (int j = i+1; j < 12; ++j) {
                if (!adjacent(i,j)) continue;
                for (int k = j+1; k < 12; ++k) {
                    if (!adjacent(i,k) || !adjacent(j,k)) continue;
                    const auto a = vertices[i]*unit;
                    auto b = vertices[j]*unit, c = vertices[k]*unit;
                    if (glm::dot(glm::cross(b-a,c-a),a) < 0) std::swap(b,c);
                    addTriangle((i+j+k)%5 == 0 ? dark : light,a,b,c);
                }
            }
        }
        return std::array<Mesh, 2>{std::move(light), std::move(dark)};
    }();
    const ScopedMaterial finish{semiGloss};
    drawMesh(panels[0],white);
    drawMesh(panels[1],graphite);
}

void drawVerticalPanel(glm::vec3 center, float width, float height, glm::vec3 color) {
    if (showingNormals()) {
        drawFaceNormal(center, {0, 0, 1});
        return;
    }
    glColor3f(color.r,color.g,color.b);
    glNormal3f(0,0,1);
    glBegin(GL_QUADS);
    glVertex3f(center.x-width*.5f,center.y-height*.5f,center.z);
    glVertex3f(center.x+width*.5f,center.y-height*.5f,center.z);
    glVertex3f(center.x+width*.5f,center.y+height*.5f,center.z);
    glVertex3f(center.x-width*.5f,center.y+height*.5f,center.z);
    glEnd();
}

void drawShopScarf(float x, float y, float z) {
    drawBox({x,y,z},{.24f,.72f,.035f},deepRed);
    for (float d : {-.31f,-.21f,.21f,.31f}) {
        drawVerticalPanel({x,y+d,z+.020f},.23f,.068f,white);
    }
}

void drawCap(float x, float y, float z) {
    Mesh crown;
    addWedge(crown, {{{x-.16f,z-.12f},{x+.16f,z-.12f},{x+.15f,z+.127f},{x-.15f,z+.127f}}},
             y,y+.13f);
    drawMesh(crown,red);
    drawPaving({{x,z+.14f},{.28f,.24f}},y+.0505f,graphite);
    drawVerticalPanel({x,y+.027f,z+.26f},.28f,.047f,graphite);
}

void drawFoldedKit(float x, float y, float z, glm::vec3 cloth) {
    drawPaving({{x,z},{.40f,.30f}},y+.054f,cloth);
    drawVerticalPanel({x,y+.027f,z+.15f},.40f,.054f,cloth);
    drawPaving({{x,z+.057f},{.34f,.048f}},y+.056f,white);
    drawPaving({{x-.10f,z-.033f},{.074f,.067f}},y+.057f,white);
}

void drawWindowMannequin(float x, glm::vec3 kit, glm::vec3 trim) {
    drawPaving({{x,3.98f},{.93f,.64f}},.127f,graphite);
    for (float side : {-1.0f,1.0f}) {
        drawBox({x+side*.135f,.36f,4.02f},{.14f,.44f,.16f},metal);
        drawBox({x+side*.14f,.63f,4.02f},{.23f,.24f,.22f},kit);
        drawBox({x+side*.135f,.17f,4.08f},{.18f,.09f,.26f},graphite);
    }
    drawBox({x,1.20f,4.03f},{.60f,.83f,.25f},kit);
    drawJersey(x,1.26f,kit,trim,4.19f);
    const ScopedMatrix head;
    glTranslatef(x,1.94f,4.03f);
    glScalef(1,1.17f,.94f);
    glColor3f(.63f,.55f,.49f);
    citylab::shapes::sphere(.135f,6,3);
}

void drawShopEntry(GLuint signs) {
    constexpr float front = 5.025f;
    for (float side : {-1.0f,1.0f}) {
        const float windowX = side*4.65f;
        drawVerticalPanel({windowX,2.50f,front},.082f,.91f,metal);
        drawVerticalPanel({windowX,1.17f,front},6.49f,.070f,white);
        drawVerticalPanel({windowX,2.95f,front},6.49f,.095f,metal);
        drawVerticalPanel({windowX,2.05f,front},6.49f,.048f,metal);
        drawVerticalPanel({side*1.35f,2.05f,front},.08f,1.90f,white);

        // Both glazed leaves are held open against the reveals.
        const ScopedMatrix door;
        glTranslatef(side*1.32f,0,4.89f);
        glRotatef(side*85.0f,0,1,0);
        const float leaf = -side*.58f;
        drawVerticalPanel({leaf,2.79f,0},1.20f,.075f,metal);
        drawVerticalPanel({leaf,.205f,0},1.20f,.10f,graphite);
        drawVerticalPanel({leaf*2,1.52f,0},.072f,2.56f,metal);
        drawBox({leaf*1.81f,1.17f,.042f},{.055f,.31f,.066f},metal);
    }
    drawBox({0,2.947f,5.08f},{2.5f,.045f,.24f},white);
    drawWayfinding(signs,Wayfinding::Hours,{1.71f,2.38f,front+.008f},.69f,.31f);
    drawWayfinding(signs,Wayfinding::Matchday,{-3.62f,2.61f,front+.009f},1.75f,.40f);
    drawPaving({{0,4.81f},{2.29f,.32f}},.126f,deepRed);
}

void drawShopDisplays(GLuint signs) {
    drawPaving({{0,0},{2.4f,9.3f}},.123f, {.67f,.68f,.70f});
    for (float x : {-5.6f,-2.8f,0.0f,2.8f,5.6f}) {
        drawBox({x,3.71f,0},{.09f,.06f,7.8f},white);
    }

    // The rear apparel wall and its freestanding rack leave an open centre aisle.
    drawBox({-3.0f,2.57f,-4.18f},{7.4f,.12f,.33f},graphite);
    drawBox({-3.0f,1.0f,-4.18f},{7.4f,.10f,.65f},metal);
    drawWayfinding(signs,Wayfinding::Kits,{-3,2.92f,-4.31f},2.4f,.32f);
    drawJersey(-5.47f,1.87f,red,white,-4.07f);
    drawJersey(-3.10f,1.87f,white,red,-4.07f);
    drawJersey(-.75f,1.87f,blue,white,-4.07f);
    for (float x : {-5.1f,-3.1f,-1.1f}) {
        drawFoldedKit(x,1.054f,-4.13f,x < -3 ? red : white);
    }
    drawWayfinding(signs,Wayfinding::JerseyPrice,{-4.53f,1.03f,-3.846f},.70f,.16f);
    for (float x : {-3.95f,-2.25f}) {
        drawBox({x,1.41f,.4f},{.055f,1.07f,.055f},metal);
    }
    drawBox({-3.1f,1.96f,.40f},{1.78f,.055f,.065f},metal);
    drawFoldedKit(-3.09f,.995f,.43f,red);
    drawPaving({{-3.1f,.40f},{2.36f,1.15f}},.99f,white);

    {
        const ScopedMatrix scarfRack;
        glTranslatef(-6.3f,0,-1.15f);
        glRotatef(90,0,1,0);
        drawBox({0,1.96f,0},{2.30f,.065f,.08f},metal);
        drawWayfinding(signs,Wayfinding::Scarves,{0,2.25f,.10f},1.42f,.27f);
        for (float x : {-.63f,.63f}) drawShopScarf(x,1.54f,.045f);
        drawWayfinding(signs,Wayfinding::ScarfPrice,{.52f,1.0f,.568f},.57f,.15f);
    }

    drawBox({3.1f,1.00f,.40f},{2.43f,.10f,1.19f},metal);
    drawBox({2.43f,1.114f,.42f},{.29f,.128f,.25f},graphite);
    drawShopBall(2.43f,1.334f,.42f);
    drawWayfinding(signs,Wayfinding::BallPrice,{2.47f,1.0f,1.001f},.67f,.13f);
    drawCap(3.13f,1.05f,.52f);
    drawBox({3.83f,1.16f,.46f},{.36f,.22f,.30f},deepRed);
    drawBox({3.83f,1.24f,.615f},{.22f,.06f,.012f},white);

    drawBox({6.57f,.44f,1.95f},{1.55f,.64f,.85f},graphite);
    drawBox({6.57f,2.23f,1.95f},{1.62f,.22f,.92f},metal);
    drawWayfinding(signs,Wayfinding::Footballs,{6.57f,2.23f,2.416f},1.57f,.19f);
    drawBox({7.31f,1.49f,1.95f},{.06f,1.47f,.84f},graphite);
    for (float y : {1.12f,1.61f}) {
        drawBox({6.57f,y,1.95f},{1.49f,.05f,.79f},metal);
        if (y > 1.5f) drawShopBall(6.15f,y+.195f,1.82f);
    }
    for (float z : {1.54f,2.36f}) {
        drawBox({5.82f,1.49f,z},{.06f,1.47f,.06f},metal);
    }


}

void drawFanShop(const Footprint& shop, GLuint signs, const StadiumTextures& textures) {
    const ScopedMatrix storefront;
    glTranslatef(shop.center.x, 0, shop.center.y);
    const float scale = shop.size.x / fanShopSize.x;
    glScalef(scale, scale, scale);

    drawClerestories(8,5,2.55f);
    drawBox({0, 0.059f, 0}, {16, 0.118f, 10}, palette::concrete);
    drawTiledGround({{0,0},{16,10}}, .12f, palette::concrete, textures.wood, 1.8f);
    for (std::size_t i = 0; i < shopObstacles.size(); ++i) {
        const auto& box = shopObstacles[i];
        // Both storefront panes and the cabinet have continuous collision.
        if (i == 3 || i == 4 || i == 9) continue;
        if (i < 3) drawBuildingWall(box, scale, textures.concrete);
        else drawBox(box.center, box.size, box.color);
    }
    drawBox({0, 3.95f, 0}, {16.4f, 0.30f, 10.4f}, palette::steel);
    drawSheetRoof({0, 4.15f, 0}, {16.4f, 0.12f, 10.4f}, scale, textures.roof);
    drawBuildingWall({{0,3.50f,4.92f},{16,.78f,.42f},palette::facadeRed}, scale, 0, 1.5f/scale);
    drawWayfinding(signs,Wayfinding::FanShop,{0,3.52f,5.144f},6.6f,.63f);
    drawBox({0, 3.03f, 5.14f}, {16.4f, 0.16f, 0.84f}, palette::facadeWhite);

    for (const float x : {-4.65f, 4.65f}) {
        drawBuildingWall({{x,.54f,4.87f},{6.70f,.85f,.26f},palette::facadeRed}, scale, 0, 1.5f/scale);
        drawBox({x, 1.08f, 4.75f}, {6.70f, 0.12f, 0.50f}, palette::facadeWhite);
    }
    for (const float x : {-7.88f, -1.42f, 1.42f, 7.88f}) {
        drawBox({x, 2.03f, 4.88f}, {0.24f, 1.85f, 0.25f}, palette::facadeWhite);
    }
    drawJersey(-6.55f, 2.02f, palette::facadeRed, palette::facadeWhite);
    drawWindowMannequin(-5.60f,red,white);
    drawWindowMannequin( 5.08f,white,red);
    drawJersey(-4.65f, 2.02f, palette::facadeWhite, palette::facadeRed);
    drawJersey(-2.75f, 2.02f, windowGlass, palette::facadeWhite);

    drawShopScarf(3.35f,2.40f,4.75f);
    drawShopScarf(4.65f,2.40f,4.75f);
    drawShopScarf(5.95f,2.40f,4.75f);
    drawBox({4.65f, 1.63f, 4.73f}, {4.45f, 0.09f, 0.43f}, palette::facadeWhite);
    for (const float x : {3.15f,4.65f}) drawCap(x,1.68f,4.72f);
    drawShopBall(6.15f, 1.85f, 4.73f);
    drawShopDisplays(signs);
    drawShopEntry(signs);

}

struct ParkedCar {
    int row;
    int stall;
    int model;
    glm::vec3 color;
};

struct CarModel {
    float width, length, hood, cabinHeight, cabinRear, cabinFront;
};

constexpr CarModel carModels[]{
    {1.76f,4.35f,.48f,.62f,.60f,.13f},  // Sedan
    {1.73f,3.83f,.47f,.71f,.79f,.21f},  // Hatchback
    {1.91f,4.51f,.63f,.73f,.80f,.29f},  // SUV
    {1.88f,4.40f,.37f,.48f,.47f,.07f},  // Sports car
};

constexpr ParkedCar parkedCars[]{
    {-1,1,1,blue}, {-1,3,3,red}, {-1,5,0,white},
    {1,0,1,white},
    {1,4,0,{.45f,.48f,.53f}}, {1,5,3,{.82f,.55f,.13f}},
};

constexpr float carWheelRadius = .28f;
constexpr int movingCarModel = 1;
constexpr glm::vec3 movingCarPaint{.12f,.33f,.54f};

template<class Point>
void addCarLenses(Mesh& mesh, const CarModel& model, bool rear, const Point& point) {
    const float w = model.width*.5f, l = model.length*.5f, y = .22f+model.hood;
    for (float side : {-1.f,1.f}) {
        const float a = (side < 0 ? -.92f : .45f)*w;
        const float b = (side < 0 ? -.45f : .92f)*w;
        if (rear) addQuad(mesh,point(b,y,-l+.053f),point(a,y,-l+.053f),
                         point(a,y+.09f,-l+.075f),point(b,y+.09f,-l+.075f));
        else addQuad(mesh,point(a,y,l-.073f),point(b,y,l-.073f),
                     point(b,y+.09f,l-.100f),point(a,y+.09f,l-.100f));
    }
}

glm::vec3 lensColor(bool rear) {
    return rear ? glm::vec3{.66f,.04f,.06f} : glm::vec3{.9f,.87f,.76f};
}

void drawMovingLenses(bool rear) {
    Mesh mesh;
    addCarLenses(mesh,carModels[movingCarModel],rear,[](float x,float y,float z) {
        return glm::vec3{x,y,z};
    });
    drawMesh(mesh,lensColor(rear));
}

void drawWheel(float x, float z, float side) {
    constexpr int sides = 6;
    constexpr float radius = carWheelRadius;
    Mesh rubber, rim;
    const auto point = [&](int i, float offset, float r) {
        const auto p = ovalPoint({r, r}, glm::two_pi<float>() * (i % sides) / sides);
        return glm::vec3{x + offset, radius + p.x, z + p.y};
    };
    const auto triangle = [&](Mesh& mesh, glm::vec3 a, glm::vec3 b, glm::vec3 c) {
        if (side > 0) addTriangle(mesh, a, b, c);
        else addTriangle(mesh, a, c, b);
    };
    for (int i = 0; i < sides; ++i) {
        const auto a = point(i+1, 0, radius), b = point(i, 0, radius);
        const auto c = point(i, -.16f*side, radius), d = point(i+1, -.16f*side, radius);
        const auto radial = [&](glm::vec3 p) -> SurfaceVertex {
            return {p, glm::normalize(glm::vec3{0, p.y-radius, p.z-z})};
        };
        if (side > 0) {
            addSmoothTriangle(rubber, radial(a), radial(b), radial(c));
            addSmoothTriangle(rubber, radial(a), radial(c), radial(d));
        } else {
            addSmoothTriangle(rubber, radial(a), radial(c), radial(b));
            addSmoothTriangle(rubber, radial(a), radial(d), radial(c));
        }

    }
    for (int i = 1; i < sides - 1; ++i)
        triangle(rubber,point(0,0,radius),point(i,0,radius),point(i+1,0,radius));
    for (int i = 1; i < sides - 1; ++i)
        triangle(rim, point(0,.002f*side,.18f), point(i,.002f*side,.18f), point(i+1,.002f*side,.18f));
    drawMesh(rubber, graphite);
    const ScopedMaterial finish{polished};
    drawMesh(rim, {.60f,.64f,.69f});
}

void drawCar(int modelIndex, glm::vec3 paint, bool drawWheels = true) {
    const auto& model = carModels[modelIndex];
    const float w = model.width*.5f, l = model.length*.5f;
    Mesh body, cabin, glazing, bumper, mirrors, plates;
    auto ring = [](float width, float y, float rear, float front) -> std::array<glm::vec3,4> {
        return {{{-width,y,rear},{width,y,rear},{width,y,front},{-width,y,front}}};
    };
    auto shell = [](Mesh& mesh, const auto& base, const auto& top) {
        for (int i = 0; i < 4; ++i) {
            const int j = (i+1)%4;
            addQuad(mesh, base[j], base[i], top[i], top[j]);
        }
    };
    const auto sill = ring(w*.98f,.30f,-l,l);
    const auto belt = ring(w,.35f+model.hood,-l+.10f,l-.13f);
    const float rearDeck = -l*.66f, hoodStart = l*.46f;
    auto skin = belt;
    for (auto& p : skin) p.y -= .036f;
    const auto cross = [&](float z, float height, float side) { return glm::vec3{side*w,height,z}; };
    const auto cap = [&](float a,float ya,float b,float yb) {
        addQuad(body,cross(a,ya,-1),cross(b,yb,-1),cross(b,yb,1),cross(a,ya,1));
    };
    shell(body,sill,skin);
    cap(skin[0].z,skin[0].y,rearDeck,belt[0].y);
    cap(rearDeck,belt[0].y,hoodStart,belt[0].y);
    cap(hoodStart,belt[0].y,skin[2].z,skin[2].y);
    for (float side : {-1.f,1.f}) {
        const auto sideQuad = [&](float a,float b,float ya,float yb) {
            auto p = cross(a,skin[0].y,side), q = cross(b,skin[0].y,side);
            auto r = cross(b,yb,side), s = cross(a,ya,side);
            if (side < 0) addQuad(body,p,q,r,s);
            else addQuad(body,s,r,q,p);
        };
        sideQuad(skin[0].z,rearDeck,skin[0].y,belt[0].y);
        sideQuad(rearDeck,hoodStart,belt[0].y,belt[0].y);
        sideQuad(hoodStart,skin[2].z,belt[0].y,skin[2].y);
    }
    const auto window = ring(w*.90f,belt[0].y+.012f,-l*.87f,l*.50f);
    const auto roof = ring(w*.71f,belt[0].y+model.cabinHeight,-l*model.cabinRear,l*model.cabinFront);
    shell(glazing,window,roof);
    addQuad(cabin,roof[3],roof[2],roof[1],roof[0]);
    for (float side : {-1.0f,1.0f}) {
        const float x = side*w;
        addQuad(cabin,{x*.905f,window[0].y,-.19f},{x*.905f,window[0].y,-.11f},
                {x*.715f,roof[0].y,-.15f},{x*.715f,roof[0].y,-.23f});
        const glm::vec3 mirror{x*1.10f,window[0].y+.09f,l*.38f};
        const auto inner = mirror - glm::vec3{side*.19f,.065f,0};
        const std::array<glm::vec3, 4> points{{inner, mirror+glm::vec3{0,.025f,.070f},
            mirror+glm::vec3{0,.034f,-.076f}, mirror+glm::vec3{0,-.045f,.013f}}};
        for (int i = 0; i < 4; ++i) {
            auto a = points[(i+1)%4], b = points[(i+2)%4], c = points[(i+3)%4];
            if (glm::dot(glm::cross(b-a,c-a),points[i]-a) > 0) std::swap(b,c);
            addTriangle(mirrors,a,b,c);
        }
        const float sillX = side*w*1.003f;
        if (!showingNormals()) {
            glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
            glDisable(GL_LIGHTING);
            glColor3f(.15f,.17f,.20f);
            glBegin(GL_LINE_STRIP);
            glVertex3f(sillX,belt[0].y-.03f,l*.44f);
            glVertex3f(sillX,belt[0].y-.30f,l*.32f);
            glVertex3f(sillX,belt[0].y-.30f,-l*.42f);
            glVertex3f(sillX,belt[0].y-.03f,-l*.53f);
            glEnd();
            glColor3f(.71f,.74f,.79f);
            glBegin(GL_LINES);
            glVertex3f(sillX,belt[0].y-.11f,-l*.18f);
            glVertex3f(sillX,belt[0].y-.11f,-l*.29f);
            glEnd();
            glPopAttrib();
        }
        if (drawWheels)
            for (float z : {-l*.61f,l*.61f}) drawWheel(x+.015f*side,z,side);

    }
    for (float side : {-1.0f,1.0f}) {
        const float z = side*(l+.015f);
        const auto panel = [&](Mesh& mesh, float x, float bottom, float top, float faceZ) {
            addQuad(mesh, {-side * x, bottom, faceZ}, {side * x, bottom, faceZ},
                    {side * x, top, faceZ}, {-side * x, top, faceZ});
        };
        panel(bumper, w * .95f, .30f, .43f, z);
        panel(plates, .15f, .342f, .407f, z + side * .006f);
    }
    {
        const ScopedMaterial finish{polished};
        drawMesh(body, paint);
        drawMesh(cabin, paint);
        drawMesh(mirrors, paint);
        if (modelIndex == 3) {
            drawBox({0,belt[0].y+.12f,-l*.85f},{w*1.76f,.26f,.064f},graphite);
            drawBox({0,belt[0].y+.264f,-l*.85f},{w*1.84f,.051f,.22f},paint);
        } else if (modelIndex == 2) {
            for (float side : {-1.f,1.f}) {
                drawBox({side*w*.55f,roof[0].y+.034f,(roof[0].z+roof[2].z)*.5f},
                        {.063f,.068f,(roof[2].z-roof[0].z)*.89f},{.62f,.67f,.71f});
            }
        }
    }
    { const ScopedMaterial finish{polished}; drawMesh(glazing, {.11f, .18f, .23f}); }
    drawMesh(bumper, graphite);
    drawMesh(plates,{.80f,.84f,.88f});
    drawVerticalPanel({0,belt[0].y-.17f,l-.067f},w*.70f,.077f,graphite);
}

constexpr glm::vec3 parkingAsphalt{.23f,.25f,.28f};
constexpr float asphaltHeight = .126f;

template<std::size_t N>
void drawParkingCurb(const std::array<glm::vec2,N>& edge) {
    constexpr float width = .20f;
    const auto normal = [&](std::size_t segment) {
        const auto d = glm::normalize(edge[segment+1]-edge[segment]);
        return glm::vec2{d.y,-d.x};
    };
    const auto outer = [&](std::size_t i) {
        if (i == 0) return edge[i]+width*normal(0);
        if (i == N-1) return edge[i]+width*normal(i-1);
        const auto a = normal(i-1), b = normal(i);
        return edge[i]+width*(a+b)/(1+glm::dot(a,b));
    };
    const auto vertex = [](glm::vec2 p, float y) { return glm::vec3{p.x,y,p.y}; };
    Mesh bevel, face;
    for (std::size_t i = 1; i < N; ++i) {
        const auto a = outer(i-1), b = outer(i);
        addQuad(bevel,vertex(edge[i-1],asphaltHeight),vertex(edge[i],asphaltHeight),
                vertex(b,.215f),vertex(a,.215f));
        addQuad(face,vertex(a,.215f),vertex(b,.215f),vertex(b,.013f),vertex(a,.013f));
    }
    drawMesh(bevel,{.61f,.62f,.60f});
    drawMesh(face,{.48f,.49f,.47f});
}

void drawParkingPavement(const Footprint& parking, GLuint asphalt) {
    const ScopedMatrix frame;
    const float scale = parking.size.x/20.0f;
    glTranslatef(parking.center.x,0,parking.center.y);
    glScalef(scale,1,scale);

    drawTiledGround({{0,0},{20,18}},asphaltHeight,parkingAsphalt,asphalt,4.0f,3.0f);
    drawPaving({{-11,0},{2,3.2f}},asphaltHeight,palette::paving);
    drawParkingCurb(std::array<glm::vec2,4>{{{-10,-1.6f},{-10,-9},{10,-9},{10,-3}}});
    drawParkingCurb(std::array<glm::vec2,4>{{{10,3},{10,9},{-10,9},{-10,1.6f}}});
}

// The city hedge opens only at the front gate. Reserve its left four metres
// for pedestrians and sweep two three-metre lanes around the shop.
void drawAccessRoad(GLuint signs, float scale, GLuint asphalt) {
    const ScopedMatrix road;
    glScalef(scale,1,scale);
    const auto strip = [asphalt](float x,float z,float w,float d) {
        drawTiledGround({{x,z},{w,d}},asphaltHeight,parkingAsphalt,asphalt,4.0f);
    };
    strip(2,49.5f,6,1);
    strip(37.5f,43,59,6);
    strip(74,10,6,52);
    const auto bend = [asphalt](glm::vec2 center,float radius,float start) {
        std::array<glm::vec2,parkingBendSegments+1> outer{},inner{};
        Mesh surface;
        const auto at = [](glm::vec2 p) { return glm::vec3{p.x,asphaltHeight,p.y}; };
        for (int i=0;i<=parkingBendSegments;++i) {
            const float a = glm::radians(start+90.f*i/parkingBendSegments);
            outer[i] = center + ovalPoint(glm::vec2{radius+3},a);
            inner[parkingBendSegments-i] = center + ovalPoint(glm::vec2{radius-3},a);
            if (i) addQuad(surface,at(outer[i-1]),at(inner[parkingBendSegments+1-i]),
                           at(inner[parkingBendSegments-i]),at(outer[i]));
        }
        mapGroundUv(surface, 4.0f);
        drawTexturedMesh(surface,parkingAsphalt,asphalt);
        drawParkingCurb(outer);
        drawParkingCurb(inner);
    };
    bend({8,49},6,180);
    bend({67,36},7,0);
    bend({67,-16},7,-90);
    for (float s : {-1.f,1.f}) {
        drawBox({37.5f,.112f,43+s*3.1f},{59,.21f,.20f},metal);
        drawBox({74+s*3.1f,.112f,-13.25f},{.20f,.21f,5.5f},metal);
        drawBox({74+s*3.1f,.112f,13.75f},{.20f,.21f,44.5f},metal);
    }
    // Flush crossing from the public spine to the pay station.
    drawPaving({{58,-9.5f},{26,2}},.126f,palette::paving);
    drawPaving({{77.95f,-9.5f},{1.9f,2}},.143f,palette::paving);
    drawPaving({{78.45f,-5.75f},{.9f,5.5f}},.143f,palette::paving);
    for (int i=0;i<8;++i) drawPaving({{71.45f+.73f*i,-9.5f},{.36f,2}},.134f,white);
    for (int i=0;i<14;++i) {
        drawPaving({{11+4.f*i,43},{2,.10f}},.14f,white);
        if (i != 1) drawPaving({{74,-14+3.7f*i},{.10f,1.8f}},.14f,white);
    }
    const auto arrow = [](float x,float z,float yaw) {
        const ScopedMatrix frame;
        glTranslatef(x,.146f,z);
        glRotatef(yaw,0,1,0);
        drawPaving({{-.5f,0},{1.6f,.25f}},0,white);
        Mesh head;
        addTriangle(head,{1.27f,0,0},{.3f,0,-.62f},{.3f,0,.62f});
        drawMesh(head,white);
    };
    for (float x : {12.f,38.f,63.f}) {
        arrow(x,44.5f,0);
        arrow(x,41.5f,180);
    }
    for (float z : {-12.f,10.f,32.f}) {
        arrow(75.5f,z,90);
        arrow(72.5f,z,-90);
    }
    arrow(3.4f,48.5f,70);
    arrow(.6f,48.3f,-110);
    const auto marker = [&](float x,float z,float yaw,Wayfinding label) {
        const ScopedMatrix face;
        glTranslatef(x,0,z);
        glRotatef(yaw,0,1,0);
        drawBox({0,1.1f,0},{.12f,2.2f,.12f},graphite);
        drawBox({0,2.27f,0},{3.6f,.65f,.16f},graphite);
        drawWayfinding(signs,label,{0,2.27f,.088f},3.54f,.60f,false);
    };
    marker(8.5f,47.5f,-45,Wayfinding::Entry);
    marker(69.25f,-16.f,-135,Wayfinding::Exit);
}

void drawParkingGround(const Footprint& parking, GLuint signs, GLuint asphalt) {
    const float scale = parking.size.x / 20.0f;
    const auto local = [&](float x, float z) { return parking.center+glm::vec2{x,z}*scale; };
    const auto mark = [&](float x, float z, float w, float d, glm::vec3 paint = white) {
        drawPaving({local(x,z),glm::vec2{w,d}*scale},.142f,paint);
    };

    drawParkingPavement(parking, asphalt);
    for (int row : {-1,1}) {
        for (int i = 0; i <= 6; ++i) mark(-8.4f+3*i,6.0f*row,.105f,5.1f);
        mark(.6f,8.52f*row,18.0f,.11f);
        for (int i = 0; i < 6; ++i) {
            const auto location = parkingStallCenter(parking,row,i);
            const ScopedMatrix number;
            glTranslatef(location.x,.147f,parking.center.y+row*3.86f*scale);
            glRotatef(row > 0 ? 180.0f : 0.0f,0,1,0);
            glRotatef(-90,1,0,0);
            const int index = static_cast<int>(Wayfinding::Stall01) + (row > 0 ? 6 : 0) + i;
            drawWayfinding(signs,static_cast<Wayfinding>(index),{},.73f*scale,.37f*scale,false);
        }
    }
    mark(-6.9f,-6.0f,2.7f,4.80f,blue);
    {
        const auto symbol = local(-6.9f,-5.58f);
        const ScopedMatrix wheelchair;
        glTranslatef(symbol.x,.148f,symbol.y);
        glScalef(scale,scale,scale);
        glColor3f(1,1,1);
        glNormal3f(0,1,0);
        glBegin(GL_LINE_STRIP);
        for (int i = 0; i <= 8; ++i) {
            const auto p = ovalPoint({.34f,.34f},.2f+i*.54f);
            glVertex3f(p.x-.08f,0,p.y-.10f);
        }
        glEnd();
        glBegin(GL_LINE_STRIP);
        glVertex3f(.03f,0,-.35f); glVertex3f(.03f,0,.03f);
        glVertex3f(.28f,0,.03f); glVertex3f(.46f,0,.29f);
        glEnd();
        drawPaving({{.03f,-.47f},{.13f,.13f}},.001f,white);
    }
    for (int i = 0; i < 5; ++i) mark(-9.2f,-1.2f+.6f*i,1.5f,.27f);
    for (float x : {-4.8f,0.f,4.8f}) mark(x,0,1.75f,.08f,metal);
    for (float side : {-1.0f,1.0f}) {
        const auto p = local(side*4.8f,side*1.35f);
        Mesh arrow;
        const auto tip = p+glm::vec2{side*.78f,0}*scale;
        addTriangle(arrow,{tip.x,.146f,tip.y},
                    {tip.x-side*.47f*scale,.146f,tip.y-.38f*scale},
                    {tip.x-side*.47f*scale,.146f,tip.y+.38f*scale});
        drawMesh(arrow,white);
        mark(side*4.8f-.18f*side,side*1.35f,1.06f,.18f);
    }
}

void drawParking(const Footprint& parking, GLuint signs) {
    const float scale = parking.size.x / 20.0f;
    const auto local = [&](float x, float z) { return parking.center + glm::vec2{x, z} * scale; };
    for (const auto& car : parkedCars) {
        const ScopedMatrix parked;
        const auto p = parkingStallCenter(parking,car.row,car.stall);
        glTranslatef(p.x,.143f,p.y);
        glRotatef(car.row > 0 ? 0.0f : 180.0f,0,1,0);
        glScalef(scale,scale,scale);
        const auto& model = carModels[car.model];
        drawUnderbodyShade(.0015f/scale,{model.width*.91f,model.length*.91f});
        drawCar(car.model,car.color);
    }
    for (int row : {-1,1}) {
        for (int stall = 0; stall < 6; ++stall) {
            if (row < 0 && stall == 0) continue;
            const auto p = parkingStallCenter(parking,row,stall) + glm::vec2{0,row*2.35f*scale};
            drawPaving({p,{1.50f*scale,.24f*scale}},.198f,metal);
            const ScopedMatrix stop;
            glTranslatef(p.x,.162f,p.y-row*.12f*scale);
            glRotatef(row > 0 ? 0.0f : 180.0f,0,1,0);
            drawVerticalPanel({},1.50f*scale,.07f,graphite);
        }
    }
    const auto kiosk = local(20.75f,18);
    drawPaving({local(20.625f,17),{.75f*scale,4.f*scale}},.143f,palette::paving);
    drawBox({kiosk.x,.73f,kiosk.y},{.44f,1.18f,.31f},graphite);
    drawWayfinding(signs,Wayfinding::Pay,{kiosk.x,1.13f,kiosk.y+.159f},.415f,.24f);
    drawVerticalPanel({kiosk.x,.91f,kiosk.y+.159f},.28f,.10f,glassHighlight);
    drawVerticalPanel({kiosk.x,.71f,kiosk.y+.159f},.22f,.035f,metal);
    for (const auto offset : parkingLampOffsets) {
        const auto lamp = local(offset.x,offset.y);
        { const ScopedMaterial finish{polished}; drawBox({lamp.x,1.71f,lamp.y},{.105f,3.15f,.105f},metal); }
        drawBox({lamp.x,3.31f,lamp.y},{.47f,.13f,.28f},graphite);
    }
    const auto accessible = local(-6.9f,-8.77f);
    drawBox({accessible.x,.75f,accessible.y},{.08f,1.45f,.08f},metal);
    drawWayfinding(signs,Wayfinding::Accessible,{accessible.x,1.47f,accessible.y+.045f},1.48f,.32f,false);
}

void drawBroadcastVan(GLuint signs) {
    const ScopedMatrix frame;
    glTranslatef(broadcastVan.center.x,0,broadcastVan.center.z);
    constexpr auto paint = palette::facadeWhite;

    drawBox({0,.64f,-.02f},{1.98f,.64f,4.89f},paint);
    drawBox({0,1.48f,-1.32f},{1.98f,1.04f,2.24f},paint);
    drawBox({0,1.97f,.415f},{1.82f,.06f,1.23f},paint);

    QuadMesh panels;
    addQuad(panels,{-.99f,.96f,2.43f},{.99f,.96f,2.43f},
            {.99f,1.12f,1.68f},{-.99f,1.12f,1.68f});
    addQuad(panels,{-.99f,1.12f,1.68f},{.99f,1.12f,1.68f},
            {.99f,1.12f,-.20f},{-.99f,1.12f,-.20f});
    Mesh hoodCheeks;
    addTriangle(hoodCheeks,{.99f,.96f,1.68f},{.99f,1.12f,1.68f},{.99f,.96f,2.43f});
    addTriangle(hoodCheeks,{-.99f,.96f,2.43f},{-.99f,1.12f,1.68f},{-.99f,.96f,1.68f});
    drawMesh(hoodCheeks,paint);
    for (int i : {1,2}) {
        const auto& pane = vanPanes[i];
        addQuad(panels,pane[0]-glm::vec3{0,.16f,0},pane[1]-glm::vec3{0,.16f,0},pane[1],pane[0]);
    }
    drawMesh(panels,paint);

    drawBox({0,.39f,2.44f},{1.99f,.15f,.15f},graphite);
    drawVerticalPanel({0,.71f,2.427f},.94f,.19f,graphite);
    drawVerticalPanel({0,.73f,2.429f},.79f,.025f,metal);
    drawWayfinding(signs,Wayfinding::TechnicalBay,{0,.45f,2.517f},.83f,.13f,false);

    QuadMesh pillars;
    for (float side : {-1.f,1.f}) {
        const auto column = [&](float x, float y, float z) { return glm::vec3{side*x,y,z}; };
        const auto a = column(.91f,1.12f,1.681f), b = column(.99f,1.12f,1.681f);
        const auto c = column(.91f,1.94f,1.031f), d = column(.85f,1.94f,1.031f);
        if (side > 0) addQuad(pillars,a,b,c,d);
        else addQuad(pillars,b,a,d,c);
        drawBox(column(1.04f,1.28f,1.30f),{.16f,.15f,.20f},graphite);
        drawVerticalPanel(column(.73f,.76f,2.428f),.35f,.15f,{.84f,.88f,.88f});
        drawBox(column(1.0f,1.25f,-1.32f),{.018f,.21f,2.08f},palette::facadeRed);
        for (float z : {-1.64f,1.56f}) drawWheel(1.06f*side,z,side);

        const float seat = side*.46f;
        drawBox({seat,1.18f,.17f},{.55f,.11f,.48f},graphite);
        drawBox({seat,1.41f,-.035f},{.55f,.49f,.10f},graphite);
    }
    drawMesh(pillars,paint);

    drawBox({0,1.18f,1.23f},{1.73f,.14f,.38f},graphite);
    const ScopedMatrix wheel;
    glTranslatef(-.46f,1.36f,1.04f);
    glRotatef(-24.f,1,0,0);
    if (!showingNormals()) {
        glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
        glDisable(GL_LIGHTING);
        glColor3fv(&graphite.x);
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < 12; ++i) {
            const auto p = ovalPoint({.16f,.16f},glm::two_pi<float>()*i/12);
            glVertex3f(p.x,p.y,0);
        }
        glEnd();
        glBegin(GL_LINES);
        glVertex3f(-.13f,0,0); glVertex3f(.13f,0,0);
        glVertex3f(0,-.13f,0); glVertex3f(0,0,.18f);
        glEnd();
        glPopAttrib();
    }
}

void drawBroadcastVanGlass(glm::vec3 eye) {
    const ScopedMatrix frame;
    const glm::vec3 origin{broadcastVan.center.x,0,broadcastVan.center.z};
    glTranslatef(origin.x,0,origin.z);
    eye -= origin;
    auto sorted = vanPanes;
    const auto distance = [&](const VanPane& pane) {
        const auto delta = (pane[0]+pane[2])*.5f-eye;
        return glm::dot(delta,delta);
    };
    std::sort(sorted.begin(),sorted.end(),[&](const auto& a,const auto& b) {
        return distance(a) > distance(b);
    });
    glColor4f(.29f,.46f,.58f,.24f);
    glBegin(GL_QUADS);
    for (const auto& pane : sorted) {
        auto normal = glm::normalize(glm::cross(pane[1]-pane[0],pane[3]-pane[0]));
        if (glm::dot(normal,eye-pane[0]) < 0.f) normal = -normal;
        glNormal3fv(&normal.x);
        for (const auto& p : pane) glVertex3fv(&p.x);
    }
    glEnd();
}

void drawOperationsCenter(const Footprint& operations, const StadiumTextures& textures, GLuint signs) {
    const ScopedMatrix building;
    const float scale = operations.size.x / operationsCenterSize.x;
    placeOperations(operations);
    drawBox({0,.06f,0},{12,.12f,8},palette::concrete);
    for (std::size_t i = 0; i < operationsObstacles.size(); ++i) {
        const auto& box = operationsObstacles[i];
        if (i == 4) {
            // The original full-height collider also represents the glazing.
            drawBuildingWall({{-1.325f,.63f,3.84f},{3.25f,1.02f,.32f},box.color},scale,textures.concrete);
        } else if (i < 6) drawBuildingWall(box,scale,textures.concrete);
        else drawBox(box.center,box.size,box.color);
    }
    drawSheetRoof({0,3.88f,.06f},{12.38f,.23f,8.30f},scale,textures.roof);
    drawBox({0,3.58f,4.00f},{12.34f,.55f,.30f},palette::facadeRed);
    drawBox({0,3.23f,4.05f},{12.33f,.12f,.41f},palette::facadeWhite);
    drawBox({-4.05f,2.93f,3.84f},{2.30f,.64f,.32f},palette::facadeWhite);
    for (float x : {-2.92f,-1.31f,.30f,4.80f})
        drawBox({x,2.16f,3.92f},{.10f,2.06f,.23f},palette::steel);
    drawWayfinding(signs,Wayfinding::TechnicalBay,{2.56f,2.93f,3.99f},3.55f,.33f,false);

    drawBox({2.55f,4.40f,1.65f},{.25f,.82f,.25f},palette::steel);

    // The shutter is parked overhead, leaving the vehicle and kit visible.
    drawBox({2.56f,3.07f,3.31f},{4.34f,.22f,1.19f},palette::steel);
    drawBroadcastVan(signs);
    drawBox({4.48f,.64f,-2.46f},{.98f,1.04f,.97f},graphite);
    drawVerticalPanel({4.48f,.66f,-1.972f},.83f,.09f,metal);

    // Operator displays and the equipment rack are visible through the front wall.
    for (float x : {-2.66f,-.84f})
        drawBox({x,1.35f,-1.65f},{1.48f,.64f,.13f},graphite);
    drawVerticalPanel({-1.75f,2.38f,-3.651f},3.0f,.88f,graphite);
    for (float y : {.68f,1.05f,1.42f,1.79f})
        drawVerticalPanel({-.55f,y,-2.826f},1.33f,.09f,metal);

    {
        const ScopedMatrix door;
        const auto p = operationsDoorPivot;  // Hinge in operations center coordinates.
        glTranslatef(p.x, p.y, p.z);  // T(p)
        glRotatef(operationsDoorAngle, 0.0f, 1.0f, 0.0f);  // R
        glTranslatef(-p.x, -p.y, -p.z);  // T(-p)
        drawBox(p + glm::vec3{operationsDoorWidth * 0.5f, 1.27f, 0}, {operationsDoorWidth, 2.28f, 0.10f},
                palette::facadeRed);
        drawBox(p + glm::vec3{1.66f, 1.14f, 0.07f}, {0.13f, 0.08f, 0.10f}, palette::facadeWhite);
    }
}

}  // namespace

glm::mat4 broadcastDishFrame(const Footprint& operations, float seconds) {
    const float scale = operations.size.x/operationsCenterSize.x;
    glm::mat4 frame{1.f};
    frame = glm::translate(frame,{operations.center.x,0,operations.center.y});
    frame = glm::scale(frame,glm::vec3{scale});
    frame = glm::translate(frame,{2.55f,4.86f,1.65f});
    frame = glm::rotate(frame,glm::radians(48.f*std::sin(seconds*.27f)),{0,1,0});
    return glm::rotate(frame,glm::radians(59.f+10.f*std::sin(seconds*.41f)),{1,0,0});
}

void BroadcastDish::init() {
    constexpr int slices = 16, radialSteps = 4;
    const auto point = [](int ring, int slice) -> SurfaceVertex {
        const float u = float(ring)/radialSteps;
        const auto radial = ovalPoint({1,1},glm::two_pi<float>()*(slice%slices)/slices);
        const float slope = 2.f*broadcastDishRim*u/broadcastDishRadius;
        return {{radial.x*u*broadcastDishRadius,broadcastDishRim*u*u,radial.y*u*broadcastDishRadius},
                glm::normalize(glm::vec3{-slope*radial.x,1,-slope*radial.y})};
    };
    for (int i = 0; i < slices; ++i) {
        addSmoothTriangle(reflector_,point(0,i),point(1,i+1),point(1,i));
        for (int ring = 1; ring < radialSteps; ++ring) {
            const auto a = point(ring,i), b = point(ring,i+1);
            const auto c = point(ring+1,i+1), d = point(ring+1,i);
            addSmoothTriangle(reflector_,a,b,c);
            addSmoothTriangle(reflector_,a,c,d);
        }
        addTriangle(reflector_,{0,-.14f,0},point(radialSteps,i).position,point(radialSteps,i+1).position);
    }
    reflectorList_.compile([&] { drawMesh(reflector_,palette::facadeWhite); });
}

void BroadcastDish::draw(const glm::mat4& pose) const {
    const ScopedMatrix frame;
    glMultMatrixf(&pose[0][0]);
    const ScopedMaterial finish{semiGloss};
    if (showingNormals()) drawMesh(reflector_,palette::facadeWhite);
    else reflectorList_.draw([&] { drawMesh(reflector_,palette::facadeWhite); });
    drawBox({0,.28f,0},{.05f,.58f,.05f},palette::steel);
    drawBox({0,.59f,0},{.13f,.12f,.13f},graphite);
}

void drawBroadcastDisplays(const Footprint& operations, GLuint signs, GLuint font,
                           glm::vec2 ball, glm::vec2 camera, int home, int away,
                           int clockSeconds, float goal, float night) {
    if (showingNormals()) return;
    const ScopedMatrix frame;
    placeOperations(operations);
    {
        const ScopedMaterial face{emissive,glm::vec3{.52f,.49f,.48f}*night};
        drawWayfinding(signs,Wayfinding::Broadcast,{-.55f,3.59f,4.158f},8.15f,.47f,false);
    }
    {
        const ScopedMaterial room{emissive,glm::vec3{.34f,.26f,.17f}*night};
        drawVerticalPanel({-1.75f,3.34f,-2.7f},3.0f,.08f,{.77f,.69f,.54f});
    }
    const ScopedMaterial screen{emissive,glm::vec3{.58f,.66f,.72f}*(.24f+.45f*night)};
    drawVerticalPanel({-2.66f,1.35f,-1.579f},1.35f,.53f,{.04f,.16f,.13f});
    drawVerticalPanel({-.84f,1.35f,-1.579f},1.35f,.53f,
                      glm::mix(glm::vec3{.045f,.11f,.17f},glm::vec3{.44f,.045f,.09f},goal));
    drawWayfinding(signs,goal > .1f ? Wayfinding::Matchday : Wayfinding::Broadcast,
                   {-1.75f,2.38f,-3.644f},2.9f,.72f,false);

    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_TEXTURE_BIT | GL_COLOR_BUFFER_BIT);
    glDisable(GL_LIGHTING);
    const auto field = [](glm::vec2 uv) {
        uv = glm::clamp(uv,glm::vec2{-1},glm::vec2{1});
        return glm::vec3{-2.66f+uv.x*.55f,1.35f+uv.y*.19f,-1.572f};
    };
    const auto vertex = [&](glm::vec2 p) { const auto v = field(p); glVertex3fv(&v.x); };
    glColor3f(.44f,.74f,.66f);
    glBegin(GL_LINE_LOOP);
    for (glm::vec2 p : {glm::vec2{-1,-1},{1,-1},{1,1},{-1,1}}) vertex(p);
    glEnd();
    glBegin(GL_LINES);
    vertex({0,-1}); vertex({0,1});
    glColor3f(.42f,.81f,.99f);
    vertex(camera); vertex(ball);
    glEnd();
    const auto marker = field(ball);
    glColor3f(1,.91f,.46f);
    glBegin(GL_QUADS);
    for (glm::vec2 d : {glm::vec2{-.025f,-.025f},{.025f,-.025f},{.025f,.025f},{-.025f,.025f}})
        glVertex3f(marker.x+d.x,marker.y+d.y,marker.z+.001f);
    glEnd();

    if (font) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D,font);
        glEnable(GL_ALPHA_TEST);
        glAlphaFunc(GL_GREATER,.5f);
        glColor3f(.88f,.94f,1.f);
        const auto digit = [](int n) { return char('0'+n%10); };
        const int minutes = 88+clockSeconds/60, seconds = clockSeconds%60;
        const char score[]{digit(home/10),digit(home),'-',digit(away/10),digit(away)};
        const char clock[]{digit(minutes/10),digit(minutes),':',digit(seconds/10),digit(seconds)};
        const auto text = [](const char (&line)[5],float y) {
            float x = -1.31f;
            for (char c : line) {
                const auto uv = stadiumGlyphRegion(c);
                glTexCoord2f(uv.x,uv.y); glVertex3f(x,y,-1.57f);
                glTexCoord2f(uv.z,uv.y); glVertex3f(x+.15f,y,-1.57f);
                glTexCoord2f(uv.z,uv.w); glVertex3f(x+.15f,y+.16f,-1.57f);
                glTexCoord2f(uv.x,uv.w); glVertex3f(x,y+.16f,-1.57f);
                x += .20f;
            }
        };
        glBegin(GL_QUADS);
        text(score,1.36f);
        text(clock,1.14f);
        glEnd();
    }
    glPopAttrib();
}

MovingCarShadow movingCarShadow(const ParkingCarPose& pose) {
    const auto model = carModels[movingCarModel];
    const glm::vec2 right{pose.forward.y,-pose.forward.x};
    const auto x = right*(model.width*.5f*pose.scale);
    const auto z = pose.forward*(model.length*.5f*pose.scale);
    return {{{pose.center-x-z,pose.center+x-z,pose.center+x+z,pose.center-x+z}},
            movingCarGround+(.35f+model.hood+model.cabinHeight)*pose.scale};
}

void MovingParkingCar::init() {
    body_.compile([] { drawCar(movingCarModel,movingCarPaint,false); });
    for (std::size_t i = 0; i < wheels_.size(); ++i)
        wheels_[i].compile([i] { drawWheel(0,0,i == 0 ? -1.f : 1.f); });
    for (const bool rear : {false,true})
        lenses_[rear].compile([rear] { drawMovingLenses(rear); });
}

void MovingParkingCar::draw(const ParkingCarPose& pose, float night) const {
    const ScopedMatrix car;
    glTranslatef(pose.center.x,movingCarGround,pose.center.y);
    glRotatef(glm::degrees(std::atan2(pose.forward.x,pose.forward.y)),0,1,0);
    glScalef(pose.scale,pose.scale,pose.scale);
    const auto model = carModels[movingCarModel];
    const float w = model.width*.5f, l = model.length*.5f;
    drawUnderbodyShade(.0015f/pose.scale,{model.width*.91f,model.length*.91f});
    body_.draw([] { drawCar(movingCarModel,movingCarPaint,false); });

    const float roll = glm::degrees(std::remainder(pose.wheelDistance/(carWheelRadius*pose.scale),
                                                glm::two_pi<float>()));
    for (std::size_t i = 0; i < wheels_.size(); ++i) {
        const float side = i == 0 ? -1.f : 1.f;
        for (float z : {-l*.61f,l*.61f}) {
            const ScopedMatrix wheel;
            glTranslatef((w+.015f)*side,carWheelRadius,z);
            glRotatef(roll,1,0,0);
            glTranslatef(0,-carWheelRadius,0);
            wheels_[i].draw([side] { drawWheel(0,0,side); });
        }
    }

    for (const bool rear : {false,true}) {
        const float intensity = rear && (pose.speed < .2f || pose.reversing) ? .8f : .5f;
        const ScopedMaterial glow{emissive,lensColor(rear)*(night*intensity)};
        lenses_[rear].draw([rear] { drawMovingLenses(rear); });
    }
}

std::array<Footprint, 6> parkedCarFootprints(const StadiumLayout& layout) {
    std::array<Footprint, std::size(parkedCars)> footprints{};
    const float scale = layout.parking.size.x / 20.0f;
    for (std::size_t i = 0; i < footprints.size(); ++i) {
        const auto& car = parkedCars[i];
        const auto& model = carModels[car.model];
        footprints[i] = {parkingStallCenter(layout.parking,car.row,car.stall),
                         glm::vec2{model.width,model.length}*scale};
    }
    return footprints;
}

StadiumFacilities makeFacilities(const StadiumLayout& layout, citylab::Context& ctx) {
    registerPlaza(layout, ctx);
    const auto& office = layout.ticketOffice;
    const auto half = office.size * 0.5f;
    const float scale = office.size.x / ticketOfficeSize.x;
    ctx.addCollider({office.center.x - half.x, 0.0f, office.center.y - half.y},
                    {office.center.x + half.x, officeHeight * scale, office.center.y + half.y});
    for (float z : {-2.15f,0.0f,2.15f}) {
        ctx.addCollider({office.center.x+1.95f*scale,0,office.center.y+(z-.09f)*scale},
                        {office.center.x+3.40f*scale,.9f*scale,office.center.y+(z+.09f)*scale});
    }
    const auto& billboard = layout.entranceBillboard;
    const float billboardScale = billboard.size.x / entranceBillboardSize.x;
    const auto postHalf = billboardPostSize * (0.5f * billboardScale);
    for (const float x : billboardPostOffsets) {
        const float postX = billboard.center.x + x * billboardScale;
        ctx.addCollider({postX - postHalf.x, 0.0f, billboard.center.y - postHalf.z},
                        {postX + postHalf.x, (0.22f + billboardPostSize.y) * billboardScale,
                         billboard.center.y + postHalf.z});
    }
    const auto& shop = layout.fanShop;
    const float shopScale = shop.size.x / fanShopSize.x;
    const glm::vec3 shopOrigin{shop.center.x, 0, shop.center.y};
    for (const auto& box : shopObstacles) {
        addBoxCollider(ctx, shopOrigin, shopScale, box);
    }
    const float parkingScale = layout.parking.size.x / 20.0f;
    const auto parkingCenter = layout.parking.center;
    const auto meter = parkingCenter + glm::vec2{20.75f,18}*parkingScale;
    ctx.addCollider({meter.x-.23f,0,meter.y-.17f},{meter.x+.23f,1.34f,meter.y+.17f});
    addBoxCollider(ctx,{0,0,0},parkingScale,{{8.5f,1.1f,47.5f},{.15f,2.2f,.15f},graphite});
    addBoxCollider(ctx,{0,0,0},parkingScale,{{69.25f,1.1f,-16.f},{.15f,2.2f,.15f},graphite});
    for (const auto& car : parkedCars) {
        const auto spot = parkingStallCenter(layout.parking,car.row,car.stall);
        const auto model = carModels[car.model];
        const float w = model.width*.51f*parkingScale, l = model.length*.5f*parkingScale;
        ctx.addCollider({spot.x-w,0,spot.y-l}, {spot.x+w,1.7f*parkingScale,spot.y+l});
    }
    const auto& operations = layout.operationsCenter;
    const float operationsScale = operations.size.x / operationsCenterSize.x;
    const glm::vec3 operationsOrigin{operations.center.x, 0, operations.center.y};
    for (const auto& box : operationsObstacles) {
        addBoxCollider(ctx, operationsOrigin, operationsScale, box);
    }
    addBoxCollider(ctx, operationsOrigin, operationsScale,
                   broadcastVan);
    const float doorAngle = glm::radians(operationsDoorAngle);
    const glm::vec3 doorDirection{std::cos(doorAngle), 0.0f, -std::sin(doorAngle)};
    const auto doorSegment = glm::abs(doorDirection * (operationsDoorWidth / 3.0f)) +
                             glm::vec3{0.10f, 2.28f, 0.10f};
    for (int i = 0; i < 3; ++i) {
        const auto center = operationsDoorPivot + glm::vec3{0.0f, 1.27f, 0.0f} +
                            doorDirection * ((i + 0.5f) * operationsDoorWidth / 3.0f);
        addBoxCollider(ctx, operationsOrigin, operationsScale, {center, doorSegment, palette::facadeRed});
    }
    const auto& tunnel = layout.playerTunnel;
    const float tunnelScale = layout.outerSize.x / 112.0f;
    const float wallThickness = 0.22f * tunnelScale;
    for (float side : {-1.0f, 1.0f}) {
        const float wallZ = tunnel.center.y + side * (tunnel.size.y + wallThickness) * 0.5f;
        const float divider = 1.4f * tunnelScale;
        addBoxCollider(ctx, layout.stadiumCenter, 1.0f,
                       {{tunnel.center.x + divider, 1.46f, wallZ},
                        {tunnel.size.x - 2.0f * divider, 2.92f, wallThickness}, palette::concrete});
        addBoxCollider(ctx, layout.stadiumCenter, 1.0f,
                       {{tunnel.center.x - 0.5f * tunnel.size.x + divider, 0.63f, wallZ},
                        {2.0f * divider, 1.26f, wallThickness}, palette::steel});
    }
    const citylab::TextureOptions signOptions{false, true, false};
    return {makeWayfinding(ctx),
            ctx.loadTexture("assets/shahr-farsh-billboard.png", signOptions),
            makeEntranceCanopy(layout.entrancePortal.size)};
}

void drawFacilitiesGround(const StadiumLayout& layout, const StadiumFacilities& facilities, GLuint asphalt, GLuint concrete) {
    drawParkingGround(layout.parking, facilities.wayfinding, asphalt);
    drawAccessRoad(facilities.wayfinding, layout.outerSize.x / 112.0f, asphalt);
    drawTiledGround(layout.serviceLane,.122f,palette::concrete,concrete,3.f);
    const auto& operations = layout.operationsCenter;
    const float scale = operations.size.x/operationsCenterSize.x;
    const float bayFront = operations.center.y+operations.size.y*.5f;
    const float laneEdge = layout.serviceLane.center.y-layout.serviceLane.size.y*.5f;
    drawTiledGround({{operations.center.x+2.56f*scale,(bayFront+laneEdge)*.5f},
                     {4.34f*scale,laneEdge-bayFront}},
                    .122f,palette::concrete,concrete,3.f,200.f);
}

void drawFacilities(const StadiumLayout& layout, const StadiumFacilities& facilities,
                    const StadiumTextures& textures) {
    drawParking(layout.parking, facilities.wayfinding);
    drawOperationsCenter(layout.operationsCenter, textures, facilities.wayfinding);
    drawFanShop(layout.fanShop, facilities.wayfinding, textures);
    drawTicketOffice(layout.ticketOffice, facilities.wayfinding, textures.wood, textures.concrete);
    drawPlaza(layout, facilities.wayfinding, facilities.entranceCanopy, textures.cloth, textures.wood);
    for (const auto& gate : layout.turnstiles) {
        drawWayfinding(facilities.wayfinding,Wayfinding::Validate,
                       {gate.x,.827f,gate.y+.242f},.286f,.16f);
    }
    drawEntranceBillboard(layout.entranceBillboard, facilities.entranceBillboardImage);
}

void drawFacilityGlass(const StadiumLayout& layout, glm::vec3 camera) {
    if (showingNormals()) return;
    {
        const ScopedMatrix frame;
        placeOperations(layout.operationsCenter);
        const ScopedMaterial finish{polished};
        glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_CURRENT_BIT);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        const auto& operations = layout.operationsCenter;
        const float scale = operations.size.x/operationsCenterSize.x;
        const float front = operations.center.y+3.985f*scale;
        drawBroadcastVanGlass((camera-glm::vec3{operations.center.x,0,operations.center.y})/scale);
        glColor4f(.63f,.75f,.84f,.16f);
        glNormal3f(0,0,camera.z >= front ? 1.f : -1.f);
        glBegin(GL_QUADS);
        glVertex3f(-2.92f,1.14f,3.985f);
        glVertex3f(.30f,1.14f,3.985f);
        glVertex3f(.30f,3.20f,3.985f);
        glVertex3f(-2.92f,3.20f,3.985f);
        glEnd();
        glPopAttrib();
    }
    const auto& shop = layout.fanShop;
    const float scale = shop.size.x / fanShopSize.x;
    const glm::vec3 origin{shop.center.x, 0, shop.center.y};
    const auto eye = (camera - origin) / scale;
    struct Pane {
        std::array<glm::vec3, 4> corners;
        float opacity;
    };
    std::array<Pane, 5> panes{{
        {{{{-7.88f,1.14f,5.02f},{-1.42f,1.14f,5.02f},{-1.42f,2.95f,5.02f},{-7.88f,2.95f,5.02f}}}, .17f},
        {{{{1.42f,1.14f,5.02f},{7.88f,1.14f,5.02f},{7.88f,2.95f,5.02f},{1.42f,2.95f,5.02f}}}, .17f},
        {{{{5.82f,.76f,1.55f},{5.82f,.76f,2.35f},{5.82f,2.12f,2.35f},{5.82f,2.12f,1.55f}}}, .22f},
    }};
    for (int i = 0; i < 2; ++i) {
        const float side = i == 0 ? -1.0f : 1.0f;
        const float yaw = glm::radians(side * 85.0f);
        const auto corner = [&](float x, float y) {
            return glm::vec3{side * 1.32f + std::cos(yaw) * x + std::sin(yaw) * .003f, y,
                             4.89f - std::sin(yaw) * x + std::cos(yaw) * .003f};
        };
        panes[3 + i] = {{corner(0,.25f), corner(-side*1.16f,.25f),
                         corner(-side*1.16f,2.75f), corner(0,2.75f)}, .21f};
    }
    const auto distance = [&](const Pane& pane) {
        const auto offset = (pane.corners[0] + pane.corners[2]) * 0.5f - eye;
        return glm::dot(offset, offset);
    };
    std::sort(panes.begin(), panes.end(), [&](const auto& a, const auto& b) {
        return distance(a) > distance(b);
    });

    const ScopedMatrix frame;
    glTranslatef(origin.x, origin.y, origin.z);
    glScalef(scale, scale, scale);
    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_CURRENT_BIT);
    glEnable(GL_BLEND);
    {
        const ScopedMaterial finish{polished};
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        glBegin(GL_QUADS);
        for (const auto& pane : panes) {
            glColor4f(.48f, .65f, .73f, pane.opacity);
            const auto& [a,b,c,d] = pane.corners;
            auto normal = glm::normalize(glm::cross(b-a,d-a));
            if (glm::dot(eye-a,normal) < 0.0f) normal = -normal;
            glNormal3fv(&normal.x);
            for (const auto corner : pane.corners) glVertex3fv(&corner.x);
        }
        glEnd();
    }
    glPopAttrib();
}

void drawParkingLenses(const Footprint& parking, bool rear, bool active) {
    const float scale = parking.size.x / 20.0f;
    Mesh lenses;
    for (const auto& car : parkedCars) {
        const bool lightsOn = car.row < 0 ? car.stall == 1 : car.stall == 4;
        if (lightsOn != active) continue;
        const auto center = parkingStallCenter(parking, car.row, car.stall);
        const auto model = carModels[car.model];
        const float yaw = car.row > 0 ? 1.f : -1.f;
        addCarLenses(lenses,model,rear,[&](float x,float height,float z) {
            return glm::vec3{center.x+x*scale*yaw,.143f+height*scale,center.y+z*scale*yaw};
        });
    }
    drawMesh(lenses,lensColor(rear));
}

void drawFacilityLights(const StadiumLayout& layout, float night) {
    const auto lamp = entranceLampPosition(layout);
    drawBox({lamp.x + 0.56f, 0.12f, lamp.z + 0.58f}, {0.40f, 0.24f, 0.40f}, palette::concrete);
    drawBox({lamp.x + 0.56f, lamp.y * 0.5f, lamp.z + 0.58f}, {0.15f, lamp.y, 0.15f}, palette::steel);
    drawBox(lamp + glm::vec3{0.25f, 0.16f, 0.27f}, {0.84f, 0.18f, 0.72f}, palette::steel);
    const auto shop = layout.fanShop;
    const auto front = shop.center.y + shop.size.y * 0.5f;
    if (night > 0 && !showingNormals()) {
        const ScopedMaterial windows{emissive, glm::vec3{.24f,.18f,.10f} * night};
        const auto clerestoryGlow = [](const Footprint& building, float halfWidth, float halfDepth) {
            const ScopedMatrix walls;
            glTranslatef(building.center.x,0,building.center.y);
            const float scale = building.size.x / (2*halfWidth);
            glScalef(scale,scale,scale);
            drawClerestories(halfWidth,halfDepth,2.55f,false,true);
        };
        clerestoryGlow(shop,8,5);
        const auto& office = layout.ticketOffice;
        const ScopedMatrix booth;
        glTranslatef(office.center.x,0,office.center.y);
        glRotatef(ticketOfficeYaw,0,1,0);
        const float scale = office.size.x / ticketOfficeSize.x;
        glScalef(scale,scale,scale);
        drawClerestories(2.6f,1.70f,2.02f,true,true);
        for (float x : {-1.215f,1.215f})
            drawVerticalPanel({x,1.575f,1.6215f},1.91f,.92f,{.09f,.07f,.05f});
    }
    const ScopedMaterial glow{emissive, glm::vec3{0.9f, 0.52f, 0.23f} * night};
    drawBox(lamp, {0.41f, 0.14f, 0.34f}, {0.79f, 0.72f, 0.58f});
    for (float side : {-1.0f, 1.0f}) {
        drawBox({shop.center.x + side * 4.65f, 2.98f, front + 0.34f}, {2.15f, .055f, .15f}, white);
    }
    {
        const ScopedMatrix store;
        glTranslatef(shop.center.x,0,shop.center.y);
        const float scale = shop.size.x / fanShopSize.x;
        glScalef(scale,scale,scale);
        for (float x : {-4.35f,0.f,4.35f})
            drawBox({x,3.68f,-.3f},{.14f,.042f,6.20f},white);
    }
    const float parkingScale = layout.parking.size.x / 20.0f;
    for (const auto offset : parkingLampOffsets) {
        const auto p = layout.parking.center + offset * parkingScale;
        drawBox({p.x,3.242f,p.y}, {.38f,.036f,.22f}, white);
        drawLampPool({p.x,asphaltHeight+.004f,p.y},2.6f,night);
    }
    const ScopedMatrix booth;
    glTranslatef(layout.ticketOffice.center.x,0,layout.ticketOffice.center.y);
    glRotatef(ticketOfficeYaw,0,1,0);
    const float boothScale = layout.ticketOffice.size.x / ticketOfficeSize.x;
    glScalef(boothScale,boothScale,boothScale);
    for (float x : {-1.215f,1.215f}) {
        drawBox({x,3.012f,2.33f}, {1.58f,.035f,.14f}, white);
        drawLampPool({x,.128f/boothScale,2.67f},2.6f,night);
    }
}

void drawPlayerTunnel(const StadiumLayout& layout, GLuint concrete) {
    const auto& tunnel = layout.playerTunnel;
    const float scale = layout.outerSize.x / 112.0f;
    const float wallThickness = 0.22f * scale;
    const float thresholdX = tunnel.center.x - 0.5f * tunnel.size.x;
    const float roofLength = tunnel.size.x - 2.8f * scale;
    const float roofX = tunnel.center.x + 1.4f * scale;
    drawPad(tunnel, 0.121f, palette::concrete);
    drawBox({roofX, 2.99f, tunnel.center.y}, {roofLength, 0.22f, tunnel.size.y + 2.0f * wallThickness},
            palette::steel);
    drawBox({thresholdX + 2.8f * scale, 2.85f, tunnel.center.y}, {0.18f * scale, 0.23f, tunnel.size.y},
            palette::facadeRed);
    for (float side : {-1.0f, 1.0f}) {
        const float edge = tunnel.center.y + side * tunnel.size.y * 0.5f;
        const float wallZ = edge + side * wallThickness * 0.5f;
        drawTexturedBox({roofX, 1.46f, wallZ}, {roofLength, 2.92f, wallThickness}, palette::concrete, concrete, 3.0f);
        drawBox({thresholdX + 1.4f * scale, 0.63f, wallZ}, {2.80f * scale, 1.26f, wallThickness},
                palette::steel);
        drawBox({tunnel.center.x, 0.99f, edge}, {tunnel.size.x, 0.14f, 0.025f}, palette::facadeRed);
    }
}

void drawTunnelHood(const StadiumLayout& layout, float extension) {
    if (extension < .01f) return;
    const auto& tunnel = layout.playerTunnel;
    const float mouth = tunnel.center.x - tunnel.size.x*.5f;
    const float width = tunnel.size.y*.48f;
    const float reach = .92f*extension;
    Mesh cloth;
    const auto rib = [&](float u, float side) {
        return glm::vec3{mouth-reach*u, 2.87f-.12f*u, tunnel.center.y+side*width};
    };
    for (int i = 0; i < 3; ++i) {
        const float a = i/3.f, b = (i+1)/3.f;
        const auto left = rib(a,-1), right = rib(a,1), front = rib(b,1), back = rib(b,-1);
        auto ridge = (left+right+front+back)*.25f;
        ridge.y += .17f;
        for (const auto& face : std::array<std::array<glm::vec3,3>,4>{{{left,back,ridge},
                {back,front,ridge},{front,right,ridge},{right,left,ridge}}}) {
            addTriangle(cloth,face[0],face[1],face[2]);
            addTriangle(cloth,face[2],face[1],face[0]);
        }
        drawBox(rib(b,0),{.045f,.06f,2*width},palette::steel);
    }
    glPushAttrib(GL_ENABLE_BIT | GL_POLYGON_BIT);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    drawMesh(cloth,palette::facadeRed);
    glPopAttrib();
}

void drawTunnelLights(const StadiumLayout& layout, float night) {
    const auto& tunnel = layout.playerTunnel;
    const float scale = layout.outerSize.x / 112.0f;
    const float roofLength = tunnel.size.x - 2.8f*scale;
    const float roofX = tunnel.center.x + 1.4f*scale;
    const ScopedMaterial glow{emissive, glm::vec3{.52f,.37f,.20f}*night};
    for (float fraction : {-0.33f, 0.0f, 0.33f}) {
        drawBox({roofX + roofLength * fraction, 2.86f, tunnel.center.y}, {0.50f * scale, 0.035f, 0.32f * scale},
                {1.0f, 0.91f, 0.66f});
    }
}

}  // namespace team12
