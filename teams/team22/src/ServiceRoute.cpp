#include "ServiceRoute.h"
#include "Drawing.h"
#include <algorithm>
#include <cmath>

namespace team22 {
namespace {
using namespace drawing;
}

void ServiceRoute::drawVehicle() const {
    const auto p = pose_.position, forward = pose_.forward;
    const float wheelDegrees = glm::degrees(float(std::fmod(pose_.traveledMeters/RoutePath::wheelRadius, 6.283185307179586)));
    constexpr float wheelRadius = RoutePath::wheelRadius;
    glPushMatrix();
    glTranslatef(p.x, .034f, p.y);
    glRotatef(glm::degrees(std::atan2(forward.x, forward.y)), 0, 1, 0);
    const float wet = pose_.washSeconds >= 0 ? eased(pose_.washSeconds/2.f) : 0.f;
    const Color paint = glm::mix(Color{.15f,.46f,.65f},Color{.10f,.34f,.48f},wet*.55f);
    constexpr Color trim{.12f,.17f,.20f}, glass{.25f,.40f,.48f};
    // Compact sedan with separate hood, trunk, cabin and contrasting bumpers.
    paving(0, .003f, 0, 1.65f, 3.72f, {.13f,.15f,.15f});
    block(0,.51f,0,1.68f,.47f,3.55f,paint);
    block(0,.77f,.99f,1.59f,.14f,1.44f,paint);
    block(0,.78f,-1.23f,1.59f,.14f,.92f,paint);
    block(0,.33f,1.78f,1.50f,.15f,.12f,trim);
    block(0,.33f,-1.78f,1.50f,.15f,.12f,trim);
    // Sloping windshields and roof (each window is a single glass face).
    color(glass);
    glBegin(GL_QUADS);
    glNormal3f(0,.65f,.76f);
    glVertex3f(-.70f,.84f,.90f); glVertex3f(.70f,.84f,.90f);
    glVertex3f(.58f,1.30f,.50f); glVertex3f(-.58f,1.30f,.50f);
    glNormal3f(0,.65f,-.76f);
    glVertex3f(.70f,.84f,-.96f); glVertex3f(-.70f,.84f,-.96f);
    glVertex3f(-.58f,1.30f,-.57f); glVertex3f(.58f,1.30f,-.57f);
    for(float side : {-1.f,1.f}) {
        glNormal3f(side,.2f,0);
        const float front=side>0?-.96f:.90f, back=side>0?.90f:-.96f;
        const float topFront=side>0?-.57f:.50f, topBack=side>0?.50f:-.57f;
        glVertex3f(side*.70f,.84f,back); glVertex3f(side*.70f,.84f,front);
        glVertex3f(side*.58f,1.30f,topFront); glVertex3f(side*.58f,1.30f,topBack);
    }
    glEnd();
    block(0,1.315f,-.035f,1.21f,.075f,1.13f,paint);
    // Patches of suds build up during washing and shrink during the rinse.
    if (pose_.washSeconds >= 0 && pose_.washSeconds < 8.5f) {
        const float u=pose_.washSeconds;
        const float foam=eased(u/2.5f)*(1-eased((u-5.8f)/2.7f));
        color({.86f,.95f,.97f});
        for (float z : {-1.34f,-.27f,.25f,1.15f})
            for (float x : {-.39f,.0f,.39f}) {
                glPushMatrix();
                const bool roof=std::abs(z)<.5f;
                glTranslatef(x,roof?1.357f:.857f,z);
                glScalef(1.0f,.95f,.68f);
                citylab::shapes::disk(.22f*foam,8);
                glPopMatrix();
            }
    }
    for (float side : {-1.f,1.f}) {
        block(side*.64f,1.065f,-.045f,.055f,.43f,.065f,trim);
        block(side*.83f,.77f,.50f,.12f,.13f,.24f,paint);
        block(side*.51f,.61f,1.775f,.30f,.12f,.044f,{.97f,.92f,.65f});
        luminousPanel(side*.54f,.60f,-1.775f,.26f,.13f,.043f,
                      pose_.braking ? Color{1.f,.23f,.10f} : Color{.42f,.08f,.055f});
        for (float z : {-1.14f,1.14f}) {
            glPushMatrix();
            glTranslatef(side*.76f,wheelRadius,z);
            glRotatef(-side*90,0,0,1);
            glRotatef(side * wheelDegrees,0,1,0);
            color(trim);
            citylab::shapes::cylinder(wheelRadius,.18f,12);
            block(0,.185f,0,.33f,.027f,.061f,paint);
            glPopMatrix();
        }
    }
    glPopMatrix();
}

void ServiceRoute::drawQueueMarking() const {
    const auto p = path_.curves()[RoutePath::queueIndex][0], forward = tangent(path_.curves()[RoutePath::queueIndex],0);
    glPushMatrix();
    glTranslatef(p.x,.052f,p.y);
    glRotatef(glm::degrees(std::atan2(forward.x,forward.y)),0,1,0);
    constexpr Color paint{.96f,.72f,.28f};
    paving(0,0,2.05f,2.62f,.14f,paint);
    for (float x : {-1.25f,1.25f}) {
        for (float z : {-1.60f,-.58f,.44f,1.46f})
            paving(x,0,z,.11f,.62f,paint);
    }
    glPopMatrix();
}

void ServiceRoute::drawGuide() const {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LINE_BIT | GL_POINT_BIT);
    glDisable(GL_LIGHTING);
    glLineWidth(2);
    color({.1f,1.f,.72f});
    glBegin(GL_LINE_LOOP);
    for (const auto& c : path_.curves())
        for (int j = 0; j < 24; ++j) {
            const auto p = point(c, float(j)/24);
            glVertex3f(p.x,.17f,p.y);
        }
    glEnd();
    color({1,.72f,.28f});
    glPointSize(6);
    for (const auto& c : path_.curves()) {
        glBegin(GL_LINE_STRIP);
        for (auto p : c) glVertex3f(p.x,.24f,p.y);
        glEnd();
        glBegin(GL_POINTS);
        for (auto p : c) glVertex3f(p.x,.30f,p.y);
        glEnd();
    }
    // Independent midpoint from the hand calculation in the report.
    glPushMatrix();
    const auto midpoint=point(path_.curves()[0],.5f);
    glTranslatef(midpoint.x,.34f,midpoint.y);
    color({1.f,.36f,.07f});
    citylab::shapes::sphere(.32f,8,5);
    glPopMatrix();
    glPopAttrib();
}
}
