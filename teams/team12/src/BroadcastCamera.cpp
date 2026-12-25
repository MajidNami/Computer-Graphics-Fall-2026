#include "BroadcastCamera.h"

#include <cmath>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

namespace team12 {
namespace {

constexpr glm::vec3 dark{0.12f, 0.14f, 0.16f};
constexpr glm::vec3 orange{0.97f, 0.49f, 0.075f};
constexpr glm::vec3 aluminum{0.68f, 0.71f, 0.74f};
constexpr float hingeHeight = 1.26f;
constexpr float boomLength = 4.35f;
constexpr glm::vec3 headPivot{boomLength, -0.40f, 0.0f};
constexpr glm::vec3 up{0.0f, 1.0f, 0.0f};
constexpr float nearDistance = 20.0f;
constexpr float farDistance = 48.0f;
constexpr float lowLiftDegrees = 6.0f;
constexpr float highLiftDegrees = 46.0f;

void drawBase() {
    drawBox({0.0f, 0.12f, 0.0f}, {1.86f, 0.24f, 1.45f}, dark);
    for (const float x : {-0.77f, 0.77f}) {
        drawBox({x, 0.07f, 0.0f}, {0.26f, 0.14f, 1.9f}, aluminum);
    }
    drawBox({0.0f, 0.34f, 0.0f}, {0.96f, 0.24f, 0.83f}, orange);
}

void drawTurret() {
    drawBox({0.0f, 0.75f, 0.0f}, {0.64f, 0.64f, 0.60f}, dark);
    drawBox({0.0f, 0.97f, 0.0f}, {0.80f, 0.18f, 0.83f}, orange);
    for (const float side : {-1.0f, 1.0f}) {
        drawBox({0.0f, 1.16f, side * 0.32f}, {0.38f, 0.42f, 0.13f}, aluminum);
    }
}

void drawBoom() {
    drawBox({1.66f, 0.0f, 0.0f}, {5.4f, 0.19f, 0.31f}, orange);
    drawBox({1.72f, 0.20f, 0.0f}, {4.75f, 0.10f, 0.15f}, aluminum);
    for (const float x : {-0.42f, 0.88f, 2.18f, 3.48f}) {
        drawBox({x, 0.10f, 0.0f}, {0.13f, 0.24f, 0.17f}, dark);
    }
    drawBox({-1.10f, -0.07f, 0.0f}, {0.58f, 0.53f, 0.55f}, dark);
    drawBox({boomLength, -0.20f, 0.0f}, {0.29f, 0.40f, 0.36f}, aluminum);
}

void drawHead() {
    drawBox({0.0f, 0.0f, 0.0f}, {0.74f, 0.34f, 0.48f}, dark);
    drawBox({0.47f, 0.0f, 0.0f}, {0.32f, 0.27f, 0.32f}, dark);
    drawBox({0.638f, 0.0f, 0.0f}, {0.018f, 0.19f, 0.21f}, {0.16f, 0.57f, 0.73f});
    drawBox({-0.18f, 0.22f, 0.06f}, {0.16f, 0.12f, 0.16f}, {1.0f, 0.14f, 0.14f});
}

}  // namespace

void BroadcastCamera::init(const StadiumLayout& layout, glm::vec3 ballPosition) {
    scale_ = layout.pitch.size.x / 70.0f;
    const float z = layout.pitch.center.y + layout.pitch.size.y * 0.5f
                    + layout.sidelineClearance + 4.75f * scale_;
    origin_ = {layout.pitch.center.x + 10.0f * scale_, 0.012f, z};
    baseList_.compile(drawBase);
    turretList_.compile(drawTurret);
    boomList_.compile(drawBoom);
    headList_.compile(drawHead);
    update(ballPosition);
}

void BroadcastCamera::update(glm::vec3 ballPosition) {
    const auto offset = ballPosition - origin_;
    const float yaw = std::atan2(-offset.z, offset.x);
    const float distance = std::hypot(offset.x, offset.z) / scale_;
    const float heightBlend = glm::smoothstep(nearDistance, farDistance, distance);
    const float lift = glm::radians(glm::mix(lowLiftDegrees, highLiftDegrees, heightBlend));
    turret_ = glm::rotate(glm::mat4{1.0f}, yaw, up);
    boom_ = glm::rotate(glm::translate(glm::mat4{1.0f}, glm::vec3{0.0f, hingeHeight, 0.0f}),
                        lift, glm::vec3{0.0f, 0.0f, 1.0f});

    const auto parent = lensParentFrame();
    const auto toLocal = glm::transpose(glm::mat3(parent));
    const auto forward = glm::normalize(toLocal * (ballPosition - glm::vec3(parent[3])));
    const auto right = glm::normalize(glm::cross(forward, toLocal * up));
    const auto headUp = glm::cross(right, forward);
    head_ = {glm::vec4{forward, 0.0f}, glm::vec4{headUp, 0.0f}, glm::vec4{right, 0.0f}, glm::vec4{0, 0, 0, 1}};
}

glm::mat4 BroadcastCamera::lensParentFrame() const {
    const auto base = glm::scale(glm::translate(glm::mat4{1.0f}, origin_), glm::vec3{scale_});
    return glm::translate(base * turret_ * boom_, headPivot);
}

glm::mat4 BroadcastCamera::lensFrame() const {
    return lensParentFrame() * head_;
}

void BroadcastCamera::draw() const {
    const ScopedMatrix base;
    glTranslatef(origin_.x, origin_.y, origin_.z);
    glScalef(scale_, scale_, scale_);
    baseList_.draw(drawBase);

    const ScopedMatrix turret;
    glMultMatrixf(glm::value_ptr(turret_));
    turretList_.draw(drawTurret);

    const ScopedMatrix boom;
    glMultMatrixf(glm::value_ptr(boom_));
    boomList_.draw(drawBoom);

    const ScopedMatrix head;
    glTranslatef(headPivot.x, headPivot.y, headPivot.z);
    glMultMatrixf(glm::value_ptr(head_));
    headList_.draw(drawHead);
}

}  // namespace team12
