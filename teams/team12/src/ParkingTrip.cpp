#include "ParkingTrip.h"

#include <algorithm>
#include <cmath>

#include <glm/gtc/constants.hpp>

#include "Animation.h"
#include "Geometry.h"

namespace team12 {
namespace {

constexpr double readerPause = 2.2;
constexpr double parkedPause = 4.0;
constexpr double gearPause = .65;
constexpr float readerStop = -2.95f;

}  // namespace

glm::vec2 parkingStallCenter(const Footprint& parking, int row, int stall) {
    const float scale = parking.size.x/20.f;
    return parking.center+glm::vec2{.6f+(stall-2.5f)*3.f,row*6.f}*scale;
}

void ParkingTrip::Leg::append(glm::vec2 position, glm::vec2 tangent) {
    const float step = points.empty() ? 0.f : glm::length(position-points.back().position);
    if (!points.empty() && step < .0001f) return;
    points.push_back({position,glm::normalize(tangent),length()+step});
}

void ParkingTrip::Leg::line(glm::vec2 start, glm::vec2 end) {
    append(start,end-start);
    append(end,end-start);
}

void ParkingTrip::Leg::arc(glm::vec2 center, float radius, float start, float end) {
    constexpr int divisions = 32;
    const float direction = end > start ? 1.f : -1.f;
    for (int i = 0; i <= divisions; ++i) {
        const auto axis = ovalPoint({1,1},glm::mix(start,end,float(i)/divisions));
        append(center+radius*axis,direction*glm::vec2{-axis.y,axis.x});
    }
}

void ParkingTrip::Leg::shift(glm::vec2 start, glm::vec2 end) {
    constexpr int divisions = 24;
    const auto travel = end-start;
    for (int i = 0; i <= divisions; ++i) {
        const float u = float(i)/divisions;
        append(start+glm::vec2{travel.x*u,travel.y*smoothUnit(u)},
               {travel.x,travel.y*6.f*u*(1.f-u)});
    }
}

float ParkingTrip::Leg::length() const {
    return points.empty() ? 0.f : points.back().distance;
}

double ParkingTrip::Leg::duration() const { return length()/speed + 1.0; }

ParkingCarPose ParkingTrip::Leg::sample(double elapsed, float scale, float previousDistance) const {
    const auto time = duration();
    const float t = float(std::clamp(elapsed,0.0,time));
    const auto ramp = [](float u) { return u*u*u*(1.f-.5f*u); };
    const float slowdown = float(time)-t;
    float distance = speed*(t-.5f);
    if (t < 1.f) distance = speed*ramp(t);
    else if (slowdown < 1.f) distance = length()-speed*ramp(slowdown);
    distance = std::clamp(distance,0.f,length());
    const auto it = std::upper_bound(points.begin()+1,points.end(),distance,
        [](float d,const Point& point) { return d < point.distance; });
    const auto& b = it == points.end() ? points.back() : *it;
    const auto& a = it == points.end() ? points[points.size()-2] : *(it-1);
    const float u = (distance-a.distance)/(b.distance-a.distance);
    const float sign = reverse ? -1.f : 1.f;
    return {scale*glm::mix(a.position,b.position,u),
            sign*glm::normalize(glm::mix(a.tangent,b.tangent,u)),
            scale*(previousDistance+sign*distance),scale*speed*smoothUnit(std::min(t,slowdown)),
            scale,reverse};
}

void ParkingTrip::init(const StadiumLayout& layout) {
    scale_ = layout.outerSize.x/112.f;
    constexpr float quarter = glm::half_pi<float>();
    constexpr float startX = 13.5f;
    constexpr float turnRadius = 4.f;
    // South row, zero-based stall 3. Stall 0 in the other row remains accessible.
    const auto stall = parkingStallCenter(layout.parking,1,3)/scale_;
    constexpr float aisleArrival = -24.5f;
    constexpr float aisleDeparture = -21.5f;
    const float turnZ = aisleArrival+turnRadius;

    approach_ = {{},6.f,false};
    approach_.shift({startX,44.4f},{27,44.5f});
    approach_.line({27,44.5f},{67,44.5f});
    approach_.arc({67,36},8.5f,quarter,0);
    approach_.line({75.5f,36},{75.5f,readerStop});

    intoStall_ = {{},3.8f,false};
    intoStall_.line({75.5f,readerStop},{75.5f,-16});
    intoStall_.arc({67,-16},8.5f,0,-quarter);
    intoStall_.line({67,aisleArrival},{stall.x+turnRadius,aisleArrival});
    intoStall_.arc({stall.x+turnRadius,turnZ},turnRadius,-quarter,-2*quarter);
    intoStall_.line({stall.x,turnZ},stall);

    fromStall_ = {{},2.4f,true};
    fromStall_.line(stall,{stall.x,turnZ});
    fromStall_.arc({stall.x-turnRadius,turnZ},turnRadius,0,-quarter);

    exit_ = {{},5.2f,false};
    exit_.shift({stall.x-turnRadius,aisleArrival},{67,aisleDeparture});
    exit_.arc({67,-16},5.5f,-quarter,0);
    exit_.line({72.5f,-16},{72.5f,36});
    exit_.arc({67,36},5.5f,0,quarter);
    exit_.shift({67,41.5f},{27,41.6f});
    exit_.line({27,41.6f},{startX,41.6f});
    turnaround_ = {{},1.65f,false};
    turnaround_.arc({startX,43},1.4f,-quarter,-3*quarter);
}

double ParkingTrip::duration() const {
    return approach_.duration()+readerPause+intoStall_.duration()+parkedPause
        +fromStall_.duration()+gearPause+exit_.duration()+turnaround_.duration();
}

ParkingTripSample ParkingTrip::sample(double elapsed) const {
    const double afterApproach = elapsed-approach_.duration();
    if (afterApproach < 0)
        return {approach_.sample(elapsed,scale_,0),{}};
    if (afterApproach < readerPause) {
        const float opening = smoothUnit(float((afterApproach-.35)/1.5));
        return {approach_.sample(approach_.duration(),scale_,0),{90.f*opening,opening >= 1.f}};
    }

    const float arrivalDistance = approach_.length();
    const double arrivalTime = afterApproach-readerPause;
    if (arrivalTime < intoStall_.duration()) {
        auto car = intoStall_.sample(arrivalTime,scale_,arrivalDistance);
        const float distanceFromStop = car.wheelDistance/scale_-arrivalDistance;
        const float closing = smoothUnit((distanceFromStop-8.5f)/5.7f);
        return {car,{90.f*(1.f-closing),closing == 0.f}};
    }

    const double parkedTime = arrivalTime-intoStall_.duration();
    if (parkedTime < parkedPause)
        return {intoStall_.sample(intoStall_.duration(),scale_,arrivalDistance),{}};

    const float parkedDistance = arrivalDistance+intoStall_.length();
    const double backingTime = parkedTime-parkedPause;
    if (backingTime < fromStall_.duration()+gearPause)
        return {fromStall_.sample(backingTime,scale_,parkedDistance),{}};

    const double exitTime = backingTime-fromStall_.duration()-gearPause;
    const float exitDistance = parkedDistance-fromStall_.length();
    if (exitTime < exit_.duration())
        return {exit_.sample(exitTime,scale_,exitDistance),{}};
    return {turnaround_.sample(exitTime-exit_.duration(),scale_,exitDistance+exit_.length()),{}};
}

}  // namespace team12
