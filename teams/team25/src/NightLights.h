#pragma once

#include <array>

#include <citylab/CityLab.h>

namespace team25::night {

// Brightness at distance d is 1 / (1 + linear * d + quadratic * d * d).
struct Lamp {
    glm::vec3 ambient, diffuse, specular;
    float linear, quadratic;
};

// Two light colors: warm where visitors walk, cool where people work.
constexpr glm::vec3 kWarm{1.00f, 0.76f, 0.45f}, kCool{0.58f, 0.80f, 1.00f};
constexpr glm::vec3 kWarmAmbient{0.16f, 0.12f, 0.07f}, kCoolAmbient{0.08f, 0.11f, 0.14f};
constexpr glm::vec3 kWarmDiffuse{2.40f, 1.82f, 1.08f}, kCoolDiffuse{1.39f, 1.92f, 2.40f};

// Half brightness at 5.0, 4.0, 3.33, 3.33, 3.9 and 2.5 m.
constexpr Lamp kCanopy{kWarmAmbient, kWarmDiffuse, kWarm, 0.05f, 0.03f};
constexpr Lamp kGate{kWarmAmbient, kWarmDiffuse, kWarm, 0.09f, 0.04f};
constexpr Lamp kWarmDoor{kWarmAmbient, kWarmDiffuse, kWarm, 0.10f, 0.06f};  // control building, greenhouse
constexpr Lamp kCoolDoor{kCoolAmbient, kCoolDiffuse, kCool, 0.10f, 0.06f};  // workshop
constexpr Lamp kCart{kCoolAmbient, {2.78f, 3.84f, 4.80f}, kCool, 0.10f, 0.04f};  // twice as bright: a headlight
constexpr Lamp kWork{kCoolAmbient, kCoolDiffuse, kCool, 0.15f, 0.10f};  // battery circuit, B lever

// A cutoff of 180 degrees means an ordinary point light. Inside a smaller cone the
// light is multiplied by cos(angle from the direction) ^ exponent.
struct Spot {
    glm::vec3 direction{0.0f, 0.0f, 1.0f};
    float cutoff = 180.0f, exponent = 0.0f;
};

struct Fixture {
    Lamp lamp;
    glm::vec3 position;
    bool on;
    Spot spot{};
};

// Call before drawing the surfaces that the lamp should light. OpenGL puts the
// position and the direction through the modelview matrix that is current here.
inline void shine(GLenum slot, const Fixture& fixture, bool withAmbient) {
    const Lamp& lamp = fixture.lamp;
    const glm::vec4 place(fixture.position, 1.0f);  // w = 1: a point light
    const glm::vec4 ambient(withAmbient ? lamp.ambient : glm::vec3(0.0f), 1.0f);
    const glm::vec4 diffuse(lamp.diffuse, 1.0f), specular(lamp.specular, 1.0f);
    glLightfv(slot, GL_POSITION, glm::value_ptr(place));
    glLightfv(slot, GL_AMBIENT, glm::value_ptr(ambient));
    glLightfv(slot, GL_DIFFUSE, glm::value_ptr(diffuse));
    glLightfv(slot, GL_SPECULAR, glm::value_ptr(specular));
    glLightf(slot, GL_CONSTANT_ATTENUATION, 1.0f);
    glLightf(slot, GL_LINEAR_ATTENUATION, lamp.linear);
    glLightf(slot, GL_QUADRATIC_ATTENUATION, lamp.quadratic);
    glLightfv(slot, GL_SPOT_DIRECTION, glm::value_ptr(fixture.spot.direction));
    glLightf(slot, GL_SPOT_CUTOFF, fixture.spot.cutoff);
    glLightf(slot, GL_SPOT_EXPONENT, fixture.spot.exponent);
    glEnable(slot);
}

// A zone may use four lights, but the plant has more lamps. A lamp reaches only a
// few metres, so each area is drawn with the four lamps that matter there.
inline void lightArea(const std::array<Fixture, 4>& fixtures, bool withAmbient) {
    for (int i = 0; i < 4; ++i) {
        const GLenum slot = GL_LIGHT1 + i;
        if (fixtures[i].on) shine(slot, fixtures[i], withAmbient);
        else glDisable(slot);
    }
}

// A lamp lens: it glows at night and is an ordinary box by day.
inline void lens(glm::vec3 color, glm::vec3 center, glm::vec3 size, bool on) {
    const glm::vec4 glow(on ? color : glm::vec3(0.0f), 1.0f);
    const glm::vec4 dark(0.0f, 0.0f, 0.0f, 1.0f);
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, glm::value_ptr(glow));
    glColor3fv(glm::value_ptr(color * 0.6f));
    glPushMatrix();
    glTranslatef(center.x, center.y, center.z);
    citylab::shapes::box(size.x, size.y, size.z);
    glPopMatrix();
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, glm::value_ptr(dark));
}

}  // namespace team25::night
