#include "Orrery.h"

#include "common/Colors.h"
#include "common/Drawing.h"
#include "scene/Layout.h"

#include <citylab/CityLab.h>

#include <cmath>
#include <stdexcept>

namespace team03 {
namespace {

constexpr float GroundHeight = 0.01f;
constexpr float PlinthHalfWidth = 1.41f;
constexpr float PlinthHeight = 0.58f;
constexpr float AxleHeight = 1.56f;
constexpr float EarthOrbitRadius = 0.88f;
constexpr float MoonOrbitRadius = 0.41f;
constexpr float EarthRadius = 0.17f;
constexpr float MoonRadius = 0.083f;
constexpr double EarthPeriodSeconds = 16.0;
constexpr double MoonPeriodSeconds = 5.0;

constexpr Color Teal{0.13f, 0.38f, 0.38f};
constexpr Color Brass{0.81f, 0.62f, 0.32f};
constexpr Color SunColor{0.96f, 0.66f, 0.19f};
constexpr Color EarthColor{0.24f, 0.58f, 0.72f};
constexpr Color MoonColor{0.79f, 0.77f, 0.71f};

void box(const Vec3& center, const Vec3& size, const Color& color) {
    Transform transform;
    transform.position = center;
    transform.scale = size;
    drawing::drawBox(transform, color);
}

void drawBody(GLuint mesh, float height, float radius, const Color& color) {
    glPushMatrix();
    glTranslatef(0.0f, height, 0.0f);
    glScalef(radius, radius, radius);
    drawing::setColor(color);
    glCallList(mesh);
    glPopMatrix();
}

float turnDegrees(double seconds, double periodSeconds) {
    return static_cast<float>(std::fmod(seconds, periodSeconds) * 360.0 / periodSeconds);
}

}  // namespace

Orrery::~Orrery() {
    if (sphereList_ != 0) {
        glDeleteLists(sphereList_, 1);
    }
}

void Orrery::init(const SceneLayout& layout, citylab::Context& context) {
    center_ = {layout.mainPathWidth * 0.5f + 3.0f, GroundHeight, layout.childrenLibrary.position.z + 2.0f};
    context.addCollider({center_.x - PlinthHalfWidth, center_.y, center_.z - PlinthHalfWidth},
                        {center_.x + PlinthHalfWidth, center_.y + PlinthHeight, center_.z + PlinthHalfWidth});

    sphereList_ = glGenLists(1);
    if (sphereList_ == 0) {
        throw std::runtime_error("Failed to create orrery sphere list");
    }
    glNewList(sphereList_, GL_COMPILE);
    drawing::drawSphere(1.0f, 8, 5);
    glEndList();
    update(0.0);
}

void Orrery::update(double seconds) {
    earthDegrees_ = turnDegrees(seconds, EarthPeriodSeconds);
    moonDegrees_ = turnDegrees(seconds, MoonPeriodSeconds);
}

void Orrery::drawStatic() const {
    glPushMatrix();
    glTranslatef(center_.x, center_.y, center_.z);
    box({0.0f, 0.25f, 0.0f}, {2.82f, 0.50f, 2.82f}, colors::Concrete);
    box({0.0f, 0.54f, 0.0f}, {2.82f, 0.08f, 2.82f}, Teal);
    box({0.0f, 0.70f, 0.0f}, {0.44f, 0.24f, 0.44f}, colors::LightWood);
    box({0.0f, 1.19f, 0.0f}, {0.12f, 0.74f, 0.12f}, colors::Metal);
    drawBody(sphereList_, 1.78f, 0.22f, SunColor);
    glPopMatrix();
}

void Orrery::drawDynamic() const {
    glPushMatrix();
    glTranslatef(center_.x, center_.y + AxleHeight, center_.z);

    // At the Sun axle, the arm carries the Earth pivot and every child of it.
    glRotatef(earthDegrees_, 0.0f, 1.0f, 0.0f);
    box({EarthOrbitRadius * 0.5f, 0.0f, 0.0f}, {EarthOrbitRadius, 0.055f, 0.075f}, Brass);
    glTranslatef(EarthOrbitRadius, 0.0f, 0.0f);
    box({0.0f, 0.09f, 0.0f}, {0.06f, 0.18f, 0.06f}, Brass);
    drawBody(sphereList_, 0.26f, EarthRadius, EarthColor);

    // At the Earth axle, the Moon turns independently in its parent's frame.
    glRotatef(moonDegrees_, 0.0f, 1.0f, 0.0f);
    box({MoonOrbitRadius * 0.5f, 0.042f, 0.0f}, {MoonOrbitRadius, 0.034f, 0.043f}, colors::Metal);
    glTranslatef(MoonOrbitRadius, 0.0f, 0.0f);
    box({0.0f, 0.084f, 0.0f}, {0.037f, 0.084f, 0.037f}, colors::Metal);
    drawBody(sphereList_, 0.16f, MoonRadius, MoonColor);
    glPopMatrix();
}

}  // namespace team03
