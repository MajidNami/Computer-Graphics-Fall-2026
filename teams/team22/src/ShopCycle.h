#pragma once
#include "Motion.h"
#include <glm/glm.hpp>

namespace team22 {
struct ShopCycle {
    static constexpr float period=43.f, floor=.12f;
    // The chosen products match the two vacant positions in the right shelf.
    static constexpr glm::vec3 shelfBox{3.03f,.990f,-35.73f};
    static constexpr glm::vec3 shelfBottle{3.03f,1.385f,-35.07f};
    static constexpr glm::vec3 counterBox{1.53f,1.343f,-38.30f};
    static constexpr glm::vec3 counterBottle{.80f,1.298f,-38.31f};
    static constexpr glm::vec3 terminal{1.07f,1.27f,-38.13f};
    glm::vec3 body{}, left{}, right{}, box{}, bottle{}, card{};
    float yaw=180, stride=0, cashier=0;
    bool cardVisible=false, paid=false, processing=false;
    static float lerpTime(float t,float a,float b) {return eased((t-a)/(b-a));}
    static ShopCycle at(double seconds) {
        const float t=float(std::fmod(std::isfinite(seconds)?std::max(0.0,seconds):0.0,period));
        ShopCycle p;
        const auto ease=[t](float a,float b){return lerpTime(t,a,b);};
        struct Stop {float t,x,z;};
        constexpr Stop stops[]={{0,0,-28.75f},{3.5f,0,-32.2f},{7.5f,2.36f,-35.96f},
            {10.5f,2.36f,-35.96f},{12.3f,2.36f,-34.84f},{15.3f,2.36f,-34.84f},
            {18.7f,1.30f,-37.73f},{31.5f,1.30f,-37.73f},{34.5f,0,-35.6f},
            {41,0,-28.75f},{43,0,-28.75f}};
        for(unsigned i=1;i<sizeof(stops)/sizeof(stops[0]);++i) if(t<=stops[i].t) {
            const auto a=stops[i-1],b=stops[i];const float u=ease(a.t,b.t);
            p.body={glm::mix(a.x,b.x,u),floor,glm::mix(a.z,b.z,u)};
            const bool walking=a.x!=b.x || a.z!=b.z;
            p.stride=walking?.13f*std::sin(t*12.f)*std::sin(3.14159265f*u):0;
            break;
        }
        // Unwrapped headings turn smoothly; the customer faces each item and the POS.
        struct Heading {float t,a;};
        constexpr Heading heads[]={{0,180},{3.2f,180},{4.0f,150},{7.0f,150},{7.5f,90},
            {10.5f,90},{11,0},{11.9f,0},{12.3f,90},{15.3f,90},{16,198},
            {18.4f,198},{18.7f,180},{31.5f,180},{32.2f,326},{34.5f,360},{41.3f,360},{43,180}};
        for(unsigned i=1;i<sizeof(heads)/sizeof(heads[0]);++i)if(t<=heads[i].t){
            p.yaw=glm::mix(heads[i-1].a,heads[i].a,ease(heads[i-1].t,heads[i].t));break;
        }
        const float a=glm::radians(p.yaw);
        const auto local=[&](glm::vec3 v){return p.body+glm::vec3{std::cos(a)*v.x+std::sin(a)*v.z,
                                              v.y,-std::sin(a)*v.x+std::cos(a)*v.z};};
        const auto restL=local({-.25f,.76f,.07f}),restR=local({.25f,.76f,.07f});
        const auto holdL=local({-.21f,1.00f,.27f}),holdR=local({.21f,1.04f,.27f});
        const auto boxGrip=[](glm::vec3 center){return center+glm::vec3{-.105f,0,0};};
        const auto bottleGrip=[](glm::vec3 center){return center+glm::vec3{-.085f,0,0};};
        // First reach, then lift. Product is stationary until hand contacts it.
        p.left=glm::mix(restL,boxGrip(shelfBox),ease(7.5f,8.6f));
        p.left=glm::mix(p.left,holdL,ease(8.6f,10.1f));
        p.box=t<8.6f?shelfBox:p.left+glm::vec3{.105f,0,0};
        p.right=glm::mix(restR,bottleGrip(shelfBottle),ease(12.3f,13.4f));
        p.right=glm::mix(p.right,holdR,ease(13.4f,15.f));
        p.bottle=t<13.4f?shelfBottle:p.right+glm::vec3{.085f,0,0};

        // Set items down one at a time; the products stay put during payment.
        const auto placeL=counterBox-glm::vec3{.105f,0,0};
        const auto placeR=counterBottle-glm::vec3{.085f,0,0};
        if(t>=18.7f){
            p.left=glm::mix(holdL,placeL,ease(18.7f,20.0f));
            p.box=p.left+glm::vec3{.105f,0,0};
            p.right=glm::mix(holdR,placeR,ease(20,21.3f));
            p.bottle=p.right+glm::vec3{.085f,0,0};
        }
        if(t>=20){
            p.box=counterBox;
            p.left=glm::mix(placeL,restL,ease(20,20.7f));
        }
        if(t>=21.3f){
            p.bottle=counterBottle;
            p.right=glm::mix(placeR,restR,ease(21.3f,22.0f));
        }
        // Card rises from pocket, meets the terminal, then goes back.
        const auto pocket=local({.23f,.69f,.04f});
        if(t>=22.f && t<27.5f){
            p.right=glm::mix(restR,pocket,ease(22,22.7f));
            p.right=glm::mix(p.right,terminal+glm::vec3{0,.032f,0},ease(22.7f,24));
            p.right=glm::mix(p.right,pocket,ease(26,27));
            p.cardVisible=t>=22.7f && t<27;
            p.card=p.right+glm::vec3{0,-.015f,0};
            p.right=glm::mix(p.right,restR,ease(27,27.5f));
        }
        p.processing=t>=24 && t<25.5f;
        p.paid=t>=25.5f && t<31.5f;
        p.cashier=ease(21.3f,22.5f)*(1-ease(26,27.2f));
        // Pick up purchases and carry them to the exit.
        if(t>=27.5f) {
            p.left=glm::mix(restL,placeL,ease(27.5f,28.5f));
            p.left=glm::mix(p.left,holdL,ease(28.5f,29.3f));
            if(t>=28.5f)p.box=p.left+glm::vec3{.105f,0,0};
            p.right=glm::mix(restR,placeR,ease(29.3f,30.2f));
            p.right=glm::mix(p.right,holdR,ease(30.2f,31.3f));
            if(t>=30.2f)p.bottle=p.right+glm::vec3{.085f,0,0};
        }
        return p;
    }
};
}
