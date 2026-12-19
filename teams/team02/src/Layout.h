#pragma once
// Plot layout (derived once from the plot size), bench placement and the
// tree table. State and placement data only; no drawing.

#include "Config.h"

namespace team02 {

struct Layout {
    float halfW = 0.0f;
    float halfD = 0.0f;
    float planX = 0.0f;
    float cafeX = 0.0f;
    float atomX = 0.0f;
    float atomZ = 0.0f;
    float museumX = 0.0f;
    float museumZ = 0.0f;
};

// Reads the plot size and derives every plot-level position from it.
Layout makeLayout(const PlotInfo& plot);

// One bench: position on the plot and the direction it faces (yaw about y).
struct BenchSpec {
    float x, z, yawDeg;
};

// Benches sit beside the walkways, round the atom sculpture and on the plazas.
std::vector<BenchSpec> makeBenches(const Layout& l);

// One tree instance: position as a fraction of the half-size, plus a scale.
// The tree geometry is defined once (drawTree) and drawn once per entry.
struct TreeSpec {
    float fx;
    float fz;
    float scale;
};

inline constexpr TreeSpec kTrees[] = {
    // Back rows
    {-0.850f, -0.88f, 1.2f}, {-0.425f, -0.88f, 1.0f}, { 0.000f, -0.88f, 1.3f},
    { 0.425f, -0.88f, 0.9f}, { 0.850f, -0.88f, 1.1f},
    // (the museum stands at the middle of this row, so only the flanks remain)
    {-0.850f, -0.56f, 1.0f}, {-0.620f, -0.56f, 1.1f},
    { 0.620f, -0.56f, 1.2f}, { 0.850f, -0.56f, 1.0f},
    // Beside the buildings
    {-0.960f,  0.00f, 1.0f}, { 0.960f,  0.00f, 1.0f},
    {-0.200f,  0.04f, 0.9f}, { 0.200f,  0.04f, 0.9f},
    // Front right
    { 0.250f,  0.44f, 1.1f}, { 0.600f,  0.44f, 1.0f}, { 0.900f,  0.44f, 1.2f},
    { 0.250f,  0.76f, 1.0f}, { 0.600f,  0.76f, 1.3f}, { 0.900f,  0.76f, 1.0f},
    // Front left
    {-0.550f,  0.44f, 1.0f}, {-0.850f,  0.44f, 1.2f},
    {-0.800f,  0.74f, 1.1f}, {-0.550f,  0.92f, 0.9f},
    // Added: fill the open lawns (checked against paths, plazas and buildings)
    {-0.850f,  0.64f, 1.1f}, {-0.675f,  0.88f, 1.0f},
    {-0.925f,  0.24f, 1.2f}, {-0.825f, -0.24f, 1.0f},
    { 0.750f, -0.28f, 1.1f}, { 0.925f, -0.44f, 1.2f},
    {-0.925f, -0.44f, 1.1f}, {-0.300f,  0.16f, 1.0f},
    { 0.350f,  0.60f, 1.1f}, { 0.750f,  0.92f, 1.1f},
    {-0.375f,  0.90f, 1.2f}, {-0.600f,  0.62f, 1.1f},
};

}  // namespace team02
