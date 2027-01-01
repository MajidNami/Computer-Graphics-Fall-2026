// Run from the repository root after building team07. See README.md.
#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>

#include "../src/Interiors.h"
#include "engine/Collision.h"
#include "engine/VertexCount.h"
#include "framework/PlatformWindow.h"
#include "zones/ZoneHost.h"

int main() {
    using namespace citylab;
    PlatformWindow window(320, 180, "South Tower check", 0);
    const auto layout = Layout::load("city/layout.json");
    const auto registry = Registry::load(std::filesystem::current_path(), layout, {"team07"});
    const auto& team = *registry.findTeam("team07");
    const auto& plot = *layout.findPlot(team.plotId);
    CollisionWorld world;
    ZoneHost zone(team, plot, layout, world, [](std::string&) { return linkedZones().at("team07")(); });
    zone.start();
    assert(zone.running() && zone.textureCount() <= 16 && zone.colliderCount() <= 400);
    const glm::vec3 tower{12.48f, 2.94f, -6.f};
    // Climb both flights, then walk from the landing to the main attraction and back.
    auto feet = plot.localToWorld(tower + glm::vec3{0, 0, 7});
    const auto walk = [&](float x, float z, float floor) {
        const auto target = plot.localToWorld(tower + glm::vec3{x, 3.34f * floor, z});
        feet = world.move(feet, {target.x - feet.x, target.z - feet.z});
        assert(glm::distance(feet, target) < .03f);
    };
    walk(0, 4, 0);
    walk(-5.68f, 4, 0);
    for (int level = 1; level <= 6; ++level) {
        walk(-5.68f, -1.33f, level - .5f);
        walk(-3.69f, -1.33f, level - .5f);
        walk(-3.69f, 3.67f, level);
        if (level == 1) {
            walk(-3.69f, 5.32f, level);
            walk(.92f, 5.32f, level);
            walk(.92f, 3.91f, level);
            walk(3.1f, 3.91f, level);
            walk(5.86f, 3.91f, level);
            walk(.92f, 3.91f, level);
            walk(.92f, 1.62f, level);
            walk(-.45f, 1.62f, level);
            walk(.92f, 1.62f, level);
            walk(1.43f, -3.5f, level);
            walk(1.43f, -5.05f, level);
            walk(.92f, 1.36f, level);
            walk(.92f, 5.32f, level);
            walk(-3.69f, 5.32f, level);
            walk(-3.69f, 3.67f, level);
        } else {
            walk(2.55f, 3.67f, level);
            if (level == 2 || level == 4) walk(2.55f, .73f, level);
            walk(2.55f, 3.67f, level);
        }
        walk(-5.68f, 3.67f, level);
    }
    CityFrame frame;
    frame.dt = .05f;
    frame.sunDirection = {0, .91f, -.42f};
    long peak = 0;
    using Use = team07::Interactions;
    Use actions;
    const auto press = [&](Use::Target expected, int level, float x, float z) {
        const glm::vec3 local{x, team07::kLevelRise * level + 1.6f, z};
        actions.update(local, .05f);
        assert(actions.nearby == expected);
        actions.use();
        frame.eye = plot.localToWorld(tower + local);
        zone.update(frame, true);
        zone.key('f');
        for (int i = 0; i < 22; ++i) {
            zone.update(frame, true);
            if (i != 0 && i != 21) continue;
            const auto m = measureDrawing([&] { zone.draw(true); });
            assert(zone.running() && !m.overflow && m.vertices > 0);
            peak = std::max(peak, m.vertices);
        }
    };
    press(Use::None, 1, 8.2f, 3.75f);
    assert(!actions.copy);
    press(Use::Blinds, 1, 1.16f, 3.5f);
    press(Use::Jelly, 1, 3.1f, 3.91f);
    press(Use::Copier, 1, 5.86f, 3.91f);
    assert(actions.raised && actions.wobble > 0 && actions.copy > 0);
    press(Use::Bell, 2, 2.5f, 5.1f);
    press(Use::Bench, 2, 2.5f, -.91f);
    assert(actions.ring > 0 && actions.soul > 0);
    press(Use::Switch, 3, 4.1f, 3.68f);
    press(Use::Bonfire, 4, 2.5f, .79f);
    press(Use::Red, 5, 2.1f, -3.9f);
    assert(actions.pill == -1);
    press(Use::Blue, 5, 3.2f, -3.9f);
    assert(actions.pill == 1);
    press(Use::Telescope, 6, 5.1f, -4.4f);
    actions.update({}, 4);
    assert(!actions.ring && !actions.soul && !actions.copy && !actions.wobble);
    assert(actions.blind == 1 && actions.heat == 1 && actions.lift == 1 && actions.zoom == 1);
    actions.use();
    assert(actions.zoomed && actions.nearby == Use::None);
    press(Use::Telescope, 6, 5.1f, -4.4f);
    actions.update({}, 1);
    assert(actions.zoom == 0);
    zone.reset();
    constexpr glm::vec2 locations[] = {{-3.69f, 0}, {2.5f, 3.25f}, {7.96f, 7.96f},
                                       {-7.96f, 7.96f}, {-3.69f, 6.8f}};
    for (int pass = 0; pass < 2; ++pass) {
        if (pass) {
            frame.daylight = 0;
            for (char key : {'n', '1', 'b'}) zone.key(key);
        }
        for (int level = 0; level <= 6; ++level) {
            for (const auto& location : locations) {
                for (float h : {.08f, .48f, 1.6f, 2.67f, 2.97f}) {
                    frame.eye = plot.localToWorld(tower + glm::vec3{location.x, 3.34f * level + h, location.y});
                    zone.update(frame, true);
                    const auto m = measureDrawing([&] { zone.draw(true); });
                    peak = std::max(peak, m.vertices);
                    assert(zone.running() && !m.overflow && m.vertices > 0);
                }
            }
        }
    }
    std::cout << peak << " vertices at peak, " << zone.colliderCount() << " colliders" << std::endl;
    assert(peak <= 100000 && zone.warnings().empty());
}
