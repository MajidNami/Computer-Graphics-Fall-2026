#include "KiddieTrain.h"

#include <cmath>

#include <citylab/CityLab.h>

#include "Parts.h"

namespace team08 {

using namespace citylab;

namespace {
constexpr float kTrainY = 0.05f;  // the plaza paving
// The loop round the fountain (radius 6.5 m) and the U-turn by the gate
// (radius 3.5 m) are quarter circles; a quarter circle of radius r is
// matched by a Bezier whose end tangents have length k r, k = 4(sqrt2 - 1).
constexpr float kQuarterCircle = 1.65685f;
constexpr float kLoopRadius = 6.5f;
constexpr float kTurnRadius = 3.5f;
constexpr float kLaneX = 3.5f;    // the two straight-ish runs up the boulevard, x = -3.5 and +3.5
constexpr float kTurnZ = 13.0f;   // where the U-turn begins, measured from the fountain centre

// Distances along the curve from the engine's centre to each carriage's centre.
constexpr float kCarriageOffsets[kTrainCarriages] = {2.75f, 5.30f};
constexpr float kWheelWidth = 0.14f;

// B(0.5) of segment 0, worked out by hand with de Casteljau in the report.
constexpr float kHandB05X = 5.000f, kHandB05Z = 21.121f;

void drawTrainWheel() {  // origin at the wheel centre, axle along x
    glPushMatrix();
    glColor3f(0.12f, 0.12f, 0.12f);
    glPushMatrix();
    glRotatef(90.0f, 0.0f, 0.0f, 1.0f);
    glTranslatef(0.0f, -kWheelWidth * 0.5f, 0.0f);
    shapes::cylinder(kTrainWheelRadius, kWheelWidth, 10);
    glPopMatrix();
    glColor3f(0.95f, 0.80f, 0.20f);  // a yellow spoke shows the spin
    scaledBox(kWheelWidth + 0.02f, 0.4f, 0.07f);
    glPopMatrix();
}

// The four wheels of a car (each a call of the wheel list), spun about their axles.
void drawWheels(GLuint wheel, float halfBase, float spinDegrees) {
    for (float x : {-0.62f, 0.62f}) {
        for (float z : {-halfBase, halfBase}) {
            glPushMatrix();
            glTranslatef(x, kTrainWheelRadius, z);     // the axle frame
            glRotatef(spinDegrees, 1.0f, 0.0f, 0.0f);  // rolling: r * angle = distance
            glCallList(wheel);
            glPopMatrix();
        }
    }
}

void boxAt(float x, float y, float z, float w, float h, float d) {
    glPushMatrix();
    glTranslatef(x, y, z);
    scaledBox(w, h, d);
    glPopMatrix();
}

// The engine, a little steam locomotive, without its wheels. Origin on the
// ground under its centre, nose +z.
void drawEngine() {
    glColor3f(0.20f, 0.20f, 0.22f);
    boxAt(0.0f, 0.42f, 0.0f, 1.2f, 0.22f, 2.5f);  // chassis

    glColor3f(0.80f, 0.15f, 0.15f);  // boiler, a cylinder lying along z
    glPushMatrix();
    glTranslatef(0.0f, 0.95f, -0.25f);
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    shapes::cylinder(0.42f, 1.45f, 14);
    glPopMatrix();
    glColor3f(0.12f, 0.12f, 0.12f);  // smoke box at the front
    glPushMatrix();
    glTranslatef(0.0f, 0.95f, 1.2f);
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    shapes::cylinder(0.44f, 0.12f, 14);
    glPopMatrix();
    glPushMatrix();  // chimney with a flared top
    glTranslatef(0.0f, 1.3f, 0.9f);
    shapes::cylinder(0.12f, 0.45f, 8);
    glTranslatef(0.0f, 0.45f, 0.0f);
    shapes::cylinder(0.2f, 0.12f, 8);
    glPopMatrix();
    glColor3f(0.90f, 0.72f, 0.25f);  // brass dome and head lamp
    glPushMatrix();
    glTranslatef(0.0f, 1.35f, 0.3f);
    shapes::sphere(0.17f, 8, 5);
    glPopMatrix();
    glColor3f(1.0f, 0.92f, 0.55f);
    boxAt(0.0f, 1.05f, 1.34f, 0.22f, 0.22f, 0.06f);

    glColor3f(0.20f, 0.45f, 0.80f);
    boxAt(0.0f, 1.05f, -0.78f, 1.15f, 1.05f, 0.95f);  // cab
    glColor3f(0.22f, 0.28f, 0.33f);
    boxAt(0.0f, 1.3f, -0.72f, 1.17f, 0.35f, 0.7f);    // cab windows
    glColor3f(0.80f, 0.15f, 0.15f);
    boxAt(0.0f, 1.63f, -0.78f, 1.35f, 0.1f, 1.15f);   // cab roof
    boxAt(0.0f, 0.45f, 1.28f, 1.25f, 0.2f, 0.1f);     // buffer beam
}

// An open carriage with two benches and a striped canopy. Same conventions.
void drawCarriage(int index) {
    const float body[][3] = {{0.95f, 0.75f, 0.20f}, {0.30f, 0.65f, 0.40f}};
    const float* c = body[index % 2];

    glColor3f(0.20f, 0.20f, 0.22f);
    boxAt(0.0f, 0.42f, 0.0f, 1.1f, 0.2f, 2.0f);   // chassis
    boxAt(0.0f, 0.42f, 1.15f, 0.12f, 0.1f, 0.4f); // draw bar to the car in front
    glColor3f(c[0], c[1], c[2]);
    boxAt(0.0f, 0.75f, 0.0f, 1.2f, 0.45f, 2.1f);  // body
    glColor3f(0.55f, 0.35f, 0.22f);
    for (float z : {-0.45f, 0.45f}) {  // benches, facing forwards
        boxAt(0.0f, 1.06f, z, 1.0f, 0.12f, 0.4f);
        boxAt(0.0f, 1.32f, z - 0.2f, 1.0f, 0.4f, 0.06f);
    }
    glColor3f(0.85f, 0.85f, 0.88f);
    for (float x : {-0.55f, 0.55f}) {  // canopy posts
        for (float z : {-0.95f, 0.95f}) boxAt(x, 1.47f, z, 0.06f, 1.0f, 0.06f);
    }
    glColor3f(0.95f, 0.95f, 0.95f);
    boxAt(0.0f, 2.0f, 0.0f, 1.3f, 0.08f, 2.2f);   // canopy
    glColor3f(0.85f, 0.20f, 0.25f);
    boxAt(0.0f, 2.0f, 0.0f, 1.32f, 0.1f, 0.5f);   // its red stripe
}

constexpr float kEngineHalfBase = 0.8f, kCarriageHalfBase = 0.65f;  // axle to centre, m
}  // namespace

void KiddieTrain::init(const SiteLayout& layout) {
    const glm::vec3 f(layout.fountain.x, kTrainY, layout.fountain.z);
    const float tc = kQuarterCircle * kLoopRadius, tu = kQuarterCircle * kTurnRadius;
    // Clockwise seen from above: down the east run, round the fountain on
    // the mall side, up the west run, and the U-turn on the gate side.
    const std::vector<anim::Knot> knots = {
        {f + glm::vec3(kLaneX, 0.0f, kTurnZ), {0.0f, 0.0f, -tu}},                      // K0
        {f + glm::vec3(kLoopRadius, 0.0f, 0.0f), {0.0f, 0.0f, -tc}},                   // K1
        {f + glm::vec3(0.0f, 0.0f, -kLoopRadius), {-tc, 0.0f, 0.0f}},                  // K2
        {f + glm::vec3(-kLoopRadius, 0.0f, 0.0f), {0.0f, 0.0f, tc}},                   // K3
        {f + glm::vec3(-kLaneX, 0.0f, kTurnZ), {0.0f, 0.0f, tu}},                      // K4
        {f + glm::vec3(0.0f, 0.0f, kTurnZ + kTurnRadius), {tu, 0.0f, 0.0f}},           // K5
    };
    path_.build(knots, true);
    rate_ = static_cast<float>(path_.segments()) * kTrainAverageSpeed / path_.length();

    engine_ = glGenLists(1);
    glNewList(engine_, GL_COMPILE);
    drawEngine();
    glEndList();
    carriages_ = glGenLists(kTrainCarriages);
    for (int k = 0; k < kTrainCarriages; ++k) {
        glNewList(carriages_ + k, GL_COMPILE);
        drawCarriage(k);
        glEndList();
    }
    wheel_ = glGenLists(1);
    glNewList(wheel_, GL_COMPILE);
    drawTrainWheel();
    glEndList();
    reset();
}

void KiddieTrain::reset() {
    u_ = 0.0f;
    wheelDegrees_ = 0.0f;
}

void KiddieTrain::update(float dt) {
    const float before = path_.distanceAt(u_);
    u_ = path_.wrap(u_ + rate_ * dt);  // equal steps in u per second
    float travelled = path_.distanceAt(u_) - before;
    if (travelled < 0.0f) travelled += path_.length();  // passed the start of the loop
    // Rolling without slipping: the wheels turn by s / r radians.
    wheelDegrees_ = std::fmod(wheelDegrees_ + travelled / kTrainWheelRadius * anim::kDegPerRad, 360.0f);
}

void KiddieTrain::draw() const {
    const float engineDistance = path_.distanceAt(u_);
    for (int car = 0; car <= kTrainCarriages; ++car) {
        const float u = car == 0 ? u_ : path_.paramAtDistance(engineDistance - kCarriageOffsets[car - 1]);
        const glm::vec3 p = path_.point(u);
        const glm::vec3 d = path_.derivative(u);  // the direction of travel
        const float yaw = std::atan2(d.x, d.z) * anim::kDegPerRad;  // Ry(yaw) turns +z (the nose) onto d
        glPushMatrix();
        glTranslatef(p.x, p.y, p.z);
        glRotatef(yaw, 0.0f, 1.0f, 0.0f);
        glCallList(car == 0 ? engine_ : carriages_ + (car - 1));
        drawWheels(wheel_, car == 0 ? kEngineHalfBase : kCarriageHalfBase, wheelDegrees_);
        glPopMatrix();
    }
}

void KiddieTrain::drawPath() const {
    constexpr float kLift = 0.3f;  // drawn a little above the paving
    path_.drawDebug(kLift);
    glColor3f(1.0f, 0.1f, 0.6f);  // the hand-computed B(0.5) of segment 0 (report)
    glPushMatrix();
    glTranslatef(kHandB05X, kTrainY + kLift, kHandB05Z);
    shapes::sphere(0.22f, 10, 6);
    glPopMatrix();
}

}  // namespace team08
