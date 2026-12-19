// Plot layout and bench placement.

#include "Layout.h"

namespace team02 {

Layout makeLayout(const PlotInfo& plot) {
    Layout l;
    l.halfW = plot.width * 0.5f;
    l.halfD = plot.depth * 0.5f;
    l.planX = kPlanetariumFx * l.halfW;
    l.cafeX = kCafeFx * l.halfW;
    l.atomX = kAtomFx * l.halfW;
    l.atomZ = kAtomFz * l.halfD;
    l.museumX = 0.0f;                    // on the main axis
    l.museumZ = kMuseumFz * l.halfD;
    return l;
}

namespace {

// Yaw that turns a bench (modelled facing +z) towards the point (tx, tz).
float yawTowards(float x, float z, float tx, float tz) {
    return std::atan2(tx - x, tz - z) / kDegToRad;
}

}  // namespace

// Benches sit beside the walkways, round the atom sculpture and on the plazas.
// Positions come from the layout, so they follow the plot if it changes size.
std::vector<BenchSpec> makeBenches(const Layout& l) {
    std::vector<BenchSpec> b;

    // Pairs facing each other across the main walkway.
    for (float z : {0.66f * l.halfD, 0.16f * l.halfD}) {
        b.push_back({-kWalkBenchX, z,  90.0f});
        b.push_back({ kWalkBenchX, z, -90.0f});
    }

    // Three round the atom sculpture, all facing it.
    const float a = kAtomBenchOffset;
    b.push_back({l.atomX - a, l.atomZ, yawTowards(l.atomX - a, l.atomZ, l.atomX, l.atomZ)});
    b.push_back({l.atomX, l.atomZ - a, yawTowards(l.atomX, l.atomZ - a, l.atomX, l.atomZ)});
    b.push_back({l.atomX, l.atomZ + a, yawTowards(l.atomX, l.atomZ + a, l.atomX, l.atomZ)});

    // Both sides of the cross walkway, between the planetarium and the cafe.
    const float crossZ = kCrossWalkFz * l.halfD;
    for (float x : {-0.30f * l.halfW, 0.225f * l.halfW}) {
        b.push_back({x, crossZ + kCrossBenchDz, 180.0f});
    }

    // Museum forecourt and the plaza at the back of the main axis.
    const float forecourtZ = l.museumZ + kMuseumHalfD + 3.5f;
    const float backZ      = kBackPlazaFz * l.halfD;
    b.push_back({-5.5f, forecourtZ,  90.0f});
    b.push_back({ 5.5f, forecourtZ, -90.0f});
    b.push_back({-6.5f, backZ,  90.0f});
    b.push_back({ 6.5f, backZ, -90.0f});
    return b;
}

namespace {

struct Rect {
    float x0, x1, z0, z1;
};
struct Disc {
    float x, z, r;
};

Rect centred(float cx, float cz, float w, float d) {
    return {cx - 0.5f * w, cx + 0.5f * w, cz - 0.5f * d, cz + 0.5f * d};
}

bool hits(const Rect& r, float x, float z, float margin) {
    return x > r.x0 - margin && x < r.x1 + margin && z > r.z0 - margin && z < r.z1 + margin;
}

bool hits(const Disc& d, float x, float z, float margin) {
    return std::hypot(x - d.x, z - d.z) < d.r + margin;
}

}  // namespace

// Rows of trees at equal spacing (data in kTreeRows). Whatever stands in the way
// of a path, plaza, building, bench, the drone gear or a sprinkler is left out.
std::vector<TreeSpec> makeTrees(const Layout& l, const std::vector<BenchSpec>& benches) {
    const float crossZ = kCrossWalkFz * l.halfD;
    const std::vector<Rect> rects = {
        {-0.5f * kWalkWidth, 0.5f * kWalkWidth, kWalkEndFz * l.halfD, l.halfD},       // main walkway
        {l.planX, l.cafeX, crossZ - 0.5f * kCrossWalkWidth, crossZ + 0.5f * kCrossWalkWidth},
        centred(0.0f, l.halfD - 0.5f * kGatePlazaDepth, kGatePlazaWidth, kGatePlazaDepth),
        centred(0.0f, kBackPlazaFz * l.halfD, kBackPlazaW, kBackPlazaD),
        centred(l.atomX, l.atomZ, kAtomPlazaSize, kAtomPlazaSize),
        centred(l.planX, kRowZ + kForecourtZ, kPlanForecourtWidth, kForecourtDepth),
        centred(l.cafeX, kRowZ + kForecourtZ, kCafeTerraceWidth, kForecourtDepth),
        centred(l.museumX, l.museumZ + kMuseumHalfD + kMuseumForecourtOff,
                kMuseumForecourtW, kMuseumForecourtD),
        centred(l.museumX, l.museumZ, 2.0f * kMuseumHalfL, 2.0f * kMuseumHalfD),      // museum
        {l.cafeX - kCafeHalfW, l.cafeX + kCafeHalfW, kRowZ - kCafeHalfD,
         kRowZ + kCafeHalfD + kCafeAwningReach},                                       // cafe
    };

    std::vector<Disc> discs = {
        {l.planX, kRowZ, kFoundationRadius},                                           // planetarium
        {kPadFx * l.halfW, kPadFz * l.halfD, kPadRadius},                              // landing pad
        {kPadFx * l.halfW, kPadFz * l.halfD + kConsoleDz, kConsoleKeepout},            // console
    };
    for (const BenchSpec& b : benches) discs.push_back({b.x, b.z, kBenchKeepout});
    for (const SprinklerSpec& s : kSprinklers) {
        discs.push_back({s.fx * l.halfW, s.fz * l.halfD, kSprinklerKeepout});
    }

    std::vector<TreeSpec> trees;
    for (const TreeRow& row : kTreeRows) {
        for (int k = 0; k < row.count; ++k) {
            const float t = (row.count > 1) ? static_cast<float>(k) / (row.count - 1) : 0.5f;
            const float x = (row.fx0 + (row.fx1 - row.fx0) * t) * l.halfW;
            const float z = (row.fz0 + (row.fz1 - row.fz0) * t) * l.halfD;

            bool free = true;
            for (const Rect& r : rects) free = free && !hits(r, x, z, kTreeClearance);
            for (const Disc& d : discs) free = free && !hits(d, x, z, kTreeClearance * 0.5f);
            if (free) trees.push_back({x, z, row.scale});
        }
    }
    return trees;
}

}  // namespace team02
