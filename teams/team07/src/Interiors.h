#pragma once

#include "Geometry.h"
#include "ScrantonOffice.h"

namespace team07 {

struct Finishes {
    GLuint directory{}, signs{}, moon{}, district{}, wallpaper{}, panels{}, lights{}, concrete{};
    GLuint carpet{}, wood{}, ceiling{}, marble{}, code{};
    GLuint south{}, stone{}, vistas{};
    void init(citylab::Context& ctx);
};

inline constexpr float kTowerHalfWidth = 8.f;
inline constexpr float kLevelRise = 3.34f;

struct Interactions {
    enum Target { None, Copier, Jelly, Blinds, Bell, Bench, Switch, Bonfire, Red, Blue, Telescope };
    Target nearby{};
    bool raised{}, latched{}, kindled{}, zoomed{};
    int pill{};
    float copy{}, wobble{}, blind{}, ring{}, soul{}, lift{}, heat{}, zoom{};

    void update(glm::vec3 eye, float dt);
    void use();
    void prompt(const Finishes& f, glm::vec3 eye) const;
};

inline constexpr float kPodium = 2.94f;
inline constexpr float kPlazaFront = 36.0f;
inline constexpr bool themed(int level) {
    return level >= 2 && level <= 6;
}

void drawLevel(const Finishes& f, int level, double time, const glm::vec3& eye, const Interactions& actions);
void addLevelColliders(citylab::Context& ctx, int level, const glm::vec3& origin);
void drawName(const Finishes& f, int row, glm::vec3 center, float width);
void drawSign(GLuint atlas, int index, glm::vec3 center, float width, float angle = 0.0f);
void drawPodium(const citylab::Context& ctx, const Finishes& f);
void addPodiumColliders(citylab::Context& ctx);

}  // namespace team07
