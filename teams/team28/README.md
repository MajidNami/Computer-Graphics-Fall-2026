# team28 · Car Factory

## Members

| Name | Student ID | GitHub login |
|---|---|---|
| AmirHossein Motaghian | 40131043 | amirhossein2831 |
| Mobin Zaki | 40131017 | MobinZ16 |

## Place

- Plot: EN-4, Energy and Industry district, 80 × 100 m
- Place from `city/places.json`: `car-factory`
- The plot is an automobile production campus. The entrance drive leads from the street gate to the assembly hall. A marked crossing connects the paint shop and administration office, and outer service paths link back to the loading yards. Near the gate, visitors can see a finished car and a robot display beside the drive, across from a canopy and parking area.

## Site plan

The following plan, Phase 1 checklist, transform experiments and validation numbers document the merged Phase 1 baseline. The Phase 2 additions are described in a separate section below.

![Labeled overhead map of the EN-4 car factory](report/plan.jpg)

The main drive meets the assembly hall's roll-up door at local `z = -8 m`. At `z = 20–24 m`, the crossing connects to the paint shop and office approaches, which end at their front façades (`z = 17.5 m` and `z = 14 m`). Separate spurs reach the display and the canopy. The loading pads repeat on a 10 m grid in the rear yards; marked parking, planted islands and the central drive break up the rest of the site.

For Table 1, row 1, a separate check of the footprints on a 0.5 m grid found a largest empty axis-aligned square of **12 × 12 m**. This treated plain grass and gravel as empty and counted only buildings, paths, parking, loading pads, display areas and planted beds as occupied. CityLab checks boundaries and gate access, not empty-area coverage.

## Phase 1 checklist

All functions below are in [`src/MyZone.cpp`](src/MyZone.cpp).

| Table 1 requirement | Implementation |
|---|---|
| Ground and paths | Full 80 × 100 m plot with connected approaches and distinct uses; see the site plan and `drawScene`, `pedestrianNetwork`, `logisticsYards`, `parking` and `landscape`. |
| Main structures | `assemblyHall`, `paintShop` and `office` each have at least eight modeled parts. Their main volumes stand 16 m, 10 m and 6 m high, respectively. |
| Landmark | `robotLandmark` has eight modeled parts above a pedestal and reaches 11.25 m above ground. It faces the gate. |
| Transformations | `box` uses translation, rotation and non-uniform scale for building walls, roofs and doors. `robotLandmark` turns the arms about Z and the lower strut about X. |
| Pivot rotation | `hingedDoor` rotates two doors by ±28° around their off-center hinge points. |
| Reuse | `tree` (16 instances), `lamp` (8) and `crate` (32) are placed by loops with varied positions, rotations and, for trees, scales. |
| Custom meshes | `carBody` is a closed 12-triangle mesh. `sawRoof` is a closed six-quad wedge used on the canopy. |
| Hierarchy | `assemblyHall` has three bays with 48 window pieces across the front and back, plus nine two-part machine assemblies. |

## Math in code

In `visitorDisplay`, the car body uses `M = T(12, 0.86, 35.65) · R_y(-12°)`. The rightmost factor acts first: the car turns about its own Y axis, then the translation positions it on the display. Each door adds `T(p) · R_y(side × 28°) · T(-p)` in car-local space, where `p = (0.85, 0.45, side × 0.87)` and `side` is `-1` or `+1`. The first operation on a vertex subtracts the hinge position; the last adds it back, so the hinge itself stays fixed.

### Manual vertex check

Take vertex `v[6] = (1.55, 1.00, 0.75)` from `carBody`. For `θ = -12°`, `cos θ ≈ 0.978148` and `sin θ ≈ -0.207912`:

1. Rotate: `x′ = 1.55 cos θ + 0.75 sin θ ≈ 1.360195`, `y′ = 1.00`, `z′ = -1.55 sin θ + 0.75 cos θ ≈ 1.055874`.
2. Translate: `(x′ + 12, y′ + 0.86, z′ + 35.65) ≈ (13.360195, 1.86, 36.705874)` in plot coordinates.

![Cyan debug sphere centered on the calculated car-body vertex](report/vertex.jpg)

The cyan sphere was drawn directly at the calculated plot coordinates, outside the car's transform. It was removed after the screenshot.

### Transform-order experiment

| Before: `T · R_y` (submitted) | After swapping: `R_y · T` (experiment only) |
|---|---|
| ![Car on its display platform](report/order-before.jpg) | ![Car displaced toward the drive after swapping the transforms](report/order-after.jpg) |

With `T · R_y`, the car rotates in place before it is moved onto the platform. With `R_y · T`, the translation is also rotated about the plot origin, bringing the car toward the drive while the pedestal and robot stay put. Both screenshots use the same camera. The submitted code keeps `T · R_y`.

### Assembly hall hierarchy

```text
Assembly hall root: T(0, 0, -22)
├── Shell, roof and roll-up door: hall-local transforms
└── Bay i = -1, 0, 1: T(9i, 0, 0)
    ├── Front/rear window pieces: T(xj, 9, ±14.15) · S(size)
    │   xj = (j - 1.5) × 2.15, j = 0…3; trim is offset 0.07 m in -Z
    └── Machine station k = -1, 0, 1: T(3k, 2, 3i)
        ├── Body: S(2.4, 4, 2)
        └── Trim: T(0, 2.1, 1.05) · S(1.4, 1.1, 0.08)
```

Moving the hall root carries all bay, window and machine transforms with it.

## Validation status

Staff registered `team28` for `car-factory`. `python3 tools/citylab.py check team28` now runs on **EN-4** and passes. The accompanying lint run reports no rule violations.

## Phases

| Phase | What we built | Status |
|---|---|---|
| 1 | Car-factory campus, custom meshes, hierarchy and reusable parts | Implemented |
| 2 | Inspection track, robot arm, eased doors and shutter, synchronized barrier and wheels, cargo lifts, welding sparks | Implemented |
| 3 | | |

## Keys

| Key | Action |
|---|---|
| `o` | Open/close the display car's doors; press again to reverse the current transition. |
| `p` | Toggle the inspection path, control polygon, control points and midpoint marker. |
| `F8` | Standard CityLab reset: restore all motion and hide the debug overlay. |

Use the keys while on or near EN-4.

## Sources and licences

No third-party models, textures or images are included in this team folder. The report images are captures of the factory running in the [course-provided CityLab project](https://github.com/MajidNami/Computer-Graphics-Fall-2026), which also provides the SDK and surrounding city. The [project README](../../README.md) lists the licences for its bundled dependencies. The course-provided `assets/README.md` is a template, not an imported asset.

## Contributions and AI tools

- **AmirHossein Motaghian (`amirhossein2831`):** Worked jointly with Mobin on the factory design, implementation, testing and review. AmirHossein handled the Git commits and PR submission through his GitHub account and coordinated the EN-4 registration with course staff.
- **Mobin Zaki (`MobinZ16`):** Worked jointly with AmirHossein on the factory design, implementation, testing and review. The work was collaborative rather than divided into separately owned components.
- **OpenCode (AI coding assistant):** Used to automate parts of the workflow, speed up implementation and testing, and help prepare screenshots and the report. Both teammates checked the implementation and reviewed the resulting scene and checker output.

## Verified screenshots

- [Front view](report/front.jpg)
- [Aerial view](report/aerial.jpg)
- [Street view at visitor eye height](report/street.jpg)
- [Night view](report/night.jpg)
- [Robot landmark close-up](report/landmark.jpg)

## Local checker result

On **EN-4**: **PASS (0 failures, 0 warnings)**. The plot drew 22,032 of the allowed 100,000 vertices per frame. All vertices stayed within bounds, the 10 m gate was open, and OpenGL state was balanced.

# Phase 2 · Animate the Plot

## Design and minimum requirements

The existing factory remains in place. A dedicated inspection track in the front-right grounds demonstrates a finished vehicle without crossing the visitor drive. A roadside robotic arm handles a stamped panel beside the assembly hall, a welding workcell produces sparks, and the rear cargo platforms demonstrate loading. The original visitor car's doors and hall shutter are now dynamic. Static geometry is still compiled once into a display list. `Animation.h` contains the time-dependent state and mathematics; `MyZone.cpp` contains the drawing functions and the `Zone` callbacks.

| Phase 2 Table 1 item | Value and code |
|---|---|
| Moving elements | Eight distinct elements listed below across the entrance/inspection area, assembly yard and rear loading yard; the car and shutter are visible from the gate. |
| Hierarchy | `industrialArm`, root → shoulder → elbow → gripper; shoulder excursion 37°, elbow 52°, both moving during the cycle. |
| Easing | `DoorMotion` (1.6 s, keyboard, 67° hinge rotation), `shutterOpening` (2.5 s, timed); also used in `ArmCycle` and `barrierAngle`. |
| Bézier | `InspectionTrack`, eight cubic segments, approximately 60.26 m, all eight joins including closure C1; `inspectionCar` aligns +X to the derivative; `p` toggles `trackOverlay`. |
| Particles | `WeldingSparks`, 160 simultaneous particles, explicit Euler, gravity and constant wind, randomized emission parameters and age-dependent color/trail length. |
| Phase 1 integration | Three buildings, landmark, two hinged doors, custom meshes and hall hierarchy retained. 13 trees, 8 lamps and 32 crates (8 on lifts) continue to reuse geometry. The track and workcell add occupied areas while the gate and paths stay clear. A repeated 0.5 m footprint check found a largest empty axis-aligned square of 12 × 12 m even without counting the new track. `reset` restores the animation state and random seed. |

## Moving elements

| Element | Purpose | Motion and parameters | Trigger | Animation principle |
|---|---|---|---|---|
| Industrial arm | Moves a stamped panel for inspection | Shoulder −55° to −18°; elbow −76° to −24°; 8 s cycle | Time/keyframe file | Arc motion, slow in/out; linked joints |
| Inspection car | Finished-vehicle test drive | 5 m/s, 60.26 m closed track | Continuous | Smooth arcs |
| Four car wheels | Visible rolling | −v/r radians per second; radius 0.216 m after scale | Car travel | Follow-through / coordinated rotation |
| Display doors | Visitor demonstration | 5° to 72°, 1.6 s in either direction | `o` | Slow in/out, arcs |
| Track barrier | Clears the inspection route before the car arrives | 0–90°, starts opening 9 m ahead of the crossing and is fully open 4 m ahead | Car distance | Anticipation |
| Assembly shutter | Shows the loading bay opening | 4.8 m opening, 2.5 s rise, 2.5 s hold, 2.5 s close, 2.5 s hold | Time | Slow in/out |
| Four cargo lifts | Move parts to loading height | 0.75 ± 0.55 m, period 6 s, phases 0, π/2, π, 3π/2 | Continuous | Periodic motion |
| Welding sparks | Show active metalwork | 160 particles, 0.35–0.50 s lifetime | Continuous | Ballistic arcs and fading trails |

The car's heading is derived from the tangent; its wheel rotation uses the same traveled distance as the car position. The barrier's eased rotation is tied to distance along the curve, so it opens before the car arrives and closes after it clears the crossing. These are two coordinated pairs. The arm's short links and bounded joint angles keep its sweep between the paint shop and entrance drive.

## Math in code — inspection track

`InspectionTrack::build` converts a closed uniform Catmull–Rom spline through eight waypoints to cubic Bézier segments. The following coordinates are plot-local `(x,z)` in metres; every control point has `y = 0.15 m`. This centerline is above the road surface at `y = 0.045 m`; vehicle rendering places the wheels on the surface.

For consecutive waypoints `A, B, C, D`, the segment from B to C has controls `P0=B`, `P1=B+(C−A)/6`, `P2=C−(D−B)/6`, `P3=C`. Indices wrap around the closed loop. For segment 0, `A=(19,31)`, `B=(23,26)`, `C=(31,26)`, `D=(36,31)`, giving `P1=(25,151/6)` and `P2=(173/6,151/6)`.

| Segment | P0 | P1 | P2 | P3 | End derivative = next start derivative |
|---|---|---|---|---|---|
| 0 | (23,26) | (25,25.1667) | (28.8333,25.1667) | (31,26) | (6.5,2.5) |
| 1 | (31,26) | (33.1667,26.8333) | (35.1667,28.8333) | (36,31) | (2.5,6.5) |
| 2 | (36,31) | (36.8333,33.1667) | (36.8333,36.8333) | (36,39) | (−2.5,6.5) |
| 3 | (36,39) | (35.1667,41.1667) | (33.1667,43.1667) | (31,44) | (−6.5,2.5) |
| 4 | (31,44) | (28.8333,44.8333) | (25,44.8333) | (23,44) | (−6,−2.5) |
| 5 | (23,44) | (21,43.1667) | (19.6667,41.1667) | (19,39) | (−2,−6.5) |
| 6 | (19,39) | (18.3333,36.8333) | (18.3333,33.1667) | (19,31) | (2,−6.5) |
| 7 | (19,31) | (19.6667,28.8333) | (21,26.8333) | (23,26) | (6,−2.5) |

The shared endpoint gives C0. The final column lists both `3(P3−P2)` and `3(Q1−Q0)` for each join, evaluated using the unrounded controls, proving C1 including segment 7 → 0. `Cubic::point` uses Bernstein polynomials; `Cubic::tangent` evaluates their analytic derivative. With the car's front along local +X, its yaw is `atan2(−B′z,B′x)`.

### de Casteljau midpoint (segment 0)

At `t=0.5`, each interpolation is the average of its endpoints:

- First level: `(24,307/12)`, `(323/12,151/6)`, `(359/12,307/12)`.
- Second level: `(611/24,609/24)`, `(682/24,609/24)`.
- Third level: `(1293/48,609/24) = (26.9375,25.375)`.

The Y coordinate remains 0.15 at every interpolation. Thus `B(0.5) = (26.9375,0.15,25.375)`. `trackOverlay` independently places the white sphere at exactly those plot-local coordinates. Cyan is the Bézier curve/waypoints; yellow is the control polygon/handles (raised slightly to distinguish them from the curve).

![Inspection route, control polygon and white midpoint sphere](report/p2-curve.jpg)

### Constant-speed comparison (bonus)

The initialization samples 128 chords per segment and accumulates their lengths into a lookup table. Runtime uses `s = (s + 5 Δt) mod L` and a binary search plus linear interpolation in the table to obtain the segment parameter. This approximates inverse arc length; no ready-made spline function is used. At equal parameter increments for the same lap duration, sampled speed varied from 4.265 to 5.896 m/s. With arc-length lookup, 2,000 sampled 0.01 s steps measured approximately 4.994–5.003 m/s. The lap takes about 12.05 s. Wheel angle integrates distance divided by the scaled radius `0.36 × 0.6 = 0.216 m`.

## Easing

`ease(u) = 3u² − 2u³`, for clamped `u = elapsed / duration`. Its derivative `6u − 6u²` equals zero at both `u=0` and `u=1`, so the interpolation starts and ends with zero speed. A door angle is `a + (b−a) ease(u)`. `DoorMotion::toggle` records the current angle as the next starting value, changes the target and resets elapsed time; reversing midway does not jump in position. The door's local hinge transform retains `T(p) · R_y(side × angle) · T(−p)` from Phase 1, with the pivot now at `(0.85,0.45,side × 1.04)` and a short physical bracket to keep the rotating slab clear of the tapered body. The timed shutter uses the same easing for its opening and closing strokes.

| Doors opened with `o` | After `F8` |
|---|---|
| ![Open doors](report/p2-doors-open.jpg) | ![Reset doors](report/p2-doors-reset.jpg) |

## Particle system

In `Spark::step`, explicit Euler uses `p_next = p + v Δt`, then `v_next = v + a Δt`, and `age_next = age + Δt`. Gravity is `(0,−9.81,0)` m/s² and constant wind is `(0.8,0,0.35)` m/s², so total acceleration is `(0.8,−9.81,0.35)`. The emitter at `(-10.5,1.65,-3)` randomizes azimuth 0–180° toward +Z (away from the welding torch), elevation 55–75°, speed 3.5–5 m/s and lifetime 0.35–0.50 s. The fixed pool of 160 particles recycles each expired spark, with staggered initial ages and a deterministic seed for F8. The normalized remaining life controls streak length and changes the color from yellow-white toward red.

For a representative valid emission `p0=(-10.5,1.65,-3)`, `v0=(2,4,0)` m/s, and `Δt=0.1 s`:

| Step | Position (m) | Velocity (m/s) |
|---|---|---|
| 0 | (−10.5,1.65,−3) | (2,4,0) |
| 1 | (−10.3,2.05,−3) | (2.08,3.019,0.035) |
| 2 | (−10.092,2.3519,−2.9965) | (2.16,2.038,0.07) |

![Welding workcell and spark system](report/p2-sparks.jpg)

## Animated hierarchy and keyframes

```text
Industrial arm: T(-12.5,0,4)
├── Base and pedestal
└── Shoulder: T(0,1.9,0) · Rz(α(t))
    ├── Joint housing and 2.5 m upper link
    └── Elbow: T(0,2.5,0) · Rz(β(t))
        ├── Joint housing and 2 m forearm
        └── Gripper: T(0,2,0)
            ├── Palm and fingers
            └── Stamped panel
```

`α(t)` is eased between the pairs (0,−18°), (2,−55°), (4,−28°), (6,−46°), (8,−18°), using time modulo 8 s. `β(t) = −50° + 26° sin(2πt/8)`. All child translations and rotations are relative to the parent joint; changing the root carries the whole arm and panel. The five shoulder keyframes are read by `ArmCycle::load` from [`assets/arm-keyframes.txt`](assets/arm-keyframes.txt) using `ctx.assetPath` in `init`. Editing the values and restarting the program changes the motion without recompiling. A valid file uses increasing times from 0 to 8, angles between −60° and −12°, and identical first/last angles for a seamless loop.

| Arm pose A | Arm pose B |
|---|---|
| ![First arm pose](report/p2-arm-a.jpg) | ![Second arm pose](report/p2-arm-b.jpg) |

## Bonus features

- Periodic motion: `liftHeight` implements `0.75 + 0.55 sin(2πt/6 + iπ/2)` for four cargo lifts.
- Constant speed: the arc-length table and comparison above.
- Catmull–Rom: eight waypoints converted to C1 cubic Bézier segments, as derived above.
- File keyframes: five eased shoulder keyframes loaded at initialization, as described above.

## Phase 2 screenshots and validation

The Phase 2 screenshots are JPGs captured using the running city's F12 function on EN-4. The views above document the two arm poses, the curve, the welding system and the door/reset test. Additional views:

- [Entrance at visitor eye height](report/p2-gate.jpg)
- [Inspection track with path overlay disabled](report/p2-curve-off.jpg)
- [Four cargo lifts at different phases](report/p2-lifts.jpg)

Latest Phase 2 `python3 tools/citylab.py check team28`: **PASS on EN-4 (0 failures, 0 warnings)**, 25,790 of 100,000 vertices, 4.46 ms average draw time (limit 6 ms), 1.8 MB team folder, open gate, balanced OpenGL state and moving geometry detected. Lint passes for all three source files.

The checker verifies runtime compatibility and detects geometry movement. The keyboard screenshots were captured after sending `p`, `o` and `F8` to the running city. The Phase 2 test in [`tests/animation.cpp`](tests/animation.cpp) independently verifies curve closure, midpoint, speed, barrier timing, door reversal, keyframe loading, the two Euler steps, and particle lifetime/bounds/reset over 18,000 variable time steps. It also samples the moving car's footprint and barrier clearance across a full lap, the door sweep across its entire angle range, and the arm's link envelope across its full cycle. The minimum sampled car-corner clearance from the display platform is about 0.685 m. To reproduce it from the repository root on Linux:

```bash
mkdir -p build/team28-phase2
c++ -std=c++17 -O2 -Iteams/team28/src -Icore/external/glm teams/team28/tests/animation.cpp -o build/team28-phase2/test
build/team28-phase2/test
```

## Phase 2 contributions and sources

The team uses the same collaborative workflow described in Phase 1, with AmirHossein handling Git submission. OpenCode assisted with animation implementation, numerical tests, screenshot capture and report preparation. The new keyframes are authored in the team folder; no external models or media were added. Both members should review the final Phase 2 implementation and be able to explain the equations and animation state at the demo.
