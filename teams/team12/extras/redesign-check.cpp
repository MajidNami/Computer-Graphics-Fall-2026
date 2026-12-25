// Standalone regression check. Link the team objects and the CityLab core/SDK.
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <vector>

#include "citylab/CityLab.h"
#include "engine/Collision.h"
#include "engine/VertexCount.h"
#include "framework/PlatformWindow.h"
#include "Celebration.h"
#include "BroadcastCamera.h"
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

void walk(const TestContext& ctx, std::initializer_list<glm::vec2> points) {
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

float shot(team12::MatchAnimation& match, team12::StadiumCelebration& celebration,
           team12::Shot attempt, team12::Scorer expected, float dt) {
    float first = -1;
    const int steps = static_cast<int>(std::ceil(13.0f/dt));
    for (int i = 0; i < steps; ++i) {
        const auto event = match.update(dt,i == 0 ? attempt : team12::Shot::None);
        celebration.update(dt,event);
        if (event.scorer != team12::Scorer::None) {
            require(first < 0 && event.scorer == expected,"wrong scorer or duplicate score event");
            first = (i+1)*dt-event.age;
            require(celebration.active() && celebration.strength() > 0,"goal did not start celebration");
        }
    }
    require((first >= 0) == (expected != team12::Scorer::None),"incorrect goal classification");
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
    auto last = kickoff;
    std::vector<Scorer> scorers;
    float secondGoal = 0.0f;
    const int requestStep = static_cast<int>(std::ceil(8.0f / dt));
    const int steps = static_cast<int>(std::ceil(22.0f / dt));
    for (int i = 0; i < steps; ++i) {
        Shot request = i == 0 ? Shot::Barcelona : Shot::None;
        if (queueBayern && i == requestStep) request = Shot::Bayern;
        const auto event = match.update(dt, request);
        const auto position = match.ballPosition();
        require(glm::distance(position, last) <= 32.0f * dt, "ball jumped between frames");
        last = position;
        if (event.scorer != Scorer::None) {
            scorers.push_back(event.scorer);
            if (scorers.size() == 2) secondGoal = (i + 1) * dt - event.age;
        }
    }
    require(scorers == std::vector<Scorer>{Scorer::Barcelona, Scorer::Bayern}, "wrong shot handoff");
    require((secondGoal < 19.0f) == queueBayern, "queued shot did not bypass the automatic wait");

    match.reset();
    match.update(dt, Shot::Bayern);
    match.update(dt, Shot::Barcelona);
    match.reset();
    require(match.ballPosition() == kickoff, "reset did not restore the kickoff position");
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
    using team12::Scorer;
    using team12::Shot;
    float previous = 0;
    for (float dt : {.1f,.008f}) {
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
                 " (dt=0.1 and 0.008 s)\n";
    std::cout << "Both cameras track the ball, Spidercam follows play and cruise holds 2 m/s at both timesteps\n";

    auto zone = factory();
    zone->init(ctx);
    require(ctx.world.size() <= 400,"collider budget");
    walk(ctx,{{0,54},{0,37.55f},{-18,37.55f},{-18,23}});
    walk(ctx,{{0,42},{0,36},{59,36},{59,28},{57.5f,28}});
    walk(ctx,{{0,42},{0,36},{43,36},{43,-23},{48.7f,-23}});
    walk(ctx,{{43,-23},{43,-37},{54.9f,-37},{54.9f,-39}});
    walk(ctx,{{43,-23},{18.5f,-23}});
    walk(ctx,{{0,46},{6.8f,47.13f},{7.8f,47.13f}});
    for (float x : {68.25f,70.15f}) {
        walk(ctx,{{x,-23},{x,16.9f},{58.0f,16.9f}});
    }
    std::cout << "Approach routes pass for stadium, shop, parking, operations, tunnel, tickets and parking turnaround\n";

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
            if (measure.overflow || measure.vertices > 100000) {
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
