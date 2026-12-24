// Standalone CPU regression tests. No OpenGL context or city window required.
#include "Motion.h"
#include "RoutePath.h"
#include "ShutterTrack.h"
#include "WaterSpray.h"
#include "WashPose.h"
#include "RefuelMotion.h"
#include "ServiceCycles.h"
#include "ShopCycle.h"
#include <cassert>
#include <iostream>
#include <limits>
#include <sstream>

using namespace team22;
bool near(float a, float b, float eps=.002f) { return std::abs(a-b)<eps; }

void easingAndBarrier() {
    assert(eased(0)==0 && eased(1)==1 && near(eased(.5f),.5f));
    assert(eased(-1)==0 && eased(2)==1);
    BarrierMotion b;
    b.toggle(); b.update(1.1f);
    assert(near(b.angle(),39));
    const auto middle=b.angle();
    b.toggle(); b.update(0);
    assert(b.angle()==middle);
    b.update(2.2f); assert(near(b.angle(),0));
    b.toggle(); b.update(2.2f); assert(near(b.angle(),78));
    b.reset(); assert(b.angle()==0);
    assert(repeatingEase(0,12,0,2.5f,6)==0);
    assert(repeatingEase(12,12,0,2.5f,6)==0);
}

void route() {
    const RoutePath r;
    assert(r.length()>30);
    const auto& c=r.curves();
    for (int i=0; i<RoutePath::pieces; ++i) {
        const auto& a=c[i]; const auto& b=c[(i+1)%RoutePath::pieces];
        assert(glm::length(a[3]-b[0])<.001f);
        assert(glm::length(tangent(a,1)-tangent(b,0))<.001f);
    }
    assert(glm::length(point(c[0],.5f)-glm::vec2(-17.18125f,-5.825f))<.003f);
    const auto start=r.pose(0), loop=r.pose(r.cycleSeconds());
    assert(glm::length(start.position-loop.position)<.001f);
    assert(glm::length(start.forward-loop.forward)<.001f);
    assert(near(float(loop.traveledMeters),r.length()));
    assert(glm::length(r.pose(-1).position-start.position)<.001f);
    int washSamples=0, queueSamples=0, freeSamples=0;
    float minSpeed=100, maxSpeed=0;
    for(double t=0;t<r.cycleSeconds();t+=.01) {
        const auto a=r.pose(t), b=r.pose(t+.01);
        assert(glm::length(a.forward)>1.f);
        assert(a.position.x>-23 && a.position.x<-8 && a.position.y>-13 && a.position.y<6);
        assert(b.traveledMeters+1e-4>=a.traveledMeters);
        // Full oriented sedan footprint stays behind the pump forecourt (z=6.8).
        const auto f=glm::normalize(a.forward);
        assert(a.position.y+1.86f*std::abs(f.y)+.94f*std::abs(f.x)<6.8f);
        if(a.washSeconds>=0) {
            assert(a.speed==0 && glm::length(a.position-glm::vec2(-17,-3))<.001f);
            ++washSamples;
        } else if(a.stopped && b.stopped) {
            assert(glm::length(a.position-glm::vec2(-17,4.1f))<.002f);
            assert(a.braking && a.speed==0);
            ++queueSamples;
        }
        // The entire vehicle must pass the gate with the barrier fully raised.
        if(a.washSeconds<0 && std::abs(a.position.x+17)<1 && std::abs(a.position.y-1.65f)<2)
            assert(a.gateAngle>=77);
        if(a.speed>2.999f && b.speed>2.999f) {
            const float speed=glm::length(a.position-b.position)/.01f;
            minSpeed=std::min(speed,minSpeed); maxSpeed=std::max(speed,maxSpeed); ++freeSamples;
        }
    }
    assert(washSamples>=1199 && washSamples<=1201 && queueSamples>=298 && queueSamples<=302);
    assert(freeSamples>1000 && minSpeed>2.85f && maxSpeed<3.15f);
    // Baseline: advance each cubic's parameter uniformly, allotting equal
    // time per piece while keeping the same total length / target speed.
    const float secondsPerPiece=r.length()/RoutePath::speedMetersPerSecond/RoutePath::pieces;
    float baselineMin=100.f, baselineMax=0.f;
    for (const auto& cubic : c) for (int i=0;i<=1000;++i) {
        const float v=glm::length(tangent(cubic,float(i)/1000.f))/secondsPerPiece;
        baselineMin=std::min(baselineMin,v); baselineMax=std::max(baselineMax,v);
    }
    assert(baselineMax-baselineMin>maxSpeed-minSpeed);
    std::cout<<"route "<<r.length()<<" m; free speed "<<minSpeed<<".."<<maxSpeed<<" m/s\n";
    std::cout<<"uniform-parameter baseline "<<baselineMin<<".."<<baselineMax<<" m/s\n";
}

void shutter() {
    ShutterTrack track;
    std::istringstream input("0 0\n3 1\n7 1\n11 0\n13 0\n");
    assert(track.load(input));
    assert(near(track.position(1.5),.5f));
    assert(track.position(13)==0);
    for(const char* bad : {"0 0 0 1 7 1 11 0 13 0", "0 0 3 2 7 1 11 0 13 0",
                           "0 0 3 1 7 1 11 0 13 1", "0 0 3 1 7 1 11 0 13 0 trailing"}) {
        std::istringstream data(bad);
        assert(!track.load(data));
        assert(near(track.position(1.5),.5f));
    }
}

void water() {
    WaterSpray::Drop manual{{0,2.88f,0},{0,-2,0},0,1};
    WaterSpray::integrate(manual,.1f); WaterSpray::integrate(manual,.1f);
    assert(glm::length(manual.p-glm::vec3(.0085f,2.3819f,.0024f))<.0001f);
    assert(glm::length(manual.velocity-glm::vec3(.17f,-3.962f,.048f))<.0001f);
    WaterSpray s; s.reset();
    const auto first=s.drops();
    for(int i=0;i<1200;++i) {
        s.update(1.f/60);
        assert(s.drops().size()==144);
        for(const auto& d:s.drops()) {
            assert(d.age>=0 && d.age<d.life && d.p.y>.08f);
            assert(d.life>=.51f && d.life<=.69f && std::isfinite(d.p.x));
        }
    }
    s.reset();
    for(std::size_t i=0;i<first.size();++i)
        assert(glm::length(first[i].p-s.drops()[i].p)==0);
    s.update(std::numeric_limits<float>::quiet_NaN());
    assert(glm::length(first[0].p-s.drops()[0].p)==0);
}

void washPose() {
    float minShoulder=100, maxShoulder=-100, minElbow=100, maxElbow=-100;
    for(double t=0;t<12;t+=.01) {
        const auto p=WashPose::at(t,.5f);
        minShoulder=std::min(minShoulder,p.shoulder); maxShoulder=std::max(maxShoulder,p.shoulder);
        minElbow=std::min(minElbow,p.elbow); maxElbow=std::max(maxElbow,p.elbow);
        const float elbowY=2.79f+1.82f*std::sin(glm::radians(p.shoulder));
        const float tipY=elbowY+1.38f*std::sin(glm::radians(p.shoulder+p.elbow));
        assert(elbowY+.21f<4.065f && tipY+.21f<4.065f);
        assert(tipY-1.f>1.3f);
        if(t>=1.5 && t<=7) assert(near(tipY,2.35f,.01f));
        assert(p.spraying==(float(t)<8.5f) && p.drying==(float(t)>=8.5f && float(t)<12.f));
    }
    assert(maxShoulder-minShoulder>30.f && maxElbow-minElbow>30.f);
    const auto idle=WashPose::at(-1,0);
    assert(!idle.spraying && !idle.drying);
    const auto drying=WashPose::at(9.5,0);
    assert(!drying.spraying && drying.drying && near(drying.fans[0],23.f));
}

void refueling() {
    const auto start=RefuelPose::at(0);
    assert(glm::length(start.hand-start.grip)>.20f && start.liters==0);
    const auto grip=RefuelPose::at(2.5);
    assert(glm::length(grip.hand-grip.grip)<.001f);
    assert(glm::length(grip.grip-start.grip)<.001f);
    for(int cycle=0;cycle<3;++cycle) {
        const double offset=20*cycle;
        float last=0;
        for(double t=0;t<20;t+=.01) {
            const auto p=RefuelPose::at(offset+t);
            assert(p.liters>=last-.001f); last=p.liters;
            if(t>=2.5 && t<=17.9) assert(glm::length(p.hand-p.grip)<.001f);
            if(p.pumping) assert(glm::length(p.grip-glm::vec3(-2.05f,.856f,1.095f))<.001f);
            const float a=glm::radians(p.yaw);
            const auto v=p.hand-p.body;
            const glm::vec3 h{std::cos(a)*v.x-std::sin(a)*v.z,v.y,std::sin(a)*v.x+std::cos(a)*v.z};
            assert(glm::length(h-glm::vec3(-.237f,1.188f,.037f))<.66f);
        }
        assert(near(RefuelPose::at(offset+10).liters,(36+6*cycle)/2.f));
        assert(near(RefuelPose::at(offset+19).liters,36+6*cycle));
        assert(glm::length(RefuelPose::at(offset+19.5).hand-start.hand)<.001f);
    }
    assert(RefuelPose::at(60).liters==0);
}

void serviceCycles() {
    const auto start=EvCycle::at(0);
    assert(start.z==EvCycle::approachZ && !start.driverVisible && !start.connected);
    assert(near(EvCycle::at(6).z,EvCycle::parkedZ));
    assert(EvCycle::at(8).door>60 && EvCycle::at(8).driverVisible);
    assert(near(EvCycle::at(24.5).charge,27) && near(EvCycle::at(31).charge,80));
    assert(near(EvCycle::at(55).z,start.z));
    float last=27;
    for(double t=0;t<55;t+=.01) {
        const auto e=EvCycle::at(t);
        assert(e.charge+1e-4>=last);last=e.charge;
        if(e.moving) assert(!e.connected && e.door==0 && !e.driverVisible);
        if(e.connected) {
            assert(near(e.z,EvCycle::parkedZ));
            assert(glm::length(e.grip-glm::vec3(22.08f,.755f,-.99f))<.001f);
        }
        if(e.driverVisible) {
            const float a=glm::radians(e.yaw), h=.64f+.36f*e.stand;
            const auto v=e.hand-e.driver;
            const glm::vec3 local{std::cos(a)*v.x-std::sin(a)*v.z,v.y/h,
                                  std::sin(a)*v.x+std::cos(a)*v.z};
            assert(glm::length(local-glm::vec3(-.225f,1.18f,0))<.74f);
        }
        if(e.door>0) assert(near(e.z,EvCycle::parkedZ));
    }
    assert(TankerCycle::at(0).gate==0 && near(TankerCycle::at(11).z,TankerCycle::stopZ));
    for(double t=0;t<36;t+=.01) {
        const auto p=TankerCycle::at(t);
        if(p.z-3.5f<=-7.65f && p.z+3.4f>=-7.65f) assert(p.gate>=77.f);
        if(p.hose>0) assert(near(p.z,TankerCycle::stopZ) && !p.reversing);
        if(p.pumping) assert(near(p.hose,1) && p.transfer>=0 && p.transfer<=1);
    }
    assert(near(TankerCycle::at(36).z,TankerCycle::approachZ));
}
void shopCycle() {
    const auto a=ShopCycle::at(0);
    assert(glm::length(a.box-ShopCycle::shelfBox)<.001f);
    assert(glm::length(a.bottle-ShopCycle::shelfBottle)<.001f);
    assert(!a.paid && !a.cardVisible);
    const auto selected=ShopCycle::at(15);
    assert(glm::length(selected.box-selected.left-glm::vec3(.105f,0,0))<.001f);
    assert(glm::length(selected.bottle-selected.right-glm::vec3(.085f,0,0))<.001f);
    const auto pay=ShopCycle::at(24.5);
    assert(pay.processing && pay.cardVisible && !pay.paid);
    assert(glm::length(pay.card-ShopCycle::terminal)<.025f);
    assert(glm::length(pay.box-ShopCycle::counterBox)<.001f);
    assert(glm::length(pay.bottle-ShopCycle::counterBottle)<.001f);
    assert(ShopCycle::at(26).paid);
    const auto leave=ShopCycle::at(35);
    assert(glm::length(leave.box-leave.left-glm::vec3(.105f,0,0))<.001f);
    assert(glm::length(leave.bottle-leave.right-glm::vec3(.085f,0,0))<.001f);
    for(double t=0;t<42.99;t+=.01) {
        const auto p=ShopCycle::at(t),q=ShopCycle::at(t+.01);
        assert(glm::length(p.body-q.body)<.032f);
        assert(glm::length(p.box-q.box)<.06f && glm::length(p.bottle-q.bottle)<.06f);
        const float h=glm::radians(p.yaw);
        for(float side:{-1.f,1.f}) {
            const auto v=(side<0?p.left:p.right)-p.body;
            const glm::vec3 local{std::cos(h)*v.x-std::sin(h)*v.z,v.y,std::sin(h)*v.x+std::cos(h)*v.z};
            assert(glm::length(local-glm::vec3(side*.17f,1.17f,0))<.75f);
        }
    }
    const auto reset=ShopCycle::at(43);
    assert(glm::length(reset.body-a.body)<.001f && glm::length(reset.box-a.box)<.001f);
}
int main() {
    easingAndBarrier(); route(); shutter(); water(); washPose(); refueling(); serviceCycles(); shopCycle();
    std::cout<<"phase 2 CPU regression checks: PASS\n";
}
