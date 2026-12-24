#include "Plaza.h"

#include <algorithm>
#include <array>
#include <glm/gtc/constants.hpp>
#include "Roof.h"

namespace team12 {
namespace {

using namespace plazaPalette;
constexpr int signWidth = 128;
constexpr int signHeight = 16;
constexpr int atlasHeight = 1024;
constexpr int signCount = static_cast<int>(Wayfinding::Count);
static_assert(signCount * signHeight <= atlasHeight);
constexpr std::array<std::string_view, signCount> signs{{
    "ALLIANZ ARENA", "< STADIUM", "TICKETS >", "FAN SHOP >", "PARKING >",
    "01  EUR 25", "02  EUR 25", "HOME / AWAY", "SCARVES", "FOOTBALLS",
    "CHECKOUT", "ACCESSIBLE", "ENTRY >", "< EXIT", "TICKETS", "FC BAYERN FAN SHOP", "OPEN 10:00-20:00", "MATCHDAY COLLECTION",
    "EUR 89", "EUR 18", "EUR 24", "TICKET VALIDATION", "PAY HERE",
    "01", "02", "03", "04", "05", "06", "07", "08", "09", "10", "11", "12"
}};

glm::vec2 portalColumn(const StadiumLayout& layout, float side) {
    return layout.entrancePortal.center + glm::vec2{side * (layout.plot.gateWidth * 0.5f + 0.5f), 0};
}

glm::vec2 waitingBench(const StadiumLayout& layout, float index) {
    return layout.ticketCourt.center + glm::vec2{2.8f * index, -3.2f};
}

void fixtureCollider(citylab::Context& ctx, glm::vec2 center, glm::vec2 half, float height) {
    ctx.addCollider({center.x - half.x, 0, center.y - half.y},
                    {center.x + half.x, height, center.y + half.y});
}

void translateTo(glm::vec2 point) {
    glTranslatef(point.x, 0, point.y);
}

void drawPortal(const StadiumLayout& layout, GLuint texture) {
    const auto& portal = layout.entrancePortal;
    for (float side : {-1.0f, 1.0f}) {
        const auto p = portalColumn(layout, side);
        drawBox({p.x,.28f,p.y}, {0.72f,.56f,1.9f}, graphite);
        drawBox({p.x,4.35f,p.y}, {.42f,8.3f,1.28f}, metal);
        drawBox({p.x + side*.24f,4.37f,p.y}, {.20f,8.34f,1.36f}, red);
        drawBox({p.x,4.31f,p.y+.654f}, {.11f,7.44f,.042f}, white);
    }
    const ScopedMatrix frame;
    translateTo(portal.center);
    glTranslatef(0,4.35f,0);
    Mesh canopy;
    const float w = portal.size.x * .5f;
    const float d = portal.size.y * .5f;
    const std::array<glm::vec2, 4> footprint{{{-w+.48f,d}, {w-.48f,d}, {w,-d}, {-w,-d}}};
    addWedge(canopy, footprint, 3.78f, 4.12f);
    drawMesh(canopy, deepRed);
    drawBox({0,4.14f,-.2f}, {portal.size.x-.92f,.075f,portal.size.y-.52f}, metal);
    drawBox({0,4.31f,d-.14f}, {8.20f,1.03f,.36f}, graphite);
    drawWayfinding(texture, Wayfinding::Arena, {0,4.31f,d+.046f}, 7.7f,.91f);
    for (float side : {-1.0f,1.0f}) {
        const float x = side*4.54f;
        Mesh badge, diamond;
        addQuad(badge, {x-.29f,4.30f,d}, {x,4.01f,d}, {x+.29f,4.30f,d}, {x,4.59f,d});
        addQuad(diamond, {x-.12f,4.30f,d+.01f}, {x,4.11f,d+.01f},
                {x+.12f,4.30f,d+.01f}, {x,4.49f,d+.01f});
        drawMesh(badge, white);
        drawMesh(diamond, blue);
        drawBox({side*2.7f,3.76f,0}, {3.8f,.06f,.085f}, white);
    }
}

void drawDirectory(GLuint texture, glm::vec2 point) {
    const ScopedMatrix frame;
    translateTo(point);
    glRotatef(-18,0,1,0);
    drawBox({0,1.28f,0}, {1.8f,2.25f,.16f}, graphite);
    drawBox({0,.12f,0}, {1.92f,.24f,.47f}, metal);
    constexpr Wayfinding labels[]{Wayfinding::Stadium,Wayfinding::Tickets,Wayfinding::Shop,Wayfinding::Parking};
    for (int i = 0; i < 4; ++i) {
        drawWayfinding(texture, labels[i], {0,2.18f-i*.29f,.088f}, 1.72f,.26f);
    }
    // A compact plan of the oval and eastern public spine.
    glColor3f(white.r,white.g,white.b);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 12; ++i) {
        const auto p = ovalPoint({.47f,.23f}, glm::two_pi<float>()*i/12.0f);
        glVertex3f(p.x-.18f,p.y+.61f,.09f);
    }
    glEnd();
    drawBox({.46f,.62f,.09f}, {.09f,.48f,.012f}, red);
    drawBox({.60f,.76f,.09f}, {.22f,.13f,.012f}, blue);
}

}  // namespace

GLuint makeWayfinding(citylab::Context& ctx) {
    std::vector<unsigned char> pixels(signWidth * atlasHeight * 4);
    for (int i = 0; i < signCount; ++i) {
        for (int row = 1; row < signHeight-1; ++row) {
            for (int x = 1; x < signWidth-1; ++x) {
                const auto p = 4*((i*signHeight+row)*signWidth+x);
                pixels[p] = row < 3 ? 186 : 28;
                pixels[p+1] = row < 3 ? 5 : 32;
                pixels[p+2] = row < 3 ? 45 : 40;
                pixels[p+3] = 255;
            }
        }
        const int letters = static_cast<int>(signs[i].size());
        const int advance = std::min(10,(signWidth-8)/letters);
        const int offset = (signWidth - advance*letters+advance-5)/2;
        for (std::size_t c = 0; c < signs[i].size(); ++c) {
            const char ch = signs[i][c];
            auto glyph = stadiumGlyph(ch);
            if (ch == '<') glyph = {2,4,8,16,8,4,2};
            if (ch == '>') glyph = {8,4,2,1,2,4,8};
            if (ch == '/') glyph = {1,1,2,4,8,16,16};
            for (int r = 0; r < 7; ++r) {
                for (int x = 0; x < 5; ++x) {
                    if ((glyph[r] & (16u >> x)) == 0) continue;
                    const auto p = 4*((i*signHeight+12-r)*signWidth+offset+advance*c+x);
                    pixels[p] = pixels[p+1] = pixels[p+2] = 248;
                }
            }
        }
    }
    return ctx.createTexture(signWidth, atlasHeight, pixels.data(), {false, false, true});
}

void drawWayfinding(GLuint texture, Wayfinding label, glm::vec3 center, float width, float height) {
    if (!texture) return;
    glPushAttrib(GL_ENABLE_BIT | GL_TEXTURE_BIT | GL_CURRENT_BIT);
    glDisable(GL_LIGHTING);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, texture);
    glColor3f(1,1,1);
    const float lo = (static_cast<int>(label)*signHeight+1.5f)/atlasHeight;
    const float hi = (static_cast<int>(label)*signHeight+signHeight-1.5f)/atlasHeight;
    const float l = center.x-width*.5f, r = center.x+width*.5f;
    const float b = center.y-height*.5f, t = center.y+height*.5f;
    glBegin(GL_QUADS);
    glTexCoord2f(.012f,lo); glVertex3f(l,b,center.z);
    glTexCoord2f(.988f,lo); glVertex3f(r,b,center.z);
    glTexCoord2f(.988f,hi); glVertex3f(r,t,center.z);
    glTexCoord2f(.012f,hi); glVertex3f(l,t,center.z);
    glEnd();
    glPopAttrib();
}

void drawPaving(Footprint area, float height, glm::vec3 paint) {
    const auto lo = area.center-area.size*.5f, hi = area.center+area.size*.5f;
    glColor3f(paint.r,paint.g,paint.b);
    glNormal3f(0,1,0);
    glBegin(GL_QUADS);
    glVertex3f(lo.x,height,lo.y); glVertex3f(lo.x,height,hi.y);
    glVertex3f(hi.x,height,hi.y); glVertex3f(hi.x,height,lo.y);
    glEnd();
}

void drawPlazaBench() {
    drawBox({0,.47f,0}, {1.78f,.085f,.47f}, {.25f,.17f,.12f});
    drawBox({0,.82f,-.23f}, {1.76f,.26f,.075f}, {.30f,.20f,.13f});
    drawBox({0,.94f,-.23f}, {1.75f,.045f,.084f}, deepRed);
    for (float side : {-1.0f,1.0f}) {
        drawBox({side*.69f,.22f,0}, {.095f,.44f,.42f}, graphite);
        drawBox({side*.69f,.62f,-.23f}, {.086f,.64f,.08f}, metal);
    }
}

void drawPlazaPlanter() {
    drawBox({0,.24f,0}, {1.08f,.48f,1.08f}, graphite);
    drawBox({0,.46f,0}, {1.14f,.10f,1.14f}, metal);
    Mesh shrub;
    const glm::vec3 tip{0,.92f,0};
    addTriangle(shrub, {-.48f,.51f,-.44f}, tip, {.48f,.51f,-.44f});
    addTriangle(shrub, {.48f,.51f,-.44f}, tip, {.48f,.51f,.44f});
    drawMesh(shrub, {.22f,.42f,.20f});
    shrub.clear();
    addTriangle(shrub, {.48f,.51f,.44f}, tip, {-.48f,.51f,.44f});
    addTriangle(shrub, {-.48f,.51f,.44f}, tip, {-.48f,.51f,-.44f});
    drawMesh(shrub, {.32f,.48f,.21f});
}

void drawPlazaBin() {
    drawBox({0,.4f,0}, {.36f,.80f,.37f}, graphite);
    drawBox({0,.80f,0}, {.41f,.10f,.40f}, metal);
    drawBox({0,.67f,.189f}, {.23f,.10f,.015f}, deepRed);
}

void registerPlaza(const StadiumLayout& layout, citylab::Context& ctx) {
    for (float side : {-1.0f, 1.0f}) {
        fixtureCollider(ctx, portalColumn(layout, side), {.37f,.96f}, 8.54f);
        fixtureCollider(ctx, waitingBench(layout, side), {.90f,.27f}, .98f);
    }
    fixtureCollider(ctx, layout.directory, {.99f,.53f}, 2.41f);
}

void drawPlaza(const StadiumLayout& layout, GLuint texture) {
    drawPortal(layout, texture);
    const auto path = layout.paths[0];
    const float width = path.size.x;
    const float south = path.center.y - path.size.y*.5f;
    for (float side : {-1.0f,1.0f}) {
        const float x = side*(width*.5f-.25f);
        drawPaving({{x,path.center.y},{.16f,path.size.y}}, .132f, metal);
        drawPaving({{x-side*.29f,path.center.y},{.12f,path.size.y}}, .133f, deepRed);
    }
    for (float z = south+.6f; z < layout.plot.depth*.5f-.18f; z += 1.15f) {
        drawPaving({{path.center.x,z},{width-.8f,.038f}}, .134f, graphite);
    }
    const auto promenade = layout.paths[1];
    for (float side : {-1.0f,1.0f}) {
        drawPaving({{promenade.center.x,promenade.center.y+side*(promenade.size.y*.5f-.2f)},
                    {promenade.size.x,.12f}}, .134f, metal);
    }
    for (float x = promenade.center.x-promenade.size.x*.5f+1; x < promenade.center.x+promenade.size.x*.5f; x += 2.2f) {
        drawPaving({{x,promenade.center.y},{.036f,promenade.size.y-.44f}}, .135f, graphite);
    }
    for (float side : {-1.0f,1.0f}) {
        const ScopedMatrix bench;
        translateTo(waitingBench(layout,side));
        glTranslatef(0,.122f,0);
        drawPlazaBench();
        glTranslatef(side*1.35f,0,0);
        drawPlazaPlanter();
    }
    {
        const ScopedMatrix bin;
        translateTo(waitingBench(layout,0));
        glTranslatef(0,.122f,0);
        drawPlazaBin();
    }
    drawDirectory(texture, layout.directory);
}

}  // namespace team12
