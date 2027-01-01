// Standalone regression check. Link the team objects and the CityLab core/SDK.
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <vector>

#include "citylab/CityLab.h"
#include "engine/Clock.h"
#include "engine/Collision.h"
#include "engine/VertexCount.h"
#include "framework/PlatformWindow.h"
#include "Celebration.h"
#include "BroadcastCamera.h"
#include "AnimatedFacilities.h"
#include "Roof.h"
#include "Spidercam.h"

namespace {
citylab::detail::ZoneFactory factory = nullptr;

void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

class TestContext final : public citylab::Context {
public:
    TestContext() {
        plotInfo.width = 160.0f;
        plotInfo.depth = 100.0f;
        plotInfo.gateWidth = 10.0f;
    }

    const std::string& teamId() const override { return id; }
    const citylab::PlotInfo& plot() const override { return plotInfo; }
    const citylab::Frame& frame() const override { return now; }
    std::string assetPath(const std::string& name) const override { return "teams/team12/" + name; }
    GLuint loadTexture(const std::string&, const citylab::TextureOptions&) override { return textures.empty() ? 0 : textures.back(); }
    GLuint createTexture(int width, int height, const unsigned char* pixels,
                         const citylab::TextureOptions&) override {
        auto& texture = textures.emplace_back(0);
        glGenTextures(1,&texture);
        glBindTexture(GL_TEXTURE_2D,texture);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,width,height,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
        return texture;
    }
    void addCollider(const glm::vec3& low, const glm::vec3& high) override { world.add({low,high}); }
    void log(const std::string& message) const override { std::cout << message << '\n'; }
    ~TestContext() override { if (!textures.empty()) glDeleteTextures(static_cast<GLsizei>(textures.size()),textures.data()); }

    citylab::CollisionWorld world;
    citylab::Frame now;

private:
    const std::string id = "team12";
    citylab::PlotInfo plotInfo;
    std::vector<GLuint> textures;
};

void walk(const TestContext& ctx, const std::vector<glm::vec2>& points) {
    auto point = points.begin();
    glm::vec3 feet{point->x,0,point->y};
    for (++point; point != points.end(); ++point) {
        const glm::vec2 start{feet.x,feet.z};
        const auto displacement = *point-start;
        const int steps = std::max(1,static_cast<int>(std::ceil(glm::length(displacement)/.08f)));
        for (int i = 0; i < steps; ++i) feet = ctx.world.move(feet,displacement/static_cast<float>(steps));
        if (glm::distance(glm::vec2{feet.x,feet.z},*point) >= .12f) {
            std::cerr << "Blocked walk towards " << point->x << ',' << point->y
                      << " at " << feet.x << ',' << feet.z << '\n';
            throw std::runtime_error("pedestrian approach");
        }
    }
}

void checkPortalStairs(const TestContext& ctx,const team12::StadiumLayout& layout) {
    const auto moveTo = [&](glm::vec3& feet,glm::vec2 local,float height) {
        const glm::vec2 target = local+glm::vec2{layout.stadiumCenter.x,layout.stadiumCenter.z};
        const auto displacement = target-glm::vec2{feet.x,feet.z};
        const int steps = std::max(1,int(std::ceil(glm::length(displacement)/.04f)));
        for (int i = 0; i < steps; ++i) feet = ctx.world.move(feet,displacement/float(steps));
        if (glm::distance(glm::vec2{feet.x,feet.z},target) > .12f || std::abs(feet.y-height) > .12f) {
            std::cerr << "Stair walk toward " << local.x << ',' << height << ',' << local.y
                      << " stopped at " << feet.x-layout.stadiumCenter.x << ',' << feet.y << ','
                      << feet.z-layout.stadiumCenter.z << std::endl;
            throw std::runtime_error("portal stairs");
        }
    };
    const auto inner = layout.innerSize*.5f;
    for (glm::vec2 outward : {glm::vec2{1,0},glm::vec2{0,1},glm::vec2{-1,0},glm::vec2{0,-1}}) {
        const glm::vec2 across{-outward.y,outward.x};
        const glm::vec2 foot = outward*inner;
        const bool north = outward.y < 0.f;
        glm::vec3 feet = layout.stadiumCenter+glm::vec3{foot.x+8.5f*outward.x,0,foot.y+8.5f*outward.y};
        moveTo(feet,foot-outward*(north ? 8.1f : 1.8f),0.f);
        for (float side : {-1.58f,1.58f}) {
            if (north) {
                moveTo(feet,foot-.7f*outward+side*across,0.f);
                moveTo(feet,foot+5.9f*outward+side*across,6.5f);
                moveTo(feet,foot+5.9f*outward,6.5f);
                moveTo(feet,foot+1.86f*outward,6.5f);
                moveTo(feet,foot+1.86f*outward+side*across,6.5f);
                moveTo(feet,foot+5.9f*outward+side*across,12.7f);
                moveTo(feet,foot+5.9f*outward,12.7f);
                moveTo(feet,foot+1.86f*outward,12.7f);
                moveTo(feet,foot+1.86f*outward+side*across,12.7f);
                moveTo(feet,foot+1.86f*outward,12.7f);
                moveTo(feet,foot+5.9f*outward,12.7f);
                moveTo(feet,foot+5.9f*outward+side*across,12.7f);
                moveTo(feet,foot+1.86f*outward+side*across,6.5f);
                moveTo(feet,foot+1.86f*outward,6.5f);
                moveTo(feet,foot+5.9f*outward,6.5f);
                moveTo(feet,foot+5.9f*outward+side*across,6.5f);
                moveTo(feet,foot-.7f*outward+side*across,0.f);
                moveTo(feet,foot-.7f*outward,0.f);
            } else {
                moveTo(feet,foot-.7f*outward+side*across,0.f);
                moveTo(feet,foot+6.1f*outward+side*across,4.46f);
                moveTo(feet,foot-.7f*outward+side*across,0.f);
                moveTo(feet,foot-.7f*outward,0.f);
            }
        }
    }
    std::cout << "Four clear portals, both flanking flights at each portal and the walkable middle and upper floors pass."
              << std::endl;
}

float shot(team12::MatchAnimation& match, team12::StadiumCelebration& celebration,
           team12::Shot attempt, team12::Scorer expected, float dt) {
    float first = -1;
    bool netMoved = false;
    const int steps = static_cast<int>(std::ceil((team12::matchTiming::cycleSeconds+team12::matchTiming::preparationSeconds+.2f)/dt));
    for (int i = 0; i < steps; ++i) {
        const auto event = match.update(dt,i == 0 ? attempt : team12::Shot::None);
        celebration.update(dt,event);
        netMoved |= std::abs(match.netDeflection()) > .002f;
        if (event.scorer != team12::Scorer::None) {
            require(first < 0 && event.scorer == expected,"wrong scorer or duplicate score event");
            first = (i+1)*dt-event.age;
            require(celebration.active() && celebration.strength() > 0,"goal did not start celebration");
        }
    }
    require((first >= 0) == (expected != team12::Scorer::None),"incorrect goal classification");
    require(netMoved == (expected != team12::Scorer::None),"goal-net response did not match the outcome");
    require(!celebration.active() && celebration.strength() == 0,"did not restore normal state");
    require(std::abs(match.ballPosition().x) < .001f && std::abs(match.ballPosition().z) < .001f,
            "ball did not return to midfield");
    return first;
}

void checkShotHandoff(team12::MatchAnimation& match, float dt, bool queueBayern) {
    using team12::Scorer;
    using team12::Shot;
    match.reset();
    const auto kickoff = match.ballPosition();
    const auto formation = match.playerPoses();
    auto last = kickoff;
    std::vector<Scorer> scorers;
    team12::StadiumCelebration celebration;
    auto previousPhase = match.phase();
    float secondGoal = 0.0f;
    const int requestStep = static_cast<int>(std::ceil(8.0f / dt));
    const int steps = static_cast<int>(std::ceil(24.0f / dt));
    for (int i = 0; i < steps; ++i) {
        Shot request = i == 0 ? Shot::Barcelona : Shot::None;
        // An older queued miss must yield to the later manual Bayern request.
        if (queueBayern && i == requestStep-2) request = Shot::Wide;
        if (queueBayern && i == requestStep) request = Shot::Bayern;
        const auto event = match.update(dt, request);
        celebration.update(dt,event);
        if (previousPhase != team12::MatchPhase::Preparation &&
            match.phase() == team12::MatchPhase::Preparation && !scorers.empty()) {
            require(celebration.strength() == 0.f,"new buildup interrupted a celebration");
        }
        previousPhase = match.phase();
        const auto position = match.ballPosition();
        require(glm::distance(position, last) <= 32.0f * dt, "ball jumped between frames");
        last = position;
        if (event.scorer != Scorer::None) {
            scorers.push_back(event.scorer);
            if (scorers.size() == 2) secondGoal = (i + 1) * dt - event.age;
        }
    }
    require(scorers == std::vector<Scorer>{Scorer::Barcelona, Scorer::Bayern}, "wrong shot handoff");
    require((secondGoal < 19.0f+team12::matchTiming::preparationSeconds) == queueBayern, "queued shot did not bypass the automatic wait");

    match.reset();
    match.update(dt, Shot::Bayern);
    match.update(dt, Shot::Barcelona);
    match.reset();
    require(match.ballPosition() == kickoff, "reset did not restore the kickoff position");
    for (std::size_t i = 0; i < formation.size(); ++i) {
        const auto& pose = match.playerPoses()[i];
        require(pose.position == formation[i].position && pose.heading == formation[i].heading &&
                pose.legs[0].hip == formation[i].legs[0].hip,"reset did not restore an outfield player");
    }
    require(match.update(1.0f, Shot::None).scorer == Scorer::None && match.ballPosition() == kickoff,
            "reset did not clear the queued shot");
}

void checkAutomaticPlay(team12::MatchAnimation& match, float dt) {
    using team12::Scorer;
    using team12::Shot;
    match.reset();
    const auto kickoff = match.ballPosition();
    const int afterFirstPass = static_cast<int>(std::ceil(1.35f / dt));
    const int afterSecondPass = static_cast<int>(std::ceil(3.0f / dt));
    glm::vec3 previousRoute{};
    std::vector<Scorer> scorers;
    for (int attack = 0; attack < 4; ++attack) {
        // Wait at midfield until the automatic attack starts.
        const int waitSteps = static_cast<int>(std::ceil(4.0f / dt));
        for (int i = 0; i < waitSteps && match.ballPosition() == kickoff; ++i) {
            match.update(dt, Shot::None);
        }
        require(match.ballPosition() != kickoff, "automatic attack did not start");

        glm::vec3 firstEnd{};
        for (int i = 1; i < afterSecondPass; ++i) {
            const auto event = match.update(dt, Shot::None);
            const auto ball = match.ballPosition();
            require(event.scorer == Scorer::None, "goal before the buildup finished");
            require(std::abs(ball.x) < 30.0f && std::abs(ball.z) <= 8.01f,
                    "pass left its pitch corridor");
            if (i + 1 == afterFirstPass) firstEnd = ball;
        }
        const auto secondEnd = match.ballPosition();
        const float side = attack % 2 == 0 ? 1.0f : -1.0f;
        require(firstEnd.x * side > 7.0f && secondEnd.x * side > 21.0f && firstEnd.z * secondEnd.z < 0.0f,
                "the two passes did not zigzag toward the attacking goal");
        if (attack > 0) {
            require(glm::distance(glm::vec3{std::abs(firstEnd.x), firstEnd.y, firstEnd.z}, previousRoute) > .01f,
                    "the automatic buildup repeated the same pass");
        }
        previousRoute = {std::abs(firstEnd.x), firstEnd.y, firstEnd.z};

        const int returnSteps = static_cast<int>(std::ceil(10.0f / dt));
        for (int i = 0; i < returnSteps; ++i) {
            const auto event = match.update(dt, Shot::None);
            if (event.scorer != Scorer::None) scorers.push_back(event.scorer);
        }
        require(match.ballPosition() == kickoff, "automatic attack did not return to midfield");
    }
    require(scorers == std::vector<Scorer>{Scorer::Bayern, Scorer::Barcelona, Scorer::Bayern, Scorer::Barcelona},
            "automatic goals did not alternate teams");
}


void checkChoreography(team12::MatchAnimation& match, const team12::StadiumLayout& layout) {
    using namespace team12;
    using namespace matchTiming;
    const auto flat = [](glm::vec3 p) { return glm::vec2{p.x,p.z}; };
    const std::array<Shot,5> outcomes{Shot::Bayern,Shot::Barcelona,Shot::Post,Shot::Crossbar,Shot::Wide};
    const std::array<float,3> releases{0.f,firstPassSeconds,shotStartSeconds};
    const auto half = layout.pitch.size*.5f;
    float minPlayers = 100.f, minBall = 100.f, peakSpeed = 0.f;
    float minToe = 100.f, maxContact = 0.f, minContact = 100.f;
    match.reset();
    const auto kickoff = match.playerPoses();
    for (int attack = 0; attack < 60; ++attack) {
        const auto shot = outcomes[attack%outcomes.size()];
        const std::array<std::size_t,3> active = shot == Shot::Barcelona
            ? std::array<std::size_t,3>{3,5,4} : std::array<std::size_t,3>{1,2,0};
        match.update(0.f,shot);
        require(match.phase() == MatchPhase::Preparation,"manual shot must start with anticipation");
        auto last = match.playerPoses();
        int contact = 0;
        constexpr float sampleSeconds = .0125f;
        const int maxSteps = static_cast<int>(std::ceil((preparationSeconds+cycleSeconds)/sampleSeconds))+8;
        for (int step = 0; step < maxSteps && match.phase() != MatchPhase::Initial; ++step) {
            const float now = match.sequenceSeconds();
            float dt = sampleSeconds;
            if (contact < 3 && now+dt >= releases[contact])
                dt = releases[contact]-now;
            match.update(dt,Shot::None);
            const auto poses = match.playerPoses();
            const auto ball = match.ballPosition();
            for (std::size_t i = 0; i < poses.size(); ++i) {
                const auto p = flat(poses[i].position);
                require(std::abs(p.x) < half.x-2.f && std::abs(p.y) < half.y-2.f,"outfield left play");
                minBall = std::min(minBall,glm::distance(p,flat(ball)));
                const float toe = glm::distance(OutfieldPlayers::rightToe(poses[i],i),ball);
                minToe = std::min(minToe,toe);
                if (dt > .0001f) peakSpeed = std::max(peakSpeed,glm::distance(p,flat(last[i].position))/dt);
                for (std::size_t j = i+1; j < poses.size(); ++j)
                    minPlayers = std::min(minPlayers,glm::distance(p,flat(poses[j].position)));
            }
            if (contact < 3 && match.sequenceSeconds() >= releases[contact]-1e-6f) {
                const auto player = active[contact];
                const float d = glm::distance(OutfieldPlayers::rightToe(poses[player],player),ball);
                maxContact = std::max(maxContact,d);
                minContact = std::min(minContact,d);
                ++contact;
            }
            last = poses;
        }
        require(contact == 3,"missed player release event");
        require(match.phase() == MatchPhase::Initial,"the sequence did not finish");
        for (std::size_t i = 0; i < kickoff.size(); ++i)
            require(glm::distance(match.playerPoses()[i].position,kickoff[i].position)<.001f,
                    "recovery did not end at formation");
    }
    constexpr float matchBallRadius = .14f;
    require(minPlayers > 1.f && minBall > .38f,"player or ball spacing");
    require(minToe >= matchBallRadius-.003f,"boot penetrated the ball");
    require(minContact >= matchBallRadius && maxContact <= matchBallRadius+.012f,
            "release and kicking toe are out of sync");
    require(peakSpeed < 9.f,"outfield sprint speed");
    std::cout << "60 sequences: minimum player gap " << minPlayers << " m, ball-root gap " << minBall
              << " m, toe distance at release " << minContact << ".." << maxContact
              << " m, peak speed " << peakSpeed << " m/s\n";
}

void checkCameraTracking(team12::MatchAnimation& match, team12::StadiumLayout layout, float dt) {
    // Exercise a different pitch frame so a pitch-local target cannot pass by accident.
    layout.pitch.center = {1.5f, -2.0f};
    layout.pitchYawDegrees = 24.0f;
    const glm::vec3 pitchOffset{layout.pitch.center.x, team12::previewMarkingHeight, layout.pitch.center.y};
    const float yaw = glm::radians(layout.pitchYawDegrees);
    const glm::vec3 pitchRight{std::cos(yaw), 0.0f, -std::sin(yaw)};
    const glm::vec3 pitchForward{std::sin(yaw), 0.0f, std::cos(yaw)};

    const auto targetInStadium = [&](glm::vec3 ball) {
        const auto expected = pitchOffset + pitchRight * ball.x + pitchForward * ball.z + glm::vec3{0, ball.y, 0};
        const auto target = team12::pitchPointInStadium(layout, ball);
        require(glm::distance(expected, target) < .00001f, "ball target was transformed incorrectly");
        return target;
    };

    match.reset();
    const auto kickoff = targetInStadium(match.ballPosition());
    team12::BroadcastCamera crane;
    team12::Spidercam camera;
    crane.init(layout, kickoff);
    camera.init(layout, kickoff);
    const auto initialCrane = crane.lensFrame();
    const auto initial = camera.lensFrame();
    auto last = glm::vec3(initial[3]);
    const int steps = static_cast<int>(std::ceil(45.0f / dt));
    for (int i = 1; i <= steps; ++i) {
        match.update(dt, team12::Shot::None);
        const auto target = targetInStadium(match.ballPosition());
        camera.update(dt, target);
        crane.update(target);
        const auto& frame = camera.lensFrame();
        const auto craneFrame = crane.lensFrame();
        const auto pivot = glm::vec3(frame[3]);
        require(glm::dot(glm::vec3(frame[2]), glm::normalize(target - pivot)) > .99999f,
                "Spidercam lost the ball");
        const auto craneAim = glm::normalize(target - glm::vec3(craneFrame[3]));
        require(glm::dot(glm::normalize(glm::vec3(craneFrame[0])), craneAim) > .99999f,
                "the sideline camera lost the ball");
        require(glm::distance(pivot, last) / dt < 8.08f, "Spidercam jumped while tracking");
        last = pivot;
    }

    const int trackingSteps = static_cast<int>(std::ceil(9.0f / dt));
    for (const float side : {1.0f, -1.0f}) {
        const glm::vec3 goal{side * 35.0f, kickoff.y, 0.0f};
        for (int i = 0; i < trackingSteps; ++i) camera.update(dt, goal);
        require(camera.lensFrame()[3].x * side > 20.0f, "Spidercam did not move toward the active goal");
    }

    const int cruiseSteps = static_cast<int>(std::ceil(70.0f / dt));
    last = glm::vec3(camera.lensFrame()[3]);
    for (int i = 0; i < cruiseSteps; ++i) {
        camera.update(dt, kickoff, i == 0);
        const auto pivot = glm::vec3(camera.lensFrame()[3]);
        if (i * dt > 2.0f) {
            require(std::abs(glm::distance(pivot, last) / dt - 2.0f) < .035f,
                    "Spidercam did not maintain 2 m/s in cruise mode");
        }
        last = pivot;
    }

    const auto pivot = glm::vec3(camera.lensFrame()[3]);
    camera.update(0.0f, {pivot.x, kickoff.y, pivot.z});
    require(glm::vec3(camera.lensFrame()[2]).y < -.99999f &&
            std::abs(glm::length(glm::vec3(camera.lensFrame()[0])) - 1.0f) < .00001f,
            "Spidercam gimbal became unstable directly over the ball");
    match.reset();
    const auto resetTarget = targetInStadium(match.ballPosition());
    camera.reset(resetTarget);
    crane.update(resetTarget);
    require(camera.lensFrame() == initial, "Spidercam reset did not restore the kickoff view");
    require(crane.lensFrame() == initialCrane, "sideline camera reset did not restore the kickoff view");
}
}  // namespace

namespace citylab::detail {
bool registerZone(const char*, ZoneFactory fn) {
    factory = fn;
    return true;
}
}

int main() try {
    PlatformWindow window(640,360,"Stadium regression check",0);
    TestContext ctx;
    const auto layout = team12::makeStadiumLayout(ctx.plot());
    const auto pitch = team12::makePitch(layout);
    team12::MatchAnimation match;
    match.init(layout,pitch);
    checkChoreography(match,layout);
    using team12::Scorer;
    using team12::Shot;
    float previous = 0;
    for (float dt : {.1f,1.f/60.f,.008f}) {
        team12::StadiumCelebration celebration;
        match.reset();
        const float first = shot(match,celebration,Shot::Bayern,Scorer::Bayern,dt);
        if (previous > 0) require(std::abs(previous-first) < .001f,"timestep changed goal timing");
        previous = first;
        shot(match,celebration,Shot::Barcelona,Scorer::Barcelona,dt);
        shot(match,celebration,Shot::Bayern,Scorer::Bayern,dt);
        shot(match,celebration,Shot::Post,Scorer::None,dt);
        shot(match,celebration,Shot::Crossbar,Scorer::None,dt);
        shot(match,celebration,Shot::Wide,Scorer::None,dt);
        require(celebration.bayern() == 10 && celebration.barcelona() == 3,"incorrect final score");
        checkShotHandoff(match, dt, true);
        checkShotHandoff(match, dt, false);
        checkAutomaticPlay(match, dt);
        checkCameraTracking(match, layout, dt);
    }
    std::cout << "Alternating goals, randomized passes, misses, midfield return, shot handoffs and reset pass"
                 " (10, 60 and 125 Hz)\n";
    std::cout << "Both cameras track the ball, Spidercam follows play and cruise holds 2 m/s at all three timesteps\n";

    auto zone = factory();
    zone->init(ctx);
    require(ctx.world.size() <= 400,"collider budget");
    checkPortalStairs(ctx,layout);
    walk(ctx,{{-3,54},{-3,37.55f},{-18,37.55f},{-18,23}});
    walk(ctx,{{-3,42},{-3,36},{59,36},{59,28},{57.5f,28}});
    walk(ctx,{{-3,42},{-3,36},{43,36},{43,-23},{48.7f,-23}});
    walk(ctx,{{43,-23},{43,-37},{54.9f,-37},{54.9f,-39}});
    walk(ctx,{{43,-23},{18.5f,-23}});
    // Reach the open technical bay from the service lane beside the parked van.
    walk(ctx,{{63.15f,-34.f},{63.15f,-38.4f}});
    for (float z : {44.285f,46.715f}) walk(ctx,{{-3,z},{-11.7f,z}});
    team12::ParkingTrip parking;
    parking.init(layout);
    const auto parkedCars = team12::parkedCarFootprints(layout);
    const auto initialCar = parking.sample(0).car;
    const auto finalCar = parking.sample(parking.duration()).car;
    require(glm::length(initialCar.center-finalCar.center) < .001f,"parking loop position");
    require(glm::dot(initialCar.forward,finalCar.forward) > .999f,"parking loop heading");
    bool waitedAtReader = false, backedOut = false, parked = false, crossedArm = false;
    bool seenGreen = false, closedAfterPassing = false;
    const float axleRadius = .28f;
    const auto stall = layout.parking.center+glm::vec2{2.1f,6.f};
    auto previousCar = initialCar;
    for (int i = 0; i <= int(parking.duration()*144)+1; ++i) {
        const auto trip = parking.sample(double(i)/144);
        const auto& car = trip.car;
        const auto shadow = team12::movingCarShadow(car);
        const glm::vec2 right{car.forward.y,-car.forward.x};
        const auto overlaps = [&](team12::Footprint obstacle) {
            for (const auto axis : {car.forward,right,glm::vec2{1,0},glm::vec2{0,1}}) {
                float extent = 0.f;
                for (const auto p : shadow.perimeter)
                    extent = std::max(extent,std::abs(glm::dot(p-car.center,axis)));
                const float other = glm::dot(glm::abs(axis),obstacle.size*.5f);
                if (std::abs(glm::dot(obstacle.center-car.center,axis)) >= extent+other)
                    return false;
            }
            return true;
        };
        for (const auto& obstacle : parkedCars)
            require(!overlaps(obstacle),"parking car clips a parked vehicle");
        require(!overlaps({{74.f,-4.25f},{.46f,1.25f}}),"parking car clips the reader");
        require(!overlaps({{77.47f,-7.f},{.48f,.54f}}),"parking car clips the gate cabinet");
        for (const auto point : shadow.perimeter) {
            require(point.x >= 10.f && point.x < 77.f && point.y < 46.1f,"parking car clears plot gate and outer curb");
        }
        // The beam and its housing occupy the entry lane only.
        if (overlaps({{75.78f,-6.633f},{3.32f,.11f}})) {
            require(trip.gate.green && trip.gate.degrees >= 89.99f,"parking car crosses an open arm");
            crossedArm = true;
        }
        waitedAtReader |= !trip.gate.green && glm::length(car.center-glm::vec2{75.5f,-2.95f}) < .02f && car.speed == 0.f;
        parked |= glm::length(car.center-stall) < .02f && car.speed == 0.f;
        backedOut |= car.reversing && car.speed > .5f;
        seenGreen |= trip.gate.green;
        closedAfterPassing |= seenGreen && trip.gate.degrees == 0.f;
        require(glm::dot(previousCar.forward,car.forward) > .998f,"parking car heading jumps");
        const float signedTravel = car.wheelDistance-previousCar.wheelDistance;
        const float displacement = glm::length(car.center-previousCar.center);
        require(std::abs(std::abs(signedTravel)-displacement) < .003f,"wheel travel differs from arc length");
        if (car.reversing && car.speed > .05f)
            require(signedTravel/axleRadius <= 0.f,"wheel rotates forward while reversing");
        previousCar = car;
    }
    require(waitedAtReader && parked && backedOut && crossedArm && closedAfterPassing,"missing parking phase");
    TestContext dispatchContext;
    team12::AnimatedFacilities dispatch;
    dispatch.init(dispatchContext,layout);
    dispatchContext.now.time = 150;
    dispatchContext.now.dt = .2f;
    dispatch.update(dispatchContext.now,false,false,false);
    require(glm::length(dispatch.parkingCar().center-initialCar.center) < .001f,"idle car uses an absolute clock");
    dispatch.update(dispatchContext.now,false,false,true);
    require(dispatch.parkingCar().speed > .1f && dispatch.parkingCar().wheelDistance > 0.f,"manual dispatch");
    dispatch.reset();
    require(glm::length(dispatch.parkingCar().center-initialCar.center) < .001f
            && dispatch.parkingCar().wheelDistance == 0.f,"vehicle reset");
    std::cout << "Parking car waits, clears the raised arm, parks, reverses and loops\n";
    walk(ctx,{{3.5f,51},{3.5f,49},{4.8f,45.8f},{8,44.5f},{67,44.5f},{73,42},
              {75.5f,36},{75.5f,-16},{73,-22},{67,-24.5f},{50,-24.5f}});
    walk(ctx,{{50,-21.5f},{67,-21.5f},{71,-20},{72.5f,-16},{72.5f,36},{71,40},
              {67,41.5f},{8,41.5f},{2.7f,43.7f},{.5f,49},{.5f,51}});
    walk(ctx,{{43,-9.5f},{78.45f,-9.5f},{78.45f,-4.3f},{77.75f,-4.3f}});
    walk(ctx,{{43,2},{69,2},{69,36},{59,36}});
    walk(ctx,{{24,36},{24,33},{20,33},{20,25.5f},{29,25.5f},{29,33},{24,33}});
    walk(ctx,{{43,-5},{36,-5}});
    const auto concourse = [&](int i) {
        const float angle = glm::radians(i*.5f);
        const auto p = team12::ovalPoint(layout.outerSize*.5f+glm::vec2{3.2f},angle);
        auto point = p + glm::vec2{layout.stadiumCenter.x,layout.stadiumCenter.z};
        // Join the main promenade past the turnstiles and the directory.
        if (point.y > 30 && point.x > -21 && point.x < 1) point.y = 37.55f;
        return point;
    };
    std::vector<glm::vec2> circuit;
    for (int i=0; i<=720; ++i) circuit.push_back(concourse(i));
    walk(ctx,circuit);
    std::cout << "Stadium, shop, parking entry and exit, operations, tunnel, tickets and monument pass\n";
    const auto roof = team12::makeStadiumRoof(layout,ctx);
    for (const auto scorer : {Scorer::Bayern,Scorer::Barcelona}) {
        team12::StadiumCelebration celebration;
        celebration.update(0,{scorer,0});
        team12::ScoreText score, announcement;
        team12::updateScoreboard(roof,celebration,score,announcement);
        require(!score.empty() && !roof.timer.empty() && !announcement.empty(),"missing scoreboard region");
        for (const auto& glyph : announcement) {
            for (const auto& point : glyph.corners) {
                require(point.y >= 8.86f-.001f && point.y <= 10.14f+.001f,"announcement outside strip");
            }
        }
        for (const auto& glyph : roof.timer) {
            for (const auto& point : glyph.corners) {
                require(point.y >= 10.75f-.001f && point.y <= 12.47f+.001f,"timer outside region");
            }
        }
    }
    std::cout << "Scoreboard timer and both goal messages stay in disjoint regions\n";

    citylab::CityClock clock;
    zone->reset();
    ctx.now.time = 0;
    ctx.now.dt = .1f;
    zone->onKey('p');
    zone->onKey('y');
    zone->onKey('b');
    for (int i = 0; i < 90; ++i) {
        ctx.now.time += ctx.now.dt;
        zone->update(ctx.now);
    }
    long daylightPeak = 0;
    int peakMinute = 0;
    for (int minute = 0; minute < 24 * 60; minute += 2) {
        clock.setHours(minute / 60.0f);
        const auto sky = clock.environment();
        // SP-1 turns the city axes 180 degrees about Y.
        ctx.now.sunDirection = {-sky.sunDirection.x, sky.sunDirection.y, -sky.sunDirection.z};
        ctx.now.daylight = sky.daylight;
        const auto sample = citylab::measureDrawing([&] { zone->draw(ctx); });
        require(!sample.overflow, "full-day feedback overflow");
        if (sample.vertices > daylightPeak) {
            daylightPeak = sample.vertices;
            peakMinute = minute;
        }
    }
    std::cout << "Peak sampled over the full day with the hood, curve and celebration active: "
              << daylightPeak << " vertices at minute " << peakMinute << '\n';
    require(daylightPeak <= team12::vertexBudget::limit, "full-day vertex budget");
    ctx.now.sunDirection = {0, 1, 0};

    long peak = 0;
    ctx.now.daylight = 0.0f;
    for (const int kick : {'b','n'}) {
        zone->reset();
        ctx.now.time = 0;
        zone->onKey('p');
        zone->onKey('g');
        zone->onKey(kick);
        for (int i = 0; i < 180; ++i) {
            ctx.now.dt = .1f;
            ctx.now.time += ctx.now.dt;
            zone->update(ctx.now);
            if (i%2 != 0) continue;
            const auto measure = citylab::measureDrawing([&] { zone->draw(ctx); });
            if (measure.overflow || measure.vertices > team12::vertexBudget::limit) {
                std::cerr << "Vertex budget exceeded: " << measure.vertices << '\n';
                throw std::runtime_error("draw exceeds vertex budget");
            }
            require(glGetError() == GL_NO_ERROR,"OpenGL error");
            peak = std::max(peak,measure.vertices);
        }
    }
    std::cout << "Peak sampled with curve enabled and goal celebration: " << peak << " vertices\n";
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
