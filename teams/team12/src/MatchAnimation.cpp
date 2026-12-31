#include "Materials.h"
#include "MatchAnimation.h"

#include <algorithm>
#include <cmath>
#include <glm/gtc/type_ptr.hpp>

#include "Animation.h"
#include "Landscape.h"

namespace team12 {
namespace {

using namespace matchTiming;
constexpr float firstKickSeconds = 2.4f;
constexpr float repeatWaitSeconds = 3.8f;
constexpr unsigned passSeed = 1226;
constexpr float arcHeight = 0.92f;
constexpr float netResponseSeconds = 1.05f;
constexpr float netDamping = 4.6f;   // Per second.
constexpr float netFrequency = 12.0f; // Radians per second.
constexpr float netAmplitude = 0.44f; // Metres at the centre, before damping.
// Even a manual request queued during a goal waits until its celebration is over.
static_assert(cycleSeconds > impactSeconds+goalCelebrationSeconds);
constexpr std::array<glm::vec3,2> keeperShirts{{{.82f,.045f,.12f},{.12f,.27f,.82f}}};
constexpr std::array<glm::vec3,2> keeperShorts{{{.92f,.91f,.88f},{.48f,.055f,.21f}}};

void drawKeeperBody(glm::vec3 shirt) {
    drawBox({0,.28f,0},{.43f,.57f,.25f},shirt);
    drawBox({0,.68f,.016f},{.23f,.26f,.22f},{.72f,.49f,.35f});
}

void makeKeeperLimb(Mesh& mesh) {
    const std::array<glm::vec3,3> top{{{-.5f,0,.35f},{.5f,0,.35f},{0,0,-.65f}}};
    const glm::vec3 down{0,-1,0};
    addTriangle(mesh,top[0],top[1],top[2]);
    addTriangle(mesh,top[2]+down,top[1]+down,top[0]+down);
    for (std::size_t i = 0; i < top.size(); ++i) {
        const auto next = (i+1)%top.size();
        addQuad(mesh,top[i]+down,top[next]+down,top[next],top[i]);
    }
}

}  // namespace

void MatchAnimation::init(const StadiumLayout& layout, const PitchScene& pitch, GLuint numberFont) {
    outfield_.init(layout.pitch.size,numberFont);
    scale_ = std::min(pitch.halfLength / 35.0f, layout.pitch.size.y / 36.0f);
    radius_ = 0.14f * scale_;
    impactY_ = pitch.goalHeight * 0.34f;
    // At impact the leading surface of the ball reaches the tilted net.
    const float slope = 0.57f * pitch.rearDepth / pitch.goalHeight;
    goalLine_ = pitch.halfLength;
    goalWidth_ = pitch.goalWidth;
    goalHeight_ = pitch.goalHeight;
    netX_ = pitch.halfLength + pitch.rearDepth - slope * impactY_
             - radius_ * std::hypot(1.0f, slope);

    buildFootball(whitePanels_, darkPanels_);
    meshScale_ = radius_ / glm::length(whitePanels_.front().vertices.front().position);
    ballList_.compile([&] { drawBall(); });
    makeKeeperLimb(keeperLimb_);
    for (std::size_t i = 0; i < keeperBodies_.size(); ++i) {
        keeperBodies_[i].compile([&] { drawKeeperBody(keeperShirts[i]); });
        keeperLimbs_[i].compile([&] { drawMesh(keeperLimb_,keeperShorts[i]); });
    }
    reset();
}

void MatchAnimation::reset() {
    outfield_.reset();
    waitSeconds_ = firstKickSeconds-preparationSeconds;
    shotSeconds_ = 0.0f;
    queuedShot_ = Shot::None;
    nextAutomaticShot_ = Shot::Bayern;
    random_.seed(passSeed);
    ballPosition_ = {0.0f, radius_, 0.0f};
    orientation_ = {1, 0, 0, 0};
    netDeflection_ = 0.0f;
    inPlay_ = false;
}

glm::vec3 MatchAnimation::flightPosition(float u) const {
    const float travel = u * u * (2.0f - u);
    const float lift = 4.0f * arcHeight * scale_ * u * (1.0f - u);
    return {glm::mix(secondPassEnd_.x, impactX_, travel),
            glm::mix(radius_, targetY_, u) + lift,
            glm::mix(secondPassEnd_.z, targetZ_, travel)};
}

float MatchAnimation::flightTimeAt(float x) const {
    float lo = 0.0f, hi = 1.0f;
    for (int i = 0; i < 20; ++i) {
        const float u = (lo + hi) * .5f;
        if (flightPosition(u).x < x) lo = u;
        else hi = u;
    }
    return hi;
}

void MatchAnimation::beginShot(Shot request) {
    shot_ = request;
    shotSeconds_ = -preparationSeconds;
    netDeflection_ = 0;
    inPlay_ = true;
    side_ = request == Shot::Barcelona ? -1.0f : 1.0f;
    if (request == Shot::Bayern) nextAutomaticShot_ = Shot::Barcelona;
    if (request == Shot::Barcelona) nextAutomaticShot_ = Shot::Bayern;

    const auto sample = [&](float low, float high) {
        return std::uniform_real_distribution<float>(low, high)(random_);
    };
    const float wing = sample(0.0f, 1.0f) < 0.5f ? -1.0f : 1.0f;
    firstPassEnd_ = {goalLine_ * sample(0.22f, 0.34f), radius_, wing * scale_ * sample(5.0f, 8.0f)};
    secondPassEnd_ = {goalLine_ * sample(0.62f, 0.72f), radius_, -wing * scale_ * sample(5.0f, 7.0f)};
    kickoffOrientation_ = orientation_;
    firstPassOrientation_ = rollFrom(kickoffOrientation_, firstPassEnd_ - glm::vec3{0.0f, radius_, 0.0f});
    secondPassOrientation_ = rollFrom(firstPassOrientation_, secondPassEnd_ - firstPassEnd_);

    impactX_ = netX_;
    targetY_ = impactY_;
    targetZ_ = 0;
    const float shotWing = -wing;
    if (request == Shot::Post || request == Shot::Crossbar) {
        impactX_ = goalLine_ - goalPostWidth*.5f - radius_;
        if (request == Shot::Post) targetZ_ = shotWing * goalWidth_ * 0.5f;
        else targetY_ = goalHeight_;
    }
    if (request == Shot::Wide) {
        targetZ_ = shotWing * (goalWidth_ * 0.5f + 1.6f * scale_);
    }

    choreography_.plan(outfield_.kickoff(),{side_,scale_,radius_,
        {firstPassEnd_.x,firstPassEnd_.z},{secondPassEnd_.x,secondPassEnd_.z},{impactX_,targetZ_}});

    shotScorer_ = Scorer::None;
    const float fullCrossing = goalLine_ + pitchLineWidth*.5f + radius_;
    if (impactX_ > fullCrossing) {
        const float firstContact = flightTimeAt(goalLine_ - goalPostWidth*.5f - radius_);
        const float crossing = flightTimeAt(fullCrossing);
        const float lastContact = flightTimeAt(goalLine_ + goalPostWidth*.5f + radius_);
        // The lateral trajectory is monotone. The vertical parabola peaks
        // either inside the post slab or at one of its endpoints.
        const float lift = 4.0f * arcHeight * scale_;
        const float apex = std::clamp((targetY_ - radius_ + lift)/(2*lift),firstContact,lastContact);
        const float highest = flightPosition(apex).y;
        const float widest = std::max(std::abs(flightPosition(firstContact).z),
                                      std::abs(flightPosition(lastContact).z));
        if (highest + radius_ < goalHeight_ - goalPostWidth*.5f &&
            widest + radius_ < goalWidth_*.5f - goalPostWidth*.5f) {
            shotScorer_ = side_ > 0 ? Scorer::Bayern : Scorer::Barcelona;
            goalSeconds_ = shotStartSeconds + crossing * flightSeconds;
        }
    }
}

GoalEvent MatchAnimation::update(float dt, Shot request) {
    if (request != Shot::None) queuedShot_ = request;

    GoalEvent event;
    while (true) {
        if (!inPlay_) {
            const float untilKick = queuedShot_ == Shot::None ? waitSeconds_ : 0.0f;
            if (dt < untilKick) {
                waitSeconds_ -= dt;
                return event;
            }
            dt -= untilKick;
            beginShot(queuedShot_ == Shot::None ? nextAutomaticShot_ : queuedShot_);
            queuedShot_ = Shot::None;
        }

        const float next = shotSeconds_ + dt;
        if (shotScorer_ != Scorer::None && shotSeconds_ < goalSeconds_ && next >= goalSeconds_) {
            event = {shotScorer_, next - goalSeconds_};
        }
        shotSeconds_ = std::min(next, cycleSeconds);
        sampleShot();
        if (next < cycleSeconds) return event;

        // A queued shot can start as soon as the return reaches midfield.
        dt = next - cycleSeconds;
        inPlay_ = false;
        waitSeconds_ = repeatWaitSeconds-preparationSeconds;
    }
}

glm::quat MatchAnimation::rollFrom(glm::quat orientation, glm::vec3 displacement) const {
    const glm::vec3 axis{displacement.z, 0.0f, -side_ * displacement.x};
    const float distance = glm::length(axis);
    if (distance == 0.0f) return orientation;
    return glm::normalize(glm::angleAxis(distance / radius_, axis / distance) * orientation);
}

MatchPhase MatchAnimation::phase() const {
    if (!inPlay_) return MatchPhase::Initial;
    if (shotSeconds_ < 0.f) return MatchPhase::Preparation;
    if (shotSeconds_ < firstPassSeconds) return MatchPhase::FirstPass;
    if (shotSeconds_ < shotStartSeconds) return MatchPhase::SecondPass;
    if (shotSeconds_ < impactSeconds) return MatchPhase::Flight;
    if (shotSeconds_ < returnStartSeconds) return MatchPhase::Result;
    return MatchPhase::Recovery;
}

void MatchAnimation::sampleShot() {
    const bool scored = shotScorer_ != Scorer::None;
    const float reaction = shotSeconds_-(scored ? goalSeconds_ : impactSeconds);
    outfield_.setPoses(choreography_.sample(shotSeconds_,reaction,scored));
    if (shotSeconds_ < firstPassSeconds) {
        const glm::vec3 kickoff{0.0f, radius_, 0.0f};
        ballPosition_ = glm::mix(kickoff, firstPassEnd_, smoothUnit(shotSeconds_ / firstPassSeconds));
        orientation_ = rollFrom(kickoffOrientation_, ballPosition_ - kickoff);
    } else if (shotSeconds_ < shotStartSeconds) {
        const float progress = (shotSeconds_ - firstPassSeconds) / secondPassSeconds;
        ballPosition_ = glm::mix(firstPassEnd_, secondPassEnd_, smoothUnit(progress));
        orientation_ = rollFrom(firstPassOrientation_, ballPosition_ - firstPassEnd_);
    } else if (shotSeconds_ < impactSeconds) {
        ballPosition_ = flightPosition((shotSeconds_ - shotStartSeconds) / flightSeconds);
        orientation_ = rollFrom(secondPassOrientation_, ballPosition_ - secondPassEnd_);
    } else {
        const float sinceImpact = shotSeconds_ - impactSeconds;
        if (shotScorer_ != Scorer::None) {
            const float remaining = 1.0f - glm::smoothstep(netResponseSeconds*.75f,netResponseSeconds,sinceImpact);
            netDeflection_ = scale_*netAmplitude*std::exp(-netDamping*sinceImpact)
                           * std::sin(netFrequency*sinceImpact)*remaining;
        }
        const float settledX = impactX_ - (shot_ == Shot::Crossbar || shot_ == Shot::Post
                                          ? 1.75f : .72f)*scale_;
        const float settle = std::min(sinceImpact / settleSeconds,1.0f);
        const float retreat = glm::smoothstep(returnStartSeconds,cycleSeconds,shotSeconds_);
        const float rebound = std::max(0.0f,netDeflection_)*.46f*(1-settle);
        const glm::vec3 impact{impactX_, targetY_, targetZ_};
        const glm::vec3 settling{
            glm::mix(impactX_, settledX, smoothUnit(settle)) + rebound,
            radius_ + (targetY_ - radius_) * (1.0f - settle) * (1.0f - settle),
            targetZ_ - (shot_ == Shot::Post ? std::copysign(1.35f*scale_*smoothUnit(settle), targetZ_) : 0.0f)
        };
        ballPosition_ = glm::mix(settling, glm::vec3{0.0f, radius_, 0.0f}, retreat);
        const auto impactOrientation = rollFrom(secondPassOrientation_, impact - secondPassEnd_);
        const auto settlingOrientation = rollFrom(impactOrientation, settling - impact);
        orientation_ = rollFrom(settlingOrientation, ballPosition_ - settling);
    }
    ballPosition_.x *= side_;
}

void MatchAnimation::drawBall() const {
    const ScopedMatrix meshFrame;
    glScalef(meshScale_, meshScale_, meshScale_);
    const ScopedMaterial finish{semiGloss};
    drawMesh(whitePanels_, {0.98f, 0.97f, 0.93f});
    drawMesh(darkPanels_, {0.09f, 0.10f, 0.12f});
}

void MatchAnimation::drawKeepers() const {
    const float range = goalWidth_*.36f;
    const auto track = [range](float z) { return range*std::tanh(z/range); };
    glPushAttrib(GL_CURRENT_BIT);
    for (std::size_t i = 0; i < keeperBodies_.size(); ++i) {
        const float side = i == 0 ? -1.f : 1.f;
        float z = track(ballPosition_.z);
        float dive = 0.0f;
        float direction = 1.0f;
        if (inPlay_ && side == side_ && shotSeconds_ >= shotStartSeconds) {
            const float start = track(secondPassEnd_.z);
            const float target = std::clamp(targetZ_,-range,range);
            const float move = smoothUnit((shotSeconds_-shotStartSeconds)/(flightSeconds*.92f));
            const float recovery = smoothUnit((shotSeconds_-returnStartSeconds)/1.65f);
            direction = target != start ? std::copysign(1.f,target-start) : -std::copysign(1.f,start);
            dive = move*(1.f-recovery);
            z = glm::mix(glm::mix(start,target,move),0.f,recovery);
        }
        const float stride = std::clamp(z/range,-1.f,1.f);
        const ScopedMatrix keeper;
        glTranslatef(side*(goalLine_-.55f*scale_),(.81f-.35f*dive)*scale_,z);
        glRotatef(direction*dive*72.f,1,0,0);
        glRotatef(-side*90.f,0,1,0);
        glScalef(scale_,scale_,scale_);
        keeperBodies_[i].draw([&] { drawKeeperBody(keeperShirts[i]); });
        const auto limb = [&](glm::vec3 joint,float angle,glm::vec3 size) {
            const ScopedMatrix articulation;
            glTranslatef(joint.x,joint.y,joint.z);
            glRotatef(angle,0,0,1);
            glScalef(size.x,size.y,size.z);
            keeperLimbs_[i].draw([&] { drawMesh(keeperLimb_,keeperShorts[i]); });
        };
        for (float limbSide : {-1.f,1.f}) {
            const float reach = limbSide == direction*side ? 107.f : 55.f;
            limb({limbSide*.21f,.50f,.02f},limbSide*(21.f+reach*dive),{.15f,.55f,.15f});
            limb({limbSide*.10f,.04f,0},limbSide*(9.f+20.f*dive)+stride*limbSide*8.f,
                 {.18f,.82f,.22f});
        }
    }
    glPopAttrib();
}

void MatchAnimation::drawContactShadows() const {
    if (showingNormals()) return;
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    const auto softContact = [](glm::vec3 center,glm::vec2 axes,float height,float yaw,float opacity) {
        const ScopedMatrix frame;
        glTranslatef(center.x,height,center.z);
        glRotatef(yaw,0.f,1.f,0.f);
        glBegin(GL_TRIANGLE_FAN);
        glColor4f(.028f,.034f,.037f,opacity);
        glVertex3f(0,0,0);
        glColor4f(.028f,.034f,.037f,0.f);
        for (int i = 0; i <= 8; ++i) {
            const auto p = ovalPoint(axes,-glm::two_pi<float>()*(i%8)/8.f);
            glVertex3f(p.x,0,p.y);
        }
        glEnd();
    };
    for (const auto& pose : outfield_.poses())
        softContact(pose.position,{.34f,.42f},.014f,pose.heading,.22f);
    const float lift = glm::smoothstep(0.f,1.35f,ballPosition_.y-radius_);
    softContact(ballPosition_,glm::vec2{radius_*(1.16f+.28f*lift)},pitchMarkingY+.004f,0.f,.40f-.29f*lift);
    glPopAttrib();
}

void MatchAnimation::draw(const StadiumLayout& layout, const PitchScene& pitch, bool contactShadows) const {
    const ScopedMatrix pitchFrame;
    applyPitchTransform(layout);
    if (contactShadows) drawContactShadows();
    drawResponsiveGoalNet(pitch, 1.0f, side_ > 0 ? netDeflection_ : 0);
    drawResponsiveGoalNet(pitch, -1.0f, side_ < 0 ? netDeflection_ : 0);
    drawKeepers();
    outfield_.draw();

    const ScopedMatrix ballFrame;
    const auto position = ballPosition();
    glTranslatef(position.x, position.y, position.z);
    glMultMatrixf(glm::value_ptr(glm::mat4_cast(orientation_)));
    ballList_.draw([&] { drawBall(); });
}

}  // namespace team12
