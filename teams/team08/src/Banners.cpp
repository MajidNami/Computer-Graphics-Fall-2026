#include "Banners.h"

#include <cmath>

#include <citylab/CityLab.h>

#include "Animation.h"
#include "Parts.h"

namespace team08 {

namespace {
// In the lamp frame (the post stands at the origin, its arm reaches over +z).
constexpr float kBracketY = 4.4f;      // height of the bracket that carries the banner
constexpr float kBracketReach = 1.0f;  // how far it reaches over the boulevard
constexpr float kBannerTop = 4.33f;    // the hinge line, just under the bracket
constexpr float kBannerHeight = 1.6f;
constexpr float kBannerWidth = 0.75f;
constexpr float kBannerCentreZ = 0.6f;

const float kBannerColours[][3] = {{0.85f, 0.20f, 0.25f}, {0.95f, 0.70f, 0.15f}, {0.20f, 0.55f, 0.80f}};
}  // namespace

float SwayingBanners::angleDegrees(float z, float side, float halfDepth) const {
    const float phi = kBannerPhasePerMetre * (halfDepth - z) + (side > 0.0f ? 0.6f : 0.0f);
    return kBannerAmplitudeDegrees * std::sin(2.0f * anim::kPi * time_ / kBannerPeriodSeconds + phi);
}

void SwayingBanners::draw(const SiteLayout& layout) const {
    int index = 0;
    for (const Placement& lamp : layout.lamps) {
        const float side = lamp.x < 0.0f ? -1.0f : 1.0f;
        const float* c = kBannerColours[index++ % 3];

        glPushMatrix();
        glTranslatef(lamp.x, lamp.y, lamp.z);  // the lamp frame (as in the display list)
        glRotatef(lamp.yaw, 0.0f, 1.0f, 0.0f);

        glColor3f(0.25f, 0.26f, 0.28f);  // the bracket (it does not move)
        glPushMatrix();
        glTranslatef(0.0f, kBracketY, kBracketReach * 0.5f);
        scaledBox(0.06f, 0.06f, kBracketReach);
        glPopMatrix();

        // The banner swings about its top edge, along the bracket (the z axis
        // of this frame). In the banner's frame (origin at its centre) the
        // hinge is p = (0, h/2, 0).
        glTranslatef(0.0f, kBannerTop - kBannerHeight * 0.5f, kBannerCentreZ);  // the banner frame
        glTranslatef(0.0f, kBannerHeight * 0.5f, 0.0f);                          // T(p)
        glRotatef(angleDegrees(lamp.z, side, layout.halfDepth), 0.0f, 0.0f, 1.0f);  // R = Rz(angle(t))
        glTranslatef(0.0f, -kBannerHeight * 0.5f, 0.0f);                         // T(-p)
        glColor3f(c[0], c[1], c[2]);
        scaledBox(0.03f, kBannerHeight, kBannerWidth);
        glColor3f(0.97f, 0.96f, 0.92f);  // a white band across it
        scaledBox(0.04f, 0.3f, kBannerWidth);
        glPopMatrix();
    }
}

}  // namespace team08
