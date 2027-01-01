#include "Textures.h"
#include "Materials.h"
#include "Plaza.h"

#include <algorithm>
#include <cmath>
#include <array>
#include <glm/gtc/constants.hpp>
#include "Roof.h"
#include "FlagArtwork.h"

namespace team12 {
namespace {

using namespace plazaPalette;
constexpr int signWidth = 256;
constexpr int signHeight = 32;
constexpr int atlasWidth = 2*signWidth;
constexpr int atlasHeight = 1024;
constexpr int signCount = static_cast<int>(Wayfinding::Count);
static_assert((signCount + 1) / 2 * signHeight <= atlasHeight);
struct FlagRegion { int x, y, width, height; };
constexpr FlagRegion bayernFlag{0,640,flagArtwork::bayernWidth,flagArtwork::bayernHeight};
constexpr FlagRegion germanyFlag{386,640,120,72};
static_assert((signCount+1)/2*signHeight <= bayernFlag.y);
static_assert(bayernFlag.y+bayernFlag.height <= atlasHeight);
static_assert(germanyFlag.x+germanyFlag.width <= atlasWidth);
static_assert([] {
    int pixels = 0;
    for (const auto run : flagArtwork::bayernRuns) pixels += run >> 4;
    return pixels == bayernFlag.width*bayernFlag.height;
}(), "Bayern flag data must fill its atlas rectangle");

constexpr std::array<std::string_view, signCount> signs{{
    "ALLIANZ ARENA", "STADIUM", "TICKETS", "FAN SHOP", "PARKING",
    "01  EUR 25", "02  EUR 25", "HOME / AWAY", "SCARVES", "FOOTBALLS",
    "CHECKOUT", "ACCESSIBLE", "PARKING ENTRY", "PARKING EXIT", "TICKETS", "FC BAYERN FAN SHOP", "OPEN 10:00-20:00", "MATCHDAY COLLECTION",
    "EUR 89", "EUR 18", "EUR 24", "TICKET VALIDATION", "PAY HERE",
    "01", "02", "03", "04", "05", "06", "07", "08", "09", "10", "11", "12", "ARENA BROADCAST / VAR", "TECHNICAL BAY"
}};

glm::vec2 portalColumn(const StadiumLayout& layout, float side) {
    return layout.entrancePortal.center + glm::vec2{side * (layout.plot.gateWidth * 0.5f + 0.5f), 0};
}

glm::vec2 ticketQueueBin(const StadiumLayout& layout) {
    return glm::vec2{-8.65f,48.65f}*(layout.outerSize.x/112.f);
}

void fixtureCollider(citylab::Context& ctx, glm::vec2 center, glm::vec2 half, float height) {
    ctx.addCollider({center.x - half.x, 0, center.y - half.y},
                    {center.x + half.x, height, center.y + half.y});
}

void translateTo(glm::vec2 point) {
    glTranslatef(point.x, 0, point.y);
}

void drawPortal(const StadiumLayout& layout, GLuint texture, const Canopy& canopy, GLuint cloth) {
    const auto& portal = layout.entrancePortal;
    for (float side : {-1.0f, 1.0f}) {
        const auto p = portalColumn(layout, side);
        drawBox({p.x,.28f,p.y}, {0.72f,.56f,.98f}, graphite);
        {
            const ScopedMaterial finish{polished};
            drawBox({p.x,4.35f,p.y}, {.42f,8.3f,.79f}, metal);
        }
        drawBox({p.x + side*.24f,4.37f,p.y}, {.20f,8.34f,.82f}, red);
        drawBox({p.x,4.31f,p.y+.406f}, {.11f,7.44f,.042f}, white);
    }
    const ScopedMatrix frame;
    translateTo(portal.center);
    glTranslatef(0,4.35f,0);
    const float d = portal.size.y * 0.5f;
    glPushAttrib(GL_ENABLE_BIT | GL_POLYGON_BIT);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    constexpr glm::vec3 canopyRed{.68f,.045f,.133f};
    drawTexturedMesh(canopy.clothFront, deepRed, cloth, canopyRed);
    if (!showingNormals()) drawTexturedMesh(canopy.clothBack, deepRed, cloth, canopyRed);
    glPopAttrib();
    if (showingNormals()) drawSurfaceMarker(canopy.midpoint);
    drawBox({0,3.37f,d+.14f}, {8.20f,1.03f,.36f}, graphite);
    drawWayfinding(texture, Wayfinding::Arena, {0,3.37f,d+.325f}, 7.7f,.91f);
    Mesh cables;
    for (float side : {-1.f,1.f}) for (float depth : {-1.f,1.f}) {
        const glm::vec3 anchor{side*5.5f,3.58f,depth*.33f};
        const glm::vec3 tip{side*portal.size.x*.5f,depth > 0 ? 3.95f : 3.83f,depth*d};
        const glm::vec3 width{.016f,0,0}, height{0,.016f,0};
        addQuad(cables,anchor-width,tip-width,tip+width,anchor+width);
        addQuad(cables,anchor-height,tip-height,tip+height,anchor+height);
    }
    drawMesh(cables,metal);
    for (float side : {-1.0f,1.0f}) {
        const float x = side*4.54f;
        drawBox({side * 5.5f, 3.69f, 0}, {.19f, .53f, portal.size.y}, metal);
        drawBox({side * 3.94f, 4.19f, d + .14f}, {.085f, .62f, .085f}, metal);
        Mesh badge, diamond;
        addQuad(badge, {x-.29f,3.37f,d+.32f}, {x,3.08f,d+.32f}, {x+.29f,3.37f,d+.32f}, {x,3.66f,d+.32f});
        addQuad(diamond, {x-.12f,3.37f,d+.32f+.01f}, {x,3.18f,d+.32f+.01f},
                {x+.12f,3.37f,d+.32f+.01f}, {x,3.56f,d+.32f+.01f});
        drawMesh(badge, white);
        drawMesh(diamond, blue);
        drawBox({side*2.7f,3.76f,0}, {3.8f,.06f,.085f}, white);
    }
}

void drawDirectory(GLuint texture, const StadiumLayout& layout, GLuint wood) {
    const ScopedMatrix frame;
    translateTo(layout.directory);
    drawBox({0,1.44f,0},{2.54f,2.24f,.16f},graphite);
    drawTexturedBox({0,.22f,0},{2.64f,.20f,.54f},metal,wood,1.6f);
    drawBox({0,2.60f,0},{2.54f,.08f,.17f},red);
    const glm::vec2 entrance{layout.stadiumCenter.x,layout.stadiumCenter.z+layout.mainEntrance.y};
    const glm::vec2 destinations[]{entrance,layout.ticketOffice.center,layout.fanShop.center,layout.parking.center};
    constexpr Wayfinding labels[]{Wayfinding::Stadium,Wayfinding::Tickets,Wayfinding::Shop,Wayfinding::Parking};
    for (int i = 0; i < 4; ++i) {
        const float y = 2.26f-i*.52f;
        drawWayfinding(texture,labels[i],{.22f,y,.089f},1.95f,.40f);
        // Viewed from +Z, forward (-Z) is up on the directory.
        const auto d = destinations[i]-layout.directory;
        const ScopedMatrix arrow;
        glTranslatef(-.94f,y,.094f);
        glRotatef(glm::degrees(std::atan2(-d.y,d.x)),0,0,1);
        Mesh head;
        addTriangle(head,{.18f,0,0},{-.02f,.135f,0},{-.02f,-.135f,0});
        addQuad(head,{-.16f,-.045f,0},{-.02f,-.045f,0},{-.02f,.045f,0},{-.16f,.045f,0});
        drawMesh(head,white);
    }
}

}  // namespace

GLuint makeWayfinding(citylab::Context& ctx) {
    std::vector<unsigned char> pixels(atlasWidth * atlasHeight * 4);
    for (int i = 0; i < signCount; ++i) {
        const int x0 = (i%2)*signWidth, y0 = (i/2)*signHeight;
        const auto pixel = [&](int x, int y) { return pixels.data()+4*((y0+y)*atlasWidth+x0+x); };
        for (int y = 1; y < signHeight-1; ++y) for (int x = 1; x < signWidth-1; ++x) {
            auto* p = pixel(x,y);
            p[0] = y < 5 ? 186 : 28;
            p[1] = y < 5 ? 5 : 32;
            p[2] = y < 5 ? 45 : 40;
            p[3] = 255;
        }
        const auto text = signs[i];
        const bool directory = i >= int(Wayfinding::Stadium) && i <= int(Wayfinding::Parking);
        const int advance = std::min(directory ? 27 : 20, (signWidth-18)/static_cast<int>(text.size()));
        const int glyphWidth = std::min(directory ? 4 : 3, std::max(1, advance/6));
        const int offset = directory ? 18 : (signWidth - advance*static_cast<int>(text.size())+advance-5*glyphWidth)/2;
        for (std::size_t c = 0; c < text.size(); ++c) {
            auto glyph = stadiumGlyph(text[c]);
            if (text[c] == '/') glyph = {1,1,2,4,8,16,16};
            for (int y=0; y<7; ++y) for (int x=0; x<5; ++x) {
                if (!(glyph[y] & (16u >> x))) continue;
                for (int dy=0; dy<2; ++dy) for (int dx=0; dx<glyphWidth; ++dx) {
                    auto* p = pixel(offset+advance*c+x*glyphWidth+dx, 23-y*2+dy);
                    p[0] = p[1] = p[2] = 248;
                }
            }
        }
    }
    const auto writeFlagPixel = [&](FlagRegion region,int x,int y,const unsigned char* color) {
        auto* pixel = pixels.data()+4*((region.y+y)*atlasWidth+region.x+x);
        std::copy_n(color,3,pixel);
        pixel[3] = 255;
    };
    int offset = 0;
    for (const auto run : flagArtwork::bayernRuns) {
        for (int i = 0; i < (run >> 4); ++i, ++offset)
            writeFlagPixel(bayernFlag,offset%bayernFlag.width,offset/bayernFlag.width,
                           flagArtwork::bayernPalette[run & 15]);
    }
    constexpr unsigned char germany[3][3]{{255,206,0},{221,0,0},{0,0,0}};
    for (int y = 0; y < germanyFlag.height; ++y)
        for (int x = 0; x < germanyFlag.width; ++x)
            writeFlagPixel(germanyFlag,x,y,germany[y*3/germanyFlag.height]);
    return ctx.createTexture(atlasWidth, atlasHeight, pixels.data(), {false, false, true});
}

glm::vec4 flagAtlasRegion(bool germany) {
    const auto r = germany ? germanyFlag : bayernFlag;
    return {(r.x+.5f)/atlasWidth,(r.y+.5f)/atlasHeight,
            (r.x+r.width-.5f)/atlasWidth,(r.y+r.height-.5f)/atlasHeight};
}

void drawWayfinding(GLuint texture, Wayfinding label, glm::vec3 center, float width, float height, bool backlit) {
    if (showingNormals() || !texture) return;
    glPushAttrib(GL_ENABLE_BIT | GL_TEXTURE_BIT | GL_CURRENT_BIT);
    if (!backlit) glNormal3f(0,0,1);
    else glDisable(GL_LIGHTING);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, texture);
    glColor3f(1,1,1);
    const int index = static_cast<int>(label);
    const int x = (index%2)*signWidth, y = (index/2)*signHeight;
    const float lo = (y+1.5f)/atlasHeight, hi = (y+signHeight-1.5f)/atlasHeight;
    const float left = (x+1.5f)/atlasWidth, right = (x+signWidth-1.5f)/atlasWidth;
    const float l = center.x-width*.5f, r = center.x+width*.5f;
    const float b = center.y-height*.5f, t = center.y+height*.5f;
    glBegin(GL_QUADS);
    glTexCoord2f(left,lo); glVertex3f(l,b,center.z);
    glTexCoord2f(right,lo); glVertex3f(r,b,center.z);
    glTexCoord2f(right,hi); glVertex3f(r,t,center.z);
    glTexCoord2f(left,hi); glVertex3f(l,t,center.z);
    glEnd();
    glPopAttrib();
}

void drawPaving(Footprint area, float height, glm::vec3 paint) {
    if (showingNormals()) {
        drawFaceNormal({area.center.x, height, area.center.y}, {0, 1, 0});
        return;
    }
    const auto lo = area.center-area.size*.5f, hi = area.center+area.size*.5f;
    glColor3f(paint.r,paint.g,paint.b);
    glNormal3f(0,1,0);
    glBegin(GL_QUADS);
    glVertex3f(lo.x,height,lo.y); glVertex3f(lo.x,height,hi.y);
    glVertex3f(hi.x,height,hi.y); glVertex3f(hi.x,height,lo.y);
    glEnd();
}

void drawPlazaBench(GLuint wood) {
    const ScopedMaterial finish{semiGloss};
    drawTexturedBox({0,.47f,0},{1.78f,.085f,.47f},deepRed,wood,1.6f);
    drawTexturedBox({0,.714f,-.198f},{1.76f,.42f,.075f},deepRed,wood,1.6f);
    for (float side : {-1.f,1.f})
        drawBox({side*.69f,.22f,0},{.095f,.44f,.42f},graphite);
}

void drawPlazaBin() {
    drawBox({0,.4f,0}, {.36f,.80f,.37f}, graphite);
    drawBox({0,.80f,0}, {.41f,.10f,.40f}, metal);
    drawBox({0,.67f,.189f}, {.23f,.10f,.015f}, deepRed);
}

void registerPlaza(const StadiumLayout& layout, citylab::Context& ctx) {
    for (float side : {-1.0f, 1.0f}) {
        fixtureCollider(ctx, portalColumn(layout, side), {.37f,.49f}, 8.54f);
    }
    fixtureCollider(ctx, layout.directory, {1.32f,.27f}, 2.64f);
}

void drawPlaza(const StadiumLayout& layout, GLuint texture, const Canopy& canopy, GLuint cloth, GLuint wood) {
    drawPortal(layout, texture, canopy, cloth);
    const auto path = layout.paths[0];
    const float width = path.size.x;
    const float south = path.center.y - path.size.y*.5f;
    for (float side : {-1.0f,1.0f}) {
        const float x = path.center.x + side*(width*.5f-.25f);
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
    {
        const ScopedMatrix bin;
        translateTo(ticketQueueBin(layout));
        glTranslatef(0,.122f,0);
        drawPlazaBin();
    }
    drawDirectory(texture, layout, wood);
}

}  // namespace team12
