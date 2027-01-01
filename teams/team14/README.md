# team14 · Swimming Pool — Aquatic Centre

| Name | Student ID | GitHub login |
|---|---|---|
| Mohammad Mahdi Haeri (محمد مهدی حائری) | 40131008 | MahdiHaeri |
| Seyed Ali Mohammad Dastan (سید علی محمد داستان) | 40131017 | seyedalida |

**Plot SP-6 · Sports & Leisure · 80 × 100 m · place `swimming-pool`.**

From the gate, the visitor walks into a paved plaza with a revolved fountain and a
leaning wave sign. A straight axis lined with lamps leads to the glass front of the
indoor **Aquatic Hall**, a 25 m, eight-lane competition pool under a barrel-vault roof
with a grandstand. Left of the axis, the **Locker & Changing Pavilion** serves the
**Leisure Pool**, with rows of sun loungers and umbrellas. On the right, the 10 m
**Diving Tower** stands over the 4.5 m deep **Diving Pool** and marks the plot from the
street. Behind it, the **Slide Tower** drops a three-piece slide into a splash pool,
next to a snack **Kiosk**. A cross promenade joins everything in front of the hall,
and a pump house and branching trees fill the back corners.

![Labelled site map](report/site-map.jpg)

## Phase 1 minimums (Table 1)

| Row | In our plot | Where |
|---|---|---|
| Ground & paths | The whole plot is designed: lawn cut around three sunken pools, teak decks, a two-tone plaza, a main axis, a cross promenade and branch paths to every structure, plus a hedge and glass fence. No uniform empty area is larger than 20 × 20 m. | `Grounds.cpp`: `drawGrounds`, `drawLawnWithHoles`, `drawDeckAround`, `drawPlaza`, `drawFence`; paths are data in `Layout.cpp` |
| Main structures (≥3, ≥8 parts, one >8 m / 2 floors) | **Aquatic Hall**: 14.1 m tall, podium, stairs, pool, 7 lane ropes, 16 starting blocks, grandstand with 60 seats, walls, vault, 18 window bays, tie beams. **Locker Pavilion**: 2 storeys (7.8 m), 9 windows, hinged door, canopy, 6 solar panels, showers. **Slide Tower**: 11.8 m, 4 columns, 2 decks, roof, 2 stair flights, 3 slide pieces with posts. The **Kiosk** is an extra structure. | `AquaticHall.cpp: drawAquaticHall`, `LockerPavilion.cpp: drawLockerPavilion`, `SlideTower.cpp: drawSlideTower, drawKiosk` |
| Landmark (≥5 parts, ≥4 m, visible from the street) | **Diving tower**: 2 pylons, 2 cross braces, 4 platforms (3/5/7.5/10 m) with blue edges and 8 railings, a ladder, a mast and a flag. It is 13.6 m to the flag top and sits straight in the view through the gate. | `DivingTower.cpp: drawDivingTower` |
| Basic transforms | `block()` stretches a unit cube with `glScalef(w, h, d)`; every wall, slab, lane rope, plank and panel uses it (hundreds of non-uniform parts). Rotations about axes other than y: slide pieces `Rx(pitch)`, solar panels `Rx(25°)`, kiosk awning `Rx(20°)`, lounger backrests and palm fronds `Rx`; hall tie beams, diving-tower braces and the palm trunk `Rz`. | `Primitives.cpp: block`, `SlideTower.cpp`, `LockerPavilion.cpp: drawSolarPanels`, `AquaticHall.cpp: drawRoof` |
| Rotation about a point (≥2) | 1) the pavilion door about its hinge, `p = (−0.6, 0, 0)`; 2) every lounger backrest about its hinge edge, `p = (0, 0, 0.375)`; 3) the kiosk awning about its back edge, `p = (0, 0, −0.8)`. Each has `T(p)`, `R` and `T(-p)` comments in the code. | `LockerPavilion.cpp: drawEntrance`, `Furniture.cpp: sunLounger`, `SlideTower.cpp: drawKioskAwning` |
| Reuse (3 own geometries × ≥5) | `sunLounger` × 13 (rule: two rows, `x = first + 3i`, varied backrest angle), `beachUmbrella` × 9 (data array, each with its own heading and scale), `palmTree` × 12 (loop along the edges, scale and heading by rule), `startingBlock` × 16, `spectatorSeat` × 60, `windowBay` × 27, `branchingTree` × 6 | `Furniture.cpp`; instances in `Layout.cpp: buildLayout`, drawn by `Landscape.cpp`, `AquaticHall.cpp` |
| Hand-built shapes (≥2, one ≥10 faces) | `vaultRoof`: closed barrel-vault shell, **50 faces** (12 segments × 4 + 2). `steppedPrism`: closed flight of steps, 4n + 2 faces (22 for the hall stairs, 50 for each slide-tower flight). `wedgePrism`: 6 faces (starting blocks, kiosk awning). Also `archInfill` (glass gable fan) and `revolvedSurface`. Every face is counter-clockwise from outside, with `glNormal3f(0,1,0)` before `glBegin`. | `CustomShapes.cpp` |
| Hierarchy (3 levels, ≥12 leaves) | Hall → Grandstand → Row (3) → Seat (**60 leaves**); also Hall → Façade → Window bay (18 leaves) | `AquaticHall.cpp: drawGrandstand, drawSeatRow, drawFrontFacade` |

`check`: **PASS, 0 failed, 0 warnings**. 58 772 of 100 000 vertices; `draw()` ≈ 1.7 ms;
every vertex is inside the plot; the gate is open; 26 colliders.

## Hierarchy: the hall's coordinate tree

```text
plot frame (set by the city before draw)
└── hall            T_h = T(0, 0, −D + 19) · Ry(hall.yaw)        site.hall (Layout.cpp)
    ├── podium, stairs, indoor pool, walls        (in the hall frame)
    ├── roof        T(0, 9.6, 0) → vaultRoof, archInfill ×2, tie beams Rz(±10.8°)
    ├── façade      T_f = T(0, 1.6, 14.8)
    │   └── window bay b, b = 0…9 (lower & upper)   T(x_b, 0 | 4, 0)   18 leaves
    └── grandstand  T_g = T(0, 1.6, −11.6)    steppedPrism(3, 0.45, 1.0)
        └── row r, r = 0…2        T_r = T(0, 0.45(r+1), −(r+0.5))
            └── seat s, s = 0…19  T_s = T(0.7(s − 9.5), 0, 0)    60 leaves
```

A seat's matrix is `M = T_h · T_g · T_r · T_s`. Each level is defined only relative to
its parent, and the non-uniform scales are applied only at the leaves (`block()`).
**Test:** we changed only `site.hall` (moved it to x = −4 and turned it by 10°). Every
part moved and turned with it, and the colliders followed, because they come from the
same `Placement`:

![The hall moved and turned by changing only its placement](report/hierarchy-moved.jpg)

## Math in code

The kiosk awning (`SlideTower.cpp: drawKioskAwning`, a `wedgePrism`) is placed by

```text
M = T(K) · Ry(−20°) · T(A) · T(p) · Rx(20°) · T(−p)
K = (14, 0, −1)       kiosk position in the plot (site.kiosk)
Ry(−20°)              kiosk heading, turns its counter towards the main axis
A = (0, 2.45, 2.8)    centre of the awning in the kiosk frame
p = (0, 0, −0.8)      hinge: the awning's back edge, in the awning's own frame
```

Reading from right to left: `T(−p)` moves the hinge to the origin, `Rx(20°)` drops the
front edge, and `T(p)` puts the hinge back, so the back edge stays on the wall. `T(A)`
then places the awning on the kiosk, and `T(K)·Ry` place the kiosk in the plot. The
product is

```text
    | 0.93969  −0.11698  −0.32139  13.05884 |
M = | 0        0.93969   −0.34202   2.17638 |
    | 0.34202   0.32139   0.88302   1.58580 |
    | 0         0         0         1       |
```

### One vertex by hand

The front-right bottom corner of the wedge, `v = (2.5, 0, 0.8)`:

```text
T(−p) v            = (2.5,  0,        1.6)
Rx(20°)            : y' = 0·cos20 − 1.6·sin20 = −0.54723
                     z' = 0·sin20 + 1.6·cos20 =  1.50351
                   = (2.5, −0.54723,  1.50351)
T(p)               = (2.5, −0.54723,  0.70351)
T(A)               = (2.5,  1.90277,  3.50351)
Ry(−20°)           : x' =  2.5·cos20 − 3.50351·sin20 = 1.15095
                     z' =  2.5·sin20 + 3.50351·cos20 = 4.14726
                   = (1.15095, 1.90277, 4.14726)
T(K)               = (15.15095, 1.90277, 3.14726)
```

`MyZone.cpp` draws a small orange sphere at the hand-computed point
`kHandComputedVertex = (15.151, 1.903, 3.147)` (key **M**). It sits exactly on the
awning corner:

![Marker on the awning corner](report/order-before.jpg)

### Order experiment

Key **O** swaps `T(p)` and `R`: `T(A) · Rx(20°) · T(p) · T(−p)`. The two translations are
now next to each other and cancel, so the awning turns about its **centre** instead of
its hinge. Its back edge leaves the wall and lifts, and the corner moves to
`(15.134, 2.176, 3.193)`, off the marker:

| Correct `T(p)·R·T(−p)` | Swapped `R·T(p)·T(−p)` |
|---|---|
| ![before](report/order-before.jpg) | ![after](report/order-after.jpg) |

## Bonus

1. **Display list (3).** All static geometry is compiled once in `init()`
   (`MyZone.cpp`, `glNewList(staticScene_)` around `drawStaticScene`). `draw()` only
   calls the list and draws the awning and marker. Key **L** switches to immediate mode
   for comparison. On our macOS test machine, `check` measured 1.70 ms with the list and
   1.66 ms without. This driver reports that it *cannot measure display lists*, so
   there is no measurable gain here. The vertex count is the same either way (58 772).
2. **Custom matrix with `glMultMatrixf` (2).** The wave sign at the plaza leans with the
   shear `x' = x + 0.35·y` (`Bonus.cpp: drawWaveSign`). OpenGL stores the matrix
   column-major, so the shear factor (row 0, column 1) is **index 4** of the array:
   ```text
   | 1  0.35  0  0 |      GLfloat m[16] = {1,0,0,0,  0.35,1,0,0,  0,0,1,0,  0,0,0,1};
   | 0  1     0  0 |                       col 0     col 1       col 2     col 3
   | 0  0     1  0 |
   | 0  0     0  1 |
   ```
3. **Recursive tree (3).** `Furniture.cpp: branchingTree / branch`. Each branch draws a
   cylinder, moves to its tip and draws three children in its own frame
   (`Ry(120k + 25d) · Rz(32°)`, length × 0.68). Recursion depth 3 gives 1 + 3 + 9 + 27 =
   40 branches and 27 leaf clusters: 40 × 30 + 27 × 36 = **2 172 vertices per tree**, or
   13 032 for the six trees.
4. **Surface of revolution (2).** The plaza fountain (`Bonus.cpp: drawFountain`) turns a
   14-point profile about y in 24 steps. Every vertex is computed by the `Ry` matrix
   written out in `CustomShapes.cpp: rotateProfilePoint`.

## Views

| Gate at eye level (1.7 m) | From above |
|---|---|
| ![gate](report/gate.jpg) | ![top](report/top.jpg) |
| **Landmark: the diving tower** | **Inside the Aquatic Hall** |
| ![landmark](report/landmark.jpg) | ![hall](report/hall.jpg) |

## Code structure

| File | What |
|---|---|
| `Layout.h/.cpp` | `Placement`, `SiteLayout`: every position, heading and size as data, computed once from `ctx.plot()` |
| `Palette.h`, `Primitives.h/.cpp` | named colours; `block`, `patch`, `railing`, `ladder`, transparency |
| `CustomShapes.h/.cpp` | vertex-by-vertex shapes |
| `Furniture.h/.cpp` | reusable objects |
| `Grounds`, `AquaticHall`, `Pools`, `DivingTower`, `LockerPavilion`, `SlideTower`, `Landscape`, `Bonus` | one file per area or structure (with dynamic door and waving flag extracted) |
| `Animation.h/.cpp` | `smoothstep`, `smoothstepDeriv`, `EasedValue` (jump-free mid-motion reversal), `KeyframeTrack` file loader |
| `BezierPath.h/.cpp` | Catmull-Rom to $C^1$ cubic Bezier converter, de Casteljau evaluator, analytical derivative, 64-sample/segment arc-length LUT, debug overlay |
| `ParticleSystem.h/.cpp` | fixed-pool Euler particle system with deterministic `std::mt19937`, gravity, wind, drag, prewarming, and age-based colour/alpha/size |
| `AnimatedProps.h/.cpp` | Broadcast Dive-Cam Jib Crane, Patrol Drone, Tipping Splash Bucket, Hall Sliding Doors, Floating Buoys, 3 m Springboard & Diver |
| `assets/springboard_dive.txt` | 7-keyframe springboard dive data loaded via `ctx.assetPath` (Bonus 4) |
| `Colliders.cpp` | 26 colliders from the same layout data |
| `Scene.cpp`, `MyZone.cpp` | static display list and `PoolZone` (`init` / `update` / `const draw` / `reset` / `onKey`) |

## Keys

| Key | What it does |
|---|---|
| M | show or hide the Phase 1 hand-computed vertex marker |
| O | swap `T(p)` and `R` on the kiosk awning (Phase 1 order experiment) |
| L | display list on or off (compare in F3) |
| G | toggle the Locker Pavilion door (`0° ↔ -85°`, `1.4 s` smoothstep, no mid-motion jump) |
| P | show or hide the Bezier patrol path, control polygon, control points, and `B(0.5)` sphere |
| C | toggle constant-speed arc-length LUT vs. uniform-`t` traversal on the Bezier path |
| T | trigger an immediate tipping-bucket dump and splash-pool particle burst |
| F8 | reset all Phase 1 and Phase 2 state, timers, eased values, and particle RNG seeds |

## Phases

| Phase | What we built | Status |
|---|---|---|
| 1 | The static aquatic centre | done |
| 2 | Hierarchical crane, eased doors & bucket, $C^1$ Bezier patrol drone, Euler particles, bonuses 1–4 | done |
| 3 | | |

## Contributions

- **Mohammad Mahdi Haeri:**
  - *Phase 1:* team folder and zone setup, layout data, palette and primitives, hand-built shapes, the Aquatic Hall and its hierarchy, grounds, colliders, display list, math-in-code section.
  - *Phase 2:* easing & keyframe loader (`Animation.h/.cpp`), Catmull-Rom to $C^1$ Bezier path & arc-length LUT (`BezierPath.h/.cpp`), Broadcast Dive-Cam Crane, Patrol Drone, file-driven Springboard Dive (`assets/springboard_dive.txt`), and Phase 2 math derivations.
- **Seyed Ali Mohammad Dastan:**
  - *Phase 1:* outdoor pools, diving tower, locker pavilion, slide tower and kiosk (awning pivot and order experiment), reusable furniture and the recursive tree, fountain and shear sign, screenshots.
  - *Phase 2:* extracted locker door and waving diving flag, Euler particle system (`ParticleSystem.h/.cpp`) with fountain & splash emitters, tipping splash bucket, hall sliding doors, floating buoys, `MyZone` integration/reset/keys, and Phase 2 screenshots.

## Sources and licences

No external images, models or code. The `props::` lamps, benches and flower beds come
from the CityLab SDK. Every image in `report/` is a screenshot of our own plot.
AI coding assistance (Google Antigravity) was used to design the modular Phase 2
architecture, verify coordinate clearances, generate boilerplate C++ implementations
under our review, and cross-check the manual math derivations.

---

# Phase 2 · Animate the Plot

## Phase 2 minimums (Table 1)

| Row | In our plot | Where |
|---|---|---|
| Moving elements (≥ 6 across ≥ 3 areas, ≥ 1 visible from gate) | **9 moving elements** across **5 areas + airspace**: (1) Broadcast Dive-Cam Jib Crane, (2) Patrol Quadcopter Drone, (3) Locker Pavilion Door, (4) Tipping Splash Bucket, (5) Aquatic Hall Twin Sliding Doors, (6) Plaza Fountain Particles, (7) Splash-Pool Particles, (8) 6 Floating Leisure-Pool Buoys, (9) 3 m Springboard & Diver, plus the waving Diving-Tower Flag. **4** (fountain, drone, crane, flag) are directly visible from the gate. | `MyZone.cpp`, `AnimatedProps.cpp`, `ParticleSystem.cpp`, `DivingTower.cpp`, `LockerPavilion.cpp` |
| Animated hierarchy (≥ 3 levels, ≥ 2 simultaneous joints, ≥ 30° or 1 m) | **Broadcast Dive-Cam Jib Crane**: Root pedestal → Joint 1 turret pan (`±50°`, `100°` sweep) → Joint 2 main boom pitch (`−35°..+15°`, `50°` range) → Joint 3 camera gimbal (`±35°`, `70°` range). Purely nested matrix stack. | `AnimatedProps.cpp: drawDiveCamCrane`, `MyZone.cpp: updateCrane` |
| Interpolation & easing (≥ 2 motions, ≥ 1 s, key + time, ≥ 45° non-centre pivot, no jump) | **1)** Locker door (`0° ↔ −85°`, `1.4 s`, key **`g`**, hinge `p = (−0.6, 0, 0)`). **2)** Tipping splash bucket (`−8° → +115° → 0°`, `1.2 s` dump / `1.8 s` return, time-cycled + key **`t`**, trunnion `p = (0, −0.35, 0)`). **3)** Hall sliding glass doors (`±1.6 m`, `1.5 s`, time-cycled). All use cubic smoothstep `EasedValue` starting from `current` on mid-motion re-triggers. | `Animation.cpp: smoothstep, EasedValue`, `LockerPavilion.cpp: drawLockerDoor`, `AnimatedProps.cpp: drawTippingBucket, drawHallSlidingDoors` |
| Bezier path (≥ 3 cubic segs, ≥ 30 m, $C^1$, oriented object, key toggle) | **6-segment closed Catmull-Rom → $C^1$ Bezier patrol loop**, total length **`169.579 m`**. Patrol Drone aligned via `atan2(tx, tz)` from analytical derivative `evalDerivative(t)`. Key **`p`** toggles curve, control polygon, control points, and `B(0.5)` sphere. | `BezierPath.cpp`, `AnimatedProps.cpp: drawPatrolDrone`, `MyZone.cpp: updateDrone` |
| Particle system (≥ 100 particles, Euler + `dt`, gravity + 2nd accel, random emitter, age variation) | **220 total particles**: Plaza Fountain (**160** continuous, prewarmed so all 160 are alive from frame 0) + Splash Pool (**60** burst). Euler integration with `dt` clamped to `0.05 s`, gravity `(0, −9.81, 0)`, wind `(0.6, 0, 0.4)`, drag `0.20`, random cone/speed/life, colour/alpha/size fade with age. | `ParticleSystem.cpp: ParticleSystem`, `MyZone.cpp` |
| Phase 1 & city compliance (`F8`, `check`, `lint`, `< 6 ms`, `< 100k` verts) | All Phase 1 structures and `m`/`o`/`l` keys preserved; `F8` resets all state and RNG seeds; `lint` = 0 errors; `check` = **PASS** (`92,820 / 100,000` verts, `draw()` avg **`1.23 ms`**, `moving geometry` detected). | `MyZone.cpp: reset, update, draw` |

## Moving elements & coordination

| # | Element | Meaning in Aquatic Centre | Motion type | Parameters (with units) | Trigger | Animation principle |
|---|---|---|---|---|---|---|
| 1 | **Dive-Cam Jib Crane** | Broadcast camera filming diving events | 3-joint hierarchical | Pan `±50°` (`T=10 s`), boom `−10° ± 25°` (`T=7 s`), gimbal counter-pitch | Always (coordinated with diver) | Follow-through (gimbal lag) |
| 2 | **Patrol Quadcopter** | Lifeguard safety drone scanning pools | $C^1$ Bezier loop + spinning rotors | `6.0 m/s` (LUT) or `28.0 s` loop; `169.58 m`; rotors `720 + 90·v °/s` | Always (**`c`** toggles LUT) | Arc / banking pitch |
| 3 | **Locker Pavilion Door** | Changing-room entrance | Smoothstep hinge rotation | `0° ↔ −85°` in `1.4 s`, hinge `p=(−0.6, 0, 0)` | Key **`g`** | Slow-in / slow-out |
| 4 | **Tipping Splash Bucket** | Water-play bucket above splash pool | Smoothstep trunnion rotation | `3.0 s` fill, `−8°` (`0.45 s`), `115°` (`1.2 s`), `0°` (`1.8 s`) | Time cycle + key **`t`** | Anticipation (`−8°` back-tilt) |
| 5 | **Hall Sliding Doors** | Automatic glass entrance doors | Smoothstep translation | `0 ↔ 1.6 m` per leaf in `1.5 s`, `2.0 s`/`1.5 s` pauses | Time cycle | Slow-in / slow-out |
| 6 | **Fountain Particles** | Entrance plaza water jet | Euler particle system | `160` live, `v0 ∈ [4.2, 6.2] m/s`, `life ∈ [1.0, 1.5] s` | Always (prewarmed) | Arc motion (parabolic jets) |
| 7 | **Splash-Pool Particles** | Water burst when bucket dumps | Euler particle burst | `60` pool, `v0 ∈ [2.0, 4.2] m/s`, `life ∈ [0.7, 1.2] s` | Bucket angle `> 45°` | Secondary action |
| 8 | **6 Floating Buoys** | Leisure-pool swim rings | Sinusoidal heave + tilt | `A ∈ [0.07, 0.10] m`, `T ∈ [2.0, 2.7] s`, 6 phases `φ_i` | Always | Overlapping action (phases) |
| 9 | **3 m Springboard & Diver** | Athlete diving into 4.5 m pool | Keyframes from file | 7 keyframes in `springboard_dive.txt`, `4.5 s` cycle | Always (file-driven) | Anticipation + Squash & Stretch |
| 10 | **Diving-Tower Flag** | Wind indicator at 13.6 m top | Segmented wave | 3 segments, `14°` amp, `T=1.6 s`, `0.9 rad` lag | Always | Follow-through |

**Component coordination (3 pairs):**
1. **Tipping Bucket ↔ Splash-Pool Emitter:** `splashParticles_.emitBurst(4)` fires each frame while `bucketAngleDeg_.current > 45°`.
2. **Patrol Drone ↔ 4 Rotors:** Rotor spin rate (`720 + 90·v °/s`) scales dynamically with instantaneous flight speed.
3. **Springboard Dive ↔ Dive-Cam Crane:** The crane's boom pitch adjusts with `dive_.diverY` so the camera tracks the diver's vertical arc.

## Hierarchy: Broadcast Dive-Cam Jib Crane

```text
plot frame (set by city)
└── craneRoot       T(12.0, 0.0, 28.0) · Ry(75°)           [Level 0: pedestal & base]
    └── turret      T(0, 2.2, 0) · Ry(θ1(t))               [Level 1 / Joint 1: θ1(t) = 50°·sin(2πt / 10)]
        └── boom    T(0, 0.45, 0) · Rx(θ2(t))              [Level 2 / Joint 2: θ2(t) = −10° + 25°·sin(2πt / 7) − 2·diverY]
            └── cam T(0, 0, 3.8) · Rx(θ3(t))               [Level 3 / Joint 3: θ3(t) = −0.85·θ2(t) + 12°·sin(2πt / 5 − 0.5)]
```

A camera-head point `v` is transformed by `M = T_root · Ry(75°) · T(0, 2.2, 0) · Ry(θ1) · T(0, 0.45, 0) · Rx(θ2) · T(0, 0, 3.8) · Rx(θ3)`. Moving or rotating `kCraneRootPos` moves the entire articulated rig and all its joint motions.

## Math in Code: Bezier Path, $C^1$ Continuity & de Casteljau

The 6 closed-loop waypoints are:
`Q0 = (0, 12, 36)`, `Q1 = (−24, 10, 24)`, `Q2 = (−24, 12, −6)`, `Q3 = (0, 16, −12)`, `Q4 = (24, 18, −6)`, `Q5 = (24, 16, 24)`.

Using Catmull-Rom to Bezier conversion (`P0 = Qi`, `P1 = Qi + (Q_{i+1} − Q_{i−1})/6`, `P2 = Q_{i+1} − (Q_{i+2} − Qi)/6`, `P3 = Q_{i+1}`):

| Seg | `P0` | `P1` | `P2` | `P3` |
|---|---|---|---|---|
| 0 | `(0, 12, 36)` | `(−8, 11, 36)` | `(−20, 10, 31)` | `(−24, 10, 24)` |
| 1 | `(−24, 10, 24)` | `(−28, 10, 17)` | `(−28, 11, 0)` | `(−24, 12, −6)` |
| 2 | `(−24, 12, −6)` | `(−20, 13, −12)` | `(−8, 15, −12)` | `(0, 16, −12)` |
| 3 | `(0, 16, −12)` | `(8, 17, −12)` | `(20, 18, −12)` | `(24, 18, −6)` |
| 4 | `(24, 18, −6)` | `(28, 18, 0)` | `(28, 17, 17)` | `(24, 16, 24)` |
| 5 | `(24, 16, 24)` | `(20, 15, 31)` | `(8, 13, 36)` | `(0, 12, 36)` |

**Numeric $C^1$ check at every join (`P3[i] − P2[i] == P1[i+1] − P0[i+1]`):**
- Join `0 → 1` at `(−24, 10, 24)`: `(−24, 10, 24) − (−20, 10, 31) = (−4, 0, −7) = (−28, 10, 17) − (−24, 10, 24)`
- Join `1 → 2` at `(−24, 12, −6)`: `(−24, 12, −6) − (−28, 11, 0) = (4, 1, −6) = (−20, 13, −12) − (−24, 12, −6)`
- Join `2 → 3` at `(0, 16, −12)`: `(0, 16, −12) − (−8, 15, −12) = (8, 1, 0) = (8, 17, −12) − (0, 16, −12)`
- Join `3 → 4` at `(24, 18, −6)`: `(24, 18, −6) − (20, 18, −12) = (4, 0, 6) = (28, 18, 0) − (24, 18, −6)`
- Join `4 → 5` at `(24, 16, 24)`: `(24, 16, 24) − (28, 17, 17) = (−4, −1, 7) = (20, 15, 31) − (24, 16, 24)`
- Join `5 → 0` at `(0, 12, 36)`: `(0, 12, 36) − (8, 13, 36) = (−8, −1, 0) = (−8, 11, 36) − (0, 12, 36)`

**Manual de Casteljau for Segment 0 at `t = 0.5`:**
```text
q0 = 0.5·(0, 12, 36)   + 0.5·(−8, 11, 36)  = (−4.0,  11.5,   36.0)
q1 = 0.5·(−8, 11, 36)  + 0.5·(−20, 10, 31) = (−14.0, 10.5,   33.5)
q2 = 0.5·(−20, 10, 31) + 0.5·(−24, 10, 24) = (−22.0, 10.0,   27.5)

r0 = 0.5·q0 + 0.5·q1 = (−9.0,  11.0,  34.75)
r1 = 0.5·q1 + 0.5·q2 = (−18.0, 10.25, 30.50)

B(0.5) = 0.5·r0 + 0.5·r1 = (−13.5, 10.625, 32.625)
```
In the **`p`** overlay (`report/p2-bezier.jpg`), the red sphere sits at `(−13.5, 10.625, 32.625)` directly on Segment 0.

## Easing Function

We use cubic smoothstep (`Animation.cpp: smoothstep`):
$$S(u) = 3u^2 - 2u^3, \qquad S'(u) = 6u - 6u^2 = 6u(1 - u), \qquad u \in [0, 1]$$
At the endpoints, $S'(0) = 0$ and $S'(1) = 0$, so velocity starts at zero (slow-in) and decays smoothly to zero (slow-out), peaking at $S'(0.5) = 1.5$. To prevent mid-motion jumps when **`g`** or **`t`** is pressed before a transition finishes, `EasedValue::setTarget` captures `start = current` and resets `elapsed = 0`.

## Particle System & 2-Step Euler Calculation

Each particle updates in `ParticleSystem::update` (`ParticleSystem.cpp`) with `dt = min(frame.dt, 0.05)`:
$$\mathbf{a}_n = \mathbf{g} + \mathbf{w} - k_d \mathbf{v}_n, \qquad \mathbf{v}_{n+1} = \mathbf{v}_n + \mathbf{a}_n \Delta t, \qquad \mathbf{p}_{n+1} = \mathbf{p}_n + \mathbf{v}_{n+1} \Delta t$$
with $\mathbf{g} = (0, -9.81, 0)\,\text{m/s}^2$, $\mathbf{w} = (0.6, 0, 0.4)\,\text{m/s}^2$, $k_d = 0.20\,\text{s}^{-1}$.
- **Fountain:** `160` particles (prewarmed so all `160` are alive at frame 0), cone half-angle `0.42 rad`, `v0 ∈ [4.2, 6.2] m/s`, `life ∈ [1.0, 1.5] s`, recycled at `y ≤ 0.50 m`.
- **Splash pool:** `60` burst particles, cone `0.55 rad`, `v0 ∈ [2.0, 4.2] m/s`, `life ∈ [0.7, 1.2] s`, recycled at `y ≤ −0.25 m`.

**2-step manual Euler trace** from $\mathbf{p}_0 = (0, 2.2, 36)$, $\mathbf{v}_0 = (1.0, 5.0, 0.0)$ with $\Delta t = 0.1\,\text{s}$:
- **Step 1:**
  $\mathbf{a}_0 = (0.6 - 0.2(1.0),\; -9.81 - 0.2(5.0),\; 0.4 - 0) = (0.4,\; -10.81,\; 0.4)$
  $\mathbf{v}_1 = (1.0, 5.0, 0.0) + 0.1(0.4, -10.81, 0.4) = (1.04,\; 3.919,\; 0.04)$
  $\mathbf{p}_1 = (0, 2.2, 36) + 0.1(1.04, 3.919, 0.04) = (0.104,\; 2.5919,\; 36.004)$
- **Step 2:**
  $\mathbf{a}_1 = (0.6 - 0.2(1.04),\; -9.81 - 0.2(3.919),\; 0.4 - 0.2(0.04)) = (0.392,\; -10.5938,\; 0.392)$
  $\mathbf{v}_2 = (1.04, 3.919, 0.04) + 0.1(0.392, -10.5938, 0.392) = (1.0792,\; 2.85962,\; 0.0792)$
  $\mathbf{p}_2 = (0.104, 2.5919, 36.004) + 0.1(1.0792, 2.85962, 0.0792) = (0.21192,\; 2.877862,\; 36.01192)$

## Bonus Items

1. **Periodic sinusoidal motion (2):** `AnimatedProps.cpp: drawFloatingBuoys` animates **6** swim-ring buoys in the leisure pool using `y = −0.25 + A · sin(2πt / T + φ_i)` with 6 distinct phases (`0.0, 1.1, 2.2, 3.3, 4.4, 5.2 rad`).
2. **Constant-speed path motion (3):** `BezierPath.cpp: buildArcLengthLut, sampleByDistance` precomputes 64 samples/segment (`384` total, `169.579 m`) and maps `s = 6.0 · t` via `std::lower_bound` + linear interpolation. Without LUT (uniform-`t` over `28 s`, key **`c`**), Segment 3 (`25.689 m`) runs at `5.50 m/s` while Segment 1 (`30.998 m`) runs at `6.64 m/s`; with LUT, speed stays `6.00 m/s` throughout.
3. **Catmull-Rom spline converted to $C^1$ Bezier (3):** `BezierPath.cpp: catmullRomToBezier` converts the 6 waypoints above; Segment 0 control points and all 6 $C^1$ joins are verified in *Math in Code* above.
4. **Keyframes from file (2):** `Animation.cpp: KeyframeTrack::loadFromFile` loads `assets/springboard_dive.txt` via `ctx.assetPath` in `init()` and interpolates 7 keyframes with smoothstep (`AnimatedProps.cpp: drawSpringboardDive`).

## Phase 2 Views

| Gate at eye level (`1.7 m`) | Bezier path, control polygon & `B(0.5)` |
|---|---|
| ![Gate view](report/p2-gate.jpg) | ![Bezier path](report/p2-bezier.jpg) |
| **Dive-Cam Crane (instant 1)** | **Dive-Cam Crane (instant 2) & Diver** |
| ![Crane 1](report/p2-crane-1.jpg) | ![Crane 2](report/p2-crane-2.jpg) |
| **Fountain particle system** | |
| ![Particles](report/p2-particles.jpg) | |
