#include "MatchChoreography.h"

#include <algorithm>
#include <cassert>
#include <cmath>

#include "Animation.h"

namespace team12 {
namespace {

using namespace matchTiming;

float facing(glm::vec2 direction) {
    return glm::degrees(std::atan2(direction.x,direction.y));
}

float turnToward(float from, float to, float weight) {
    return from + std::remainder(to-from,360.f)*weight;
}

glm::vec2 horizontal(glm::vec3 p) { return {p.x,p.z}; }

constexpr std::array<std::array<std::size_t,3>,2> roles{{{1,2,0},{3,5,4}}};

}  // namespace

void MatchChoreography::Track::add(float seconds, glm::vec2 position, float heading) {
    assert(size < cues.size() && (size == 0 || seconds > cues[size-1].seconds));
    cues[size++] = {seconds,position,heading};
}

void MatchChoreography::plan(const OutfieldPlayers::Poses& home, const AttackPlan& attack) {
    home_ = home;
    radius_ = attack.ballRadius;
    tracks_ = {};
    for (std::size_t i = 0; i < tracks_.size(); ++i) {
        tracks_[i].add(-preparationSeconds,horizontal(home[i].position),home[i].heading);
    }

    const float side = attack.side;
    const float scale = attack.pitchScale;
    const float wing = std::copysign(1.f,attack.firstPass.y);
    const auto map = [side](glm::vec2 p) { return glm::vec2{side*p.x,p.y}; };
    const auto field = [&](float x,float z) { return map(glm::vec2{x,z}*scale); };
    const auto attacking = roles[side > 0.f ? 0 : 1];
    const auto defending = roles[side > 0.f ? 1 : 0];
    const std::array<glm::vec2,4> ball{{{},map(attack.firstPass),map(attack.secondPass),map(attack.impact)}};
    constexpr std::array<float,3> releaseTimes{0.f,firstPassSeconds,shotStartSeconds};
    const std::array<glm::vec2,3> support{{
        field(4.0f,-wing*4.6f),ball[1]+field(2.4f,wing*2.3f),ball[2]+field(1.7f,-wing*1.9f)
    }};
    for (std::size_t role = 0; role < attacking.size(); ++role) {
        const auto player = attacking[role];
        auto& track = tracks_[player];
        track.release = releaseTimes[role];
        const auto forward = glm::normalize(ball[role+1]-ball[role]);
        const glm::vec2 right{forward.y,-forward.x};
        const auto reach = OutfieldPlayers::strikeOffset(player,radius_);
        const auto root = ball[role]-right*reach.x-forward*reach.y;
        const float heading = facing(forward);
        track.add(track.release-.18f,root,heading);
        track.add(track.release+.53f,root,heading);
        track.add(track.release+2.10f,support[role],facing(ball[role+1]-support[role]));
        track.add(returnStartSeconds+.40f,support[role],facing(ball[3]-support[role]));
    }

    auto& marker = tracks_[defending[0]];
    const auto sidestep = field(3.2f,-wing*3.6f);
    const auto press = field(7.0f,-wing*2.6f);
    marker.add(-.10f,sidestep,facing(-sidestep));
    marker.add(1.82f,press,facing(ball[1]-press));
    marker.add(3.95f,press,facing(ball[2]-press));
    marker.add(returnStartSeconds,field(4.9f,-wing*3.4f),facing(ball[3]-press));

    const auto cover = field(-5.4f,wing*3.3f);
    auto& midfielder = tracks_[defending[1]];
    midfielder.add(2.65f,cover,facing(ball[1]-cover));
    midfielder.add(returnStartSeconds+.3f,cover,facing(ball[2]-cover));

    const auto sweep = field(-16.5f,-wing*2.6f);
    auto& defender = tracks_[defending[2]];
    defender.add(3.65f,sweep,facing(ball[2]-sweep));
    defender.add(returnStartSeconds+.3f,sweep,facing(ball[3]-sweep));

    for (std::size_t i = 0; i < tracks_.size(); ++i) {
        tracks_[i].add(cycleSeconds,horizontal(home_[i].position),home_[i].heading);
    }
}

OutfieldPlayers::Poses MatchChoreography::sample(float seconds, float reactionSeconds, bool scored) const {
    auto poses = home_;
    for (std::size_t i = 0; i < tracks_.size(); ++i) {
        const auto& track = tracks_[i];
        auto& pose = poses[i];
        float distance = 0.f;
        for (std::size_t j = 1; j < track.size; ++j) {
            const auto& a = track.cues[j-1];
            const auto& b = track.cues[j];
            const auto delta = b.position-a.position;
            const float length = glm::length(delta);
            if (seconds > b.seconds) {
                distance += length;
                continue;
            }

            const float duration = b.seconds-a.seconds;
            const float u = glm::clamp((seconds-a.seconds)/duration,0.f,1.f);
            const float eased = smoothUnit(u);
            const auto p = a.position+eased*delta;
            const float speed = length*6.f*u*(1.f-u)/duration;
            pose.position.x = p.x;
            pose.position.z = p.y;
            const float along = length > .01f ? facing(delta) : a.heading;
            pose.heading = turnToward(turnToward(a.heading,along,smoothUnit(u/.25f)),
                                     b.heading,smoothUnit((u-.72f)/.28f));
            OutfieldPlayers::poseStride(pose,i,speed,distance+eased*length);
            break;
        }

        if (track.release < 0.f) continue;
        OutfieldPlayers::poseKick(pose,i,seconds-track.release,radius_);
        if (reactionSeconds < 0.f) continue;
        const float reaction = smoothUnit(reactionSeconds/.45f)*
            (1.f-smoothUnit((reactionSeconds-1.15f)/1.1f));
        for (std::size_t arm = 0; arm < 2; ++arm) {
            const float side = arm == 0 ? -1.f : 1.f;
            const glm::vec3 gesture = scored ? glm::vec3{-128.f,0,side*27.f} :
                                               glm::vec3{-59.f,0,side*48.f};
            pose.arms[arm].shoulder = glm::mix(pose.arms[arm].shoulder,gesture,reaction);
            pose.arms[arm].elbow = glm::mix(pose.arms[arm].elbow,scored ? -32.f : -54.f,reaction);
        }
        pose.head.x += reaction*(scored ? -7.f : 17.f);
    }
    return poses;
}

}  // namespace team12
