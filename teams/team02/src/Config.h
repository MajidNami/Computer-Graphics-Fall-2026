#pragma once
// Every named constant and data table of the team02 zone (sizes, layout
// fractions, motion speeds, colours, per-object specs). Geometry code reads
// these; nothing here draws.

#include <citylab/CityLab.h>
#include <algorithm>
#include <cmath>
#include <vector>

namespace team02 {

using namespace citylab;

// ===========================================================================
// Constants
// ===========================================================================
inline constexpr float kPi       = 3.14159265f;
inline constexpr float kDegToRad = kPi / 180.0f;

// ---- Plot layout (fractions of the half-size) -----------------------------
inline constexpr float kPlanetariumFx = -0.600f;  // planetarium centre, x
inline constexpr float kCafeFx        =  0.600f;  // cafe centre, x
inline constexpr float kRowZ          =  0.0f;    // both buildings sit on the centre line
inline constexpr float kAtomFx        = -0.200f;  // atom sculpture, x
inline constexpr float kAtomFz        =  0.620f;  // atom sculpture, z
inline constexpr float kWalkEndFz     = -0.380f;  // back end of the main walkway (museum steps)
inline constexpr float kCrossWalkFz   =  0.300f;  // z of the cross walkway
inline constexpr float kBackPlazaFz   = -0.210f;  // plaza at the back end of the walkway

// ---- Ground layers (different heights avoid z-fighting) -------------------
inline constexpr float kGrassY  = 0.01f;
inline constexpr float kStripeY = 0.02f;   // mown stripes on the lawn
inline constexpr float kPathY   = 0.03f;
inline constexpr float kPlazaY  = 0.04f;
inline constexpr float kPitY    = 0.03f;   // mulch round a tree (never overlaps a path)

inline constexpr float kWalkWidth      = 5.0f;
inline constexpr float kCrossWalkWidth = 4.0f;
inline constexpr float kGatePlazaWidth = 12.0f;
inline constexpr float kGatePlazaDepth = 8.0f;
inline constexpr float kForecourtZ     = 11.0f;  // forecourt centre in front of a building
inline constexpr float kForecourtDepth = 8.0f;
inline constexpr float kAtomPlazaSize  = 14.0f;

// ---- Planetarium ----------------------------------------------------------
// Everything below is derived from the wall radius, so the building can be
// resized by changing kWallRadius (and the interior/entrance follow).
// Wall ring: 12 bays of 30 degrees; bay 0 (facing +z) is the entrance.
inline constexpr int   kBayCount      = 12;
inline constexpr float kBayStepDeg    = 360.0f / kBayCount;
inline constexpr float kWallRadius    = 10.0f;   // centre line of the wall ring
inline constexpr float kBayWidth      = 2.0f * kWallRadius * 0.267949f;  // 2 R tan(15 deg)
inline constexpr float kWallThickness = 0.8f;
inline constexpr float kWallHeight    = 4.2f;
inline constexpr float kFloorY        = 0.35f;   // top of the foundation
inline constexpr float kWallTop       = kFloorY + kWallHeight;

inline constexpr float kFoundationRadius = kWallRadius + 2.6f;

// Dome: a hemisphere on top of the wall ring (outer shell + inner screen).
inline constexpr float kDomeRadius      = kWallRadius + 0.35f;
inline constexpr float kInnerDomeRadius = kWallRadius;  // covers the inner wall corners
inline constexpr int   kDomeRings       = 8;
inline constexpr int   kDomeSegments    = 24;
inline constexpr int   kGlassEvery      = 6;     // every 6th meridian is a glass band

// Stars on the inner dome (golden-angle spiral).
inline constexpr int   kStarCount       = 220;
inline constexpr float kGoldenAngle     = 2.39996f;

// Interior.
inline constexpr float kInteriorFloorRadius = kWallRadius - kWallThickness * 0.5f - 0.05f;
inline constexpr float kInteriorFloorLift   = 0.02f;
inline constexpr int   kAisleLightCount     = 8;

// Entrance: the doorway fills most of the empty bay.
inline constexpr float kPlanDoorHalfWidth = kBayWidth * 0.5f - 0.3f;
inline constexpr float kPlanDoorHeight    = 3.2f;
inline constexpr float kPlanDoorOpenDeg   = 75.0f;

// Seating: concentric arcs around the projector, aisle left open at +z.
struct SeatRow {
    float radius;
    int   count;
};
inline constexpr SeatRow kSeatRows[] = {{4.4f, 13}, {6.2f, 19}, {8.0f, 25}};
inline constexpr float kSeatArcStartDeg = 40.0f;
inline constexpr float kSeatArcEndDeg   = 320.0f;

// ---- Cafe (local frame: origin at the centre of the building) -------------
inline constexpr float kCafeWidth    = 16.0f;
inline constexpr float kCafeDepth    = 14.0f;
inline constexpr float kCafeHalfW    = kCafeWidth * 0.5f;
inline constexpr float kCafeHalfD    = kCafeDepth * 0.5f;
inline constexpr float kCafeSlab     = 0.35f;                         // floor level
inline constexpr float kCafeWallH    = 5.0f;
inline constexpr float kCafeWallT    = 0.35f;
inline constexpr float kCafeWallTop  = kCafeSlab + kCafeWallH;
inline constexpr float kCafeWallMidY = kCafeSlab + kCafeWallH * 0.5f;
inline constexpr float kCafeWallX    = kCafeHalfW - kCafeWallT * 0.5f; // side wall centre
inline constexpr float kCafeWallZ    = kCafeHalfD - kCafeWallT * 0.5f; // front/back wall centre
inline constexpr float kCafePierW    = 1.5f;
inline constexpr float kCafeBeamH    = 1.0f;
inline constexpr float kCafeBeamBottom = kCafeWallTop - kCafeBeamH;
inline constexpr float kCafeSillTop  = 1.5f;
inline constexpr float kCafeDoorW    = 3.0f;
inline constexpr float kCafeDoorH    = 2.8f;
inline constexpr float kCafeDoorOpenDeg = 65.0f;

inline constexpr float kCafeAwningWidth = 13.0f;
inline constexpr float kCafeAwningDepth = 2.5f;
inline constexpr int   kCafeAwningStripes = 12;
inline constexpr float kCafeAwningPostX = 6.2f;
inline constexpr float kCafeAwningPostZ = kCafeHalfD + 2.0f;

inline constexpr float kCafeCounterZ     = -4.0f;
inline constexpr float kCafeCounterWidth = 7.0f;
inline constexpr float kCafeCounterTopWidth = 7.4f;
inline constexpr float kCafeCounterTopDepth = 1.45f;

// Cafe tables (offset from the cafe centre): two inside on the floor slab,
// four outside on the terrace.
struct TableSpec {
    float dx;
    float y;    // height of the floor the table stands on
    float dz;
};
inline constexpr float kCafeTerraceTableZ = kCafeHalfD + 4.0f;
inline constexpr float kCafeIndoorTableX  = 4.2f;
inline constexpr float kCafeIndoorTableZ  = 1.8f;
inline constexpr TableSpec kCafeTables[] = {
    {-kCafeIndoorTableX, kCafeSlab, kCafeIndoorTableZ},
    { kCafeIndoorTableX, kCafeSlab, kCafeIndoorTableZ},
    {-7.0f, 0.0f, kCafeTerraceTableZ}, {-4.0f, 0.0f, kCafeTerraceTableZ},
    { 4.0f, 0.0f, kCafeTerraceTableZ}, { 7.0f, 0.0f, kCafeTerraceTableZ},
};
inline constexpr float kCafeChairOffsetZ   = 1.45f;
inline constexpr float kCafeTerraceWidth   = 24.0f;
inline constexpr float kPlanForecourtWidth = 12.0f;

// Warm LED strip above the counter.
inline constexpr float kCafeLedZ = kCafeCounterZ + 1.0f;

// ---- Counter items (cafe frame) --------------------------------------------
inline constexpr float kCounterTopY     = 1.58f;   // top surface of the counter
inline constexpr float kCoffeeMachineX  = -2.4f;
inline constexpr float kCradleX         =  0.0f;
inline constexpr float kLavaLampX       =  2.4f;

// Newton's cradle.
inline constexpr int   kCradleBalls     = 5;
inline constexpr float kCradleBallR     = 0.08f;
inline constexpr float kCradleStringLen = 0.45f;
inline constexpr float kCradleBarY      = 0.66f;   // pivot height above the counter
inline constexpr float kCradleHalfW     = 0.70f;
inline constexpr float kCradleHalfD     = 0.20f;
inline constexpr float kCradleSwingDeg  = 35.0f;
inline constexpr float kCradleSwingSec  = 1.0f;    // from one raised end to the other

// Lava lamp.
inline constexpr int   kLavaBubbles     = 6;
inline constexpr float kLavaBaseH       = 0.22f;
inline constexpr float kLavaGlassR      = 0.16f;
inline constexpr float kLavaGlassH      = 0.70f;
inline constexpr float kLavaBubbleR     = 0.055f;
inline constexpr float kLavaRiseSec     = 7.0f;    // bottom to top

// Aquarium against the left wall (its long side runs along z).
inline constexpr float kTankW        = 0.80f;      // x
inline constexpr float kTankL        = 2.20f;      // z, fits between the two paintings
inline constexpr float kTankH        = 1.00f;
inline constexpr float kTankStandH   = 0.80f;
inline constexpr float kTankX        = -kCafeHalfW + kCafeWallT + kTankW * 0.5f + 0.05f;
inline constexpr float kTankZ        = 0.0f;
inline constexpr float kTankBaseY    = kCafeSlab + kTankStandH;   // bottom of the water
inline constexpr float kFishSwimHalf = 0.70f;      // swim distance either side of centre
inline constexpr float kFishTurnHalf = 0.08f;      // width of the turning loop
inline constexpr float kTailWagDeg   = 25.0f;
inline constexpr float kTailWagHz    = 2.0f;

// ---- Park benches ---------------------------------------------------------
inline constexpr float kBenchHalfW   = 0.9f;    // half length of the seat
inline constexpr float kBenchHalfD   = 0.3f;    // half depth, used for the collider
inline constexpr float kBenchSeatH   = 0.45f;
inline constexpr float kBenchHeight  = 0.95f;   // collider height
inline constexpr float kWalkBenchX   = kWalkWidth * 0.5f + 0.6f;   // beside the main walkway
inline constexpr float kCrossBenchDz = kCrossWalkWidth * 0.5f + 0.9f;  // beside the cross walkway
inline constexpr float kAtomBenchOffset = 6.2f; // from the atom centre, inside its plaza

// ---- Atom sculpture -------------------------------------------------------
inline constexpr float kOrbitRadius = 4.5f;
inline constexpr float kAtomColliderHalf = 4.0f;

// ---- Phase 2: electrons on the atom sculpture -------------------------------
inline constexpr int   kElectronCount  = 3;
inline constexpr float kNucleusY       = 7.5f;     // nucleus centre above the ground (m)
inline constexpr float kOrbitTiltDeg   = 35.264f;  // tilt of every orbital plane
inline constexpr float kOrbitSpacingDeg = 120.0f;  // azimuth between two orbital planes
inline constexpr float kElectronRadius = 0.32f;
inline constexpr float kElectronStartDeg[kElectronCount] = {0.0f, 120.0f, 240.0f};
inline constexpr float kElectronSpeedDeg[kElectronCount] = {45.0f, 60.0f, 75.0f};  // degrees per second

// ---- Phase 2: quadcopter and its controller (plot-local metres) -------------
inline constexpr float kPadFx = -0.475f;           // landing pad, fractions of the half-size
inline constexpr float kPadFz =  0.590f;
inline constexpr float kPadRadius   = 1.8f;
inline constexpr float kPadHeight   = 0.08f;

inline constexpr float kConsoleDz     = 3.9f;      // console stands this far in front of the pad
inline constexpr float kConsoleHalfW  = 0.60f;
inline constexpr float kConsoleHalfD  = 0.35f;
inline constexpr float kConsoleH      = 1.00f;
inline constexpr float kConsoleTiltDeg = 25.0f;    // panel leans towards the visitor
inline constexpr float kStickX        = 0.28f;     // joystick distance from the panel centre
inline constexpr float kStickLen      = 0.20f;
inline constexpr float kStickMaxDeg   = 32.0f;

inline constexpr float kDroneBodyW    = 0.55f;
inline constexpr float kDroneBodyH    = 0.18f;
inline constexpr float kDroneArmLen   = 0.75f;
inline constexpr float kDroneArmT     = 0.07f;
inline constexpr float kDroneMotorR   = 0.09f;
inline constexpr float kDroneMotorH   = 0.16f;
inline constexpr float kDronePropLen  = 0.72f;
inline constexpr float kDronePropW    = 0.08f;
inline constexpr float kDroneGearH    = 0.28f;     // landing legs: body underside above the pad

inline constexpr float kDroneHoverH     = 13.0f;   // climb (m); clears the atom and the trees
inline constexpr float kDroneClimbSec   = 3.5f;    // take-off or landing (s)
inline constexpr float kDroneMoveSec    = 1.6f;    // one horizontal step (s)
inline constexpr float kDroneStep       = 4.0f;    // metres per key press
inline constexpr float kDroneReturnSpeed = 4.0f;   // metres per second, flying home
inline constexpr float kRotorSpinUpSec  = 1.2f;    // rotors start / stop (s)
inline constexpr float kRotorSpeedDeg   = 900.0f;  // degrees per second at full power
inline constexpr float kDroneTiltPerMps = 4.0f;    // body tilt, degrees per (m/s)
inline constexpr float kDroneMaxTiltDeg = 20.0f;
inline constexpr float kResponsePerSec  = 8.0f;    // how quickly tilt and sticks follow (1/s)

// Flight area, fractions of the half-size: the front-left quarter of the plot.
inline constexpr float kFlightMinFx = -0.85f, kFlightMaxFx = -0.05f;
inline constexpr float kFlightMinFz =  0.34f, kFlightMaxFz =  0.84f;

// Keys (w a s d q e belong to the camera).
inline constexpr int kKeyTakeOff = 't';
inline constexpr int kKeyForward = 'i';
inline constexpr int kKeyBack    = 'k';
inline constexpr int kKeyLeft    = 'j';
inline constexpr int kKeyRight   = 'l';

// ---- Science museum (local frame: origin at the centre of the footprint) ---
// Two storeys. The long side faces the street (+z) and the entrance is in the
// middle of it. Upper floor: botanical museum under a half-cylinder glass roof.
// Ground floor: info table (left), suspended solar system
// (centre), three fossils, spiral stair (right), glass cases on every wall.
inline constexpr float kMuseumFz      = -0.600f;  // centre z, fraction of the half-depth
inline constexpr float kMuseumHalfL   = 18.0f;    // half length (x)
inline constexpr float kMuseumHalfD   = 10.0f;    // half depth (z)
inline constexpr float kMuseumWallT   = 0.5f;
inline constexpr float kMuseumBase    = 0.35f;    // top of the foundation = floor level
inline constexpr float kMuseumCeil1   = 5.85f;    // underside of the upper floor slab
inline constexpr float kMuseumSlab2T  = 0.40f;
inline constexpr float kMuseumFloor2  = kMuseumCeil1 + kMuseumSlab2T;       // 6.25
inline constexpr float kGlassWallH    = 3.2f;     // upper floor: glass walls
inline constexpr float kEaveY         = kMuseumFloor2 + kGlassWallH;  // vault springs here
inline constexpr float kMuseumWallH   = kMuseumFloor2 - kMuseumBase;  // solid ground floor
inline constexpr float kMuseumWallMidY = kMuseumBase + kMuseumWallH * 0.5f;
inline constexpr float kMuseumWallX   = kMuseumHalfL - kMuseumWallT * 0.5f;  // side wall centre
inline constexpr float kMuseumWallZ   = kMuseumHalfD - kMuseumWallT * 0.5f;  // front/back wall centre
inline constexpr float kMuseumInnerX  = kMuseumHalfL - kMuseumWallT;
inline constexpr float kMuseumInnerZ  = kMuseumHalfD - kMuseumWallT;

inline constexpr float kMuseumDoorW       = 5.0f;
inline constexpr float kMuseumDoorH       = 3.6f;
inline constexpr float kMuseumDoorOpenDeg = 80.0f;
inline constexpr float kMuseumCanopyW     = 8.0f;
inline constexpr float kMuseumCanopyD     = 3.8f;

// Ground-floor windows.
inline constexpr float kWindowW        = 2.4f;
inline constexpr float kWindowPitch    = 3.2f;
inline constexpr float kWindowLowY     = 4.4f;    // clerestory, centre
inline constexpr float kWindowLowH     = 2.0f;

// Interior layout (x is across the building; +x is the visitor's right).
inline constexpr float kInfoTableX     = -12.0f;  // circular information table (left)
inline constexpr float kStairX         = 12.0f;   // spiral staircase (right)

// Spiral staircase.
inline constexpr int   kStairSteps     = 30;
inline constexpr float kStairStepDeg   = 18.0f;   // angle between two steps
inline constexpr float kStairTreadDeg  = 22.0f;   // angular width of one tread
inline constexpr float kStairStartDeg  = 160.0f;  // first step faces the room centre
inline constexpr float kStairInnerR    = 0.30f;   // also the radius of the centre column
inline constexpr float kStairOuterR    = 2.0f;
inline constexpr float kStairTreadT    = 0.15f;
inline constexpr float kStairRise      = (kMuseumFloor2 - kMuseumBase) / kStairSteps;
inline constexpr float kStairRailH     = 0.95f;
inline constexpr float kStairHoleHalf  = 2.15f;   // opening in the upper floor

// Suspended solar system.
inline constexpr float kSolarY          = 4.4f;   // height of the orbital plane
inline constexpr float kSunRadius       = 0.9f;
inline constexpr int   kOrbitLineSegments = 64;

// Display cases (glass above a cabinet).
inline constexpr float kCaseW      = 2.2f;
inline constexpr float kCaseD      = 1.0f;
inline constexpr float kCaseBaseH  = 0.9f;
inline constexpr float kCaseGlassH = 1.7f;
inline constexpr int   kBackCases  = 12;          // along the back wall
inline constexpr int   kSideCases  = 5;           // along each side wall
inline constexpr int   kFrontCases = 4;           // each side of the door

// Fossil hall.
inline constexpr int   kRexVertebrae      = 24;
inline constexpr int   kRexRibPairs       = 7;
inline constexpr int   kAmmoniteSegments  = 54;
inline constexpr float kAmmoniteStepDeg   = 20.0f;
inline constexpr float kAmmoniteR0        = 0.18f;   // radius of the spiral's first segment
inline constexpr float kAmmoniteCentreY   = 2.4f;
inline constexpr int   kTrilobiteSegments = 11;

struct Rgb {
    float r, g, b;
};

// One fish: lane in the tank, loop period, starting phase and colour.
struct FishSpec {
    float x, y;        // offset from the tank centre / height above its floor
    float periodSec;   // there and back again
    float phaseRad;
    float scale;
    Rgb   color;
};
inline constexpr FishSpec kFish[] = {
    { 0.10f, 0.30f,  9.0f, 0.0f, 1.0f, {0.98f, 0.50f, 0.10f}},
    {-0.12f, 0.48f, 12.0f, 2.1f, 0.8f, {0.98f, 0.85f, 0.15f}},
    { 0.02f, 0.66f,  8.0f, 4.0f, 0.9f, {0.90f, 0.20f, 0.25f}},
    {-0.08f, 0.78f, 11.0f, 1.0f, 0.7f, {0.25f, 0.55f, 0.95f}},
    { 0.14f, 0.56f, 14.0f, 5.2f, 0.7f, {0.95f, 0.95f, 0.95f}},
};

// Crystals and rocks are chosen per case by index.
inline constexpr Rgb kCrystalColors[] = {
    {0.62f, 0.30f, 0.82f},  // amethyst
    {0.95f, 0.78f, 0.22f},  // citrine
    {0.95f, 0.55f, 0.70f},  // rose quartz
    {0.15f, 0.70f, 0.42f},  // emerald
    {0.35f, 0.80f, 0.85f},  // aquamarine
    {0.90f, 0.93f, 0.97f},  // clear quartz
    {0.80f, 0.12f, 0.20f},  // ruby
    {0.18f, 0.32f, 0.85f},  // sapphire
};
inline constexpr int kCrystalColorCount = sizeof(kCrystalColors) / sizeof(kCrystalColors[0]);

inline constexpr Rgb kRockColors[] = {
    {0.55f, 0.54f, 0.52f},  // granite
    {0.10f, 0.10f, 0.12f},  // obsidian
    {0.78f, 0.62f, 0.40f},  // sandstone
    {0.10f, 0.45f, 0.30f},  // malachite
    {0.25f, 0.26f, 0.28f},  // basalt
    {0.78f, 0.68f, 0.25f},  // pyrite
};
inline constexpr int kRockColorCount = sizeof(kRockColors) / sizeof(kRockColors[0]);

// One planet of the solar system model.
struct PlanetSpec {
    float orbit;      // orbit radius (m)
    float radius;     // planet radius (m)
    Rgb   color;
    float phaseDeg;   // where on its orbit the planet hangs
    bool  ring;
};
inline constexpr PlanetSpec kPlanets[] = {
    {1.5f, 0.12f, {0.62f, 0.58f, 0.55f},  20.0f, false},  // Mercury
    {2.1f, 0.20f, {0.90f, 0.75f, 0.45f}, 110.0f, false},  // Venus
    {2.8f, 0.22f, {0.20f, 0.45f, 0.85f}, 200.0f, false},  // Earth
    {3.4f, 0.16f, {0.80f, 0.35f, 0.20f}, 290.0f, false},  // Mars
    {4.4f, 0.52f, {0.85f, 0.68f, 0.50f},  45.0f, false},  // Jupiter
    {5.3f, 0.44f, {0.90f, 0.82f, 0.60f}, 150.0f, true },  // Saturn
    {6.0f, 0.30f, {0.55f, 0.80f, 0.85f}, 250.0f, false},  // Uranus
    {6.6f, 0.30f, {0.25f, 0.35f, 0.80f}, 330.0f, false},  // Neptune
};

// Fossil placement on the museum floor (yaw about y, degrees).
struct FossilPose {
    float x, z, yawDeg;
};
inline constexpr FossilPose kRexPose       = {-5.8f, -2.0f, 35.0f};
inline constexpr FossilPose kAmmonitePose  = { 5.8f, -4.8f, -20.0f};
inline constexpr FossilPose kTrilobitePose = { 5.2f,  4.2f, 15.0f};

// Plinth half-sizes (shared by drawing and colliders).
inline constexpr float kRexPlinthHalfX       = 1.6f;
inline constexpr float kRexPlinthHalfZ       = 4.2f;
inline constexpr float kAmmonitePlinthHalfX  = 1.2f;
inline constexpr float kAmmonitePlinthHalfZ  = 0.6f;
inline constexpr float kTrilobitePlinthHalfX = 1.3f;
inline constexpr float kTrilobitePlinthHalfZ = 2.2f;

// ---- Botanical museum (upper floor, museum frame, y = 0 on its floor) -----
inline constexpr float kVaultR        = kMuseumWallZ;   // half-cylinder glass roof (axis = x)
inline constexpr int   kVaultSegments = 12;
inline constexpr int   kVaultRibs     = 7;
inline constexpr float kFountainR     = 2.2f;
inline constexpr float kBedH          = 0.35f;          // planter height
inline constexpr float kRailH         = 1.05f;

// The stair arrives on a small landing that leads off the +x side of the hole.
inline constexpr float kLandingX0 = kStairX + 0.40f;
inline constexpr float kLandingX1 = kStairX + kStairHoleHalf;
inline constexpr float kLandingZ0 = -0.95f;
inline constexpr float kLandingZ1 =  0.35f;

// ---- Phase 2: proximity doors ----------------------------------------------
inline constexpr float kDoorOpenDist      = 10.0f;  // viewer closer than this: open (m)
inline constexpr float kDoorCloseDist     = 11.0f;  // farther than this: close (m)
inline constexpr float kDoorMoveSec       = 1.2f;   // fully closed <-> fully open (s)
inline constexpr float kDoorSensorHeight  = 4.0f;   // ignores a viewer on an upper floor (m)
inline constexpr float kPlanDoorThickness = 0.06f;

inline constexpr float kSlideTravel    = 2.3f;      // how far each museum leaf moves (m)
inline constexpr float kSlideZ         = kMuseumHalfD + 0.14f;  // just in front of the wall
inline constexpr float kSlideFrameW    = 0.10f;
inline constexpr float kSlideFrameD    = 0.06f;

enum class Plant { Cactus, Tropical, Flower, Carnivorous };

struct BedSpec {
    float x, z, w, d;   // centre and size on the floor
    Plant plant;
};
// Four plant families, one per quarter: a long bed along the wall and an
// island, with the walkway running between them.
inline constexpr BedSpec kBeds[] = {
    {-9.2f, -7.9f, 15.4f, 2.6f, Plant::Cactus},      {-5.8f, -3.0f, 4.0f, 2.0f, Plant::Cactus},
    { 9.2f, -7.9f, 15.4f, 2.6f, Plant::Tropical},    { 5.8f, -3.0f, 4.0f, 2.0f, Plant::Tropical},
    {-9.2f,  7.9f, 15.4f, 2.6f, Plant::Flower},      {-5.8f,  3.0f, 4.0f, 2.0f, Plant::Flower},
    { 9.2f,  7.9f, 15.4f, 2.6f, Plant::Carnivorous}, { 5.8f,  3.0f, 4.0f, 2.0f, Plant::Carnivorous},
};

// How densely each family is planted. Rows run along the bed; a plant is
// never placed closer than edgeX to the short ends of the soil. Tune these
// first if `check` reports too many vertices.
struct FamilyStyle {
    float spacing;     // distance between plants along a row (m)
    int   rows;        // rows across the bed
    float edgeX;       // clear soil kept at both ends of the bed (m)
    float aisleShift;  // single-row beds: move the row towards the aisle (m)
};
inline constexpr FamilyStyle kFamilyStyles[] = {
    {2.45f, 2, 0.70f, 0.0f},   // Cactus
    {2.00f, 1, 1.50f, 0.3f},   // Tropical (wide crowns: keep them off the glass)
    {1.35f, 1, 0.35f, 0.0f},   // Flower (fewer instances to stay within the vertex budget)
    {2.55f, 1, 0.50f, 0.0f},   // Carnivorous
};
inline constexpr float kBedEdgeZ = 0.45f;   // clear soil along the long sides

// ---- Botanical museum: picture signs ---------------------------------------
// Every sign shows one picture from the team folder. Drop the image into
// assets/ using the file name listed here; until then a plain panel is drawn.
// The first four are the family labels (index = Plant enum), then the
// free-standing botany / wildlife panels.
inline constexpr const char* kSignImages[] = {
    "assets/sign_cactus.png",       "assets/sign_tropical.png",
    "assets/sign_flower.png",       "assets/sign_carnivorous.png",
    "assets/info_botany_1.jpg",     "assets/info_botany_2.png",
    "assets/info_botany_3.jpg",
    "assets/info_wildlife_1.png",   "assets/info_wildlife_2.jpg",
};
inline constexpr int kSignImageCount = sizeof(kSignImages) / sizeof(kSignImages[0]);

// Low tilted label at the aisle side of every bed.
inline constexpr float kBedSignW       = 1.0f;
inline constexpr float kBedSignH       = 0.7f;
inline constexpr float kBedSignLegH    = 0.55f;
inline constexpr float kBedSignTiltDeg = 30.0f;
inline constexpr float kBedSignGap     = 0.55f;   // from the kerb to the sign

// Upright panel at reading height, standing in the open floor space.
inline constexpr float kInfoSignW    = 1.3f;
inline constexpr float kInfoSignH    = 1.0f;
inline constexpr float kInfoSignLegH = 0.7f;      // board bottom; top is about eye height

struct InfoSignSpec {
    int   image;        // index into kSignImages
    float x, z;         // museum frame, on the upper floor
    float yawDeg;       // faces +z at 0
};
inline constexpr InfoSignSpec kInfoSigns[] = {
    {4, -16.1f, -3.4f,  90.0f}, {7, -16.1f,  3.4f,  90.0f},   // west wall
    {5, -11.5f, -4.6f,   0.0f}, {8, -11.5f,  4.6f, 180.0f},   // west hall
    {6,  16.3f, -4.2f, -90.0f},                               // by the stair landing
};

// Where the label of a bed stands: just outside the kerb, on the side that
// faces the middle of the hall, turned to face the visitor.
struct SignPose {
    float x, z, yawDeg;
};
// Only the long bed of each family carries a label; the island beside it
// belongs to the same family.
inline bool hasBedSign(const BedSpec& bed) {
    return bed.w > 10.0f;
}
inline SignPose bedSignPose(const BedSpec& bed) {
    const float towardsAisle = (bed.z < 0.0f) ? 1.0f : -1.0f;
    return {bed.x, bed.z + towardsAisle * (bed.d * 0.5f + kBedSignGap),
            towardsAisle > 0.0f ? 0.0f : 180.0f};
}

// Guard rail round the stair opening (centre x/z and half sizes, museum frame).
// The gap in the +x side is where the landing steps onto the floor.
struct RailSpec {
    float x, z, hx, hz;
};
inline constexpr float kHoleEdge = kStairHoleHalf + 0.05f;
inline constexpr RailSpec kRails[] = {
    {kStairX, -kHoleEdge, kHoleEdge, 0.05f},
    {kStairX,  kHoleEdge, kHoleEdge, 0.05f},
    {kStairX - kHoleEdge, 0.0f, 0.05f, kHoleEdge},
    {kStairX + kHoleEdge, (-kHoleEdge - 1.1f) * 0.5f, 0.05f, (kHoleEdge - 1.1f) * 0.5f},
    {kStairX + kHoleEdge, ( kHoleEdge + 0.4f) * 0.5f, 0.05f, (kHoleEdge - 0.4f) * 0.5f},
    {(kLandingX0 + kLandingX1) * 0.5f, kLandingZ1 + 0.05f,            // landing side
     (kLandingX1 - kLandingX0) * 0.5f, 0.05f},
};

// ---- Cafe paintings (cafe frame) ------------------------------------------
struct PaintingSpec {
    const char* file;       // picture inside the team folder
    float x, y, z, yawDeg;  // centre on the inner wall face, facing the room
    float w, h;             // picture size without the frame
};
inline constexpr float kArtBackZ = -kCafeHalfD + kCafeWallT + 0.06f;
inline constexpr float kArtSideX =  kCafeHalfW - kCafeWallT - 0.06f;
inline constexpr PaintingSpec kPaintings[] = {
    {"assets/painting1.jpg", -5.5f, 2.7f, kArtBackZ,   0.0f, 2.4f, 1.8f},
    {"assets/painting2.png",  0.0f, 3.4f, kArtBackZ,   0.0f, 3.2f, 2.4f},
    {"assets/painting3.png",  5.5f, 2.7f, kArtBackZ,   0.0f, 2.4f, 1.8f},
    {"assets/painting4.jpg", -kArtSideX, 2.6f, -2.5f,  90.0f, 2.4f, 1.8f},
    {"assets/painting5.png", -kArtSideX, 2.6f,  2.5f,  90.0f, 2.4f, 1.8f},
    {"assets/painting6.png",  kArtSideX, 2.6f, -2.5f, -90.0f, 2.4f, 1.8f},
    {"assets/painting7.png",  kArtSideX, 2.6f,  2.5f, -90.0f, 2.4f, 1.8f},
};
inline constexpr int kPaintingCount = sizeof(kPaintings) / sizeof(kPaintings[0]);

// ===========================================================================
// Phase 2 additions: particle fountain, Bezier butterflies, lawn sprinklers
// ===========================================================================

// A closed interval of random values.
struct Range {
    float lo, hi;
};

// ---- Particle systems (shared) ----------------------------------------------
inline constexpr float kGravity          = 9.81f;   // m/s^2, pulls along -y
inline constexpr float kParticleMaxDt    = 0.05f;   // s, longest Euler step (frame hitches)
inline constexpr float kParticleWarmupSec = 1.5f;   // s simulated by reset(), so no empty start
inline constexpr float kParticleWarmupStep = 1.0f / 60.0f;  // s, step of that warm-up

// ---- Fountain on the upper floor (museum frame, y = 0 on the upper floor) ----
// The basin and bowl are static geometry in Botanical.cpp; the water is particles.
inline constexpr float kFountainNozzleY = 1.72f;    // m, just above the centre sphere (its top is 1.70)
inline constexpr float kFountainWaterY  = 0.45f;    // m, water surface of the basin
inline constexpr int   kFountainPool    = 260;      // particles that can exist at once
inline constexpr float kFountainRate    = 150.0f;   // particles born per second
inline constexpr Range kFountainSpeed   = {3.4f, 4.2f};     // m/s
inline constexpr Range kFountainElevDeg = {68.0f, 85.0f};   // above the horizon
inline constexpr Range kFountainLifeSec = {1.2f, 1.7f};     // s
inline constexpr float kFountainDrag    = 0.25f;    // 1/s, acceleration = -drag * velocity
inline constexpr float kFountainDraftX  = 0.10f;    // m/s^2, faint draught under the vault
inline constexpr float kFountainDraftZ  = 0.05f;    // m/s^2
inline constexpr float kFountainDropStart = 0.045f; // m, half-size of a new droplet
inline constexpr float kFountainDropEnd   = 0.020f; // m, half-size of an old droplet
inline constexpr unsigned kFountainSeed = 1201u;
inline constexpr Rgb kWaterYoung = {0.85f, 0.95f, 1.00f};   // fresh spray: pale
inline constexpr Rgb kWaterOld   = {0.20f, 0.50f, 0.90f};   // old spray: deeper blue

// ---- Butterflies on the upper floor (museum frame) --------------------------
inline constexpr int   kButterflyCount   = 5;
inline constexpr int   kButterflyAnchors = 6;       // anchors per loop = Bezier segments
inline constexpr float kButterflySegmentSec = 5.0f; // s to fly one Bezier segment
inline constexpr float kButterflyWingLen = 0.20f;   // m, hinge to wing tip
inline constexpr float kButterflyFlapHz  = 5.0f;    // wing beats per second
inline constexpr float kButterflyFlapMidDeg = 15.0f;  // wing angle at mid-beat, above horizontal
inline constexpr float kButterflyFlapAmpDeg = 50.0f;  // swing either side of that
inline constexpr float kButterflyBobM    = 0.03f;   // m, body rises a little on each beat
inline constexpr int   kKeyButterflyPaths = 'b';    // shows / hides curves and control polygons

// Radius factor of anchor i of a loop: makes every loop an irregular curve, not an ellipse.
inline constexpr float kLoopWobble[kButterflyAnchors] = {1.0f, 0.82f, 1.12f, 0.90f, 1.15f, 0.88f};

struct ButterflySpec {
    float cx, cy, cz;     // centre of the loop (m)
    float rx, rz;         // loop half-sizes along x and z (m)
    float climbM;         // height change along the loop (m)
    int   wobbleShift;    // which kLoopWobble entry anchor 0 uses
    float startSeg;       // starting place on the loop, in segments
    float flapPhaseRad;   // wing-beat phase
    Rgb   wing, spot;
};
// Two loops over the flower and carnivorous beds, two along the back aisle,
// one round the fountain (the spray column is only 1.7 m wide).
inline constexpr ButterflySpec kButterflies[kButterflyCount] = {
    {-8.6f, 1.9f,  5.3f, 7.0f, 2.6f, 0.30f, 0, 0.0f, 0.0f, {0.98f, 0.55f, 0.10f}, {0.20f, 0.10f, 0.08f}},
    { 8.6f, 2.2f,  5.3f, 7.0f, 2.6f, 0.30f, 2, 2.5f, 1.3f, {0.25f, 0.55f, 0.95f}, {0.95f, 0.95f, 1.00f}},
    {-8.6f, 2.5f, -5.3f, 7.5f, 1.5f, 0.35f, 4, 4.0f, 2.6f, {0.95f, 0.85f, 0.15f}, {0.60f, 0.25f, 0.10f}},
    { 8.6f, 2.7f, -5.3f, 7.5f, 1.5f, 0.35f, 1, 1.0f, 3.9f, {0.90f, 0.30f, 0.55f}, {0.98f, 0.85f, 0.90f}},
    { 0.0f, 2.9f,  0.0f, 5.8f, 4.8f, 0.35f, 3, 3.0f, 5.2f, {0.60f, 0.35f, 0.85f}, {0.95f, 0.80f, 0.30f}},
};

// Debug overlay (key 'b').
inline constexpr int   kPathSamplesPerSegment = 24;
inline constexpr float kPathPointSize = 6.0f;

// ---- Lawn sprinklers (plot frame) ------------------------------------------
struct SprinklerSpec {
    float fx, fz;         // position, fractions of the half-size
    float startDeg;       // head angle at the start
};
inline constexpr SprinklerSpec kSprinklers[] = {
    // Each one stands in the middle of a lawn cell between two tree columns
    // (x = +-25 m and +-37 m) and two tree rows (z = 27 m, 36 m, 45 m).
    { 0.775f, 0.63f,   0.0f},    // front right lawn
    { 0.775f, 0.81f,  90.0f},
    {-0.775f, 0.63f, 180.0f},    // front left lawn
    {-0.775f, 0.81f, 270.0f},
};
inline constexpr int   kSprinklerCount = sizeof(kSprinklers) / sizeof(kSprinklers[0]);
inline constexpr float kSprinklerBaseH   = 0.30f;   // m, riser pipe
inline constexpr float kSprinklerBaseR   = 0.09f;   // m
inline constexpr float kSprinklerHeadY   = 0.36f;   // m, nozzle height above the grass
inline constexpr float kSprinklerArmLen  = 0.22f;   // m
inline constexpr float kSprinklerSpinDegPerSec = 60.0f;   // head turns once in 6 s
inline constexpr int   kSprinklerNozzles = 2;       // two opposite arms
inline constexpr int   kSprinklerPool    = 90;
inline constexpr float kSprinklerRate    = 45.0f;   // particles per second per head
inline constexpr Range kSprinklerSpeed   = {5.5f, 7.0f};    // m/s
inline constexpr Range kSprinklerElevDeg = {32.0f, 44.0f};  // above the horizon
inline constexpr Range kSprinklerScatterDeg = {-5.0f, 5.0f};  // sideways scatter round the arm
inline constexpr Range kSprinklerLifeSec = {0.9f, 1.4f};    // s
inline constexpr float kSprinklerDrag    = 0.35f;   // 1/s
inline constexpr float kSprinklerWindX   = 0.80f;   // m/s^2, breeze over the lawn
inline constexpr float kSprinklerWindZ   = 0.30f;   // m/s^2
inline constexpr float kSprinklerGroundY = 0.02f;   // m, drops die when they reach the grass
inline constexpr float kSprinklerDropStart = 0.040f;  // m, half-size of a new droplet
inline constexpr float kSprinklerDropEnd   = 0.015f;  // m
inline constexpr float kSprinklerColliderHalf = 0.15f;
inline constexpr unsigned kSprinklerSeed = 7000u;


// ===========================================================================
// Phase 2 additions: neat tree rows, lawn details and falling tree seeds
// ===========================================================================

// ---- Tree geometry (shared by drawing, colliders and seeds) -----------------
inline constexpr float kTreeTrunkR        = 0.15f;
inline constexpr float kTreeTrunkH        = 1.8f;
inline constexpr float kTreeCanopyY       = 2.8f;   // canopy centre (m, before the tree's scale)
inline constexpr float kTreeCanopyR       = 1.2f;
inline constexpr float kTreeCanopyStretch = 1.3f;   // canopy is taller than wide
inline constexpr float kTreeColliderHalf  = 0.3f;
inline constexpr float kTreeColliderH     = 3.0f;
inline constexpr float kTreePitR          = 0.85f;  // mulch disc round the trunk (m, before scale)

// ---- Neat tree layout --------------------------------------------------------
// Trees stand in straight rows with equal spacing. A row runs from (fx0, fz0)
// to (fx1, fz1), fractions of the plot half-size, with `count` trees on it.
// Every tree is then tested against the buildings, paths, plazas, benches,
// the drone gear and the sprinklers; one that would stand in the way is left out.
struct TreeRow {
    float fx0, fz0, fx1, fz1;
    int   count;
    float scale;
};
inline constexpr TreeRow kTreeRows[] = {
    {-0.900f, -0.92f,  0.900f, -0.92f,  9, 1.2f},   // back row, behind the museum
    {-0.925f, -0.72f, -0.925f,  0.90f, 10, 1.1f},   // left edge
    { 0.925f, -0.72f,  0.925f,  0.90f, 10, 1.1f},   // right edge
    {-0.625f, -0.72f, -0.625f,  0.90f, 10, 1.0f},   // left inner column
    { 0.625f, -0.72f,  0.625f,  0.90f, 10, 1.0f},   // right inner column
    {-0.160f,  0.16f, -0.160f,  0.00f,  2, 0.9f},   // pair of trees flanking the main walkway
    { 0.160f,  0.16f,  0.160f,  0.00f,  2, 0.9f},
};
inline constexpr float kTreeClearance   = 1.6f;   // m kept free round paths, plazas and buildings
inline constexpr float kBenchKeepout    = 1.4f;   // m round a bench centre
inline constexpr float kSprinklerKeepout = 3.0f;  // m round a sprinkler head
inline constexpr float kConsoleKeepout  = 2.2f;   // m round the drone console

// ---- Plazas that were literals in Grounds.cpp (named so the tree layout can use them) ----
inline constexpr float kBackPlazaW         = 18.0f;
inline constexpr float kBackPlazaD         = 7.0f;
inline constexpr float kMuseumForecourtW   = 14.0f;
inline constexpr float kMuseumForecourtD   = 6.0f;
inline constexpr float kMuseumForecourtOff = 3.0f;   // m from the front wall to the forecourt centre
inline constexpr float kCafeAwningReach    = 3.0f;   // m the cafe's awning and terrace posts reach past its front wall

// ---- Lawn details -------------------------------------------------------------
inline constexpr float kStripeWidth = 4.0f;       // m, mown stripes along the main axis
inline constexpr float kKerbW       = 0.12f;      // m, edging along the walkways
inline constexpr float kKerbH       = 0.08f;
inline constexpr float kKerbGapZ    = 0.5f;       // m kept between a kerb and a plaza or crossing

// ---- Falling tree seeds (helicopter seeds) ----------------------------------
inline constexpr int   kSeedPool        = 64;       // seeds in the air or on the grass at once
inline constexpr Range kSeedIntervalSec = {2.5f, 6.0f};   // s between two seeds of one tree
inline constexpr float kSeedLifeSec     = 3.0f;     // s from release until it has vanished
inline constexpr float kSeedSinkSec     = 0.4f;     // s at the end of that life spent sinking into the grass
inline constexpr float kSeedReleaseY    = 1.7f;     // release height = this * tree scale (m)
inline constexpr float kSeedReleaseDisc = 0.6f;     // release radius = this * canopy radius
inline constexpr float kSeedDrag        = 12.0f;    // 1/s: terminal fall speed = gravity / drag = 0.8 m/s
inline constexpr float kSeedWindX       = 2.0f;     // m/s^2: breeze, drift = wind / drag
inline constexpr float kSeedWindZ       = 0.8f;     // m/s^2
inline constexpr float kSeedKick        = 0.25f;    // m/s: random sideways start speed
inline constexpr Range kSeedSpinDegPerSec = {720.0f, 1080.0f};   // helicopter spin while falling
inline constexpr float kSeedRestY       = 0.05f;    // m, where a landed seed lies
inline constexpr float kSeedSunkY       = -0.03f;   // m, below the grass: hidden
inline constexpr float kSeedNutR        = 0.012f;   // m
inline constexpr float kSeedWingLen     = 0.09f;    // m
inline constexpr float kSeedWingRoot    = 0.008f;   // m, half width at the nut
inline constexpr float kSeedWingTip     = 0.020f;   // m, half width at the tip
inline constexpr float kSeedPitchDeg    = 12.0f;    // blade pitch
inline constexpr float kPlotEdgeMargin  = 0.3f;     // m, seeds are kept this far inside the plot
inline constexpr unsigned kSeedRandomSeed = 4242u;
inline constexpr Rgb kSeedNut  = {0.42f, 0.28f, 0.14f};
inline constexpr Rgb kSeedWing = {0.82f, 0.68f, 0.38f};


}  // namespace team02
