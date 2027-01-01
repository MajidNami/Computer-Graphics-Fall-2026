#include "LibraryMechanisms.h"

#include "common/Colors.h"
#include "common/Drawing.h"
#include "scene/Layout.h"

#include <citylab/CityLab.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <string>

namespace team03 {
namespace {

constexpr float PlazaHeight = 0.025f;
constexpr float HatchOpenDegrees = 65.0f;
constexpr float HatchTravelSeconds = 1.4f;
constexpr float MaxBrakeSeconds = 0.18f;
constexpr float TrayStartDegrees = 42.0f;
constexpr float TrayTravelMeters = 0.43f;
constexpr float VentClosedDegrees = 8.0f;
constexpr float VentOpenDegrees = 38.0f;

constexpr Vec3 HatchPivot{0.0f, 1.16f, 0.50f};
constexpr Vec3 HatchSize{1.56f, 0.46f, 0.06f};
constexpr Vec3 VentPivot{0.0f, 0.0f, 0.074f};
constexpr Vec3 VentSize{1.14f, 0.58f, 0.055f};

constexpr Color Teal{0.13f, 0.38f, 0.38f};
constexpr Color Brass{0.82f, 0.63f, 0.31f};

float smoothstep(float u) {
    u = std::clamp(u, 0.0f, 1.0f);
    return u * u * (3.0f - 2.0f * u);
}

void box(const Vec3& center, const Vec3& size, const Color& color) {
    Transform transform;
    transform.position = center;
    transform.scale = size;
    drawing::drawBox(transform, color);
}

void translate(const Vec3& position) {
    glTranslatef(position.x, position.y, position.z);
}

void rotatePullUpPanel(const Vec3& pivot, float angleDegrees) {
    translate(pivot);                              // T(p): move the origin to the upper hinge.
    glRotatef(-angleDegrees, 1.0f, 0.0f, 0.0f);    // R: swing the lower edge outward.
    glTranslatef(-pivot.x, -pivot.y, -pivot.z);      // T(-p): restore the panel's local origin.
}

void enterVent(const Vec3& mount) {
    translate(mount);
    glRotatef(-90.0f, 0.0f, 1.0f, 0.0f);
}

}  // namespace

void ReturnHatchMotion::toggle() {
    opening_ = !opening_;
    startAngle_ = angle_;
    startSpeed_ = speed_;
    elapsed_ = 0.0f;

    // Brake at the current velocity before reversing. Limit travel to the old stop.
    brakeSeconds_ = 0.0f;
    if (std::abs(startSpeed_) > 0.0001f) {
        const float remaining = startSpeed_ > 0.0f ? HatchOpenDegrees - angle_ : angle_;
        brakeSeconds_ = std::min(MaxBrakeSeconds, 1.8f * remaining / std::abs(startSpeed_));
    }
}

void ReturnHatchMotion::advance(float seconds) {
    elapsed_ = std::min(elapsed_ + std::max(0.0f, seconds), brakeSeconds_ + HatchTravelSeconds);
    if (elapsed_ < brakeSeconds_) {
        const float u = elapsed_ / brakeSeconds_;
        angle_ = startAngle_ + startSpeed_ * elapsed_ * (1.0f - 0.5f * u);
        speed_ = startSpeed_ * (1.0f - u);
        return;
    }

    const float start = startAngle_ + 0.5f * startSpeed_ * brakeSeconds_;
    const float target = opening_ ? HatchOpenDegrees : 0.0f;
    const float u = std::clamp((elapsed_ - brakeSeconds_) / HatchTravelSeconds, 0.0f, 1.0f);
    angle_ = start + (target - start) * smoothstep(u);
    speed_ = (target - start) * (6.0f * u * (1.0f - u)) / HatchTravelSeconds;
}

void LibraryMechanisms::init(const SceneLayout& layout, citylab::Context& context) {
    kiosk_ = {-11.50f, PlazaHeight, layout.landmark.position.z + 2.0f};
    const auto& children = layout.childrenLibrary;
    vent_ = {children.position.x - children.dimensions.x * 0.5f - 0.19f, 4.2f, children.position.z + 5.0f};
    // The foundation extends under the opened tray and marks the reserved footprint.
    context.addCollider({kiosk_.x - 0.97f, kiosk_.y, kiosk_.z - 0.53f},
                        {kiosk_.x + 0.97f, kiosk_.y + 0.5f, kiosk_.z + 0.98f});
    context.addCollider({kiosk_.x - 0.91f, kiosk_.y + 0.50f, kiosk_.z - 0.48f},
                        {kiosk_.x + 0.91f, kiosk_.y + 1.33f, kiosk_.z + 0.47f});
    loadVentKeyframes(context);
    reset();
}

void LibraryMechanisms::loadVentKeyframes(const citylab::Context& context) {
    ventKeyframes_ = {{0.0, VentClosedDegrees}, {2.2, VentOpenDegrees}, {3.05, VentOpenDegrees},
                     {5.25, VentClosedDegrees}, {6.1, VentClosedDegrees}};

    std::ifstream input(context.assetPath("assets/vent-cycle.txt"));
    std::vector<VentKeyframe> imported;
    VentKeyframe key{};
    bool valid = true;
    while ((input >> std::ws) && !input.eof()) {
        if (!(input >> key.seconds >> key.angleDegrees) || !std::isfinite(key.seconds) || !std::isfinite(key.angleDegrees) ||
            key.seconds < 0.0 || key.seconds > 120.0 || key.angleDegrees < VentClosedDegrees ||
            key.angleDegrees > VentOpenDegrees || imported.size() >= 32) {
            valid = false;
            break;
        }
        if (!imported.empty()) {
            const auto& prior = imported.back();
            const double interval = key.seconds - prior.seconds;
            if (interval <= 0.0 || (key.angleDegrees != prior.angleDegrees && interval < 1.0)) {
                valid = false;
                break;
            }
        }
        imported.push_back(key);
    }

    if (valid && input.eof() && imported.size() >= 4 && imported.front().seconds == 0.0 &&
        imported.front().angleDegrees == imported.back().angleDegrees) {
        ventKeyframes_.swap(imported);
        context.log("Loaded " + std::to_string(ventKeyframes_.size()) + " ventilation keyframes");
    } else {
        context.log("Using the default ventilation cycle");
    }
}

void LibraryMechanisms::queueHatchToggle() {
    hatchToggleQueued_ = !hatchToggleQueued_;
}

void LibraryMechanisms::update(const citylab::Frame& frame) {
    hatch_.advance(frame.dt);
    if (hatchToggleQueued_) {
        hatch_.toggle();
        hatchToggleQueued_ = false;
    }
    trayOffset_ = TrayTravelMeters * smoothstep((hatch_.angleDegrees() - TrayStartDegrees) /
                                                (HatchOpenDegrees - TrayStartDegrees));

    const double cycleTime = std::fmod(frame.time, ventKeyframes_.back().seconds);
    const auto next = std::upper_bound(ventKeyframes_.begin() + 1, ventKeyframes_.end(), cycleTime,
                                       [](double seconds, const VentKeyframe& key) { return seconds < key.seconds; });
    const auto& start = *(next - 1);
    const float u = static_cast<float>((cycleTime - start.seconds) / (next->seconds - start.seconds));
    ventAngle_ = start.angleDegrees + (next->angleDegrees - start.angleDegrees) * smoothstep(u);
}

void LibraryMechanisms::reset() {
    hatch_ = ReturnHatchMotion{};
    hatchToggleQueued_ = false;
    trayOffset_ = 0.0f;
    ventAngle_ = ventKeyframes_.front().angleDegrees;
}

void LibraryMechanisms::drawStatic() const {
    glPushMatrix();
    translate(kiosk_);
    box({0.0f, 0.25f, 0.225f}, {1.94f, 0.50f, 1.51f}, colors::Concrete);
    box({0.0f, 0.58f, 0.0f}, {1.82f, 0.16f, 0.94f}, Teal);
    for (float side : {-1.0f, 1.0f}) {
        box({side * 0.85f, 0.94f, 0.0f}, {0.12f, 0.56f, 0.94f}, Teal);
    }
    box({0.0f, 0.94f, -0.43f}, {1.58f, 0.56f, 0.08f}, colors::DarkWood);
    box({0.0f, 1.275f, 0.0f}, {1.82f, 0.11f, 0.94f}, colors::LightWood);
    glPopMatrix();

    glPushMatrix();
    enterVent(vent_);
    box({0.0f, -0.32f, -0.09f}, {1.40f, 0.76f, 0.22f}, colors::Metal);
    for (float side : {-1.0f, 1.0f}) {
        box({side * 0.65f, -0.29f, 0.046f}, {0.10f, 0.69f, 0.08f}, Teal);
    }
    box({0.0f, 0.053f, 0.044f}, {1.40f, 0.075f, 0.09f}, Teal);
    glPopMatrix();
}

void LibraryMechanisms::drawDynamic() const {
    glPushMatrix();
    translate(kiosk_);
    glPushMatrix();
    rotatePullUpPanel(HatchPivot, hatch_.angleDegrees());
    box({0.0f, HatchPivot.y - HatchSize.y * 0.5f, HatchPivot.z}, HatchSize, Teal);
    box({0.0f, 0.80f, 0.549f}, {0.34f, 0.039f, 0.047f}, Brass);
    for (float side : {-1.0f, 1.0f}) {
        Transform page;
        page.position = {side * 0.138f, 0.991f, 0.534f};
        page.rotationAxis = {0.0f, 0.0f, 1.0f};
        page.rotationAngle = side * 12.0f;
        page.scale = {0.26f, 0.165f, 0.012f};
        drawing::drawBox(page, colors::Paper);
    }
    glPopMatrix();

    glTranslatef(0.0f, 0.0f, trayOffset_);
    box({0.0f, 0.71f, 0.11f}, {1.20f, 0.030f, 0.56f}, colors::LightWood);
    box({0.0f, 0.747f, 0.38f}, {1.20f, 0.043f, 0.04f}, Brass);
    glPopMatrix();

    glPushMatrix();
    enterVent(vent_);
    rotatePullUpPanel(VentPivot, ventAngle_);
    box({0.0f, -VentSize.y * 0.5f, VentPivot.z}, VentSize, Teal);
    for (int grille = 1; grille <= 4; ++grille) {
        box({0.0f, -0.115f * static_cast<float>(grille), 0.109f}, {0.88f, 0.034f, 0.021f}, colors::Metal);
    }
    glPopMatrix();
}

}  // namespace team03
