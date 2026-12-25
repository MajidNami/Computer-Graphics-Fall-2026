#include "Fountain.h"

#include "common/Colors.h"
#include "common/Drawing.h"

#include <citylab/CityLab.h>

#include <algorithm>
#include <cmath>

namespace team03 {
namespace {

constexpr float Pi = 3.14159265358979323846f;
constexpr double PhysicsStepSeconds = 1.0 / 120.0;
constexpr unsigned FountainSeed = 301403u;
constexpr float GroundHeight = 0.01f;
constexpr float FoundationHalfWidth = 1.97f;
constexpr float FoundationHeight = 0.49f;
constexpr float WaterHeight = 0.62f;
constexpr float BasinTop = 0.75f;
constexpr float InnerRadius = 1.63f;
constexpr float OuterRadius = 1.86f;
constexpr int BasinSides = 20;
constexpr Vec3 Nozzle{0.0f, 0.86f, 0.0f};
constexpr float MaxConeAngle = 14.0f * Pi / 180.0f;
constexpr float MinSpeed = 3.5f;
constexpr float MaxSpeed = 4.5f;
constexpr float MinLifetime = 0.85f;
constexpr float MaxLifetime = 1.14f;

constexpr Color Water{0.24f, 0.56f, 0.62f};
constexpr Color Stone{0.72f, 0.72f, 0.67f};
constexpr Color NewDrop{0.48f, 0.79f, 0.94f};
constexpr Color OldDrop{0.76f, 0.91f, 0.95f};

constexpr Vec3 DropVertices[] = {{0, 1, 0}, {1, -0.33f, 0}, {-0.5f, -0.33f, 0.8660254f},
                                {-0.5f, -0.33f, -0.8660254f}};
struct DropFace {
    int vertices[3];
    Vec3 normal;
};
constexpr DropFace DropFaces[] = {
    {{0, 2, 1}, {0.468f, 0.352f, 0.811f}},
    {{0, 3, 2}, {-0.936f, 0.352f, 0.0f}},
    {{0, 1, 3}, {0.468f, 0.352f, -0.811f}},
    {{1, 2, 3}, {0.0f, -1.0f, 0.0f}},
};

float randomBetween(std::mt19937& source, float minimum, float maximum) {
    return std::uniform_real_distribution<float>{minimum, maximum}(source);
}

void drawBasinRim() {
    drawing::setColor(Stone);
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= BasinSides; ++i) {
        const float angle = 2.0f * Pi * i / BasinSides;
        const float x = std::cos(angle), z = -std::sin(angle);
        glNormal3f(x, 0.0f, z);
        glVertex3f(OuterRadius * x, BasinTop, OuterRadius * z);
        glVertex3f(OuterRadius * x, FoundationHeight, OuterRadius * z);
    }
    glEnd();

    glNormal3f(0.0f, 1.0f, 0.0f);
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= BasinSides; ++i) {
        const float angle = 2.0f * Pi * i / BasinSides;
        const float x = std::cos(angle), z = -std::sin(angle);
        glVertex3f(InnerRadius * x, BasinTop, InnerRadius * z);
        glVertex3f(OuterRadius * x, BasinTop, OuterRadius * z);
    }
    glEnd();

    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= BasinSides; ++i) {
        const float angle = 2.0f * Pi * i / BasinSides;
        const float x = std::cos(angle), z = -std::sin(angle);
        glNormal3f(-x, 0.0f, -z);
        glVertex3f(InnerRadius * x, WaterHeight, InnerRadius * z);
        glVertex3f(InnerRadius * x, BasinTop, InnerRadius * z);
    }
    glEnd();
}

}  // namespace

void advanceDropletEuler(WaterDroplet& particle, float seconds) {
    // Explicit Euler: advance position with the velocity at the start of the step.
    particle.position.x += particle.velocity.x * seconds;
    particle.position.y += particle.velocity.y * seconds;
    particle.position.z += particle.velocity.z * seconds;
    particle.velocity.x += FountainAcceleration.x * seconds;
    particle.velocity.y += FountainAcceleration.y * seconds;
    particle.velocity.z += FountainAcceleration.z * seconds;
    particle.age += seconds;
}

WaterDroplet FountainParticles::emit() {
    const float azimuth = randomBetween(random_, 0.0f, 2.0f * Pi);
    const float cone = randomBetween(random_, 0.0f, MaxConeAngle);
    const float speed = randomBetween(random_, MinSpeed, MaxSpeed);
    const float horizontalSpeed = speed * std::sin(cone);
    return {Nozzle, {horizontalSpeed * std::cos(azimuth), speed * std::cos(cone), horizontalSpeed * std::sin(azimuth)},
            0.0f, randomBetween(random_, MinLifetime, MaxLifetime), randomBetween(random_, 0.028f, 0.052f)};
}

void FountainParticles::reset() {
    random_.seed(FountainSeed);
    remainderSeconds_ = 0.0;
    for (auto& particle : particles_) {
        particle = emit();
        // Stagger the initial jet while keeping all particles alive immediately.
        const int steps = static_cast<int>(randomBetween(random_, 0.0f, 67.0f));
        for (int step = 0; step < steps; ++step) {
            advanceDropletEuler(particle, static_cast<float>(PhysicsStepSeconds));
        }
    }
}

void FountainParticles::update(float seconds) {
    remainderSeconds_ += std::max(0.0, static_cast<double>(seconds));
    while (remainderSeconds_ >= PhysicsStepSeconds) {
        for (auto& particle : particles_) {
            advanceDropletEuler(particle, static_cast<float>(PhysicsStepSeconds));
            if (particle.age >= particle.lifetime || particle.position.y <= WaterHeight) {
                particle = emit();
            }
        }
        remainderSeconds_ -= PhysicsStepSeconds;
    }
}

void Fountain::init(const SceneLayout& layout, citylab::Context& context, std::vector<GardenBed>& gardens) {
    center_ = {layout.halfWidth - 14.5f, GroundHeight, layout.landmark.position.z + 4.0f};
    for (auto& bed : gardens) {
        const float minimumSeparation = FoundationHalfWidth + GardenBedHalfSize;
        if (std::abs(bed.position.x - center_.x) < minimumSeparation &&
            std::abs(bed.position.z - center_.z) < minimumSeparation) {
            bed.position.x = layout.halfWidth - 9.0f;
            bed.position.z = layout.halfDepth - 5.0f;
        }
    }
    context.addCollider({center_.x - FoundationHalfWidth, center_.y, center_.z - FoundationHalfWidth},
                        {center_.x + FoundationHalfWidth, center_.y + FoundationHeight, center_.z + FoundationHalfWidth});
    particles_.reset();
}

void Fountain::drawStatic() const {
    glPushMatrix();
    glTranslatef(center_.x, center_.y, center_.z);

    Transform foundation;
    foundation.position = {0.0f, FoundationHeight * 0.5f, 0.0f};
    foundation.scale = {2.0f * FoundationHalfWidth, FoundationHeight, 2.0f * FoundationHalfWidth};
    drawing::drawBox(foundation, colors::Concrete);
    drawBasinRim();

    glTranslatef(0.0f, WaterHeight, 0.0f);
    drawing::setColor(Water);
    citylab::shapes::disk(InnerRadius, BasinSides);
    drawing::setColor(colors::Metal);
    citylab::shapes::cylinder(0.115f, Nozzle.y - WaterHeight, 8);
    glPopMatrix();
}

void Fountain::drawDynamic() const {
    glPushMatrix();
    glTranslatef(center_.x, center_.y, center_.z);
    glBegin(GL_TRIANGLES);
    for (const auto& particle : particles_.live()) {
        const float age = particle.age / particle.lifetime;
        const float radius = particle.radius * (1.0f - 0.55f * age);
        glColor3f(NewDrop.r + (OldDrop.r - NewDrop.r) * age, NewDrop.g + (OldDrop.g - NewDrop.g) * age,
                  NewDrop.b + (OldDrop.b - NewDrop.b) * age);
        for (const auto& face : DropFaces) {
            glNormal3f(face.normal.x, face.normal.y, face.normal.z);
            for (int index : face.vertices) {
                const Vec3& vertex = DropVertices[index];
                glVertex3f(particle.position.x + radius * vertex.x, particle.position.y + radius * vertex.y,
                           particle.position.z + radius * vertex.z);
            }
        }
    }
    glEnd();
    glPopMatrix();
}

}  // namespace team03
