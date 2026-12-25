// team29 - Recycling Plant (plot EN-5) · Phase 2: Animate the Plot
//
// Builds directly on Phase 1: all static geometry stays compiled in a display
// list for fast rendering, while every animated structure, hierarchical crane,
// Bezier/Catmull-Rom inspection drone, eased barrier/doors, sinusoidal signs,
// file-driven solar panels, and Euler water fountain are updated in update()
// and read-only rendered in draw() const.
//
// Keys (while standing inside plot EN-5):
//   b  - toggle weighbridge barrier arm (smoothstep easing, no-jump reversal)
//   l  - toggle promenade recycling bin lids (90 deg off-center back hinge)
//   o  - toggle sorting hall roller door #2 (smoothstep + anticipation)
//   p  - toggle Bezier/Catmull-Rom curve, control polygon & de Casteljau B(0.5)
//   v  - toggle constant-speed (arc-length) vs uniform-t on the drone path
//   F8 - reset every animation and particle RNG to its starting state

#include <citylab/CityLab.h>

#include "Animation.h"
#include "Site.h"

namespace team29 {

using namespace citylab;

constexpr bool kUseDisplayList = true;

class RecyclingPlantZone : public Zone {
public:
    void init(Context& ctx) override {
        site_ = SiteLayout::fromPlot(ctx.plot());
        meshes_ = buildMeshes();
        anim_.init(ctx, site_);

        if constexpr (kUseDisplayList) {
            scene_ = glGenLists(1);
            glNewList(scene_, GL_COMPILE);
            drawSiteStatic(site_, meshes_);
            glEndList();
        }
        addColliders(ctx, site_);
        ctx.log("recycling plant phase 2 ready on plot " + ctx.plot().id +
                " (keys: b=barrier, l=bin-lids, o=roller-door, p=bezier-path, v=const-speed)");
    }

    void update(const Frame& frame) override {
        anim_.update(frame);
    }

    void draw(const Context&) const override {
        if constexpr (kUseDisplayList) {
            glCallList(scene_);
        } else {
            drawSiteStatic(site_, meshes_);
        }
        drawSiteDynamic(site_, anim_);
    }

    void reset() override {
        anim_.reset();
    }

    void onKey(int key) override {
        anim_.onKey(key);
    }

private:
    SiteLayout site_;
    SiteMeshes meshes_;
    PlantAnimation anim_;
    GLuint scene_ = 0;
};

}  // namespace team29

CITYLAB_REGISTER_ZONE(team29::RecyclingPlantZone);
