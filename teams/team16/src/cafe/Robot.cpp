#include "cafe/Robot.h"
#include <citylab/CityLab.h>
#include <algorithm>
#include <cmath>

namespace team16 {
namespace {
using namespace citylab;

constexpr float PI = 3.14159265f;
constexpr float UPPER_ARM = 1.12f;
constexpr float FOREARM = 1.12f;
constexpr float SHOULDER_Y = 1.78f;
constexpr float CYCLE_SECONDS = 13.5f;
constexpr float POUR_START_SECONDS = 5.7f;
constexpr float CUP_SET_DOWN_SECONDS = 11.4f;
constexpr float STEAM_AFTER_SET_DOWN_SECONDS = 0.25f;

struct Vec3 { float x, y, z; };
struct Key { float time; Vec3 point; };

constexpr float GRIP_HEIGHT = 0.30f;
constexpr Vec3 PICKUP{-1.6f, 1.43f, 1.45f};
constexpr Vec3 REST{-0.65f, 2.30f, 1.65f};

// Cup positions describe its bottom. It stays on the counter until gripped.
constexpr Key CUP_KEYS[] = {
    {0.0f, PICKUP}, {1.4f, PICKUP},
    {2.2f, {-1.6f, 2.30f, 1.45f}}, {4.0f, {1.7f, 2.30f, 2.83f}},
    {4.6f, {1.7f, 1.54f, 2.83f}}, {7.9f, {1.7f, 1.54f, 2.83f}},
    {8.6f, {1.7f, 2.30f, 2.83f}}, {10.6f, {-1.6f, 2.30f, 1.45f}},
    {11.4f, PICKUP}
};

// The gripper approaches, releases, presses the button, and returns to rest.
constexpr Key HAND_KEYS[] = {
    {0.0f, REST}, {0.8f, {-1.6f, 2.05f, 1.45f}},
    {1.4f, {-1.6f, 1.73f, 1.45f}}, {2.2f, {-1.6f, 2.60f, 1.45f}},
    {4.0f, {1.7f, 2.60f, 2.83f}}, {4.6f, {1.7f, 1.84f, 2.83f}},
    {5.1f, {1.7f, 2.35f, 2.78f}}, {5.7f, {1.95f, 2.24f, 2.84f}},
    {6.7f, {1.95f, 2.24f, 2.84f}}, {7.3f, {1.7f, 2.35f, 2.78f}},
    {7.9f, {1.7f, 1.84f, 2.83f}}, {8.6f, {1.7f, 2.60f, 2.83f}},
    {10.6f, {-1.6f, 2.60f, 1.45f}}, {11.4f, {-1.6f, 1.73f, 1.45f}},
    {12.1f, {-1.6f, 2.05f, 1.45f}}, {13.5f, REST}
};

Vec3 mix(Vec3 a, Vec3 b, float t) {
    return {a.x + (b.x-a.x)*t, a.y + (b.y-a.y)*t, a.z + (b.z-a.z)*t};
}

template <std::size_t N>
Vec3 sample(const Key (&keys)[N], float time) {
    if (time <= keys[0].time) return keys[0].point;
    for (std::size_t i = 1; i < N; ++i) {
        if (time <= keys[i].time) {
            float t = (time-keys[i-1].time)/(keys[i].time-keys[i-1].time);
            t = t*t*(3.0f-2.0f*t);
            return mix(keys[i-1].point, keys[i].point, t);
        }
    }
    return keys[N-1].point;
}

void boxAt(float x, float y, float z, float w, float h, float d) {
    glPushMatrix();
    glTranslatef(x, y, z);
    shapes::box(w, h, d);
    glPopMatrix();
}

void drawJoint() {
    glColor3f(0.22f, 0.26f, 0.28f);
    shapes::sphere(0.15f, 16, 10);
    glPushMatrix();
    glRotatef(90.0f, 0.0f, 0.0f, 1.0f);
    glTranslatef(0.0f, -0.18f, 0.0f);
    glColor3f(0.65f, 0.69f, 0.70f);
    shapes::cylinder(0.075f, 0.36f, 16);
    glPopMatrix();
}

// Solve the two link arm in the vertical plane facing the target.
//T(p), R, T(-p)
void drawArm(float baseX, float baseZ, Vec3 target) {
    glPushMatrix();
    glTranslatef(baseX, 1.43f, baseZ);
    glColor3f(0.20f, 0.23f, 0.25f);
    shapes::cylinder(0.24f, 0.10f, 20);
    glColor3f(0.86f, 0.51f, 0.19f);
    glTranslatef(0.0f, 0.10f, 0.0f);
    shapes::cylinder(0.15f, 0.25f, 20);
    glTranslatef(0.0f, 0.25f, 0.0f);
    const float dx = target.x-baseX, dz = target.z-baseZ;
    const float r = std::sqrt(dx*dx+dz*dz), dy = target.y-SHOULDER_Y;
    const float cosElbow = std::clamp(
        (r*r+dy*dy-UPPER_ARM*UPPER_ARM-FOREARM*FOREARM)/(2*UPPER_ARM*FOREARM),
        -1.0f, 1.0f);
    const float elbow = -std::acos(cosElbow);
    const float shoulder = std::atan2(dy,r)-std::atan2(
        FOREARM*std::sin(elbow), UPPER_ARM+FOREARM*std::cos(elbow));
    const float degrees = 180.0f/PI;
    glRotatef(std::atan2(dx,dz)*degrees, 0,1,0);
    drawJoint();
    glRotatef(-shoulder*degrees, 1,0,0);
    glColor3f(0.86f, 0.51f, 0.19f);
    boxAt(0,0,UPPER_ARM/2, 0.18f,0.18f,UPPER_ARM);
    glTranslatef(0,0,UPPER_ARM);
    drawJoint();
    glRotatef(-elbow*degrees, 1,0,0);
    glColor3f(0.86f, 0.51f, 0.19f);
    boxAt(0,0,FOREARM/2, 0.15f,0.15f,FOREARM);
    glTranslatef(0,0,FOREARM);
    // Keep the gripper upright while its parent joints rotate.
    glRotatef((shoulder+elbow)*degrees, 1,0,0);
    drawJoint();
    glColor3f(0.25f, 0.29f, 0.31f);
    boxAt(0,-0.06f,0, 0.40f,0.10f,0.16f);
    for (float side : {-1.0f, 1.0f})
        boxAt(side*0.19f,-0.18f,0, 0.05f,0.26f,0.12f);
    glPopMatrix();
}

void drawCup(Vec3 cup, float filled) {
    glPushMatrix();
    glTranslatef(cup.x,cup.y,cup.z);
    glColor3f(0.94f, 0.87f, 0.73f);
    shapes::cylinder(0.13f, 0.20f, 24);
    glPushMatrix();
    glTranslatef(0.15f,0.11f,0);
    glRotatef(90,1,0,0);
    shapes::torus(0.073f,0.022f,16,8);
    glPopMatrix();
    glColor3f(0.29f,0.14f,0.07f);
    glTranslatef(0,0.17f+0.025f*filled,0);
    shapes::disk(0.112f,24);
    glPopMatrix();
}
} // namespace

Robot::Robot(float x, float z) : x_(x), z_(z) {}

void Robot::start() {
    if (running_) return;
    time_ = 0.0f;
    running_ = true;
}

void Robot::update(float dt) {
    if (running_) {
        time_ = std::min(time_ + dt, CYCLE_SECONDS);
        if (time_ >= CYCLE_SECONDS) {
            running_ = false;
            served_ = true;
        }
    }

    const bool emitting = running_ && time_ >= POUR_START_SECONDS
        && time_ < CUP_SET_DOWN_SECONDS + STEAM_AFTER_SET_DOWN_SECONDS;
    const Vec3 cup = sample(CUP_KEYS, time_);
    steam_.update(dt, cup.x, cup.y + 0.20f, cup.z, emitting);
}

void Robot::reset() {
    time_ = 0.0f;
    running_ = false;
    served_ = false;
    steam_.reset();
}

void Robot::draw() const {
    const Vec3 cup = sample(CUP_KEYS, time_);
    const Vec3 handler = sample(HAND_KEYS, time_);
    const float filled = served_ ? 1.0f : std::clamp((time_-5.7f)/1.0f,0.0f,1.0f);
    glPushAttrib(GL_CURRENT_BIT | GL_ENABLE_BIT);
    glPushMatrix();
    glTranslatef(x_,0,z_);
    drawArm(0.1f,1.90f,handler);
    drawCup(cup,filled);
    if (time_ >= 5.7f && time_ <= 6.7f) {
        glColor3f(0.30f,0.14f,0.06f);
        glPushMatrix();
        glTranslatef(1.7f,1.74f,2.83f);
        shapes::cylinder(0.025f,0.12f,12);
        glPopMatrix();
    }
    steam_.draw();
    glPopMatrix();
    glPopAttrib();
}

} // namespace team16
