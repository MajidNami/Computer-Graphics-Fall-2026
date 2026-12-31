#include "Lighting.h"

#include "Geometry.h"
#include "Pitch.h"

namespace team12 {
namespace {

void setLight(GLenum light, glm::vec3 position, glm::vec3 color, float distance,
              glm::vec3 direction, float cutoff, float exponent) {
    const auto aim = glm::normalize(direction);
    const glm::vec4 location{position, 1.0f};
    const glm::vec4 ambient{color * 0.075f, 1.0f};
    const glm::vec4 diffuse{color, 1.0f};
    const glm::vec4 specular{color * 0.8f, 1.0f};
    glLightfv(light, GL_POSITION, &location.x);
    glLightfv(light, GL_SPOT_DIRECTION, &aim.x);
    glLightfv(light, GL_AMBIENT, &ambient.x);
    glLightfv(light, GL_DIFFUSE, &diffuse.x);
    glLightfv(light, GL_SPECULAR, &specular.x);
    glLightf(light, GL_CONSTANT_ATTENUATION, 1.0f);
    glLightf(light, GL_LINEAR_ATTENUATION, 0.0f);
    glLightf(light, GL_QUADRATIC_ATTENUATION, 1.0f / (distance * distance));
    glLightf(light, GL_SPOT_CUTOFF, cutoff);
    glLightf(light, GL_SPOT_EXPONENT, exponent);
    glEnable(light);
}

}  // namespace

void applyBoothLight(float night) {
    // The caller scopes the entrance light to the cabin interior.
    if (night > 0.f)
        setLight(GL_LIGHT2, {0,2.28f,.32f}, glm::vec3{1.55f,1.12f,.76f} * night,
                 1.85f, {0,-1,0}, 180.f, 0.f);
}

float stadiumNightStrength(float daylight) {
    return 1.0f - glm::smoothstep(0.04f, 0.26f, daylight);
}

glm::vec3 pitchFloodlightPosition(const StadiumLayout& layout) {
    return {0.0f, layout.roofHeight - 3.0f, layout.innerSize.y * 0.45f};
}

glm::vec3 entranceLampPosition(const StadiumLayout& layout) {
    return {layout.monument.center.x - 6.0f, 6.2f, layout.monument.center.y + 3.2f};
}

void applyStadiumLights(const StadiumLayout& layout, float night, const glm::mat4& lensFrame,
                        float celebration, float pulse, int spotlightStudy) {
    if (night <= 0.0f) {
        for (auto light : {GL_LIGHT1, GL_LIGHT2, GL_LIGHT3, GL_LIGHT4}) glDisable(light);
        return;
    }

    const auto entranceLamp = entranceLampPosition(layout);
    setLight(GL_LIGHT2, entranceLamp, glm::vec3{1.55f, 1.10f, 0.69f} * night,
             16.0f, {0, -1, 0}, 180.0f, 0.0f);
    const auto& shop = layout.fanShop;
    setLight(GL_LIGHT4, {shop.center.x, 3.85f, shop.center.y + shop.size.y * 0.5f + 2.0f},
             glm::vec3{1.12f, 0.72f, 0.37f} * night, 7.0f, {0, -1, 0}, 180.0f, 0.0f);

    const ScopedMatrix stadiumFrame;
    glTranslatef(layout.stadiumCenter.x, layout.stadiumCenter.y, layout.stadiumCenter.z);
    glRotatef(layout.stadiumYawDegrees, 0, 1, 0);
    const auto floodlight = pitchFloodlightPosition(layout);
    const auto field = pitchPointInStadium(layout, {0, 0, 0});
    const auto aim = field - floodlight + (spotlightStudy == 1 ? glm::vec3{16, 0, 0} : glm::vec3{0});
    const auto goalTint = glm::mix(glm::vec3{0.25f, 0.025f, 0.045f}, glm::vec3{0.22f}, pulse);
    setLight(GL_LIGHT1, floodlight, (glm::vec3{0.92f, 1.07f, 1.30f} + celebration * goalTint) * night,
             30.0f, aim, spotlightStudy == 2 ? 26.0f : 72.0f, spotlightStudy == 3 ? 22.0f : 1.4f);

    const glm::vec3 lensForward{lensFrame[2]};
    const auto direction = glm::normalize(glm::vec3{lensForward.x, std::min(-0.2f, lensForward.y), lensForward.z});
    setLight(GL_LIGHT3, glm::vec3{lensFrame[3]} + direction * 0.5f,
             glm::vec3{0.72f, 0.75f, 0.82f} * night, 15.0f, direction, 32.0f, 5.0f);
}

}  // namespace team12
