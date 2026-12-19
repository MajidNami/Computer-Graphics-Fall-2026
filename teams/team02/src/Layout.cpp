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

}  // namespace team02
