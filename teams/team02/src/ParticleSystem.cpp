// A small particle system: an emitter, a fixed pool of particles and an
// explicit-Euler integrator.

#include "ParticleSystem.h"

namespace team02 {

void ParticleSystem::init(const EmitterSpec& spec) {
    spec_ = spec;
    pool_.assign(static_cast<size_t>(spec_.maxParticles), Particle{});
    reset();
}

void ParticleSystem::reset() {
    for (Particle& p : pool_) p.alive = false;
    rng_.seed(spec_.seed);
    bornDebt_ = 0.0f;
    nextSlot_ = 0;
    birthCount_ = 0;
    // Start the warm-up early enough that the aim ends exactly on startAimDeg.
    const int warmSteps = static_cast<int>(std::lround(kParticleWarmupSec / kParticleWarmupStep));
    aimDeg_ = spec_.startAimDeg - spec_.spinDegPerSec * kParticleWarmupStep * warmSteps;
    for (int i = 0; i < warmSteps; ++i) step(kParticleWarmupStep);
}

void ParticleSystem::update(float dt) {
    step(dt);
}

float ParticleSystem::random(const Range& r) {
    return std::uniform_real_distribution<float>(r.lo, r.hi)(rng_);
}

// One particle is born at the emitter with a random direction, speed and life.
void ParticleSystem::spawn(Particle& p) {
    const float nozzleDeg = 360.0f / static_cast<float>(spec_.nozzles);
    const float az = (aimDeg_ + nozzleDeg * static_cast<float>(birthCount_ % spec_.nozzles)
                      + random(spec_.azimuthDeg)) * kDegToRad;
    const float el = random(spec_.elevationDeg) * kDegToRad;
    const float speed = random(spec_.speed);

    // Same convention as glRotatef(az, 0, 1, 0): azimuth 0 points along +x,
    // 90 degrees points along -z.
    p.velocity = speed * glm::vec3(std::cos(el) * std::cos(az),
                                   std::sin(el),
                                   -std::cos(el) * std::sin(az));

    const float discAngle = random({0.0f, 2.0f * kPi});
    const float discR = spec_.spawnRadius * std::sqrt(random({0.0f, 1.0f}));
    p.position = spec_.position
               + spec_.muzzleOffset * glm::vec3(std::cos(az), 0.0f, -std::sin(az))
               + glm::vec3(discR * std::cos(discAngle), 0.0f, discR * std::sin(discAngle));
    p.age = 0.0f;
    p.life = random(spec_.lifeSec);
    p.alive = true;
    ++birthCount_;
}

// Explicit Euler:  x(n+1) = x(n) + v(n) dt,   v(n+1) = v(n) + a(n) dt.
void ParticleSystem::step(float dt) {
    dt = std::min(dt, kParticleMaxDt);   // a long frame must not fling particles around
    aimDeg_ = std::fmod(aimDeg_ + spec_.spinDegPerSec * dt, 360.0f);   // angle += rate * dt

    for (Particle& p : pool_) {
        if (!p.alive) continue;
        const glm::vec3 accel = spec_.gravity + spec_.wind - spec_.dragPerSec * p.velocity;
        p.position += p.velocity * dt;
        p.velocity += accel * dt;
        p.age += dt;
        if (p.age >= p.life || p.position.y < spec_.floorY) p.alive = false;
    }

    // Birth: the emitter owes `rate * dt` particles each step.
    bornDebt_ += spec_.ratePerSec * dt;
    const int n = static_cast<int>(pool_.size());
    while (bornDebt_ >= 1.0f) {
        int found = -1;
        for (int k = 0; k < n; ++k) {
            const int slot = (nextSlot_ + k) % n;
            if (!pool_[slot].alive) {
                found = slot;
                break;
            }
        }
        if (found < 0) {          // pool full: skip this birth, the count never grows
            bornDebt_ = 0.0f;
            break;
        }
        spawn(pool_[found]);
        nextSlot_ = (found + 1) % n;
        bornDebt_ -= 1.0f;
    }
}

int ParticleSystem::aliveCount() const {
    int n = 0;
    for (const Particle& p : pool_) n += p.alive ? 1 : 0;
    return n;
}

void ParticleSystem::draw() const {
    glDisable(GL_LIGHTING);               // water glows with its own colour
    glBegin(GL_TRIANGLES);
    for (const Particle& p : pool_) {
        if (!p.alive) continue;
        const float u = p.age / p.life;                                  // 0 = new, 1 = old
        const float h = spec_.sizeStart + (spec_.sizeEnd - spec_.sizeStart) * u;
        glColor3f(spec_.colorYoung.r + (spec_.colorOld.r - spec_.colorYoung.r) * u,
                  spec_.colorYoung.g + (spec_.colorOld.g - spec_.colorYoung.g) * u,
                  spec_.colorYoung.b + (spec_.colorOld.b - spec_.colorYoung.b) * u);

        // Droplet: a closed tetrahedron, tip up. Faces run anticlockwise seen from outside.
        const float x = p.position.x, y = p.position.y, z = p.position.z;
        const float tx = x,             ty = y + 1.4f * h, tz = z;
        const float ax = x + h,         ay = y - h,        az = z;
        const float bx = x - 0.5f * h,  by = y - h,        bz = z + 0.866f * h;
        const float cx = x - 0.5f * h,  cy = y - h,        cz = z - 0.866f * h;
        glVertex3f(tx, ty, tz); glVertex3f(bx, by, bz); glVertex3f(ax, ay, az);
        glVertex3f(tx, ty, tz); glVertex3f(cx, cy, cz); glVertex3f(bx, by, bz);
        glVertex3f(tx, ty, tz); glVertex3f(ax, ay, az); glVertex3f(cx, cy, cz);
        glVertex3f(ax, ay, az); glVertex3f(bx, by, bz); glVertex3f(cx, cy, cz);   // underside
    }
    glEnd();
    glEnable(GL_LIGHTING);
}

}  // namespace team02
