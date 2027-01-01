#include "Materials.h"
#include <citylab/Shapes.h>
#include "Spidercam.h"

#include <algorithm>
#include <cmath>
#include <citylab/Shapes.h>
#include <glm/gtc/type_ptr.hpp>

namespace team12 {
namespace {

constexpr float cruiseSpeed = 2.0f;           // Metres per second.
constexpr float trackingSpeedLimit = 8.0f;   // Metres per second.
constexpr float accelerationLimit = 7.0f;    // Metres per second squared.
constexpr float turnSpeed = 240.0f;          // Degrees per second.
constexpr float trackingGain = 1.25f;        // Inverse seconds.
constexpr float headingSpeed = 0.075f;       // Metres per second.
constexpr float lensPivotHeight = -0.45f;
constexpr glm::vec3 graphite{0.12f, 0.15f, 0.18f};
constexpr glm::vec3 yellow{1.0f, 0.66f, 0.09f};
constexpr glm::vec3 glass{0.13f, 0.55f, 0.72f};

void drawBody() {
    drawBox({0.0f, 0.18f, 0.0f}, {0.92f, 0.16f, 0.66f}, yellow);
    drawBox({0.0f, -0.02f, 0.0f}, {0.62f, 0.35f, 0.60f}, graphite);
    drawBox({0.0f, -0.29f, 0.0f}, {0.45f, 0.33f, 0.38f}, palette::steel);
}

void drawLens() {
    drawBox({0.0f, 0.0f, 0.17f}, {0.39f, 0.30f, 0.22f}, graphite);
    const ScopedMatrix lens;
    glTranslatef(0,0,.26f);
    glRotatef(90,1,0,0);
    glColor3fv(&graphite.x);
    citylab::shapes::cylinder(.09f,.09f,10,false);
    glTranslatef(0,.091f,0);
    const ScopedMaterial finish{polished};
    glColor3fv(&glass.x);
    citylab::shapes::disk(.087f,10);
}

void drawMounts(const std::array<glm::vec3, 4>& anchors, float scale) {
    for (const auto& anchor : anchors) {
        drawBox(anchor + glm::vec3{0.0f, 0.44f, 0.0f}, {0.18f * scale, 0.90f, 0.18f * scale},
                palette::steel);
        drawBox(anchor, {0.46f * scale, 0.26f, 0.37f * scale}, yellow);
    }
}

void vertex(const glm::vec3& point) {
    glVertex3f(point.x, point.y, point.z);
}

}  // namespace

void Spidercam::init(const StadiumLayout& layout, glm::vec3 ballPosition) {
    scale_ = layout.pitch.size.x / 70.0f;
    const float height = std::min(12.0f, layout.roofHeight - 3.0f);
    const auto point = [this, height](float x, float z) {
        return glm::vec3{x * scale_, height, z * scale_};
    };
    path_.build({point(-26.0f, 0.0f), point(-14.0f, -10.0f), point(14.0f, -10.0f),
                 point(26.0f, 0.0f), point(14.0f, 10.0f), point(-14.0f, 10.0f)});
    // Independent midpoint from the three midpoint steps of de Casteljau on A -> B.
    midpointMarker_ = point(-22.5f, -5.625f);

    // Match the rounded inner roof ring at four of its 24 truss attachment angles.
    // The winches hang below the ring, so the cables approach the aperture from below.
    const auto ring = layout.innerSize * glm::vec2{41.0f / 96.0f, 25.5f / 60.0f} + glm::vec2{0.90f};
    constexpr std::array<float, 4> angleDegrees{37.5f, 142.5f, 217.5f, 322.5f};
    for (std::size_t i = 0; i < anchors_.size(); ++i) {
        const float angle = glm::radians(angleDegrees[i]);
        const glm::vec2 direction{std::cos(angle), std::sin(angle)};
        const auto square = direction * direction;
        const auto p = ring * direction / std::sqrt(std::sqrt(glm::dot(square, square)));
        anchors_[i] = {p.x, layout.roofHeight - 1.88f, p.y};
    }
    bodyList_.compile(drawBody);
    lensList_.compile(drawLens);
    mountsList_.compile([&] { drawMounts(anchors_, scale_); });
    curveList_.compile([&] { drawCurve(); });
    reset(ballPosition);
}

void Spidercam::reset(glm::vec3 ballPosition) {
    distance_ = path_.trackingDistance(ballPosition, path_.length() * 0.25);
    velocity_ = 0.0f;
    cruising_ = false;
    forward_ = true;
    const auto pose = path_.atDistance(distance_);
    yaw_ = glm::degrees(std::atan2(pose.tangent.x, pose.tangent.z));
    aim(pose, ballPosition);
}

void Spidercam::update(float dt, glm::vec3 ballPosition, bool toggleCruise) {
    if (toggleCruise) cruising_ = !cruising_;
    float targetSpeed = cruiseSpeed;
    if (!cruising_) {
        const auto station = path_.trackingDistance(ballPosition, distance_);
        targetSpeed = std::clamp(static_cast<float>(station - distance_) * trackingGain,
                                 -trackingSpeedLimit, trackingSpeedLimit);
    }
    const float maxSpeedChange = accelerationLimit * dt;
    const float oldVelocity = velocity_;
    velocity_ += std::clamp(targetSpeed - velocity_, -maxSpeedChange, maxSpeedChange);
    distance_ = std::remainder(distance_ + 0.5 * (oldVelocity + velocity_) * dt, path_.length());

    const auto pose = path_.atDistance(distance_);
    if (std::abs(velocity_) > headingSpeed) forward_ = velocity_ > 0.0f;
    const auto tangent = forward_ ? pose.tangent : -pose.tangent;
    const float heading = glm::degrees(std::atan2(tangent.x, tangent.z));
    const float turn = std::remainder(heading - yaw_, 360.0f);
    yaw_ = std::remainder(yaw_ + std::clamp(turn, -turnSpeed * dt, turnSpeed * dt), 360.0f);
    aim(pose, ballPosition);
}

void Spidercam::aim(const BezierPath::Pose& pose, glm::vec3 target) {
    position_ = pose.position;

    const glm::vec3 pivot = position_ + glm::vec3{0.0f, lensPivotHeight * scale_, 0.0f};
    const auto forward = glm::normalize(target - pivot);
    // Keep the gimbal's roll tied to the carrier. Its horizontal right axis can
    // be projected onto the lens plane even when the ball is directly below.
    const auto carrierRight = glm::normalize(glm::vec3{pose.tangent.z, 0.0f, -pose.tangent.x});
    const auto right = glm::normalize(carrierRight - glm::dot(carrierRight, forward) * forward);
    const auto up = glm::cross(forward, right);
    lensFrame_ = {glm::vec4{right, 0.0f}, glm::vec4{up, 0.0f}, glm::vec4{forward, 0.0f}, glm::vec4{pivot, 1.0f}};
}

void Spidercam::draw(bool showCurve, float night) const {
    mountsList_.draw([&] { drawMounts(anchors_, scale_); });
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LINE_BIT);
    glDisable(GL_LIGHTING);
    glLineWidth(1.0f);
    glColor3f(0.40f, 0.45f, 0.50f);
    glBegin(GL_LINES);
    const auto attachment = position_ + glm::vec3{0.0f, 0.22f * scale_, 0.0f};
    for (const auto& anchor : anchors_) {
        vertex(anchor);
        vertex(attachment);
    }
    glEnd();
    glPopAttrib();

    if (showCurve) curveList_.draw([&] { drawCurve(); });

    {
        const ScopedMatrix carrier;
        glTranslatef(position_.x, position_.y, position_.z);
        glRotatef(yaw_, 0.0f, 1.0f, 0.0f);
        glScalef(scale_, scale_, scale_);
        bodyList_.draw(drawBody);
    }
    const ScopedMatrix gimbal;
    glMultMatrixf(glm::value_ptr(lensFrame()));
    {
        const ScopedMatrix lens;
        glScalef(scale_, scale_, scale_);
        lensList_.draw(drawLens);
    }
    if (night <= 0 || showingNormals()) return;
    constexpr int sides = 8;
    constexpr float length = 6.0f;
    constexpr float radius = 1.8f;
    const float tip = .353f*scale_;
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_LIGHTING_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glShadeModel(GL_SMOOTH);
    glBegin(GL_TRIANGLES);
    for (int i = 0; i < sides; ++i) {
        glColor4f(.65f,.76f,1.f,.06f*night);
        glVertex3f(0,0,tip);
        glColor4f(.65f,.76f,1.f,0);
        for (int j : {i,i+1}) {
            const auto rim = ovalPoint(glm::vec2{radius},j*glm::two_pi<float>()/sides);
            glVertex3f(rim.x,rim.y,tip+length);
        }
    }
    glEnd();
    glPopAttrib();
}

void Spidercam::drawCurve() const {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LINE_BIT | GL_POINT_BIT);
    glDisable(GL_LIGHTING);
    glLineWidth(2.0f);
    glColor3f(0.20f, 0.96f, 1.0f);
    constexpr int steps = 24;
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < BezierPath::segmentCount; ++i) {
        for (int n = 0; n < steps; ++n) {
            vertex(path_.position(i, static_cast<float>(n) / steps));
        }
    }
    glEnd();

    glLineWidth(1.0f);
    glColor3f(1.0f, 0.66f, 0.20f);
    for (int i = 0; i < BezierPath::segmentCount; ++i) {
        glBegin(GL_LINE_STRIP);
        for (const auto& point : path_.controls(i)) vertex(point);
        glEnd();
    }
    glPointSize(5.0f);
    glBegin(GL_POINTS);
    for (int i = 0; i < BezierPath::segmentCount; ++i) {
        for (const auto& point : path_.controls(i)) vertex(point);
    }
    glEnd();

    glLineWidth(2.0f);
    glColor3f(1.0f, 0.20f, 0.65f);
    constexpr std::array<glm::vec3, 3> markerAxes{{{0.48f, 0.0f, 0.0f},
                                                  {0.0f, 0.48f, 0.0f},
                                                  {0.0f, 0.0f, 0.48f}}};
    glBegin(GL_LINES);
    for (const auto& axis : markerAxes) {
        vertex(midpointMarker_ - axis * scale_);
        vertex(midpointMarker_ + axis * scale_);
    }
    glEnd();
    {
        const ScopedMatrix marker;
        glTranslatef(midpointMarker_.x, midpointMarker_.y, midpointMarker_.z);
        citylab::shapes::sphere(0.23f * scale_, 8, 4);
    }
    glPopAttrib();
}

}  // namespace team12
