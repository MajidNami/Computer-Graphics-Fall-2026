#pragma once

// A bird nested on the landmark nacelle. It flies at the rotor, is knocked
// back by the blades, and returns to the nest. It never stays in the disk.

#include <algorithm>
#include <cmath>

#include <citylab/CityLab.h>

#include "Furniture.h"
#include "Turbine.h"

namespace team26 {

inline constexpr float kBirdSpeed = 3.6f;

struct Bird {
    glm::vec3 position{0.0f};
    float heading = 180.0f;
    float flap = 0.0f;
    float tumble = 0.0f;
    float timer = 0.0f;
    int phase = 1;   // 1 approach, 2 knocked back, 3 wobble, 4 fly home, 5 asleep
    bool night = false;

    void reset(const TurbineData& turbine) {
        phase = 1;
        timer = 0.0f;
        tumble = 0.0f;
        night = false;
        position = rotorHub(turbine) + rotorNormal(turbine) * 6.0f + glm::vec3(0.0f, 1.2f, 0.0f);
        heading = 180.0f;
    }

    void advance(float dt, const TurbineData& turbine, float daylight) {
        const bool dark = daylight < 0.35f;
        const glm::vec3 nest = nestPoint(turbine);
        const glm::vec3 hub = rotorHub(turbine);
        const glm::vec3 normal = rotorNormal(turbine);
        const glm::vec3 gap = hub + glm::vec3(0.0f, 1.7f, 0.0f);
        flap += dt * (phase == 5 ? 2.0f : 14.0f);
        timer += dt;

        if (dark && phase < 4) {
            phase = 4;
            timer = 0.0f;
        }
        if (!dark && phase >= 4) {
            phase = 1;
            timer = 0.0f;
            night = false;
        }

        if (phase == 1) {
            flyToward(gap, kBirdSpeed, dt);
            const float side = glm::dot(position - hub, normal);
            const float radial = glm::length(glm::vec2(position.x - hub.x, position.z - hub.z));
            if (side < 0.7f && radial < 5.5f) {
                phase = 2;
                timer = 0.0f;
                position += normal * 0.6f;
            }
            return;
        }
        if (phase == 2) {
            position += normal * 3.4f * dt;
            position.y += 0.4f * dt;
            tumble += 220.0f * dt;
            if (timer > 0.85f) {
                phase = 3;
                timer = 0.0f;
            }
            return;
        }
        if (phase == 3) {
            const float wobble = std::sin(timer * 7.0f) * 0.8f;
            position.x += wobble * dt;
            heading += 90.0f * dt;
            if (timer > 0.9f) {
                phase = 1;
                timer = 0.0f;
                tumble = 0.0f;
            }
            return;
        }
        if (phase == 4) {
            flyToward(nest + glm::vec3(0.0f, 0.15f, 0.0f), kBirdSpeed * 0.8f, dt);
            if (glm::length(position - nest) < 0.4f) {
                phase = 5;
                timer = 0.0f;
                night = true;
                tumble = 0.0f;
            }
            return;
        }
        position = nest + glm::vec3(0.0f, 0.08f, 0.0f);
        heading = glm::degrees(std::atan2(normal.x, normal.z));
        night = true;
    }

    void flyToward(const glm::vec3& target, float speed, float dt) {
        glm::vec3 step = target - position;
        const float distance = glm::length(step);
        if (distance < 0.001f) return;
        step /= distance;
        heading = glm::degrees(std::atan2(step.x, step.z));
        const float move = std::min(speed * dt, distance);
        position += step * move;
    }

    static glm::vec3 rotorNormal(const TurbineData& turbine) {
        const float aim = glm::radians(turbine.yaw + turbine.nacelleYaw);
        return {std::sin(aim), 0.0f, std::cos(aim)};
    }

    static glm::vec3 rotorHub(const TurbineData& turbine) {
        const glm::vec3 n = rotorNormal(turbine);
        return turbine.position + n * turbine_detail::kRotorZ + glm::vec3(0.0f, turbine.towerHeight, 0.0f);
    }

    static glm::vec3 nestPoint(const TurbineData& turbine) {
        const float aim = glm::radians(turbine.yaw + turbine.nacelleYaw);
        const float c = std::cos(aim);
        const float s = std::sin(aim);
        const glm::vec3 local(0.55f, turbine.towerHeight + 0.78f, -1.15f);
        return turbine.position + glm::vec3(c * local.x + s * local.z, local.y, -s * local.x + c * local.z);
    }
};

inline void drawNest(const glm::vec3& nest, float yawDegrees) {
    glPushMatrix();
    glTranslatef(nest.x, nest.y, nest.z);
    glRotatef(yawDegrees, 0.0f, 1.0f, 0.0f);
    glColor3f(0.45f, 0.32f, 0.16f);
    citylab::shapes::cone(0.28f, 0.12f, 8);
    glTranslatef(0.12f, 0.02f, 0.05f);
    citylab::shapes::cone(0.16f, 0.08f, 6);
    glTranslatef(-0.22f, 0.0f, 0.08f);
    citylab::shapes::cone(0.14f, 0.07f, 6);
    glPopMatrix();
}

inline void drawBird(const Bird& bird) {
    const float wing = bird.phase == 0 ? 8.0f : 32.0f * std::sin(bird.flap);
    glPushMatrix();
    glTranslatef(bird.position.x, bird.position.y, bird.position.z);
    glRotatef(bird.heading, 0.0f, 1.0f, 0.0f);
    if (bird.phase == 2) glRotatef(bird.tumble, 1.0f, 0.2f, 0.0f);
    furnitureBox({0.0f, 0.0f, 0.0f}, {0.22f, 0.14f, 0.36f}, {0.35f, 0.42f, 0.55f});
    furnitureBox({0.0f, 0.06f, 0.22f}, {0.12f, 0.10f, 0.14f}, {0.35f, 0.42f, 0.55f});
    furnitureBox({0.0f, 0.05f, 0.32f}, {0.04f, 0.035f, 0.10f}, {0.86f, 0.62f, 0.18f});
    glPushMatrix();
    glRotatef(wing, 0.0f, 0.0f, 1.0f);
    furnitureBox({0.22f, 0.0f, 0.0f}, {0.32f, 0.025f, 0.16f}, {0.72f, 0.76f, 0.80f});
    glPopMatrix();
    glPushMatrix();
    glRotatef(-wing, 0.0f, 0.0f, 1.0f);
    furnitureBox({-0.22f, 0.0f, 0.0f}, {0.32f, 0.025f, 0.16f}, {0.72f, 0.76f, 0.80f});
    glPopMatrix();
    glPopMatrix();
}

inline void drawSleepMark(const glm::vec3& nest, double time) {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    for (int i = 0; i < 3; ++i) {
        const float age = std::fmod(static_cast<float>(time) * 0.35f + i * 0.33f, 1.0f);
        const float y = 0.35f + age * 0.9f;
        const float alpha = 1.0f - age;
        glPushMatrix();
        glTranslatef(nest.x + 0.15f, nest.y + y, nest.z);
        glRotatef(age * 40.0f, 0.0f, 0.0f, 1.0f);
        glColor4f(0.95f, 0.95f, 0.9f, alpha);
        glBegin(GL_QUADS);
        glVertex3f(-0.06f, 0.08f, 0.0f); glVertex3f(0.06f, 0.08f, 0.0f);
        glVertex3f(0.05f, 0.05f, 0.0f); glVertex3f(-0.07f, 0.05f, 0.0f);
        glVertex3f(-0.05f, 0.05f, 0.0f); glVertex3f(0.05f, 0.0f, 0.0f);
        glVertex3f(0.04f, -0.03f, 0.0f); glVertex3f(-0.06f, 0.02f, 0.0f);
        glVertex3f(-0.06f, -0.06f, 0.0f); glVertex3f(0.07f, -0.06f, 0.0f);
        glVertex3f(0.07f, -0.09f, 0.0f); glVertex3f(-0.06f, -0.09f, 0.0f);
        glEnd();
        glPopMatrix();
    }
    glDisable(GL_BLEND);
    glColor3f(1.0f, 1.0f, 1.0f);
}

inline void drawBirdAndNest(const Bird& bird, const TurbineData& turbine, double time) {
    const glm::vec3 nest = Bird::nestPoint(turbine);
    drawNest(nest, turbine.yaw + turbine.nacelleYaw);
    drawBird(bird);
    if (bird.phase == 5) drawSleepMark(nest, time);
}

}  // namespace team26
