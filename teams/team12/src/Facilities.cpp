#include "Facilities.h"

#include <array>
#include <utility>
#include <cmath>
#include <glm/gtc/constants.hpp>
#include <citylab/Shapes.h>

#include "Geometry.h"
#include "Plaza.h"
#include "Landscape.h"

namespace team12 {
namespace {

constexpr float officeHeight = 3.35f;
using namespace plazaPalette;

constexpr glm::vec3 windowGlass{0.20f, 0.34f, 0.42f};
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
    {{-0.8f, 1.04f, -2.95f}, {3.00f, 1.84f, 0.82f}, palette::steel},
    {{4.45f, 0.53f, -2.60f}, {1.45f, 0.82f, 1.22f}, palette::facadeRed},
}};

constexpr glm::vec3 operationsDoorPivot{-5.12f, 0.0f, 3.78f};
constexpr float operationsDoorAngle = 65.0f;
constexpr float operationsDoorWidth = 1.84f;

void addBoxCollider(citylab::Context& ctx, glm::vec3 origin, float scale, const SolidBox& box) {
    ctx.addCollider(origin + (box.center - box.size * 0.5f) * scale,
                    origin + (box.center + box.size * 0.5f) * scale);
}

void drawSignFace(glm::vec3 position, glm::vec2 size, float yawDegrees, GLuint texture) {
    if (texture == 0) return;

    const ScopedMatrix sign;
    glTranslatef(position.x, position.y, position.z);
    glRotatef(yawDegrees, 0.0f, 1.0f, 0.0f);
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    glPushAttrib(GL_ENABLE_BIT | GL_TEXTURE_BIT);
    glEnable(GL_TEXTURE_2D);
    glDisable(GL_LIGHTING);
    glBindTexture(GL_TEXTURE_2D, texture);
    glColor3f(1.0f, 1.0f, 1.0f);
    citylab::shapes::plane(size.x, size.y);
    glPopAttrib();
}

void drawTicketOffice(const Footprint& office, GLuint sign) {
    const ScopedMatrix booth;
    glTranslatef(office.center.x, 0.0f, office.center.y);
    glRotatef(-90.0f, 0.0f, 1.0f, 0.0f);  // Windows face the gate path.
    const float scale = office.size.x / ticketOfficeSize.x;
    glScalef(scale, scale, scale);

    drawBox({0,0.09f,0}, {5.2f,0.18f,3.4f}, palette::concrete);
    drawBox({0,1.58f,-1.59f}, {5.2f,2.80f,0.22f}, palette::facadeWhite);
    for (const float x : {-2.49f, 2.49f}) {
        drawBox({x,1.58f,-0.01f}, {0.22f,2.80f,2.94f}, palette::facadeWhite);
    }

    // Break the storefront wall at the two recessed sales windows.
    drawBox({0,0.58f,1.58f}, {5.2f,0.80f,0.24f}, palette::facadeRed);
    drawBox({0,2.55f,1.58f}, {5.2f,0.86f,0.24f}, palette::facadeRed);
    for (const float x : {-2.43f, 0.0f, 2.43f}) {
        drawBox({x,1.55f,1.58f}, {0.34f,1.14f,0.24f}, palette::facadeRed);
    }
    for (const float x : {-1.215f, 1.215f}) {
        drawBox({x,1.55f,1.56f}, {2.12f,1.12f,0.075f}, metal);
        drawBox({x,1.58f,1.605f}, {1.94f,.95f,.025f}, windowGlass);
        drawBox({x-.49f,1.87f,1.621f}, {.77f,.04f,.012f}, glassHighlight);
        drawWayfinding(sign, x < 0 ? Wayfinding::TicketOne : Wayfinding::TicketTwo,
                       {x,2.24f,1.72f}, 1.44f,.24f);
        drawBox({x,0.99f,1.69f}, {2.13f,0.12f,0.42f}, palette::facadeWhite);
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
        glTranslatef(2.608f,2.70f,0);
        glRotatef(90,0,1,0);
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
    glNormal3f(0, 0, 1);
    glColor3f(fabric.r, fabric.g, fabric.b);
    glBegin(GL_QUADS);
    glVertex3f(-0.35f, -0.56f, 0); glVertex3f(0.35f, -0.56f, 0);
    glVertex3f(0.35f, 0.56f, 0); glVertex3f(-0.35f, 0.56f, 0);
    glVertex3f(-0.66f, 0.15f, 0); glVertex3f(-0.35f, 0.24f, 0);
    glVertex3f(-0.35f, 0.56f, 0); glVertex3f(-0.74f, 0.39f, 0);
    glVertex3f(0.35f, 0.24f, 0); glVertex3f(0.66f, 0.15f, 0);
    glVertex3f(0.74f, 0.39f, 0); glVertex3f(0.35f, 0.56f, 0);
    glEnd();
    drawBox({0, 0.13f, 0.012f}, {0.70f, 0.09f, 0.015f}, trim);
    drawBox({-0.18f, 0.34f, 0.012f}, {0.10f, 0.10f, 0.015f}, trim);
    glColor3f(palette::steel.r, palette::steel.g, palette::steel.b);
    glBegin(GL_TRIANGLES);
    glVertex3f(0, 0.40f, 0.02f);
    glVertex3f(0.15f, 0.56f, 0.02f);
    glVertex3f(-0.15f, 0.56f, 0.02f);
    glEnd();
}

void drawShopBall(float x, float y, float z) {
    const ScopedMatrix ball;
    glTranslatef(x,y,z);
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
    drawMesh(light,white);
    drawMesh(dark,graphite);
}

void drawVerticalPanel(glm::vec3 center, float width, float height, glm::vec3 color) {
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
        drawVerticalPanel({x+side*.135f,.32f,4.14f},.12f,.34f,metal);
        drawVerticalPanel({x+side*.14f,.58f,4.14f},.24f,.28f,kit);
        drawVerticalPanel({x+side*.135f,.155f,4.16f},.18f,.06f,graphite);
    }
    drawJersey(x,1.26f,kit,trim,4.16f);
    drawBox({x,1.93f,4.14f},{.24f,.29f,.22f},metal);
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
        glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glEnable(GL_BLEND);
        glDisable(GL_LIGHTING);
        glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        glColor4f(.50f,.68f,.78f,.21f);
        glBegin(GL_QUADS);
        glVertex3f(0,.25f,.003f); glVertex3f(-side*1.16f,.25f,.003f);
        glVertex3f(-side*1.16f,2.75f,.003f); glVertex3f(0,2.75f,.003f);
        glEnd();
        glPopAttrib();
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
    for (float x : {-5.6f,-4.99f,-3.39f,-2.76f,-1.27f,-.64f}) {
        drawFoldedKit(x,1.054f,-4.13f,x < -3 ? red : white);
    }
    drawWayfinding(signs,Wayfinding::JerseyPrice,{-4.53f,1.03f,-3.846f},.70f,.16f);
    for (float x : {-3.95f,-2.25f}) {
        drawBox({x,1.41f,.4f},{.055f,1.07f,.055f},metal);
    }
    drawBox({-3.1f,1.96f,.40f},{1.78f,.055f,.065f},metal);
    drawJersey(-3.09f,1.47f,red,white,.43f);
    drawPaving({{-3.1f,.40f},{2.36f,1.15f}},.99f,white);

    {
        const ScopedMatrix scarfRack;
        glTranslatef(-6.3f,0,-1.15f);
        glRotatef(90,0,1,0);
        drawBox({0,1.96f,0},{2.30f,.065f,.08f},metal);
        drawWayfinding(signs,Wayfinding::Scarves,{0,2.25f,.10f},1.42f,.27f);
        for (float x : {-.73f,0.0f,.73f}) drawShopScarf(x,1.54f,.045f);
        drawWayfinding(signs,Wayfinding::ScarfPrice,{.52f,1.0f,.568f},.57f,.15f);
    }

    drawBox({3.1f,1.00f,.40f},{2.43f,.10f,1.19f},metal);
    drawBox({2.43f,1.114f,.42f},{.29f,.128f,.25f},graphite);
    drawShopBall(2.43f,1.334f,.42f);
    drawWayfinding(signs,Wayfinding::BallPrice,{2.47f,1.0f,1.001f},.67f,.13f);
    drawCap(3.13f,1.05f,.52f);
    drawBox({3.83f,1.16f,.46f},{.36f,.22f,.30f},deepRed);
    drawBox({3.83f,1.24f,.615f},{.22f,.06f,.012f},white);
    for (float x : {2.52f,3.39f}) {
        drawBox({x,1.30f,.03f},{.026f,.49f,.026f},metal);
        drawBox({x+.14f,1.47f,.03f},{.28f,.17f,.028f},red);
        drawBox({x+.14f,1.47f,.05f},{.28f,.052f,.016f},white);
    }

    drawBox({6.57f,.44f,1.95f},{1.55f,.64f,.85f},graphite);
    drawBox({6.57f,2.23f,1.95f},{1.62f,.22f,.92f},metal);
    drawWayfinding(signs,Wayfinding::Footballs,{6.57f,2.23f,2.416f},1.57f,.19f);
    drawBox({7.31f,1.49f,1.95f},{.06f,1.47f,.84f},graphite);
    for (float y : {1.12f,1.61f}) {
        drawBox({6.57f,y,1.95f},{1.49f,.05f,.79f},metal);
        drawShopBall(6.15f,y+.195f,1.82f);
    }
    for (float z : {1.54f,2.36f}) {
        drawBox({5.82f,1.49f,z},{.06f,1.47f,.06f},metal);
    }
    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_CURRENT_BIT);
    glEnable(GL_BLEND);
    glDisable(GL_LIGHTING);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glColor4f(.48f,.65f,.73f,.22f);
    glBegin(GL_QUADS);
    glVertex3f(5.82f,.76f,1.55f); glVertex3f(5.82f,.76f,2.35f);
    glVertex3f(5.82f,2.12f,2.35f); glVertex3f(5.82f,2.12f,1.55f);
    glEnd();
    glPopAttrib();

    // An oval two-tone stadium souvenir on its plinth.
    {
        const ScopedMatrix souvenir;
        glTranslatef(6.73f,1.15f,2.04f);
        glScalef(.25f,.10f,.14f);
        glColor3f(red.r,red.g,red.b);
        citylab::shapes::cylinder(.82f,.8f,8);
        glTranslatef(0,.8f,0);
        glColor3f(white.r,white.g,white.b);
        citylab::shapes::cylinder(.92f,.26f,8);
    }

    drawBox({4.65f,1.25f,-2.90f},{3.92f,.10f,.98f},white);
    drawWayfinding(signs,Wayfinding::Checkout,{4.65f,.91f,-2.463f},1.65f,.27f);
    drawBox({4.8f,1.36f,-2.93f},{.52f,.13f,.35f},graphite);
    drawBox({4.8f,1.55f,-3.04f},{.46f,.28f,.08f},graphite);
    drawVerticalPanel({4.8f,1.55f,-2.989f},.38f,.19f,windowGlass);
    drawVerticalPanel({4.8f,1.57f,-2.987f},.29f,.025f,{.59f,.93f,.70f});
    drawPaving({{4.8f,-2.81f},{.37f,.14f}},1.428f,metal);
    for (float x : {5.76f,6.12f}) {
        drawBox({x,1.48f,-2.91f},{.25f,.36f,.16f},red);
        drawBox({x,1.69f,-2.91f},{.14f,.10f,.027f},metal);
    }
}

void drawFanShop(const Footprint& shop, GLuint signs) {
    const ScopedMatrix storefront;
    glTranslatef(shop.center.x, 0, shop.center.y);
    const float scale = shop.size.x / fanShopSize.x;
    glScalef(scale, scale, scale);

    drawBox({0, 0.06f, 0}, {16, 0.12f, 10}, palette::concrete);
    for (std::size_t i = 0; i < shopObstacles.size(); ++i) {
        const auto& box = shopObstacles[i];
        // Both storefront panes and the cabinet have continuous collision.
        if (i == 3 || i == 4 || i == 9) continue;
        drawBox(box.center, box.size, box.color);
    }
    drawBox({0, 3.95f, 0}, {16.4f, 0.30f, 10.4f}, palette::steel);
    drawBox({0, 4.15f, 0}, {16.4f, 0.12f, 10.4f}, palette::facadeWhite);
    drawBox({0, 3.50f, 4.92f}, {16, 0.78f, 0.42f}, palette::facadeRed);
    drawWayfinding(signs,Wayfinding::FanShop,{0,3.52f,5.144f},6.6f,.63f);
    drawBox({0, 3.03f, 5.14f}, {16.4f, 0.16f, 0.84f}, palette::facadeWhite);

    for (const float x : {-4.65f, 4.65f}) {
        drawBox({x, 0.54f, 4.87f}, {6.70f, 0.85f, 0.26f}, palette::facadeRed);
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

    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_CURRENT_BIT);
    glEnable(GL_BLEND);
    glDisable(GL_LIGHTING);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glColor4f(.48f,.65f,.73f,.17f);
    glBegin(GL_QUADS);
    for (float x : {-4.65f,4.65f}) {
        glVertex3f(x-3.23f,1.14f,5.02f); glVertex3f(x+3.23f,1.14f,5.02f);
        glVertex3f(x+3.23f,2.95f,5.02f); glVertex3f(x-3.23f,2.95f,5.02f);
    }
    glEnd();
    glPopAttrib();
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
    {-1,2,2,{.66f,.69f,.72f}}, {-1,1,1,blue}, {-1,3,3,red}, {-1,5,0,white},
    {1,0,1,white}, {1,1,0,{.23f,.25f,.31f}}, {1,2,2,deepRed},
    {1,4,0,{.45f,.48f,.53f}}, {1,5,3,{.82f,.55f,.13f}},
};

glm::vec2 parkingSpot(const Footprint& parking, int row, int stall) {
    const float scale = parking.size.x / 24.0f;
    return parking.center + glm::vec2{-1.1f+(stall-2.5f)*3.0f,row*6.0f}*scale;
}

void drawWheel(float x, float z, float side) {
    constexpr float r = .28f;
    Mesh tire, hub;
    const auto point = [=](int j, float offset, float radius) {
        const auto p = ovalPoint({radius,radius},glm::two_pi<float>()*j/6.0f);
        return glm::vec3{x+offset,.28f+p.x,z+p.y};
    };
    // The upper tread is inside the wheel well and the underside is in
    // shadow against the pavement. Keep the visible front and back faces.
    for (int i : {1,4}) {
        addQuad(tire,point(i,0,r),point(i+1,0,r),point(i+1,-.16f*side,r),point(i,-.16f*side,r));
    }
    const auto face = [&](glm::vec3 a,glm::vec3 b,glm::vec3 c,glm::vec3 d) {
        if (side > 0) addQuad(hub,a,b,c,d);
        else addQuad(hub,d,c,b,a);
    };
    face(point(0,0,r),point(1,0,r),point(2,0,r),point(3,0,r));
    face(point(0,0,r),point(3,0,r),point(4,0,r),point(5,0,r));
    drawMesh(tire,graphite);
    drawMesh(hub,{.16f,.18f,.21f});
    hub.clear();
    constexpr float cap = .15f;
    face(point(0,.004f*side,cap),point(1,.004f*side,cap),
         point(3,.004f*side,cap),point(4,.004f*side,cap));
    drawMesh(hub,{.56f,.59f,.63f});
}

void drawCar(const CarModel& model, glm::vec3 paint) {
    const float w = model.width*.5f, l = model.length*.5f;
    Mesh body, cabin, glazing, bumper, head, tail, mirrors, plates;
    auto ring = [](float width, float y, float rear, float front) -> std::array<glm::vec3,4> {
        return {{{-width,y,rear},{width,y,rear},{width,y,front},{-width,y,front}}};
    };
    auto shell = [](Mesh& mesh, const auto& base, const auto& top) {
        for (int i = 0; i < 4; ++i) {
            const int j = (i+1)%4;
            addQuad(mesh, base[i],base[j],top[j],top[i]);
        }
    };
    const auto sill = ring(w*.98f,.30f,-l,l);
    const auto belt = ring(w,.35f+model.hood,-l+.10f,l-.13f);
    shell(body,sill,belt);
    addQuad(body,belt[3],belt[2],belt[1],belt[0]);
    const auto window = ring(w*.90f,belt[0].y+.012f,-l*.87f,l*.50f);
    const auto roof = ring(w*.71f,belt[0].y+model.cabinHeight,-l*model.cabinRear,l*model.cabinFront);
    shell(glazing,window,roof);
    addQuad(cabin,roof[3],roof[2],roof[1],roof[0]);
    for (float side : {-1.0f,1.0f}) {
        const float x = side*w;
        addQuad(cabin,{x*.905f,window[0].y,-.19f},{x*.905f,window[0].y,-.11f},
                {x*.715f,roof[0].y,-.15f},{x*.715f,roof[0].y,-.23f});
        const glm::vec3 mirror{x*1.10f,window[0].y+.09f,l*.38f};
        const auto inboard = mirror-glm::vec3{side*.19f,.065f,0};
        addTriangle(mirrors,mirror+glm::vec3{0,.025f,.070f},inboard,
                    mirror+glm::vec3{0,.034f,-.076f});
        addTriangle(mirrors,mirror+glm::vec3{0,-.045f,.061f},
                    mirror+glm::vec3{0,.025f,.070f},mirror+glm::vec3{0,.034f,-.076f});
        const float sillX = side*w*1.003f;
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
        for (float z : {-l*.61f,l*.61f}) drawWheel(x+.015f*side,z,side);
        const float lo = side < 0 ? -.92f : .45f, hi = side < 0 ? -.45f : .92f;
        const float y = belt[0].y-.13f;
        addQuad(head,{lo*w,y,l-.073f},{hi*w,y,l-.073f},
                {hi*w,y+.09f,l-.100f},{lo*w,y+.09f,l-.100f});
        addQuad(tail,{hi*w,y,-l+.053f},{lo*w,y,-l+.053f},
                {lo*w,y+.09f,-l+.075f},{hi*w,y+.09f,-l+.075f});
    }
    for (float side : {-1.0f,1.0f}) {
        const float z = side*(l+.015f);
        addQuad(bumper,{-w*.95f,.30f,z},{w*.95f,.30f,z},{w*.95f,.43f,z},{-w*.95f,.43f,z});
        addQuad(plates,{-.15f,.342f,z+side*.006f},{.15f,.342f,z+side*.006f},
                {.15f,.407f,z+side*.006f},{-.15f,.407f,z+side*.006f});
    }
    drawMesh(body,paint);
    drawMesh(glazing,{.11f,.18f,.23f});
    drawMesh(cabin,paint);
    drawMesh(bumper,graphite);
    drawMesh(mirrors,paint);
    drawMesh(plates,{.80f,.84f,.88f});
    drawVerticalPanel({0,belt[0].y-.17f,l-.067f},w*.70f,.077f,graphite);
    drawMesh(head,{1.0f,.95f,.78f});
    drawMesh(tail,{1.0f,.04f,.08f});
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

void drawParkingPavement(const Footprint& parking) {
    const ScopedMatrix frame;
    const float scale = parking.size.x/24.0f;
    glTranslatef(parking.center.x,0,parking.center.y);
    glScalef(scale,1,scale);

    // Every joint shares an edge at the same elevation. The flared throat
    // leads to the narrow drive and a chamfered turnaround behind the shop.
    Mesh asphalt;
    const auto section = [&](float leftNear, float rightNear, float nearZ,
                             float leftFar, float rightFar, float farZ) {
        addQuad(asphalt,{leftNear,asphaltHeight,nearZ},{leftFar,asphaltHeight,farZ},
                {rightFar,asphaltHeight,farZ},{rightNear,asphaltHeight,nearZ});
    };
    section(-12,12,-9,-12,12,9);
    section(7.9f,12,9,8.4f,12,12);
    section(8.4f,12,12,8.4f,12,36.8f);
    section(-2.2f,12,36.8f,-3.5f,12,38.1f);
    section(-3.5f,12,38.1f,-3.5f,12,41.7f);
    section(-3.5f,12,41.7f,-2.1f,10.65f,43.1f);
    drawMesh(asphalt,parkingAsphalt);
    // The west cut leads at grade to the existing crossing and public spine.
    drawPaving({{-13.1f,0},{2.2f,3.2f}},asphaltHeight,palette::paving);

    drawParkingCurb(std::array<glm::vec2,4>{{{-12,-1.6f},{-12,-9},{12,-9},{12,7.40f}}});
    // Leave the payment apron and barrier access open on the east edge.
    drawParkingCurb(std::array<glm::vec2,12>{{
        {12,11.8f},{12,41.7f},{10.65f,43.1f},{-2.1f,43.1f},{-3.5f,41.7f},{-3.5f,38.1f},
        {-2.2f,36.8f},{8.4f,36.8f},{8.4f,12},{7.9f,9},{-12,9},{-12,1.6f}
    }});
}

void drawParking(const Footprint& parking, GLuint signs) {
    const float scale = parking.size.x / 24.0f;
    const auto local = [&](float x, float z) { return parking.center+glm::vec2{x,z}*scale; };
    const auto mark = [&](float x, float z, float w, float d, glm::vec3 paint = white) {
        drawPaving({local(x,z),glm::vec2{w,d}*scale},.142f,paint);
    };

    drawParkingPavement(parking);
    for (int row : {-1,1}) {
        for (int i = 0; i <= 6; ++i) mark(-10.1f+3*i,6.0f*row,.105f,5.1f);
        mark(-1.1f,8.52f*row,18.0f,.11f);
        for (int i = 0; i < 6; ++i) {
            const auto location = parkingSpot(parking,row,i);
            const ScopedMatrix number;
            glTranslatef(location.x,.147f,parking.center.y+row*3.86f*scale);
            glRotatef(row > 0 ? 180.0f : 0.0f,0,1,0);
            glRotatef(-90,1,0,0);
            const int index = static_cast<int>(Wayfinding::Stall01) + (row > 0 ? 6 : 0) + i;
            drawWayfinding(signs,static_cast<Wayfinding>(index),{},.73f*scale,.37f*scale);
        }
    }
    mark(-8.6f,-6.0f,2.7f,4.80f,blue);
    {
        const auto symbol = local(-8.6f,-5.58f);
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
    for (int i = 0; i < 5; ++i) mark(-11.1f,-1.2f+.6f*i,1.2f,.27f);
    for (float x : {-6.0f,-1.2f,3.6f}) mark(x,0,1.75f,.08f,metal);
    for (float side : {-1.0f,1.0f}) {
        const auto p = local(side*4.8f,-side*1.35f);
        Mesh arrow;
        const auto tip = p+glm::vec2{side*.78f,0}*scale;
        addTriangle(arrow,{tip.x,.146f,tip.y},
                    {tip.x-side*.47f*scale,.146f,tip.y-.38f*scale},
                    {tip.x-side*.47f*scale,.146f,tip.y+.38f*scale});
        drawMesh(arrow,white);
        mark(side*4.8f-.18f*side,-side*1.35f,1.06f,.18f);
    }
    for (const auto& car : parkedCars) {
        const ScopedMatrix parked;
        const auto p = parkingSpot(parking,car.row,car.stall);
        glTranslatef(p.x,.143f,p.y);
        glRotatef(car.row > 0 ? 0.0f : 180.0f,0,1,0);
        glScalef(scale,scale,scale);
        drawCar(carModels[car.model],car.color);
    }
    for (int row : {-1,1}) {
        for (int stall = 0; stall < 6; ++stall) {
            if (row < 0 && stall == 0) continue;
            const auto p = parkingSpot(parking,row,stall) + glm::vec2{0,row*2.35f*scale};
            drawPaving({p,{1.50f*scale,.24f*scale}},.198f,metal);
            const ScopedMatrix stop;
            glTranslatef(p.x,.162f,p.y-row*.12f*scale);
            glRotatef(row > 0 ? 0.0f : 180.0f,0,1,0);
            drawVerticalPanel({},1.50f*scale,.07f,graphite);
        }
    }
    const auto hump = local(10.2f,9.25f);
    drawBox({hump.x,.144f,hump.y},{3.56f*scale,.045f,.43f*scale},graphite);
    for (float x : {8.9f,9.75f,10.6f,11.45f}) {
        drawPaving({local(x,9.25f),{.28f*scale,.39f*scale}},.168f,{.88f,.72f,.24f});
    }
    const auto kiosk = local(12.55f,8.6f);
    drawPaving({local(12.64f,8.6f),{1.28f*scale,2.4f*scale}},.143f,palette::paving);
    const auto planting = local(13.45f,8.2f);
    drawPaving({planting,{.46f*scale,2.15f*scale}},.140f,metal);
    drawPaving({planting,{.38f*scale,1.98f*scale}},.142f,{.28f,.42f,.22f});
    drawBox({kiosk.x,.73f,kiosk.y},{.44f,1.18f,.31f},graphite);
    drawWayfinding(signs,Wayfinding::Pay,{kiosk.x,1.13f,kiosk.y+.159f},.415f,.24f);
    drawVerticalPanel({kiosk.x,.91f,kiosk.y+.159f},.28f,.10f,glassHighlight);
    drawVerticalPanel({kiosk.x,.71f,kiosk.y+.159f},.22f,.035f,metal);
    for (float z : {7.49f,9.71f}) {
        const auto bollard = local(12.45f,z);
        drawBox({bollard.x,.52f,bollard.y},{.13f,.76f,.13f},metal);
        drawVerticalPanel({bollard.x,.76f,bollard.y+.068f},.13f,.10f,deepRed);
    }
    const auto barrier = local(12.26f,10.02f);
    drawBox({barrier.x,.62f,barrier.y},{.27f,.97f,.32f},deepRed);
    {
        const ScopedMatrix openGate;
        glTranslatef(barrier.x,1.06f,barrier.y);
        glRotatef(-68,0,0,1);
        drawBox({-1.42f,0,0},{2.84f,.10f,.10f},white);
        for (float x : {-.5f,-1.30f,-2.10f,-2.60f}) {
            drawVerticalPanel({x,0,.052f},.24f,.10f,deepRed);
        }
    }
    for (const glm::vec2 offset : {glm::vec2{-11.55f,7.66f},{11.68f,-7.65f}}) {
        const auto lamp = local(offset.x,offset.y);
        drawBox({lamp.x,1.71f,lamp.y},{.105f,3.15f,.105f},metal);
        drawBox({lamp.x,3.31f,lamp.y},{.47f,.13f,.28f},graphite);
        drawPaving({lamp,{.42f,.24f}},3.243f,white);
    }
    for (float side : {-1.0f,1.0f}) {
        const auto p = local(10.2f+side*2.15f,8.2f);
        drawBox({p.x,.81f,p.y},{.09f,1.6f,.09f},metal);
        drawBox({p.x,1.51f,p.y},{1.37f,.37f,.10f},graphite);
        drawWayfinding(signs,side < 0 ? Wayfinding::Entry : Wayfinding::Exit,
                       {p.x,1.51f,p.y+.052f},1.34f,.34f);
    }
    const auto accessible = local(-8.6f,-8.77f);
    drawBox({accessible.x,.75f,accessible.y},{.08f,1.45f,.08f},metal);
    drawWayfinding(signs,Wayfinding::Accessible,{accessible.x,1.47f,accessible.y+.045f},1.48f,.32f);
}

void drawOperationsCenter(const Footprint& operations) {
    const ScopedMatrix building;
    const float scale = operations.size.x / operationsCenterSize.x;
    glTranslatef(operations.center.x, 0.0f, operations.center.y);
    glScalef(scale, scale, scale);

    drawBox({0, 0.06f, 0}, {12.0f, 0.12f, 8.0f}, palette::concrete);
    for (const auto& box : operationsObstacles) drawBox(box.center, box.size, box.color);
    drawBox({0, 3.88f, 0.06f}, {12.38f, 0.23f, 8.30f}, palette::steel);
    drawBox({0, 3.58f, 4.00f}, {12.34f, 0.55f, 0.30f}, palette::facadeRed);
    drawBox({0, 3.23f, 4.05f}, {12.33f, 0.12f, 0.41f}, palette::facadeWhite);
    drawBox({-4.05f, 2.93f, 3.84f}, {2.30f, 0.64f, 0.32f}, palette::facadeWhite);
    for (float x : {0.30f, 4.80f}) {
        drawBox({x, 1.61f, 4.03f}, {0.18f, 2.97f, 0.36f}, palette::steel);
    }

    // Glazing above a closed service bay, beside the open pedestrian entrance.
    drawBox({2.56f, 1.42f, 3.83f}, {4.36f, 2.60f, 0.19f}, palette::steel);
    for (int slat = 0; slat < 6; ++slat) {
        drawBox({2.56f, 0.28f + slat * 0.36f, 3.94f}, {4.28f, 0.045f, 0.026f}, palette::concrete);
    }
    for (float x : {1.20f, 2.56f, 3.92f}) {
        drawBox({x, 2.95f, 3.89f}, {1.24f, 0.37f, 0.125f}, windowGlass);
    }
    drawBox({-1.35f, 2.00f, 4.015f}, {2.30f, 1.04f, 0.09f}, palette::steel);
    drawBox({-1.35f, 2.00f, 4.070f}, {2.14f, 0.88f, 0.03f}, windowGlass);
    drawBox({-1.35f, 2.00f, 4.093f}, {0.06f, 0.90f, 0.035f}, palette::facadeWhite);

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

StadiumFacilities makeFacilities(const StadiumLayout& layout, citylab::Context& ctx) {
    registerPlaza(layout, ctx);
    const auto& office = layout.ticketOffice;
    const auto half = office.size * 0.5f;
    const float scale = office.size.x / ticketOfficeSize.x;
    ctx.addCollider({office.center.x - half.x, 0.0f, office.center.y - half.y},
                    {office.center.x + half.x, officeHeight * scale, office.center.y + half.y});
    for (float z : {-2.15f,0.0f,2.15f}) {
        ctx.addCollider({office.center.x-3.40f*scale,0,office.center.y+(z-.09f)*scale},
                        {office.center.x-1.95f*scale,.9f*scale,office.center.y+(z+.09f)*scale});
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
    const float parkingScale = layout.parking.size.x / 24.0f;
    const auto parkingCenter = layout.parking.center;
    const auto meter = parkingCenter + glm::vec2{12.55f,8.6f}*parkingScale;
    ctx.addCollider({meter.x-.23f,0,meter.y-.17f},{meter.x+.23f,1.34f,meter.y+.17f});
    for (const auto& car : parkedCars) {
        const auto spot = parkingSpot(layout.parking,car.row,car.stall);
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
                   {{2.55f, 1.58f, 3.84f}, {4.50f, 2.92f, 0.32f}, palette::steel});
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
            ctx.loadTexture("assets/shahr-farsh-billboard.png", signOptions)};
}

void drawFacilities(const StadiumLayout& layout, const StadiumFacilities& facilities) {
    drawParking(layout.parking, facilities.wayfinding);
    drawOperationsCenter(layout.operationsCenter);
    drawFanShop(layout.fanShop, facilities.wayfinding);
    drawTicketOffice(layout.ticketOffice, facilities.wayfinding);
    drawPlaza(layout, facilities.wayfinding);
    for (const auto& gate : layout.turnstiles) {
        drawWayfinding(facilities.wayfinding,Wayfinding::Validate,
                       {gate.x,.827f,gate.y+.242f},.286f,.16f);
    }
    drawEntranceBillboard(layout.entranceBillboard, facilities.entranceBillboardImage);
}

void drawPlayerTunnel(const StadiumLayout& layout) {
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
        drawBox({roofX, 1.46f, wallZ}, {roofLength, 2.92f, wallThickness}, palette::concrete);
        drawBox({thresholdX + 1.4f * scale, 0.63f, wallZ}, {2.80f * scale, 1.26f, wallThickness},
                palette::steel);
        drawBox({tunnel.center.x, 0.99f, edge}, {tunnel.size.x, 0.14f, 0.025f}, palette::facadeRed);
    }
    for (float fraction : {-0.33f, 0.0f, 0.33f}) {
        drawBox({roofX + roofLength * fraction, 2.86f, tunnel.center.y}, {0.50f * scale, 0.035f, 0.32f * scale},
                {1.0f, 0.91f, 0.66f});
    }
}

}  // namespace team12
