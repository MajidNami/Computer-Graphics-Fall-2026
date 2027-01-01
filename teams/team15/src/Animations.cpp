#include "Animations.h"

#include <string>

namespace team15 {
namespace {
constexpr float particleWarmUpSeconds = 3.0f;  // the plume and the jets start full
constexpr Color pathCurveColor{1.00f, 0.55f, 0.05f};
constexpr Color pathPolygonColor{0.10f, 0.45f, 0.95f};
}  // namespace

void Animations::init(const Layout& l, citylab::Context& ctx) {
    layout_ = l;
    radar_.init(l);
    barrier_.init(l);
    semaphore_.init(l);
    lanterns_.init(l);
    shuttle_.init(l);
    drone_.init(l);
    yard_.init(l, ctx);
    crowd_.init(l);
    // forecourt dressing needs no state
    flocks_.init(l);
    sprinklers_.init(l);
    particles_.addEmitter(steamEmitter(l));
    for (const EmitterConfig& jet : fountainEmitters(l)) particles_.addEmitter(jet);
    sprinklerFirstEmitter_ = particles_.emitterCount();
    for (int i = 0; i < Sprinklers::count; ++i) particles_.addEmitter(sprinklers_.emitter(i));
    for (const EmitterConfig& leaf : leafEmitters(l)) particles_.addEmitter(leaf);
    restartParticles();
    ctx.log(std::string("Phase 2: crane keyframes ") + (yard_.keysFromFile() ? "read from assets/crane_keyframes.txt" : "built in (file missing)"));
    ctx.log("Phase 2: shuttle path " + std::to_string(shuttle_.path().length()) + " m, C1 " +
            (shuttle_.path().isC1() ? "yes" : "NO") + "; drone path " + std::to_string(drone_.path().length()) +
            " m, C1 " + (drone_.path().isC1() ? "yes" : "NO") + "; particles " +
            std::to_string(particles_.aliveCount()) + " of " + std::to_string(particles_.capacity()));
}

void Animations::restartParticles() {
    // Run the last few seconds before time 0, so jets, plume and leaves start full
    // and the sprinkler jets already follow their turning heads.
    particles_.reset();
    constexpr float step = 1.0f / 60.0f;
    for (float t = -particleWarmUpSeconds; t < 0.0f; t += step) {
        for (int i = 0; i < Sprinklers::count; ++i)
            particles_.setEmitterAxis(sprinklerFirstEmitter_ + static_cast<size_t>(i), sprinklers_.axisAtTime(i, t));
        particles_.update(step, windAt(t));
    }
}

void Animations::update(const citylab::Frame& frame) {
    wind_ = windAt(frame.time);
    radar_.update(frame);
    barrier_.update(frame);
    semaphore_.update(frame);
    lanterns_.update(frame, wind_);
    shuttle_.update(frame);
    drone_.update(frame);
    yard_.update(frame);
    crowd_.update(frame);
    flocks_.update(frame);
    sprinklers_.update(frame);
    for (int i = 0; i < Sprinklers::count; ++i)
        particles_.setEmitterAxis(sprinklerFirstEmitter_ + static_cast<size_t>(i), sprinklers_.axis(i));
    particles_.update(frame.dt, wind_);
}

void Animations::draw(const citylab::Context& ctx) const {
    drawExhaustStack(layout_);
    drawFountainBasins(layout_);
    radar_.draw();
    barrier_.draw();
    semaphore_.draw();
    lanterns_.draw();
    shuttle_.draw();
    drone_.draw();
    yard_.draw();
    drawForecourt(layout_);
    crowd_.draw();
    flocks_.draw();
    sprinklers_.draw();
    if (showPaths_) {
        drawPathGuide(shuttle_.path(), pathCurveColor, pathPolygonColor);
        drawPathGuide(drone_.path(), pathCurveColor, pathPolygonColor);
        for (const BezierPath& p : flocks_.paths()) drawPathGuide(p, pathCurveColor, pathPolygonColor);
    }
    particles_.draw(ctx.frame());  // translucent, so it is drawn last
}

void Animations::reset() {
    wind_ = windAt(0.0);
    radar_.reset();
    barrier_.reset();
    semaphore_.reset();
    lanterns_.reset();
    shuttle_.reset();
    drone_.reset();
    yard_.reset();
    crowd_.reset();
    flocks_.reset();
    sprinklers_.reset();
    restartParticles();
    showPaths_ = false;
}

void Animations::onKey(int key) {
    switch (key) {
    case 'b': barrier_.toggle(); break;       // open or close the ramp barrier
    case 'p': showPaths_ = !showPaths_; break; // show or hide the Bezier paths
    default: break;
    }
}

}  // namespace team15
