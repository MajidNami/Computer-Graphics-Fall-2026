#include "Animation.h"

#include <cassert>
#include <iostream>
#include <limits>

using namespace team28;

int main() {
    InspectionTrack track;
    track.build();
    assert(track.length() > 30.0f);
    for (int i = 0; i < InspectionTrack::Count; ++i) {
        const auto& a = track.segments[i];
        const auto& b = track.segments[(i + 1) % InspectionTrack::Count];
        assert(glm::length(a.p3 - b.p0) < 1e-5f);
        assert(glm::length(a.tangent(1) - b.tangent(0)) < 1e-5f);
    }
    assert(glm::length(track.pointAt(0.5f) - glm::vec3(26.9375f, 0.15f, 25.375f)) < 1e-4f);

    float minSpeed = 100.0f, maxSpeed = 0.0f;
    float minParamSpeed = 100.0f, maxParamSpeed = 0.0f;
    float platformClearance = std::numeric_limits<float>::max();
    const auto crossing = track.segments[0].p3;
    const auto crossingTangent = glm::normalize(track.segments[0].tangent(1));
    const glm::vec3 post = crossing + 2.0f * glm::vec3{-crossingTangent.z, 0, crossingTangent.x};
    for (int i = 0; i < 2000; ++i) {
        const float distance = track.length() * i / 2000;
        const auto p = track.pointAt(track.parameterAt(distance));
        const auto q = track.pointAt(track.parameterAt(distance + 0.05f));
        const float speed = glm::length(q - p) / 0.01f;
        minSpeed = std::min(minSpeed, speed);
        maxSpeed = std::max(maxSpeed, speed);
        const float t = static_cast<float>(InspectionTrack::Count) * i / 2000;
        const auto tangent = track.tangentAt(t);
        assert(glm::length(tangent) > 0);
        const float paramSpeed = glm::length(tangent) * InspectionTrack::Count * TrackSpeed / track.length();
        minParamSpeed = std::min(minParamSpeed, paramSpeed);
        maxParamSpeed = std::max(maxParamSpeed, paramSpeed);
        assert(p.x > 17 && p.x < 38 && p.z > 24 && p.z < 46);
        for (auto c : {glm::vec3(25, 0, 32), glm::vec3(30, 0, 38)})
            assert(glm::length(p - c) > 3.2f);
        // Sweep a conservative oriented vehicle footprint, including its wheels.
        const auto forward = glm::normalize(track.tangentAt(track.parameterAt(distance)));
        const glm::vec3 across{-forward.z, 0, forward.x};
        for (float x : {-1.56f, 1.56f}) {
            for (float z : {-0.75f, 0.75f}) {
                const auto corner = p + x*forward + z*across;
                assert(std::abs(corner.x) < 40 && std::abs(corner.z) < 50);
                assert(corner.x > 17.5f); // entire convex footprint clears the platform's east edge
                const float dx = std::max({7.0f-corner.x, corner.x-17.0f, 0.0f});
                const float dz = std::max({29.5f-corner.z, corner.z-38.5f, 0.0f});
                platformClearance = std::min(platformClearance, std::hypot(dx,dz));
            }
        }
        // The circular bound on the post must not touch the car rectangle.
        const auto delta = post-p;
        const float dx = std::max(std::abs(glm::dot(delta,forward))-1.56f,0.0f);
        const float dz = std::max(std::abs(glm::dot(delta,across))-0.75f,0.0f);
        assert(std::hypot(dx,dz) > 0.32f);
    }
    assert(minSpeed > 4.95f && maxSpeed < 5.05f);
    assert(platformClearance > 0.5f);
    for (float offset : {-3.0f, 0.0f, 2.0f})
        assert(barrierAngle(track, track.barrierDistance() + offset) > 89.9f);
    std::cout << "Track: " << track.length() << " m; arc-length speed " << minSpeed << ".." << maxSpeed
              << " m/s; equal parameter speed " << minParamSpeed << ".." << maxParamSpeed << " m/s\n";
    std::cout << "Minimum sampled car-corner clearance from display platform: " << platformClearance << " m\n";

    DoorMotion door;
    door.toggle();
    door.update(0.8f);
    const auto angle = door.angle;
    door.toggle();
    assert(door.angle == angle);
    door.update(DoorSeconds);
    assert(door.angle == DoorClosed);
    door.toggle();
    door.update(DoorSeconds);
    assert(door.angle == DoorOpen);
    door = DoorMotion{};
    assert(door.angle == DoorClosed);
    assert(shutterOpening(0) == 0 && shutterOpening(2.5f) == 1 && shutterOpening(10) == 0);

    // At every door angle, the inner edge stays outside the tapered body.
    // The body's half-width at height y is 1 - 0.25*y.
    for (int i = 0; i <= 670; ++i) {
        const float angleRad = (DoorClosed + (DoorOpen-DoorClosed)*i/670) * Pi/180;
        for (float x : {-2*DoorHalfLength, 0.0f}) {
            for (float z : {-DoorHalfThickness, DoorHalfThickness}) {
                const float outerZ = DoorHingeZ - x*std::sin(angleRad) + z*std::cos(angleRad);
                assert(outerZ > 1.0f-0.25f*(DoorHingeY-DoorHalfHeight));
            }
        }
    }

    ArmCycle arm;
    assert(arm.load("teams/team28/assets/arm-keyframes.txt"));
    assert(arm.shoulderAt(2) == -55);
    assert(arm.shoulderAt(8) == arm.shoulderAt(0));
    // Sample all poses: bound the entire links and the gripper by their
    // endpoint envelope plus half-widths. The paint shop is to the left,
    // the visitor drive to the right, and the ground below.
    for (int i = 0; i <= 8000; ++i) {
        const float t = ArmPeriod*i/8000;
        const float alpha = arm.shoulderAt(t)*Pi/180;
        const float beta = (ElbowCenter+ElbowAmplitude*std::sin(2*Pi*t/ArmPeriod))*Pi/180;
        const glm::vec2 shoulder{-12.5f,1.9f};
        const glm::vec2 joint = shoulder + 2.5f*glm::vec2{-std::sin(alpha),std::cos(alpha)};
        const glm::vec2 tip = joint + 2.7f*glm::vec2{-std::sin(alpha+beta),std::cos(alpha+beta)};
        for (const auto& p : {shoulder,joint,tip}) {
            assert(p.x-0.6f > -14.0f && p.x+0.6f < -4.0f);
            assert(p.y-0.6f > 0.0f && p.y+0.6f < 40.0f);
        }
        assert(std::abs(liftHeight(t,0)-liftHeight(t+LiftPeriod,0)) < 1e-5f);
    }

    Spark example{{-10.5f, 1.65f, -3.0f}, {2, 4, 0}, 0, 0.5f};
    example.step(0.1f);
    example.step(0.1f);
    assert(glm::length(example.position - glm::vec3(-10.092f, 2.3519f, -2.9965f)) < 1e-5f);
    assert(glm::length(example.velocity - glm::vec3(2.16f, 2.038f, 0.07f)) < 1e-5f);

    WeldingSparks sparks;
    sparks.reset();
    const auto initial = sparks.particles;
    // More than ten minutes of variable animation steps without rendering.
    for (int i = 0; i < 18000; ++i) {
        sparks.update(i % 3 == 0 ? 0.1f : 1.0f / 60.0f);
        for (const auto& spark : sparks.particles) {
            assert(spark.age >= 0 && spark.age < spark.life);
            assert(spark.position.y > 1.0f && spark.position.y < 4.0f);
            assert(spark.position.x > -14 && spark.position.x < -7);
            assert(spark.position.z >= WeldOrigin.z - 1e-5f && spark.position.z < -1.0f);
        }
    }
    sparks.reset();
    for (int i = 0; i < WeldingSparks::Count; ++i) {
        assert(sparks.particles[i].position == initial[i].position);
        assert(sparks.particles[i].velocity == initial[i].velocity);
        assert(sparks.particles[i].age == initial[i].age);
        assert(sparks.particles[i].life == initial[i].life);
    }
    std::cout << "Motion, continuity, clearance, easing, keyframes and particle/reset tests passed.\n";
}
