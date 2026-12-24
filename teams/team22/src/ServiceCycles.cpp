#include "ServiceCycles.h"
#include "Drawing.h"
#include "Forecourt.h"
#include "ServiceBuilding.h"

namespace team22 {
namespace {
using namespace drawing;
constexpr Color steel{.12f,.18f,.20f}, teal{.075f,.53f,.50f}, ivory{.84f,.88f,.86f}, amber{.94f,.57f,.17f};
void cylinder(glm::vec3 a,glm::vec3 b,float r,Color c,int slices=8) {
    tube(a,b,r,c,slices);
}
void hose(glm::vec3 start,glm::vec3 end,float sag,Color shade) {
    auto previous=start;
    for(int i=1;i<=7;++i) {
        const float u=float(i)/7;
        auto at=glm::mix(start,end,u);
        const float bow=std::sin(3.14159265f*u);
        at.y=std::max(.10f,at.y-sag*bow);
        at.x+=.12f*bow;
        cylinder(previous,at,.035f,shade,5);
        previous=at;
    }
}
void driver(const EvCycle& p) {
    if(!p.driverVisible) return;
    glPushMatrix();
    glTranslatef(p.driver.x,p.driver.y,p.driver.z);
    const float h=.64f+.36f*p.stand;
    glScalef(1,h,1);
    glRotatef(p.yaw,0,1,0);
    const Color coat{.22f,.40f,.60f}, skin{.74f,.52f,.36f}, pants{.18f,.21f,.27f};
    for(float side:{-1.f,1.f}) {
        const float step=side*p.walkPhase;
        cylinder({side*.10f,.78f,0},{side*.10f,.14f,step},.079f,pants,6);
        block(side*.10f,.076f,step+.055f,.16f,.14f,.26f,steel);
    }
    block(0,1.03f,0,.39f,.50f,.235f,coat);
    block(0,1.30f,0,.12f,.12f,.11f,skin);
    glPushMatrix();
    glTranslatef(0,1.49f,0);
    glScalef(.10f,.127f,.103f);
    color(skin);citylab::shapes::sphere(1,8,4);
    glPopMatrix();
    block(0,1.575f,-.012f,.177f,.065f,.18f,steel);
    for(float side:{-.036f,.036f}) block(side,1.508f,.098f,.022f,.012f,.008f,steel);
    const float a=glm::radians(p.yaw);
    const auto v=p.hand-p.driver;
    const glm::vec3 hand{std::cos(a)*v.x-std::sin(a)*v.z,v.y/h,std::sin(a)*v.x+std::cos(a)*v.z};
    const glm::vec3 shoulder{-.225f,1.18f,0};
    const auto elbow=glm::mix(shoulder,hand,.5f)+glm::vec3{-.035f,-.09f,0};
    cylinder(shoulder,elbow,.058f,coat,6);
    cylinder(elbow,hand,.046f,coat,6);
    block(hand.x,hand.y,hand.z,.082f,.085f,.098f,skin);
    cylinder({.225f,1.19f,0},{.28f,.83f,.02f},.057f,coat,6);
    block(.28f,.80f,.02f,.08f,.10f,.09f,skin);
    glPopMatrix();
}
}
void drawEvService(const EvCycle& p) {
    drawMovingEv(EvCycle::x,p.z,p.wheel,p.door);
    driver(p);
    const glm::vec3 anchor{21.48f,1.50f,-5.64f};
    hose(anchor,p.grip,.73f,steel);
    // Plug follows the hand during carry, then remains fixed to the car port.
    glPushMatrix();
    glTranslatef(p.grip.x,p.grip.y,p.grip.z);
    block(0,0,0,.14f,.105f,.09f,teal);
    block(-.092f,0,0,.055f,.065f,.063f,ivory);
    block(.04f,-.069f,0,.08f,.13f,.08f,steel);
    glPopMatrix();
}
void drawTankerService(const TankerCycle& p) {
    glPushMatrix();
    glTranslatef(TankerCycle::x,.025f,p.z);
    // Compact delivery tanker: cab in front (-Z), cylindrical tank and chassis.
    block(0,.57f,0,2.16f,.36f,6.65f,steel);
    block(0,1.43f,-2.47f,2.20f,1.70f,1.75f,ivory);
    block(0,1.97f,-3.36f,1.92f,.48f,.035f,{.17f,.31f,.39f});
    for(float side:{-1.f,1.f}) block(side*1.11f,1.96f,-2.49f,.035f,.44f,1.11f,{.17f,.31f,.39f});
    block(0,.64f,-3.37f,2.20f,.22f,.13f,steel);
    block(0,1.12f,-3.37f,.94f,.31f,.055f,steel);
    for(float y:{1.04f,1.15f,1.26f}) block(0,y,-3.405f,.84f,.027f,.022f,ivory);
    luminousPanel(0,2.36f,-2.36f,.25f,.10f,.18f,p.reversing?amber:Color{.55f,.34f,.13f});
    for(float side:{-1.f,1.f}) {
        block(side*.79f,.95f,-3.35f,.25f,.19f,.07f,{1.f,.92f,.67f});
        for(float axle:{-2.37f,1.75f,2.68f}) {
            glPushMatrix();
            glTranslatef(side*.94f,.46f,axle);
            glRotatef(-side*90,0,0,1);
            glRotatef(-side*p.wheel,0,1,0);
            color(steel);citylab::shapes::cylinder(.46f,.25f,8);
            glTranslatef(0,.253f,0);
            color(ivory);citylab::shapes::disk(.22f,8);
            glPopMatrix();
        }
    }
    // Long tank with colored band, rounded-looking end disks and valve box.
    glPushMatrix();
    glTranslatef(0,1.76f,-1.40f);
    glRotatef(90,1,0,0);
    // Local +Y maps +Z.
    color(ivory);citylab::shapes::cylinder(1.02f,4.39f,12);
    glTranslatef(0,1.85f,0);
    color(amber);citylab::shapes::cylinder(1.028f,.21f,12,false);
    glPopMatrix();
    // Mark the tank from the customer's side, separate from the colored band.
    glPushMatrix();
    glTranslatef(1.047f,1.78f,1.70f);
    glRotatef(90,0,1,0);
    block(.83f,.05f,0,1.85f,.48f,.045f,steel);
    glTranslatef(.065f,-.085f,.029f);
    glScalef(.84f,.84f,1.f);
    drawWayfindingLabel(0,0,0,"FUEL");
    glPopMatrix();
    block(0,.74f,3.12f,2.15f,.23f,.16f,steel);
    for(float side:{-1.f,1.f})
        luminousPanel(side*.78f,.87f,3.21f,.22f,.14f,.045f,p.reversing?ivory:Color{.75f,.15f,.09f});
    block(1.06f,.94f,2.17f,.19f,.43f,.50f,steel);
    glPopMatrix();

    // Delivery hose appears only after the truck has stopped and is retracted before departure.
    const glm::vec3 valve{TankerCycle::x+1.17f,.91f,p.z+2.17f};
    const glm::vec3 inlet{-22.78f,.24f,-19.76f};
    if(p.hose>.001f) hose(valve,glm::mix(valve,inlet,p.hose),.5f*p.hose,steel);
    // Simple service status / transfer level at the delivery island.
    block(-23.54f,.91f,-21.05f,.24f,1.35f,.38f,steel);
    block(-23.37f,1.49f,-21.05f,.08f,.44f,.67f,steel);
    luminousPanel(-23.317f,1.60f,-21.05f,.018f,.10f,.42f,p.pumping?teal:amber);
    const float bar=.42f*p.transfer;
    if(bar>.001f) luminousPanel(-23.313f,1.38f,-21.05f-.21f+bar*.5f,.018f,.10f,bar,teal);
}
}
