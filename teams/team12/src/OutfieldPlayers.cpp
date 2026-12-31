#include "OutfieldPlayers.h"

#include <algorithm>
#include <cmath>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "Animation.h"
#include <string_view>

#include "Materials.h"
#include "Roof.h"
#include "Textures.h"

namespace team12 {
namespace {

constexpr float hipHeight = .96f;
constexpr float thighLength = .42f;
constexpr float shinLength = .43f;
constexpr float legSocket = .104f;
constexpr float hipInset = .004f;
constexpr glm::vec3 toe{0,-.109f,.180f};
constexpr float strikeAnkleReach = .378f;
constexpr float strikePitch = -14.f;
constexpr float upperArmLength = .28f;
constexpr float forearmLength = .25f;

struct Player {
    glm::vec2 field;  // Fractions of the pitch half-extents.
    float height;
    glm::vec3 skin;
    glm::vec3 hair;
    std::string_view number;
};

constexpr std::array<Player,OutfieldPlayers::count> players{{
    {{.64f,.075f},1.82f,{.66f,.43f,.29f},{.16f,.09f,.055f},"9"},
    {{-.054f,-.065f},1.76f,{.39f,.24f,.16f},{.048f,.031f,.024f},"6"},
    {{.272f,-.038f},1.88f,{.78f,.57f,.42f},{.22f,.13f,.069f},"25"},
    {{.054f,.065f},1.79f,{.56f,.34f,.23f},{.088f,.061f,.044f},"8"},
    {{-.64f,-.075f},1.85f,{.31f,.19f,.13f},{.044f,.031f,.028f},"19"},
    {{-.272f,.038f},1.73f,{.72f,.49f,.33f},{.115f,.065f,.039f},"11"},
}};

struct Kit {
    glm::vec3 shirt, trim, shorts, socks, number;
};

constexpr Kit bayern{{.77f,.035f,.09f},{.93f,.92f,.89f},{.86f,.86f,.83f},
                     {.67f,.037f,.085f},{1.f,.96f,.90f}};
constexpr Kit barcelona{{.47f,.032f,.13f},{.064f,.20f,.59f},{.053f,.12f,.29f},
                        {.082f,.16f,.43f},{.98f,.77f,.29f}};

struct Section {
    float y;
    float halfWidth;
    float halfDepth;
    float z = 0.f;
};

void addTaperedPart(Mesh& mesh, Section bottom, Section top, bool capBottom = true, bool capTop = true) {
    const auto ring = [](Section section) -> std::array<glm::vec3,4> {
        const auto [y,x,z,center] = section;
        return {{{-x,y,center+z},{x,y,center+z},{x,y,center-z},{-x,y,center-z}}};
    };
    const auto lo = ring(bottom), hi = ring(top);
    for (std::size_t i = 0; i < lo.size(); ++i) {
        const auto next = (i+1)%lo.size();
        addQuad(mesh,lo[i],lo[next],hi[next],hi[i]);
    }
    if (capTop) addQuad(mesh,hi[0],hi[1],hi[2],hi[3]);
    if (capBottom) addQuad(mesh,lo[3],lo[2],lo[1],lo[0]);
}

void addThinPart(Mesh& mesh, Section bottom, Section top) {
    const auto ring = [](Section section) -> std::array<glm::vec3,3> {
        const auto [y,x,z,center] = section;
        return {{{-x,y,center+.65f*z},{x,y,center+.65f*z},{0,y,center-z}}};
    };
    const auto lo = ring(bottom), hi = ring(top);
    for (std::size_t i = 0; i < lo.size(); ++i) {
        const auto next = (i+1)%lo.size();
        addQuad(mesh,lo[i],lo[next],hi[next],hi[i]);
    }
    addTriangle(mesh,hi[0],hi[1],hi[2]);
    addTriangle(mesh,lo[2],lo[1],lo[0]);
}

void drawPartGeometry(const Mesh& mesh) {
    if (showingNormals()) {
        drawMesh(mesh,{1,1,1});
        return;
    }
    glBegin(GL_TRIANGLES);
    for (const auto& face : mesh) {
        for (const auto& vertex : face.vertices) {
            glNormal3fv(&vertex.normal.x);
            glVertex3fv(&vertex.position.x);
        }
    }
    glEnd();
}

void move(glm::vec3 p) {
    glTranslatef(p.x,p.y,p.z);
}

void rotate(glm::vec3 angles) {
    glRotatef(angles.z,0,0,1);
    glRotatef(angles.y,0,1,0);
    glRotatef(angles.x,1,0,0);
}

// Map markings to the tapered jersey's front and back faces. Offsets in metres.
glm::vec3 jerseyPoint(float x,float y,float side,float offset) {
    const float relative = (y-.087f)/(.532f-.087f);
    return {side*x,y,side*(glm::mix(.099f,.124f,relative)+offset)};
}

void addNumber(Mesh& mesh,std::string_view number,float side,float y,float height) {
    const float width = height*5.f/7.f;
    const float step = height*6.f/7.f;
    float x = -.5f*(width+step*(number.size()-1));
    for (char digit : number) {
        const auto uv = stadiumGlyphRegion(digit);
        const auto a = jerseyPoint(x,y,side,.0035f), b = jerseyPoint(x+width,y,side,.0035f);
        const auto c = jerseyPoint(x+width,y+height,side,.0035f);
        const auto d = jerseyPoint(x,y+height,side,.0035f);
        const auto n = glm::normalize(glm::cross(b-a,d-a));
        addSmoothTriangle(mesh,{a,n,{uv.x,uv.y}},{b,n,{uv.z,uv.y}},{c,n,{uv.z,uv.w}});
        addSmoothTriangle(mesh,{a,n,{uv.x,uv.y}},{c,n,{uv.z,uv.w}},{d,n,{uv.x,uv.w}});
        x += step;
    }
}

}  // namespace

void OutfieldPlayers::init(glm::vec2 pitchSize, GLuint numberFont) {
    numberFont_ = numberFont;
    const auto build = [&](Part part,Section bottom,Section top) {
        addTaperedPart(geometry_[static_cast<std::size_t>(part)],bottom,top);
    };
    build(Part::Hips,{-.095f,.169f,.099f},{.109f,.158f,.100f});
    build(Part::Shirt,{.087f,.158f,.099f},{.532f,.210f,.124f});
    const auto thin = [&](Part part,Section bottom,Section top) {
        addThinPart(geometry_[static_cast<std::size_t>(part)],bottom,top);
    };
    thin(Part::Neck,{0,.056f,.062f},{.104f,.053f,.061f});
    build(Part::Head,{0,.067f,.070f,.012f},{.221f,.089f,.091f});
    build(Part::Hair,{.152f,.094f,.095f,-.005f},{.25f,.082f,.083f,-.010f});
    build(Part::Arm,{-upperArmLength,.042f,.044f},{.035f,.069f,.065f});
    thin(Part::Forearm,{-forearmLength,.029f,.035f},{.023f,.041f,.052f});
    thin(Part::Hand,{-.089f,.029f,.024f},{.011f,.034f,.031f});
    build(Part::Thigh,{-thighLength+.024f,.057f,.058f},{.035f,.082f,.086f});
    // Two colors share this ring. The exposed knee and sock together are closed.
    constexpr Section sockTop{-.115f,.047f,.051f};
    addTaperedPart(geometry_[static_cast<std::size_t>(Part::KneeSkin)],
                   sockTop,{.045f,.052f,.055f},false,true);
    addTaperedPart(geometry_[static_cast<std::size_t>(Part::Shin)],
                   {-shinLength,.037f,.039f},sockTop,true,false);
    build(Part::Boot,{-.109f,.052f,.125f,.055f},{.027f,.042f,.061f,.011f});

    auto& stripe = geometry_[static_cast<std::size_t>(Part::Stripe)];
    for (float side : {-1.f,1.f}) {
        addQuad(stripe,jerseyPoint(-.046f,.101f,side,.0015f),
                jerseyPoint(.046f,.101f,side,.0015f),
                jerseyPoint(.060f,.506f,side,.0015f),
                jerseyPoint(-.060f,.506f,side,.0015f));
    }

    for (std::size_t i = 0; i < parts_.size(); ++i) {
        parts_[i].compile([&] { drawPartGeometry(geometry_[i]); });
    }
    for (std::size_t i = 0; i < count; ++i) {
        const auto& player = players[i];
        const auto p = player.field*pitchSize*.5f;
        auto& pose = kickoff_[i];
        pose.position = {p.x,.001f,p.y};
        pose.heading = glm::degrees(std::atan2(-p.x,-p.y));
        pose.torso = {2.f+float(i%3),i%2 == 0 ? 7.f : -10.f,i%2 == 0 ? 2.f : -2.f};
        pose.head.y = i%2 == 0 ? -8.f : 11.f;
        for (std::size_t limb = 0; limb < 2; ++limb) {
            const float side = limb == 0 ? -1.f : 1.f;
            pose.arms[limb].shoulder = {i%2 == limb ? -12.f : 6.f,0.f,side*(9.f+float(i%3))};
            pose.arms[limb].elbow = -(16.f+float(i%3)*5.f);
            pose.legs[limb].hip = {-4.f,side*4.f,0.f};
            pose.legs[limb].knee = 8.f;
            pose.legs[limb].ankle.x = -4.f;
        }
        addNumber(numbers_[i],player.number,-1.f,.234f,.179f);
        addNumber(numbers_[i],player.number,1.f,.337f,.086f);
    }
    reset();
}

void OutfieldPlayers::drawPart(Part part, glm::vec3 color) const {
    const auto index = static_cast<std::size_t>(part);
    glColor3fv(&color.x);
    parts_[index].draw([&] { drawPartGeometry(geometry_[index]); });
}

void OutfieldPlayers::drawPlayer(std::size_t index) const {
    const auto& player = players[index];
    const auto& pose = poses_[index];
    const bool home = index < count/2;
    const auto& kit = home ? bayern : barcelona;
    const ScopedMatrix root;
    move(pose.position);
    glRotatef(pose.heading,0,1,0);
    const float scale = modelScale(index);
    glScalef(scale,scale,scale);
    move({0,hipHeight,0});
    drawPart(Part::Hips,kit.shorts);
    {
        const ScopedMatrix torso;
        rotate(pose.torso);
        drawPart(Part::Shirt,kit.shirt);
        if (!home) drawPart(Part::Stripe,kit.trim);
        drawAdvert(numbers_[index],numberFont_,kit.number);
        {
            const ScopedMatrix head;
            move({0,.517f,0});
            drawPart(Part::Neck,player.skin);
            move({0,.076f,0});
            rotate(pose.head);
            drawPart(Part::Head,player.skin);
            drawPart(Part::Hair,player.hair);
        }
        for (std::size_t limb = 0; limb < 2; ++limb) {
            const auto& arm = pose.arms[limb];
            const float side = limb == 0 ? -1.f : 1.f;
            const ScopedMatrix shoulder;
            move({side*.214f,.458f,0});
            rotate(arm.shoulder);
            drawPart(Part::Arm,home ? kit.shirt : kit.trim);
            move({0,-upperArmLength,0});
            glRotatef(arm.elbow,1,0,0);
            drawPart(Part::Forearm,player.skin);
            move({0,-forearmLength,0});
            rotate(arm.wrist);
            drawPart(Part::Hand,player.skin);
        }
    }
    for (std::size_t limb = 0; limb < 2; ++limb) {
        const auto& leg = pose.legs[limb];
        const float side = limb == 0 ? -1.f : 1.f;
        const ScopedMatrix hip;
        move({side*legSocket,-hipInset,0});
        rotate(leg.hip);
        drawPart(Part::Thigh,kit.shorts);
        move({0,-thighLength,0});
        glRotatef(leg.knee,1,0,0);
        drawPart(Part::KneeSkin,player.skin);
        drawPart(Part::Shin,kit.socks);
        move({0,-shinLength,0});
        rotate(leg.ankle);
        drawPart(Part::Boot,{.092f,.10f,.12f});
    }
}

float OutfieldPlayers::modelScale(std::size_t player) {
    return players[player].height/1.803f;
}

namespace {

glm::vec3 pitchedToe(float degrees) {
    const auto angle = glm::radians(degrees);
    return {0,toe.y*std::cos(angle)-toe.z*std::sin(angle),
             toe.y*std::sin(angle)+toe.z*std::cos(angle)};
}

// Solve the knee-back branch of a two-link leg in the sagittal plane.
LegPose ankleAt(float scale, float rootY, glm::vec2 target, float bootPitch) {
    const float down = hipHeight-hipInset-(target.x-rootY)/scale;
    const float forward = target.y/scale;
    const float reach2 = down*down + forward*forward;
    const float cosine = glm::clamp((reach2-thighLength*thighLength-shinLength*shinLength)
                                      /(2.f*thighLength*shinLength),-1.f,1.f);
    const float bend = std::acos(cosine);
    const float hip = std::atan2(-forward,down) -
        std::atan2(shinLength*std::sin(bend),thighLength+shinLength*cosine);
    const float hipDeg = glm::degrees(hip), kneeDeg = glm::degrees(bend);
    return {{hipDeg,0,0},kneeDeg,{bootPitch-hipDeg-kneeDeg,0,0}};
}

LegPose blendLeg(LegPose from, LegPose to, float weight) {
    return {glm::mix(from.hip,to.hip,weight),glm::mix(from.knee,to.knee,weight),
            glm::mix(from.ankle,to.ankle,weight)};
}

}  // namespace

glm::vec2 OutfieldPlayers::strikeOffset(std::size_t player, float ballRadius) {
    const float scale = modelScale(player);
    // Keep a few millimetres between the toe tip and the sphere at release.
    return {legSocket*scale,(strikeAnkleReach+pitchedToe(strikePitch).z)*scale+ballRadius+.008f};
}

void OutfieldPlayers::poseStride(PlayerPose& pose, std::size_t player, float speed, float distance) {
    constexpr float cycleMetres = 2.12f;
    constexpr float stanceFraction = .39f;
    const float scale = modelScale(player);
    const float stride = cycleMetres*scale;
    const float blend = smoothUnit(speed/2.0f);
    const float phase = distance/stride;
    pose.position.y += blend*scale*(-.125f+.023f*(1.f-std::cos(2.f*glm::two_pi<float>()*phase)));
    pose.torso.x += 11.f*blend;
    for (std::size_t limb = 0; limb < 2; ++limb) {
        const float u = phase+.5f*float(limb)-std::floor(phase+.5f*float(limb));
        const float travel = stride*stanceFraction;
        const float swing = glm::clamp((u-stanceFraction)/(1.f-stanceFraction),0.f,1.f);
        // During stance the foot moves back exactly as far as the root moves forward.
        const float reach = u < stanceFraction ? .5f*travel-u*stride
            : travel*(smoothUnit(swing)-.5f);
        const float lift = .24f*scale*std::sin(glm::pi<float>()*swing)*std::sin(glm::pi<float>()*swing);
        const glm::vec2 ankle{.001f-toe.y*scale+blend*lift,blend*reach};
        pose.legs[limb] = blendLeg(pose.legs[limb],ankleAt(scale,pose.position.y,ankle,0),blend);
        const float counterSwing = std::cos(glm::two_pi<float>()*(u+.10f));
        pose.arms[limb].shoulder.x = glm::mix(pose.arms[limb].shoulder.x,37.f*counterSwing,blend);
        pose.arms[limb].elbow = glm::mix(pose.arms[limb].elbow,-76.f+13.f*counterSwing,blend);
    }
}

void OutfieldPlayers::poseKick(PlayerPose& pose, std::size_t player, float sinceRelease, float ballRadius) {
    constexpr float windup = .30f, follow = .18f, settle = .52f;
    if (sinceRelease < -windup || sinceRelease >= settle) return;
    const float scale = modelScale(player);
    const float weight = smoothUnit((sinceRelease+windup)/.16f) *
        (1.f-smoothUnit((sinceRelease-.20f)/(settle-.20f)));
    const float lift = ballRadius-pitchedToe(strikePitch).y*scale;
    const glm::vec2 backswing{.22f*scale,-.25f*scale};
    const glm::vec2 contact{lift,strikeAnkleReach*scale};
    const glm::vec2 followThrough{.31f*scale,.48f*scale};
    const glm::vec2 home{.001f-toe.y*scale,.035f};
    const auto foot = sinceRelease < 0.f
        ? glm::mix(backswing,contact,smoothUnit((sinceRelease+.16f)/.16f))
        : sinceRelease < follow
            ? glm::mix(contact,followThrough,smoothUnit(sinceRelease/follow))
            : glm::mix(followThrough,home,smoothUnit((sinceRelease-follow)/(settle-follow)));
    const float footPitch = sinceRelease < 0.f
        ? glm::mix(21.f,strikePitch,smoothUnit((sinceRelease+.16f)/.16f))
        : glm::mix(strikePitch,-22.f,smoothUnit(sinceRelease/follow));
    pose.position.y -= .051f*scale*weight;
    pose.legs[1] = blendLeg(pose.legs[1],ankleAt(scale,pose.position.y,foot,footPitch),weight);
    pose.legs[0] = blendLeg(pose.legs[0],
        ankleAt(scale,pose.position.y,{.001f-toe.y*scale,.145f*scale},0.f),weight);
    pose.torso.x += weight*(sinceRelease < 0.f
        ? glm::mix(-9.f,14.f,smoothUnit((sinceRelease+.16f)/.16f)) : 14.f);
    pose.arms[0].shoulder = glm::mix(pose.arms[0].shoulder,glm::vec3{-24.f,-7.f,-39.f},weight);
    pose.arms[1].shoulder = glm::mix(pose.arms[1].shoulder,glm::vec3{17.f,2.f,27.f},weight);
}

glm::vec3 OutfieldPlayers::rightToe(const PlayerPose& pose, std::size_t player) {
    const auto euler = [](glm::mat4 m, glm::vec3 angles) {
        m = glm::rotate(m,glm::radians(angles.z),glm::vec3{0,0,1});
        m = glm::rotate(m,glm::radians(angles.y),glm::vec3{0,1,0});
        return glm::rotate(m,glm::radians(angles.x),glm::vec3{1,0,0});
    };
    auto m = glm::translate(glm::mat4{1},pose.position);
    m = glm::rotate(m,glm::radians(pose.heading),glm::vec3{0,1,0});
    m = glm::scale(m,glm::vec3{modelScale(player)});
    m = glm::translate(m,glm::vec3{legSocket,hipHeight-hipInset,0});
    m = euler(m,pose.legs[1].hip);
    m = glm::translate(m,glm::vec3{0,-thighLength,0});
    m = glm::rotate(m,glm::radians(pose.legs[1].knee),glm::vec3{1,0,0});
    m = glm::translate(m,glm::vec3{0,-shinLength,0});
    m = euler(m,pose.legs[1].ankle);
    return glm::vec3(m*glm::vec4{toe,1});
}

void OutfieldPlayers::draw() const {
    const ScopedMaterial cloth{matte};
    glPushAttrib(GL_CURRENT_BIT);
    for (std::size_t i = 0; i < count; ++i) drawPlayer(i);
    glPopAttrib();
}

}  // namespace team12
