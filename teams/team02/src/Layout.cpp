// Plot layout and bench placement.

#include "Layout.h"

namespace team02 {

Layout makeLayout(const PlotInfo& plot) {
    Layout l;
    l.halfW = plot.width * 0.5f;
    l.halfD = plot.depth * 0.5f;
    l.planX = kPlanetariumFx * l.halfW;
    l.planZ = kPlanetariumFz * l.halfD;
    l.cafeX = kCafeFx * l.halfW;
    l.cafeZ = kCafeFz * l.halfD;
    l.atomX = kAtomFx * l.halfW;
    l.atomZ = kAtomFz * l.halfD;
    l.museumX = 0.0f;                    // on the main axis
    l.museumZ = kMuseumFz * l.halfD;

    l.treeX = kBigTreeFx * l.halfW;
    l.treeZ = kBigTreeFz * l.halfD;
    l.pathZ = kSidePathFz * l.halfD;

    // The physics department is part of the museum frame.
    l.roofY = kMuseumFloor2 * kMuseumScale;
    l.wingFrontZ = l.museumZ + (kWingCz + 0.5f * kWingL) * kMuseumScale;
    l.roofDoorX = l.museumX + kRoofDoorX * kMuseumScale;
    l.roofDoorZ = l.museumZ + kMuseumWallZ * kMuseumScale;
    return l;
}

std::vector<PathSpec> makePaths(const Layout& l) {
    const float walkEdge = 0.5f * kWalkWidth;
    const float end = kSidePathEndFx * l.halfW;
    return {{-end, -walkEdge, l.pathZ}, {walkEdge, end, l.pathZ}};
}

// Two on the back, two on the outer side and two towards the gate; the walkway
// side stays open. Positions follow the atom.
std::vector<BenchSpec> makeBenches(const Layout& l) {
    std::vector<BenchSpec> b;
    for (int s = -1; s <= 1; s += 2) {
        const float k = s * kBenchPair;
        b.push_back({l.atomX + k, l.atomZ - kBenchRing,   0.0f});
        b.push_back({l.atomX + k, l.atomZ + kBenchRing, 180.0f});
        b.push_back({l.atomX - kBenchRing, l.atomZ + k,  90.0f});
    }
    return b;
}

}  // namespace team02
