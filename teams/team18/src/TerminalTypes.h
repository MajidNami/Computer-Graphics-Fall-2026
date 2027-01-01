#pragma once

#include <citylab/CityLab.h>

namespace team18 {

struct Rgb {
    float r;
    float g;
    float b;
};

inline void setColor(const Rgb& c) {
    glColor3f(c.r, c.g, c.b);
}

// Elevation layers separated vertically to prevent z-fighting.
constexpr float kLawnY = 0.01f;
constexpr float kAsphaltY = 0.02f;
constexpr float kMarkingY = 0.03f;
constexpr float kPlazaY = 0.035f;
constexpr float kWalkwayY = 0.045f;
constexpr float kConcourseY = 0.05f;
constexpr float kTerminalPlinthY = 0.06f;
constexpr float kPlatformDeckY = 0.25f;

// Main structural coordinates and dimensions (metres, plot-local).
constexpr float kTerminalCenterX = 0.0f;
constexpr float kTerminalCenterZ = 15.0f;
constexpr float kTerminalWidth = 32.0f;
constexpr float kTerminalDepth = 16.0f;
constexpr float kTerminalGroundH = 4.2f;
constexpr float kTerminalSecondH = 3.8f;

constexpr float kPlatformCenterX = 0.0f;
constexpr float kPlatformCenterZ = -4.0f;
constexpr float kPlatformWidth = 44.0f;
constexpr float kPlatformDepth = 10.0f;
constexpr float kPlatformRoofY = 4.85f;

constexpr float kKioskCenterX = -16.0f;
constexpr float kKioskCenterZ = 31.0f;
constexpr float kWaitPavilionX = 16.0f;
constexpr float kWaitPavilionZ = 31.0f;

constexpr float kLandmarkX = -8.5f;
constexpr float kLandmarkZ = 32.5f;

constexpr float kBarrierX = 26.2f;
constexpr float kBarrierZ = 14.0f;

// Decorative plaza fountain (East Arrival Plaza, clear of Central Walkway & Waiting Pavilion).
constexpr float kFountainX = 8.8f;
constexpr float kFountainZ = 29.8f;
constexpr float kFountainOuterRadius = 1.95f;
constexpr float kFountainPoolRadius = 1.56f;
constexpr float kFountainWaterLocalY = 0.42f;
constexpr float kFountainNozzleLocalY = 1.48f;

// Gate vehicle access & collector road geometry (metres, plot-local).
constexpr float kGateRoadHalfW = 3.90f;
constexpr float kGateSidewalkOuterX = 5.25f;
constexpr float kCollectorZMin = 37.0f;
constexpr float kCollectorZMax = 44.5f;
constexpr float kEntrySignX = 6.6f;
constexpr float kEntrySignZ = 45.6f;
constexpr float kExitSignX = -6.6f;
constexpr float kExitSignZ = 45.6f;

// Palette
constexpr Rgb kGrassColor{0.34f, 0.50f, 0.24f};
constexpr Rgb kAsphaltColor{0.21f, 0.23f, 0.26f};
constexpr Rgb kMarkingWhite{0.90f, 0.91f, 0.89f};
constexpr Rgb kMarkingYellow{0.92f, 0.74f, 0.18f};
constexpr Rgb kPlazaStone{0.76f, 0.75f, 0.72f};
constexpr Rgb kWalkwayStone{0.83f, 0.80f, 0.74f};
constexpr Rgb kConcreteLight{0.86f, 0.86f, 0.84f};
constexpr Rgb kConcreteMid{0.62f, 0.64f, 0.67f};
constexpr Rgb kSteelDark{0.22f, 0.25f, 0.29f};
constexpr Rgb kTransitBlue{0.14f, 0.45f, 0.72f};
constexpr Rgb kTransitOrange{0.92f, 0.48f, 0.14f};
constexpr Rgb kGlassTint{0.56f, 0.76f, 0.88f};
constexpr Rgb kWoodWarm{0.62f, 0.43f, 0.25f};
constexpr Rgb kTrunkBrown{0.42f, 0.28f, 0.17f};
constexpr Rgb kLeafGreenA{0.24f, 0.52f, 0.23f};
constexpr Rgb kLeafGreenB{0.29f, 0.58f, 0.27f};
constexpr Rgb kLampGlow{0.98f, 0.92f, 0.72f};
constexpr Rgb kInteriorFloor{0.80f, 0.79f, 0.76f};
constexpr Rgb kInteriorRunner{0.68f, 0.70f, 0.73f};
constexpr Rgb kInteriorCeiling{0.93f, 0.93f, 0.91f};
constexpr Rgb kSkinTone{0.88f, 0.72f, 0.60f};
constexpr Rgb kUniformShirt{0.78f, 0.87f, 0.95f};
constexpr Rgb kUniformPants{0.18f, 0.21f, 0.26f};
constexpr Rgb kHairDark{0.18f, 0.14f, 0.12f};

// Ground-floor shell & interior layout constants (relative to TerminalRoot).
constexpr float kTerminalWallT = 0.30f;
constexpr float kTerminalDoorHalfW = 2.30f;
constexpr float kTerminalDoorH = 2.95f;
constexpr float kTerminalDoorOpenDeg = 70.0f;
constexpr float kTerminalWinMinY = 0.65f;
constexpr float kTerminalWinMaxY = 3.50f;
constexpr float kInteriorFloorY = 0.01f;
constexpr float kInteriorCeilingY = 4.14f;

// Interior zone placements (relative to TerminalRoot).
constexpr float kTicketCounterX = -13.05f;
constexpr float kTicketCounterZ[3] = {-3.70f, -1.50f, 0.70f};
constexpr float kTicketClerkX = -14.10f;
constexpr float kTicketClerkZ = -1.50f;

constexpr float kInfoDeskX = -6.20f;
constexpr float kInfoDeskZ = 2.60f;
constexpr float kInfoClerkX = -6.20f;
constexpr float kInfoClerkZ = 1.55f;

constexpr float kAtmX = -15.05f;
constexpr float kAtmZ = 4.60f;

constexpr float kVendingX = 14.95f;
constexpr float kVendingZ = -0.20f;

constexpr float kDepartBoardX = 5.10f;
constexpr float kDepartBoardY = 1.45f;
constexpr float kDepartBoardZ = -7.38f;

struct InteriorLightPlacement {
    float x;
    float z;
};

constexpr InteriorLightPlacement kInteriorFixtures[6] = {
    {-9.5f, -3.5f},
    {0.0f, -3.5f},
    {9.5f, -3.5f},
    {-9.5f, 3.5f},
    {0.0f, 3.5f},
    {9.5f, 3.5f},
};

// Data structures for geometry reuse ("one geometry, many transforms").
struct ColumnPlacement {
    float x;
    float z;
    float yawDeg;
    float radialScale;
};

struct LampPlacement {
    float x;
    float y;
    float z;
    float yawDeg;
    float heightScale;
};

struct TreePlacement {
    float x;
    float y;
    float z;
    float yawDeg;
    float scaleX;
    float scaleY;
    float scaleZ;
};

struct BenchPlacement {
    float x;
    float y;
    float z;
    float yawDeg;
    float lengthScale;
};

struct BusPlacement {
    float x;
    float y;
    float z;
    float yawDeg;
    Rgb bodyColor;
    Rgb stripeColor;
};

// 5 platform Y-columns supporting the covered boarding canopy.
constexpr ColumnPlacement kPlatformColumns[5] = {
    {-18.0f, kPlatformCenterZ, 0.0f, 1.00f},
    {-9.0f, kPlatformCenterZ, 180.0f, 1.00f},
    {0.0f, kPlatformCenterZ, 0.0f, 1.15f},
    {9.0f, kPlatformCenterZ, 180.0f, 1.00f},
    {18.0f, kPlatformCenterZ, 0.0f, 1.00f},
};

// 6 transit street/plaza lamps with varied heights and orientations.
constexpr LampPlacement kTransitLamps[6] = {
    {-7.2f, kPlazaY, 36.2f, 0.0f, 0.88f},
    {7.2f, kPlazaY, 36.2f, 0.0f, 0.88f},
    {-21.5f, kConcourseY, 3.0f, 0.0f, 1.00f},
    {21.5f, kConcourseY, 3.0f, 0.0f, 1.00f},
    {-7.5f, kConcourseY, -39.5f, 180.0f, 1.14f},
    {7.5f, kConcourseY, -39.5f, 180.0f, 1.14f},
};

// 6 stylized trees along front street greenbelt and rear buffer (clear of bus lanes).
constexpr TreePlacement kStylizedTrees[6] = {
    {-32.0f, kLawnY, 47.3f, 25.0f, 1.05f, 1.10f, 1.00f},
    {-20.0f, kLawnY, 47.3f, 115.0f, 0.90f, 0.88f, 0.95f},
    {20.0f, kLawnY, 47.3f, 200.0f, 1.00f, 1.15f, 1.05f},
    {32.0f, kLawnY, 47.3f, 290.0f, 0.92f, 0.90f, 0.88f},
    {-32.0f, kLawnY, -46.5f, 55.0f, 1.10f, 1.05f, 1.00f},
    {32.0f, kLawnY, -46.5f, 165.0f, 0.95f, 1.12f, 1.05f},
};

// 5 waiting benches on the boarding platform and in the waiting pavilion.
constexpr BenchPlacement kWaitingBenches[5] = {
    {-13.5f, kPlatformDeckY, -3.2f, 180.0f, 1.15f},
    {0.0f, kPlatformDeckY, -3.2f, 180.0f, 1.25f},
    {13.5f, kPlatformDeckY, -3.2f, 180.0f, 1.15f},
    {14.2f, kPlazaY, kWaitPavilionZ, 0.0f, 0.95f},
    {17.8f, kPlazaY, kWaitPavilionZ, 0.0f, 0.95f},
};

// 4 waiting seat bench rows (3 seats each) in the east waiting lounge, facing -z.
constexpr BenchPlacement kInteriorBenchRows[4] = {
    {6.6f, kInteriorFloorY, -2.2f, 180.0f, 1.00f},
    {10.4f, kInteriorFloorY, -2.2f, 180.0f, 1.00f},
    {6.6f, kInteriorFloorY, 1.8f, 180.0f, 1.00f},
    {10.4f, kInteriorFloorY, 1.8f, 180.0f, 1.00f},
};

// 2 static coach buses parked at Boarding Bays 1 and 2.
constexpr BusPlacement kStaticBuses[2] = {
    {-10.0f, kAsphaltY, -17.5f, 0.0f, {0.93f, 0.94f, 0.96f}, kTransitBlue},
    {10.0f, kAsphaltY, -17.5f, 0.0f, {0.94f, 0.93f, 0.90f}, kTransitOrange},
};

// ---------------------------------------------------------------------------
// Phase 3: Curved Surface Placements, Lighting Constants & Named Materials
// ---------------------------------------------------------------------------

// Dual C1-continuous bicubic Bezier welcome canopy spanning the Central Walkway entrance.
constexpr float kWelcomeCanopyCenterZ = 33.9f;
constexpr float kWelcomeCanopyBaseY = 4.25f;
constexpr float kWelcomeCanopyThickness = 0.20f;

// East Arrival Plaza cool-cyan floodlight mast (side-lights sculpted fountain & casts night shadow).
constexpr float kFountainLightX = 6.20f;
constexpr float kFountainLightY = 3.85f;
constexpr float kFountainLightZ = 32.40f;

// Day/night threshold derived strictly from CityLab frame.daylight (0 lights on in day).
constexpr float kNightLightDaylightThreshold = 0.72f;
constexpr float kNightLightFullDaylight = 0.18f;

struct LightSpec {
    float pos[4];
    float ambient[4];
    float diffuse[4];
    float specular[4];
    float constAtten;
    float linearAtten;
    float quadAtten;
};

// GL_LIGHT1: Warm golden point light beneath the Welcome Bezier Canopy (Arrival Plaza & Landmark).
// Half-intensity distance (1 + 0.045d + 0.008d^2 = 2) -> d = 8.72 m.
constexpr LightSpec kLightArrivalCanopy{
    {0.0f, 4.10f, kWelcomeCanopyCenterZ, 1.0f},
    {0.09f, 0.08f, 0.06f, 1.0f},
    {0.95f, 0.84f, 0.62f, 1.0f},
    {0.85f, 0.76f, 0.58f, 1.0f},
    1.0f, 0.045f, 0.008f,
};

// GL_LIGHT2: Crisp cool-cyan point light illuminating the East Plaza Fountain & Waiting Pavilion.
// Half-intensity distance (1 + 0.060d + 0.012d^2 = 2) -> d = 6.96 m.
constexpr LightSpec kLightFountainCool{
    {kFountainLightX, kFountainLightY, kFountainLightZ, 1.0f},
    {0.08f, 0.10f, 0.12f, 1.0f},
    {0.76f, 0.88f, 1.00f, 1.0f},
    {0.82f, 0.90f, 1.00f, 1.0f},
    1.0f, 0.060f, 0.012f,
};

// GL_LIGHT3: Moving Coach Bus #2 headlight SPOTLIGHT (Bonus #3).
// Local attachment on bus front bumper: (0.0, 0.88, 5.65), aimed forward & slightly downward.
// Half-intensity distance (1 + 0.035d + 0.004d^2 = 2) -> d = 12.03 m.
constexpr float kBusHeadlightLocalX = 0.0f;
constexpr float kBusHeadlightLocalY = 0.88f;
constexpr float kBusHeadlightLocalZ = 5.65f;
constexpr float kBusSpotCutoffDeg = 28.0f;
constexpr float kBusSpotExponent = 14.0f;
constexpr float kBusSpotPitchDown = -0.14f;
constexpr LightSpec kLightBusHeadlight{
    {0.0f, 0.88f, 5.65f, 1.0f},
    {0.07f, 0.07f, 0.06f, 1.0f},
    {1.00f, 0.95f, 0.82f, 1.0f},
    {1.00f, 0.96f, 0.86f, 1.0f},
    1.0f, 0.035f, 0.004f,
};

// GL_LIGHT4: Warm amber-white interior concourse point light (spills through front/rear glass at night).
// Half-intensity distance (1 + 0.050d + 0.008d^2 = 2) -> d = 8.48 m.
constexpr LightSpec kLightTerminalInterior{
    {0.0f, kTerminalPlinthY + 3.30f, kTerminalCenterZ, 1.0f},
    {0.10f, 0.09f, 0.07f, 1.0f},
    {0.92f, 0.82f, 0.66f, 1.0f},
    {0.72f, 0.65f, 0.54f, 1.0f},
    1.0f, 0.050f, 0.008f,
};

// Named material categories (Phase 3 Section 4).
// Matte:      specular = 0.0, shininess = 0.0
// Semi-gloss: specular in [0.2, 0.5], shininess in [4, 16]
// Polished:   specular >= 0.8, shininess >= 64
// Emissive:   non-zero emission scaled by nightFactor
struct MaterialSpec {
    float specular;
    float shininess;
};

// Category 1: Matte materials (diffuse concrete 0.86 vs asphalt 0.21 -> >4x ratio >= 2x required).
constexpr MaterialSpec kMatMatte{0.0f, 0.0f};
constexpr MaterialSpec kMatAsphalt{0.0f, 0.0f};
constexpr MaterialSpec kMatConcrete{0.0f, 0.0f};
constexpr MaterialSpec kMatGrass{0.0f, 0.0f};

// Category 2: Semi-gloss materials (wood, tiles, plastic, curved canopy membrane).
constexpr MaterialSpec kMatWood{0.30f, 8.0f};
constexpr MaterialSpec kMatTile{0.42f, 12.0f};
constexpr MaterialSpec kMatPlastic{0.38f, 10.0f};
constexpr MaterialSpec kMatCanopyMembrane{0.46f, 14.0f};

// Category 3: Polished materials (structural steel, bus coachwork, brass fountain nozzle, architectural glass).
constexpr MaterialSpec kMatSteel{0.88f, 76.0f};
constexpr MaterialSpec kMatBusBody{0.92f, 96.0f};
constexpr MaterialSpec kMatBrass{0.95f, 84.0f};
constexpr MaterialSpec kMatGlass{0.84f, 72.0f};
constexpr Rgb kGlassPaneTint{0.62f, 0.78f, 0.88f};
constexpr float kGlassPaneAlpha = 0.28f;

// Category 4: Emissive helper tint values (applied dynamically using nightFactor).
constexpr Rgb kEmitLampWarm{0.96f, 0.86f, 0.58f};
constexpr Rgb kEmitWindowWarm{0.72f, 0.62f, 0.42f};
constexpr Rgb kEmitBeaconAmber{0.98f, 0.72f, 0.28f};
constexpr Rgb kEmitHeadlight{1.00f, 0.96f, 0.82f};
constexpr Rgb kEmitTaillight{0.95f, 0.16f, 0.12f};

inline float computeNightFactor(float daylight) {
    if (daylight >= kNightLightDaylightThreshold) {
        return 0.0f;
    }
    const float span = kNightLightDaylightThreshold - kNightLightFullDaylight;
    const float raw = (kNightLightDaylightThreshold - daylight) / (span > 1e-4f ? span : 1.0f);
    if (raw <= 0.0f) return 0.0f;
    if (raw >= 1.0f) return 1.0f;
    return raw;
}

inline void applyMaterialSpec(const MaterialSpec& mat) {
    const GLfloat spec[4] = {mat.specular, mat.specular, mat.specular, 1.0f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, spec);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, mat.shininess);
}

inline void applyMatteColor(const Rgb& c) {
    setColor(c);
    applyMaterialSpec(kMatMatte);
}

inline void setEmissionRgb(float r, float g, float b) {
    const GLfloat e[4] = {r, g, b, 1.0f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, e);
}

inline void clearMaterialEmission() {
    const GLfloat e[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, e);
}

inline void resetMaterialDefaults() {
    applyMaterialSpec(kMatMatte);
    clearMaterialEmission();
}

}  // namespace team18
