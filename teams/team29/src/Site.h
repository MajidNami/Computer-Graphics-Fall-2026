#pragma once

// The whole plot: draws every structure and object from the SiteLayout, and
// registers what visitors cannot walk through.

#include "Animation.h"
#include "Primitives.h"
#include "SiteLayout.h"

namespace team29 {

// Geometry computed once in init(); drawing only reads it.
struct SiteMeshes {
    prim::RevolvedMesh siloShell;
};

SiteMeshes buildMeshes();
void drawSiteStatic(const SiteLayout& site, const SiteMeshes& meshes);
void drawSiteDynamic(const SiteLayout& site, const PlantAnimation& anim);
void addColliders(citylab::Context& ctx, const SiteLayout& site);

}  // namespace team29
