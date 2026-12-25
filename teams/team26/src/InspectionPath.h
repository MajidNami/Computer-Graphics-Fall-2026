#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <vector>
#include <citylab/CityLab.h>

#include "Motion.h"

namespace team26 {

struct InspectionCurve {
    glm::vec3 a, b, c, d;

    glm::vec3 point(float t) const {
        const float u = 1 - t;
        return u*u*u*a + 3*u*u*t*b + 3*u*t*t*c + t*t*t*d;
    }

    glm::vec3 tangent(float t) const {
        const float u = 1 - t;
        return 3.0f * (u*u*(b-a) + 2*u*t*(c-b) + t*t*(d-c));
    }
};

struct CameraKeyframe {
    double seconds;
    float pitchDegrees;
};

struct InspectionPath {
    static constexpr int count = 6;
    static constexpr int samples = 64;
    static constexpr float speed = 5.0f;
    std::array<InspectionCurve, count> curves{};
    std::array<float, count * samples + 1> lengths{};
    float distance = 0;
    float heading = 90;
    std::vector<CameraKeyframe> cameraKeys;
    float cameraPitch = 0;
    glm::vec3 position{};
    bool showCurve = false;
};

inline void loadCameraKeyframes(InspectionPath& path, const citylab::Context& ctx) {
    std::ifstream file(ctx.assetPath("assets/camera_keyframes.txt"));
    auto& keys = path.cameraKeys;
    keys.clear();
    while (file >> std::ws && !file.eof()) {
        CameraKeyframe key{};
        if (!(file >> key.seconds >> key.pitchDegrees) ||
            !std::isfinite(key.seconds) || !std::isfinite(key.pitchDegrees) ||
            (keys.empty() ? key.seconds != 0 : key.seconds <= keys.back().seconds)) {
            keys.clear();
            break;
        }
        keys.push_back(key);
    }
    if (file.bad() || keys.size() < 4) {
        ctx.log("Check camera_keyframes.txt: expected at least four time/angle pairs starting at zero in increasing time order.");
        keys.clear();
    }
    path.cameraPitch = keys.empty() ? 0 : keys.front().pitchDegrees;
}

inline float inspectionCameraPitch(const std::vector<CameraKeyframe>& keys, double time) {
    if (keys.empty()) return 0;
    // Mirror the scan at each end so the lens returns without a jump.
    const double duration = keys.back().seconds;
    double t = std::fmod(time, 2 * duration);
    if (t > duration) t = 2 * duration - t;
    for (std::size_t i = 1; i < keys.size(); ++i) {
        const auto& from = keys[i-1];
        const auto& to = keys[i];
        if (t <= to.seconds) {
            const float u = static_cast<float>((t - from.seconds) / (to.seconds - from.seconds));
            return from.pitchDegrees + (to.pitchDegrees - from.pitchDegrees) * easeInOut(u);
        }
    }
    return keys.back().pitchDegrees;
}

inline void resetInspectionPath(InspectionPath& path) {
    path.distance = 0;
    path.position = path.curves.front().a;
    path.heading = 90;  // First tangent points east.
    path.cameraPitch = inspectionCameraPitch(path.cameraKeys, 0);
    path.showCurve = false;
}

inline void initInspectionPath(InspectionPath& path, float halfWidth, float halfDepth, float gateWidth) {
    constexpr float altitude = 11;
    const float x = halfWidth * 0.375f;
    const float front = -gateWidth * 0.5f;
    const float step = halfDepth * 0.12f;
    constexpr int n = InspectionPath::count;
    const std::array<glm::vec3, n> stops{{
        {0, altitude, front}, {x, altitude, front-step}, {x, altitude, front-3*step},
        {0, altitude, front-4*step}, {-x, altitude, front-3*step}, {-x, altitude, front-step}
    }};
    // Uniform Catmull-Rom tangents divided by three give cubic Bezier handles.
    for (int i = 0; i < n; ++i) {
        const auto& a = stops[i];
        const auto& d = stops[(i+1)%n];
        path.curves[i] = {a, a + (d-stops[(i+n-1)%n])/6.0f,
                          d - (stops[(i+2)%n]-a)/6.0f, d};
    }

    int index = 0;
    path.lengths[0] = 0.0f;
    glm::vec3 previous = stops.front();
    for (const auto& curve : path.curves) {
        for (int j = 1; j <= path.samples; ++j) {
            const auto next = curve.point(float(j)/path.samples);
            path.lengths[index+1] = path.lengths[index] + glm::length(next-previous);
            ++index;
            previous = next;
        }
    }
    resetInspectionPath(path);
}

inline void updateInspectionPath(InspectionPath& path, const citylab::Frame& frame) {
    const auto& lengths = path.lengths;
    path.distance = std::fmod(path.distance + frame.dt * path.speed, lengths.back());
    const auto upper = std::upper_bound(lengths.begin(), lengths.end(), path.distance);
    int i = static_cast<int>(upper - lengths.begin()) - 1;
    i = std::clamp(i, 0, static_cast<int>(lengths.size()) - 2);
    const float span = lengths[i + 1] - lengths[i];
    const float fraction = span > 1.0e-5f ? (path.distance - lengths[i]) / span : 0.0f;
    const auto& curve = path.curves[i / path.samples];
    const float t = (i % path.samples + fraction) / path.samples;
    path.position = curve.point(t);
    const auto direction = curve.tangent(t);
    path.heading = glm::degrees(std::atan2(direction.x, direction.z));
    path.cameraPitch = inspectionCameraPitch(path.cameraKeys, frame.time);
}

inline void onInspectionKey(InspectionPath& path, int key) {
    if (key == 'p' || key == 'P') path.showCurve = !path.showCurve;
}

inline void drawInspectionGuides(const InspectionPath& path) {
    glDisable(GL_LIGHTING);
    glLineWidth(2);
    glColor3f(1, 0.48f, 0.04f);
    glBegin(GL_LINE_STRIP);
    for (const auto& curve : path.curves) {
        glVertex3fv(glm::value_ptr(curve.a));
        glVertex3fv(glm::value_ptr(curve.b));
        glVertex3fv(glm::value_ptr(curve.c));
    }
    glVertex3fv(glm::value_ptr(path.curves.front().a));
    glEnd();
    glColor3f(0, 1, 1);
    glLineWidth(3);
    glBegin(GL_LINE_LOOP);
    for (const auto& curve : path.curves) {
        for (int j = 0; j < path.samples; ++j)
            glVertex3fv(glm::value_ptr(curve.point(float(j)/path.samples)));
    }
    glEnd();
    glPointSize(9);
    glBegin(GL_POINTS);
    for (const auto& curve : path.curves) {
        glColor3f(1, 1, 1);
        glVertex3fv(glm::value_ptr(curve.a));
        glColor3f(1, 0.48f, 0.04f);
        glVertex3fv(glm::value_ptr(curve.b));
        glVertex3fv(glm::value_ptr(curve.c));
    }
    glEnd();
    glEnable(GL_LIGHTING);
    const auto marker = path.curves.front().point(0.5f);
    glPushMatrix();
    glTranslatef(marker.x, marker.y, marker.z);
    glColor3f(1, 0.12f, 0.36f);
    citylab::shapes::sphere(0.47f, 12, 8);
    glPopMatrix();
}

inline void drawInspectionPath(const InspectionPath& path) {
    glPushAttrib(GL_CURRENT_BIT | GL_ENABLE_BIT | GL_LINE_BIT | GL_POINT_BIT);
    if (path.showCurve) drawInspectionGuides(path);
    glPushMatrix();
    glTranslatef(path.position.x, path.position.y, path.position.z);
    glRotatef(path.heading, 0, 1, 0);
    glColor3f(1, 0.48f, 0.04f);
    citylab::shapes::box(0.68f, 0.4f, 1.28f);
    for (float side : {-1.0f, 1.0f}) {
        glPushMatrix();
        glRotatef(side*52, 0, 1, 0);
        glColor3f(0.08f, 0.16f, 0.21f);
        citylab::shapes::box(0.14f, 0.14f, 2.4f);
        for (float end : {-1.0f, 1.0f}) {
            glPushMatrix();
            glTranslatef(0, 0.12f, end*1.14f);
            citylab::shapes::torus(0.39f, 0.045f, 12, 4);
            citylab::shapes::box(0.73f, 0.05f, 0.09f);
            glPopMatrix();
        }
        glPopMatrix();
    }
    // The local +x axis faces into the loop. Tilt only the camera about local z.
    glPushMatrix();
    glTranslatef(0, -0.4f, 0);
    citylab::shapes::box(0.1f, 0.4f, 0.1f);
    glTranslatef(0, -0.2f, 0);
    glRotatef(path.cameraPitch, 0, 0, 1);
    glColor3f(0.95f, 0.92f, 0.82f);
    citylab::shapes::box(0.36f, 0.29f, 0.34f);
    glRotatef(-90, 0, 0, 1);
    glTranslatef(0, 0.18f, 0);
    glColor3f(0.05f, 0.1f, 0.13f);
    citylab::shapes::cylinder(0.13f, 0.16f, 12);
    glTranslatef(0, 0.16f, 0);
    glColor3f(0.05f, 0.78f, 0.86f);
    citylab::shapes::cylinder(0.095f, 0.015f, 12);
    glPopMatrix();
    glTranslatef(0, -0.12f, 0.66f);
    glColor3f(0.04f, 0.28f, 0.35f);
    citylab::shapes::sphere(0.19f, 8, 5);
    glPopMatrix();
    glPopAttrib();
}

}  // namespace team26
