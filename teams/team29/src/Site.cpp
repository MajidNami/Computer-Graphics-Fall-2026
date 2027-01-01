#include "Site.h"

#include <algorithm>
#include <cmath>

#include "Structures.h"

namespace team29 {

using namespace citylab;

namespace {

// The transform of one copy of a reused object.
void placeAt(const Placement& p) {
    glTranslatef(p.position.x, p.position.y, p.position.z);
    glRotatef(p.yaw, 0.0f, 1.0f, 0.0f);
    glScalef(p.scale, p.scale, p.scale);
}

void drawReusedObjects(const SiteLayout& site) {
    // First 5 bins (along the entrance promenade) have animated lids toggled by key 'l'.
    for (size_t i = 5; i < site.bins.size(); ++i) {
        const BinPlacement& bin = site.bins[i];
        glPushMatrix();
        placeAt(bin.at);
        fixtures::recyclingBin(bin.stream, bin.lidOpenDegrees);
        glPopMatrix();
    }
    for (const StreamPlacement& bale : site.bales) {
        glPushMatrix();
        placeAt(bale.at);
        fixtures::bale(bale.stream);
        glPopMatrix();
    }
    for (const StreamPlacement& skip : site.skips) {
        glPushMatrix();
        placeAt(skip.at);
        fixtures::skipContainer(skip.stream);
        glPopMatrix();
    }
    // Truck 0 (on the weighbridge) is animated in Phase 2; truck 1 stays parked at the hall.
    for (size_t i = 1; i < site.trucks.size(); ++i) {
        const TruckPlacement& truck = site.trucks[i];
        glPushMatrix();
        placeAt(truck.at);
        fixtures::wasteTruck(truck.bodyColor);
        glPopMatrix();
    }
    for (const Placement& tree : site.trees) {
        glPushMatrix();
        placeAt(tree);
        fixtures::tree();
        glPopMatrix();
    }
    for (const Placement& bollard : site.bollards) {
        glPushMatrix();
        placeAt(bollard);
        fixtures::bollard();
        glPopMatrix();
    }

    // The city's own props complete the space.
    for (const Placement& lamp : site.streetLamps) {
        glPushMatrix();
        placeAt(lamp);
        props::streetLamp();
        glPopMatrix();
    }
    for (const Placement& lamp : site.parkLamps) {
        glPushMatrix();
        placeAt(lamp);
        props::parkLamp();
        glPopMatrix();
    }
    for (const Placement& bench : site.benches) {
        glPushMatrix();
        placeAt(bench);
        props::bench();
        glPopMatrix();
    }
}

// ---- colliders ----

void addBox(Context& ctx, const Rect& r, float y0, float y1) { ctx.addCollider({r.x0, y0, r.z0}, {r.x1, y1, r.z1}); }

// The ground rectangle a local box (x0..x1, z0..z1) covers once placed.
Rect footprintAt(const Placement& p, float x0, float x1, float z0, float z1) {
    const float a = glm::radians(p.yaw), c = std::cos(a), s = std::sin(a);
    Rect r{1e9f, -1e9f, 1e9f, -1e9f};
    for (const float x : {x0, x1}) {
        for (const float z : {z0, z1}) {
            const float wx = p.position.x + p.scale * (x * c + z * s);  // Ry(yaw), as glRotatef turns it
            const float wz = p.position.z + p.scale * (-x * s + z * c);
            r.x0 = std::min(r.x0, wx);
            r.x1 = std::max(r.x1, wx);
            r.z0 = std::min(r.z0, wz);
            r.z1 = std::max(r.z1, wz);
        }
    }
    return r;
}

Rect around(const glm::vec3& c, float halfX, float halfZ) { return {c.x - halfX, c.x + halfX, c.z - halfZ, c.z + halfZ}; }

}  // namespace

SiteMeshes buildMeshes() {
    SiteMeshes meshes;
    meshes.siloShell = prim::revolve(siloProfile(), kSiloSlices);
    return meshes;
}

void drawSiteStatic(const SiteLayout& site, const SiteMeshes& meshes) {
    drawGrounds(site);
    drawFence(site);
    drawGarden(site.garden);

    drawSortingHall(site.hall);
    drawConveyor(site.hall);
    drawVisitorCenter(site.visitorCenter);
    drawBaleShed(site.baleShed);
    for (const glm::vec3& silo : site.silos) drawSilo(silo, meshes.siloShell);
    drawSiloPipes(site.silos, site.hall);
    drawGatehouse(site.gatehouse);
    drawDropOff(site.dropOff, site.skips);
    drawLandmark(site.landmark);

    drawReusedObjects(site);
}

void drawSiteDynamic(const SiteLayout& site, const PlantAnimation& anim) {
    // Section 1: Rotating plaza landmark recycling symbol (visible from gate)
    drawLandmarkArrows(site.landmark, anim.landmarkAngleDeg());

    // Section 2: Hierarchical 3-joint bale-handling crane
    anim.crane().draw();

    // Section 3: Eased weighbridge barrier ('b' + truck coordination)
    drawBarrierArm(site.gatehouse, anim.barrierAngleDeg());

    // Section 3 (time-cyclic) + Bonus #4 (file keyframes): Visitor centre doors & solar panels
    drawVisitorCenterMoving(site.visitorCenter, anim.visitorDoorDeg(), anim.solarTiltDeg());

    // Section 3 ('o' + anticipation): Sorting hall roller door #2
    drawHallRollerDoor(site.hall, anim.hallRollerDoorLift());

    // Coordinated Pair #3: Conveyor waste packages & drive rollers
    drawConveyorMoving(site.hall, anim.conveyorOffset(), anim.conveyorRollerDeg());

    // Section 3 ('l'): Promenade recycling bin lids (90 deg off-center back hinge)
    const size_t promenadeBinCount = std::min<size_t>(5, site.bins.size());
    for (size_t i = 0; i < promenadeBinCount; ++i) {
        const BinPlacement& bin = site.bins[i];
        glPushMatrix();
        placeAt(bin.at);
        fixtures::recyclingBin(bin.stream, anim.promenadeBinLidDeg());
        glPopMatrix();
    }

    // Coordinated Pair #1 & #2: Animated green waste truck with rolling wheels & ramp pitch
    if (!site.trucks.empty()) {
        glPushMatrix();
        const glm::vec3 pos = anim.truckPosition();
        glTranslatef(pos.x, pos.y, pos.z);
        glRotatef(anim.truckYawDeg(), 0.0f, 1.0f, 0.0f);
        glRotatef(anim.truckPitchDeg(), 1.0f, 0.0f, 0.0f);
        fixtures::wasteTruck(site.trucks[0].bodyColor, anim.truckWheelDeg());
        glPopMatrix();
    }

    // Bonus #1: Periodic sinusoidal sway on the 5 hanging drop-off stream signs
    std::array<float, 5> sway{};
    for (size_t i = 0; i < sway.size(); ++i) sway[i] = anim.signSwayDeg(i);
    drawDropOffSigns(site.dropOff, site.skips, sway);

    // Section 4 + Bonus #2 + Bonus #3: Environmental inspection drone on C1 Catmull-Rom->Bezier loop
    anim.drawDrone();
    if (anim.showDronePath()) {
        anim.dronePath().drawDebug(0, 0.5f);
    }

    // Section 5: Recycled-water eco-fountain particle system (180 particles)
    anim.fountain().draw();
}

void addColliders(Context& ctx, const SiteLayout& site) {
    // Buildings
    const SortingHallSpec& hall = site.hall;
    addBox(ctx, hall.footprint, 0.0f, hall.wallHeight + hall.toothHeight);
    addBox(ctx, around({hall.conveyorPivot.x + 1.0f, 0.0f, hall.conveyorPivot.z}, 1.3f, 1.1f), 0.0f, 3.3f);

    const VisitorCenterSpec& vc = site.visitorCenter;
    const float vcHeight = vc.storeyHeight * static_cast<float>(vc.storeys) + vc.roofThickness;
    addBox(ctx, around(vc.position, 0.5f * vc.width, 0.5f * vc.depth), 0.0f, vcHeight);

    const Rect& shed = site.baleShed.footprint;
    addBox(ctx, {shed.x0, shed.x1, shed.z0, shed.z0 + 0.3f}, 0.0f, 3.0f);  // push walls
    addBox(ctx, {shed.x0, shed.x0 + 0.3f, shed.z0, shed.z1}, 0.0f, 3.0f);
    addBox(ctx, {shed.x1 - 0.3f, shed.x1, shed.z0, shed.z1}, 0.0f, 3.0f);

    for (const glm::vec3& silo : site.silos) addBox(ctx, around(silo, kSiloRadius, kSiloRadius), 0.0f, kSiloHeight);

    addBox(ctx, site.gatehouse.booth, 0.0f, 3.2f);

    // The drop-off deck, and its ramp as steps low enough to walk up.
    const DropOffSpec& drop = site.dropOff;
    addBox(ctx, drop.deck, 0.0f, drop.deckHeight);
    const int steps = static_cast<int>(std::ceil(drop.deckHeight / 0.3f));
    for (int k = 1; k <= steps; ++k) {
        const float zEnd = drop.ramp.z1 - drop.ramp.depth() * (static_cast<float>(k) - 0.5f) / static_cast<float>(steps);
        addBox(ctx, {drop.ramp.x0, drop.ramp.x1, drop.ramp.z0, zEnd}, 0.0f, drop.deckHeight * k / steps);
    }

    addBox(ctx, around(site.landmark, 2.2f, 2.2f), 0.0f, 6.2f);

    // Reused objects
    using namespace fixtures;
    for (const StreamPlacement& bale : site.bales) {
        const Rect r = footprintAt(bale.at, -0.5f * kBaleWidth, 0.5f * kBaleWidth, -0.5f * kBaleLength, 0.5f * kBaleLength);
        addBox(ctx, r, bale.at.position.y, bale.at.position.y + kBaleHeight);
    }
    for (const StreamPlacement& skip : site.skips)
        addBox(ctx, footprintAt(skip.at, -0.5f * kSkipLength, 0.5f * kSkipLength, -0.5f * kSkipWidth, 0.5f * kSkipWidth),
               0.0f, kSkipHeight);
    // Skip collider for truck 0 (it drives along the truck lane in Phase 2).
    for (size_t i = 1; i < site.trucks.size(); ++i) {
        const TruckPlacement& truck = site.trucks[i];
        const Rect r = footprintAt(truck.at, -0.5f * kTruckWidth, 0.5f * kTruckWidth, -kTruckRearOverhang,
                                   kTruckLength - kTruckRearOverhang);
        addBox(ctx, r, 0.0f, kTruckHeight);
    }
    // Pedestal of the hierarchical bale-handling crane in the industrial yard.
    addBox(ctx, around({-11.0f, 0.0f, -23.0f}, 1.3f, 1.3f), 0.0f, 3.0f);
    for (const Placement& tree : site.trees) addBox(ctx, around(tree.position, 0.3f, 0.3f), 0.0f, 3.0f);
    for (const Placement& bay : site.garden.compostBays)
        addBox(ctx, footprintAt(bay, -1.25f, 1.25f, -1.15f, 1.1f), 0.0f, 1.0f);

    // The fence on the sides and the back.
    const float hw = site.halfWidth, hd = site.halfDepth;
    addBox(ctx, {-hw + 0.3f, -hw + 0.5f, -hd, hd - 0.3f}, 0.0f, 2.0f);
    addBox(ctx, {hw - 0.5f, hw - 0.3f, -hd, hd - 0.3f}, 0.0f, 2.0f);
    addBox(ctx, {-hw, hw, -hd + 0.3f, -hd + 0.5f}, 0.0f, 2.0f);
}

}  // namespace team29
