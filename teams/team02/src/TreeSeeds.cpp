// Helicopter seeds falling from the trees.
//
// One seed is a nut and a blade. Frame of a seed:  T(position) * Ry(spin) * Rx(pitch)
// with the blade along +x. It falls at its terminal speed g / drag, turning like
// a rotor, lands on the grass and then sinks into it at the end of its life.

#include "TreeSeeds.h"

namespace team02 {

void TreeSeeds::init(const Layout& layout, const std::vector<TreeSpec>& trees) {
    halfW_ = layout.halfW;
    halfD_ = layout.halfD;
    trees_ = trees;
    pool_.assign(kSeedPool, Seed{});
    countdown_.assign(trees_.size(), 0.0f);
    reset();
}

void TreeSeeds::reset() {
    rng_.seed(kSeedRandomSeed);
    for (Seed& s : pool_) s.alive = false;
    // Trees start at different moments, so the first seeds do not fall all at once.
    for (float& c : countdown_) c = random(kSeedIntervalSec);
    // Run a few seconds ahead, so the air is full of seeds from the first frame.
    for (float t = 0.0f; t < kSeedWarmupSec; t += kParticleMaxDt) update(kParticleMaxDt);
}

float TreeSeeds::random(const Range& r) {
    return std::uniform_real_distribution<float>(r.lo, r.hi)(rng_);
}

// A seed lets go of a free slot under the canopy of `tree`.
void TreeSeeds::release(const TreeSpec& tree) {
    for (Seed& s : pool_) {
        if (s.alive) continue;
        const float angle = random({0.0f, 2.0f * kPi});
        const float radius = kSeedReleaseR * tree.scale * std::sqrt(random({0.0f, 1.0f}));
        s.position = {tree.x + radius * std::cos(angle), random(kSeedReleaseY) * tree.scale,
                      tree.z + radius * std::sin(angle)};
        s.velocity = {random({-kSeedKick, kSeedKick}), 0.0f, random({-kSeedKick, kSeedKick})};
        s.age = 0.0f;
        s.spinDeg = random({0.0f, 360.0f});
        s.spinRate = random(kSeedSpinDegPerSec);
        s.landed = false;
        s.alive = true;
        return;
    }                                   // pool full: this seed is simply not released
}

// Explicit Euler:  x += v dt,  v += (gravity + breeze - drag v) dt.
void TreeSeeds::step(Seed& s, float dt) const {
    s.age += dt;
    if (!s.landed) {
        const glm::vec3 accel(kSeedWindX - kSeedDrag * s.velocity.x,
                              -kGravity - kSeedDrag * s.velocity.y,
                              kSeedWindZ - kSeedDrag * s.velocity.z);
        s.position += s.velocity * dt;
        s.velocity += accel * dt;
        s.spinDeg = std::fmod(s.spinDeg + s.spinRate * dt, 360.0f);

        // Seeds stay inside the plot, whatever the breeze does.
        s.position.x = std::clamp(s.position.x, -halfW_ + kPlotEdgeMargin, halfW_ - kPlotEdgeMargin);
        s.position.z = std::clamp(s.position.z, -halfD_ + kPlotEdgeMargin, halfD_ - kPlotEdgeMargin);

        if (s.position.y <= kSeedRestY) {          // touches the grass: lies still
            s.position.y = kSeedRestY;
            s.velocity = glm::vec3(0.0f);
            s.spinRate = 0.0f;
            s.landed = true;
        }
    }
    // The last moments: it sinks into the grass (the lawn hides it).
    const float sinkStart = kSeedLifeSec - kSeedSinkSec;
    if (s.landed && s.age > sinkStart) {
        const float u = std::min(1.0f, (s.age - sinkStart) / kSeedSinkSec);
        s.position.y = kSeedRestY + (kSeedSunkY - kSeedRestY) * u;
    }
    if (s.age >= kSeedLifeSec) s.alive = false;
}

void TreeSeeds::update(float dt) {
    dt = std::min(dt, kParticleMaxDt);
    for (Seed& s : pool_) {
        if (s.alive) step(s, dt);
    }
    for (size_t i = 0; i < trees_.size(); ++i) {
        countdown_[i] -= dt;
        if (countdown_[i] <= 0.0f) {
            release(trees_[i]);
            countdown_[i] += random(kSeedIntervalSec);
        }
    }
}

int TreeSeeds::aliveCount() const {
    int n = 0;
    for (const Seed& s : pool_) n += s.alive ? 1 : 0;
    return n;
}

namespace {

// Nut: a closed tetrahedron, tip up (12 vertices), faces anticlockwise from outside.
void drawNut(float r) {
    const float ty = 1.4f * r;
    glBegin(GL_TRIANGLES);
    glVertex3f(0, ty, 0);       glVertex3f(-0.5f * r, -r, 0.866f * r);  glVertex3f(r, -r, 0);
    glVertex3f(0, ty, 0);       glVertex3f(-0.5f * r, -r, -0.866f * r); glVertex3f(-0.5f * r, -r, 0.866f * r);
    glVertex3f(0, ty, 0);       glVertex3f(r, -r, 0);                   glVertex3f(-0.5f * r, -r, -0.866f * r);
    glVertex3f(r, -r, 0);       glVertex3f(-0.5f * r, -r, 0.866f * r);  glVertex3f(-0.5f * r, -r, -0.866f * r);
    glEnd();
}

// Blade: a flat trapezoid in the xz-plane, drawn on both sides (8 vertices).
void drawBlade() {
    const float x0 = kSeedNutR, x1 = kSeedWingLen;
    const float w0 = kSeedWingRoot, w1 = kSeedWingTip;
    glBegin(GL_QUADS);
    glVertex3f(x0, 0, -w0); glVertex3f(x1, 0, -w1); glVertex3f(x1, 0, w1); glVertex3f(x0, 0, w0);   // down
    glVertex3f(x0, 0, w0);  glVertex3f(x1, 0, w1);  glVertex3f(x1, 0, -w1); glVertex3f(x0, 0, -w0); // up
    glEnd();
}

}  // namespace

void TreeSeeds::draw() const {
    glDisable(GL_LIGHTING);                 // tiny and bright: plain colours
    for (const Seed& s : pool_) {
        if (!s.alive) continue;
        glPushMatrix();
        glTranslatef(s.position.x, s.position.y, s.position.z);
        glRotatef(s.spinDeg, 0.0f, 1.0f, 0.0f);          // the rotor turns
        glRotatef(kSeedPitchDeg, 1.0f, 0.0f, 0.0f);      // blade pitch
        glColor3f(kSeedNut.r, kSeedNut.g, kSeedNut.b);
        drawNut(kSeedNutR);
        glColor3f(kSeedWing.r, kSeedWing.g, kSeedWing.b);
        drawBlade();
        glPopMatrix();
    }
    glEnable(GL_LIGHTING);
}

}  // namespace team02
