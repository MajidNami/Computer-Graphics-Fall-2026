#include "SecurityBooth.h"
#include "Lighting.h"
#include "Materials.h"
#include "Roof.h"

#include <cmath>
#include <string_view>
#include <citylab/Shapes.h>

namespace team12 {
namespace {

// Plot +X is the driver's right. Cabin +Z faces the road, +X the crossing.
// The curb ends at x=77.2 and the crossing starts at z=-10.5.
constexpr float centerX = 78.45f, centerZ = -12.1f;
constexpr glm::vec3 graphite{.105f,.14f,.18f}, white{.88f,.89f,.87f};
constexpr glm::vec3 red{.79f,.035f,.068f}, metal{.42f,.49f,.54f};
constexpr glm::vec3 navy{.075f,.13f,.23f}, skin{.78f,.49f,.32f};

void place(float scale) {
    glScalef(scale,1,scale);
    glTranslatef(centerX,0,centerZ);
    glRotatef(-90,0,1,0);
}

void drawShell() {
    const ScopedMaterial paint{semiGloss};
    {
        const ScopedMaterial foundation{matte};
        drawBox({0,.08f,0},{3,.16f,2.25f},palette::concrete);
    }
    // Insulated back, waist panels and corner posts.
    // Bridge the last 10 cm from the crossing and extend the door landing.
    drawBox({1.55f,.0715f,0},{.10f,.143f,2.25f},palette::paving);
    drawBox({1.95f,.0715f,-.7875f},{.70f,.143f,.675f},palette::paving);
    drawBox({0,.55f,1.065f},{3,.78f,.12f},white);
    drawBox({-1.44f,.55f,0},{.12f,.78f,2.01f},white);
    drawBox({1.44f,.55f,.49f},{.12f,.78f,1.03f},white);
    for (float x : {-1.44f,1.44f})
        drawBox({x,1.68f,1.065f},{.12f,1.48f,.12f},graphite);
    drawBox({0,.32f,1.135f},{3,.12f,.02f},red);
    drawBox({0,.916f,1.1425f},{3,.048f,.035f},graphite);
    drawBox({-1.51f,.32f,0},{.02f,.12f,2.25f},red);
    drawBox({1.51f,.32f,.55f},{.02f,.12f,1.15f},red);
    // Closed pedestrian door with a vision panel, kick plate and pull.
    drawBox({1.44f,.59f,-.515f},{.12f,.86f,.98f},graphite);
    for (float z : {-.955f,-.075f})
        drawBox({1.44f,1.72f,z},{.12f,1.4f,.10f},graphite);
    drawBox({1.44f,2.28f,-.515f},{.12f,.28f,.78f},graphite);
    drawBox({1.51f,.27f,-.515f},{.02f,.17f,.88f},metal);
    for (float y : {1.08f,1.39f})
        drawBox({1.54f,y,-.075f},{.08f,.035f,.035f},metal);
    drawBox({1.6f,1.235f,-.075f},{.04f,.35f,.04f},white);


    // Sliding service sash and stainless document ledge.
    for (float x : {-.39f,.51f})
        drawBox({x,1.68f,1.065f},{.05f,1.48f,.10f},graphite);
    drawBox({.06f,1.83f,1.065f},{.85f,.05f,.10f},graphite);
    drawBox({.06f,1.045f,1.065f},{.85f,.21f,.10f},graphite);
    {
        const ScopedMaterial steel{polished};
        drawBox({.06f,1.125f,1.2075f},{1.02f,.05f,.185f},metal);
    }
    drawBox({.47f,1.36f,1.085f},{.03f,.17f,.04f},metal);
    // Continuous fascia with a recessed soffit and a thin red cap.
    drawBox({0,2.59f,0},{3.06f,.34f,2.30f},graphite);
    drawBox({0,2.795f,0},{3.28f,.07f,2.49f},red);
    drawBox({0,2.86f,0},{3.22f,.06f,2.43f},white);
    for (float x : {-1.13f,1.13f})
        drawBox({x,2.59f,1.158f},{.28f,.045f,.016f},red);

    // Bracket and weather hood aimed down the incoming lane.
    drawBox({1.31f,2.59f,1.23f},{.075f,.08f,.16f},metal);
    drawBox({1.31f,2.465f,1.28f},{.05f,.17f,.05f},metal);
    const ScopedMatrix camera;
    glTranslatef(1.31f,2.32f,1.28f);
    glRotatef(55,0,1,0);
    glRotatef(16,1,0,0);
    drawBox({0,0,0},{.145f,.13f,.26f},white);
    drawBox({0,0,.14f},{.12f,.105f,.02f},graphite);
    drawBox({0,0,.155f},{.056f,.056f,.01f},{.07f,.26f,.36f});
}

void drawDesk(bool green) {
    drawBox({-.23f,.95f,.70f},{2.16f,.07f,.59f},{.46f,.31f,.22f});
    for (float x : {-1.2f,.74f})
        drawBox({x,.5375f,.70f},{.075f,.755f,.54f},graphite);
    drawBox({.04f,.998f,.55f},{.37f,.026f,.14f},graphite);
    drawBox({.53f,1.025f,.59f},{.24f,.08f,.21f},navy);
    drawBox({.47f,1.08f,.56f},{.06f,.03f,.06f},red);
    drawBox({.59f,1.08f,.56f},{.06f,.03f,.06f},metal);
    {
        const ScopedMaterial led{emissive,green ? glm::vec3{.04f,.85f,.23f} : red};
        drawBox({.53f,1.07f,.65f},{.18f,.01f,.025f},graphite);
    }
    // Monitor faces the operator. A tiled camera display is mounted behind him.
    drawBox({-.68f,1.08f,.73f},{.055f,.19f,.055f},metal);
    drawBox({-.68f,1.36f,.73f},{.61f,.37f,.05f},graphite);
    drawBox({-.76f,1.77f,-.965f},{1.08f,.67f,.08f},graphite);
    const ScopedMaterial lcd{emissive,{.08f,.22f,.27f}};
    drawBox({-.68f,1.36f,.70f},{.55f,.31f,.01f},navy);
    for (float x : {-1.015f,-.505f}) for (float y : {1.615f,1.925f}) {
        drawBox({x,y,-.92f},{.48f,.28f,.01f},navy);
        drawBox({x,y+.08f,-.912f},{.48f,.12f,.006f},metal);
        drawBox({x+(y-1.78f)*.55f,y-.045f,-.91f},{.13f,.055f,.01f},white);
        drawBox({x-.20f,y+.10f,-.905f},{.025f,.025f,.008f},red);
    }
}

void drawOperator(float time) {
    // Pedestal chair and seated uniformed operator.
    drawBox({0,.195f,.04f},{.48f,.07f,.45f},graphite);
    drawBox({0,.39f,.04f},{.10f,.32f,.10f},metal);
    drawBox({0,.60f,.04f},{.50f,.10f,.44f},graphite);
    drawBox({0,.91f,-.215f},{.47f,.62f,.07f},graphite);
    for (float sign : {-1.f,1.f}) {
        const float x = .107f*sign;
        drawBox({x,.72f,.24f},{.18f,.14f,.44f},navy);
        drawBox({x,.495f,.39f},{.14f,.31f,.14f},navy);
        drawBox({x,.25f,.44f},{.15f,.18f,.26f},graphite);
        drawBox({sign*.242f,1.11f,.085f},{.115f,.26f,.14f},navy);
        drawBox({sign*.242f,1.045f,.285f},{.10f,.10f,.26f},skin);
        drawBox({sign*.242f,1.045f,.48f},{.105f,.08f,.13f},skin);
        drawBox({sign*.242f,1.23f,.16f},{.09f,.035f,.01f},white);
    }
    drawBox({0,1.03f,.065f},{.37f,.48f,.245f},navy);
    drawBox({0,1.18f,.194f},{.34f,.035f,.013f},white);
    drawBox({.106f,1.125f,.194f},{.052f,.06f,.013f},{.92f,.65f,.18f});
    drawBox({0,1.306f,.07f},{.12f,.072f,.12f},skin);
    const ScopedMatrix head;
    glTranslatef(0,1.452f,.07f);
    glRotatef(12.f+32.f*std::sin(glm::radians(45.f*time)),0,1,0);
    glColor3fv(&skin.x);
    citylab::shapes::sphere(.134f,10,6);
    for (float x : {-.045f,.045f}) drawBox({x,0,.126f},{.021f,.014f,.012f},graphite);
    drawBox({0,-.027f,.135f},{.028f,.036f,.024f},skin);
    drawBox({0,.10f,0},{.27f,.09f,.26f},navy);
    drawBox({0,.063f,.17f},{.245f,.018f,.08f},graphite);
    drawBox({0,.109f,.135f},{.044f,.043f,.01f},white);
}

Mesh securityLabel() {
    Mesh mesh;
    constexpr float pixel = .035f;
    int column = 0;
    for (char letter : std::string_view{"SECURITY"}) {
        const auto rows = stadiumGlyph(letter);
        for (int row = 0; row < 7; ++row) {
            int x = 0;
            while (x < 5) {
                if (!(rows[row] & (16u >> x))) { ++x; continue; }
                const int first = x;
                while (x < 5 && (rows[row] & (16u >> x))) ++x;
                const float l = (column+first-23.5f)*pixel, r = (column+x-23.5f)*pixel;
                const float y = (2.5f-row)*pixel;
                addQuad(mesh,{l,y,0},{r,y,0},{r,y+pixel,0},{l,y+pixel,0});
            }
        }
        column += 6;
    }
    return mesh;
}

}  // namespace

void SecurityBooth::init(citylab::Context& ctx, const StadiumLayout& layout) {
    scale_ = layout.parking.size.x / 20.f;
    const auto wall = [&](float x,float z,float width,float depth) {
        const float px = centerX-z, pz = centerZ+x;
        ctx.addCollider({(px-depth*.5f)*scale_,0,(pz-width*.5f)*scale_},
                        {(px+depth*.5f)*scale_,2.76f,(pz+width*.5f)*scale_});
    };
    for (float side : {-1.f,1.f}) {
        wall(0,side*1.065f,3,.12f);
        wall(side*1.44f,0,.12f,2.01f);
    }
    lettering_ = securityLabel();
    shell_.compile(drawShell);
}

void SecurityBooth::draw(float night, float time, bool green) const {
    const ScopedMatrix cabin;
    place(scale_);
    shell_.draw(drawShell);
    {
        const ScopedMaterial lamps{emissive,glm::vec3{1,.81f,.57f}*night};
        drawBox({0,2.396f,.32f},{1.14f,.048f,.27f},white);
        drawBox({1.555f,2.34f,-.48f},{.11f,.11f,.40f},white);
    }
    {
        const ScopedMaterial sign{emissive,glm::vec3{.28f+.72f*night}};
        for (int side = 0; side < 2; ++side) {
            const ScopedMatrix face;
            if (side) glRotatef(90,0,1,0);
            glTranslatef(0,2.59f,side ? 1.535f : 1.155f);
            drawMesh(lettering_,white);
        }
    }
    // ScopedMaterial restores GL_LIGHT2 before the rest of the plot is drawn.
    const ScopedMaterial interior{matte};
    applyBoothLight(night);
    drawBox({0,1.29f,-1.065f},{3,2.26f,.12f},{.85f,.79f,.67f});
    drawDesk(green);
    drawOperator(time);
}

void SecurityBooth::drawGlass(glm::vec3 camera) const {
    if (showingNormals()) return;
    const ScopedMatrix cabin;
    place(scale_);
    const glm::vec3 eye{camera.z/scale_-centerZ,camera.y,centerX-camera.x/scale_};
    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_CURRENT_BIT);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);
    {
        const ScopedMaterial glass{polished};
        glColor4f(.43f,.72f,.82f,.19f);
        glBegin(GL_QUADS);
        // Convex cabin: draw the opposite windows before the near ones.
        for (bool nearSide : {false,true}) {
            const auto pane = [&](glm::vec3 a,glm::vec3 right,float height) {
                const glm::vec3 up{0,height,0};
                const auto n = glm::normalize(glm::cross(right,up));
                if ((glm::dot(eye-a,n)>0) != nearSide) return;
                glNormal3fv(&n.x);
                for (auto p : {a,a+right,a+right+up,a+up}) glVertex3fv(&p.x);
            };
            pane({-1.38f,.94f,1.065f},{.965f,0,0},1.48f);
            pane({.535f,.94f,1.065f},{.845f,0,0},1.48f);
            pane({-.365f,1.855f,1.065f},{.85f,0,0},.565f);
            pane({-.365f,1.15f,1.065f},{.85f,0,0},.655f);
            pane({-1.44f,.94f,-1.005f},{0,0,2.01f},1.48f);
            pane({1.44f,.94f,1.005f},{0,0,-1.03f},1.48f);
            pane({1.44f,1.02f,-.125f},{0,0,-.78f},1.12f);
        }
        glEnd();
    }
    glPopAttrib();
}

}  // namespace team12
