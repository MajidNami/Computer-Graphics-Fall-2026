# Team 13 — Aurora Park

| Member | Student ID | GitHub |
|---|---|---|
| Mahya Beheshti | 40131060 | mahya-beheshti |
| Mahsa Kashani | 40131034 | mahsa-kashani |

**Topic:** Amusement Park · **Plot:** SP-4 + SP-5 (double plot, 160 × 100 m) · **Code:** `src/MyZone.cpp`

**Idea.** Aurora Park is a bright amusement park in coral, teal, cream, gold and navy. A tall
entrance arch frames the Sky Wheel at the back of the main promenade. Visitors cross a
compass-pattern fountain plaza; Coral Run (roller coaster) is on the left, the carousel and the
bumper-car pavilion on the right. A rear food-and-games avenue, a ticket plaza, picnic area,
gardens and perimeter walks complete the park. All four attractions, trees, flower beds, lamps
and fences are modelled by us; only benches come from `props::bench`.

[Jump to Phase 2](#phase-2--animate-the-plot) · [Math in code](#coral-run-math-in-code)

## Phase 1 · Submitted design

The function names, measurements and screenshots below refer to the Phase 1 submission.

## Plan

```text
                            -Z (back)
  +--------------------------------------------------------+
  |  ICE   GAMES   CAFE    FOOD    GIFTS   TOYS            |  <- food stalls
  |================ rear food avenue =====================|
  |                 SKY WHEEL            BUMPER CARS       |
  |=================== cross promenade ====================|
  |  CORAL RUN         |                                   |
  |  (roller coaster)  |  gardens (fractal    CAROUSEL     |
  |                    |  tree on the right)               |
  |                    |  FOUNTAIN PLAZA   LEANING TOWER   |
  |=================== front promenade ====================|
  |  TICKETS + benches |   picnic area                     |
  |              turned column  MAIN GATE  turned column    |
  +--------------------------   ---------------------------+
                            +Z (street)
```

![Park overview](report/overview.png)

All positions are design coordinates mapped to the plot with `plot.width / 80` and
`plot.depth / 100` (read from `ctx.plot()` in `init()`); circular rides cancel the horizontal
stretch (`at()`), so they stay round on the double plot.

## Minimum requirements (Table 1)

| Requirement | Value in our plot | Where (`src/MyZone.cpp`) |
|---|---|---|
| Ground and paths | Whole plot covered by one ground slab; central spine, 3 cross promenades, 2 perimeter walks, 4 branch paths to the rides, round fountain plaza; no bare area larger than 20 × 20 m; paths reach all four rides | `drawGround`, `drawLandscape` |
| Main structures (≥ 4 on a double plot, ≥ 8 parts, one > 8 m) | 4: Sky Wheel (140+ parts, about 27.2 m), Coral Run (250+, about 9.6 m), Carousel (150+, 9.1 m), Bumper Cars (50+) | `drawFerrisWheel`, `drawRollerCoaster`, `drawCarousel`, `drawBumperPavilion` |
| Landmark (≥ 5 parts, ≥ 4 m, visible from street) | Sky Wheel: 140+ parts, about 27.2 m, at the end of the main promenade | `drawFerrisWheel` |
| Basic transforms | All three used throughout. Non-uniform scale: every `box()` (unit cube scaled by w × h × d), tree foliage, cabin roof, stall roof. Rotation about a non-Y axis: wheel and spokes about Z, rims about X, `beam()` about an arbitrary axis | `box`, `beam`, `drawTree`, `drawCabin`, `drawFoodStall`, `drawFerrisWheel` |
| Rotation about a point (≥ 2 parts) | Boom barrier (4 instances) hinged on top of its post; two gate leaves hinged at the gate posts; each marked `T(p)`, `R`, `T(-p)` | `drawBarrier`, `drawEntrance` |
| Reuse (≥ 3 geometries, ≥ 5 instances each) | `drawTree` ×17, `drawFlowerBed` ×21, `drawParkLamp` ×10, `drawCabin` ×12, `drawHorse` ×12, `drawFoodStall` ×7. Placed by loops and rules (rows, radial, grid); instances differ in rotation, scale and colour (e.g. edge trees get a different heading and crown size per slot) | `drawLandscape`, `drawFacilities`, `drawFerrisWheel`, `drawCarousel` |
| Handmade shapes (≥ 2, one ≥ 10 faces) | `drawCanopy`: 24 triangles (12 sloping + 12 underside), used 16×. `drawPrismRoof`: 18 faces (6 side quads + 12 cap triangles), used 8× in the default scene (7 stalls and the coaster station); M adds a ninth diagnostic instance. Both closed, counter-clockwise | `drawCanopy`, `drawPrismRoof` |
| Hierarchy (3 levels, ≥ 12 parts at last level) | Sky Wheel: 5 levels; 12 cabins, 96+ parts at the last level | `drawFerrisWheel`, `MyZone::draw` |

## Math in code

`MyZone::drawMathExample` (key **M**) draws the handmade prism roof with

`M = T(−25, 0.8, 38) · T(p) · Rz(20°) · T(−p) · S(2, 1, 1.5)`, with `p = (−1, 0, 0)`.

The rightmost factor acts first. `S` stretches the roof non-uniformly. `T(p) · Rz · T(−p)` turns
it 20° about the off-centre pivot `p` on the scaled roof's lower face. `T(−25, 0.8, 38)`
places it in the front lawn. This diagnostic is off in the default scene.

### Hand calculation of one vertex

Take the raw vertex `v = (1, 0, 1)` (front cap of `drawPrismRoof`). With `cos 20° = 0.939693`,
`sin 20° = 0.342020`:

1. `S v = (2, 0, 1.5)`
2. `T(−p)`: `(3, 0, 1.5)`
3. `Rz(20°)`: `(3·cos20°, 3·sin20°, 1.5) = (2.819078, 1.026060, 1.5)`
4. `T(p)`: `(1.819078, 1.026060, 1.5)`
5. `T(−25, 0.8, 38)`: **`(−23.180922, 1.826060, 39.5)`**

A small gold sphere is drawn at this point with these constants, independent of the matrix stack.
It coincides with the roof vertex in the render:

![Original order](report/math-before.png)

### Order experiment (key **T**)

Swapping `S` with the pivot rotation gives `M' = T(−25, 0.8, 38) · S · T(p) · Rz(20°) · T(−p)`.
The same vertex becomes `(2,0,1) → (1.879385, 0.684040, 1) → (0.879385, 0.684040, 1) →
(1.758770, 0.684040, 1.5)` → **`(−23.241230, 1.484040, 39.5)`**. The result differs because a
non-uniform scale and a rotation do not commute: scaling after the rotation stretches the already
rotated (tilted) roof along the plot axes, instead of along its own axes.

| Original order | Exchanged order |
|---|---|
| ![before](report/math-before.png) | ![after](report/math-after.png) |

## Hierarchy of the Sky Wheel (`drawFerrisWheel`, `MyZone::draw`)

```text
Plot
└─ Attraction (parent): T(kWheelX·sx + shift, 0, kWheelZ·sz) · S(w, w·sy, w)     [MyZone::draw]
   ├─ platform, feet, legs, braces, fence
   └─ Wheel assembly: T(0, 15.5, 0) · Rz(8°)
      ├─ two rims, hub
      └─ Spoke frame ×12: Rz(i · 30°)
         ├─ two spokes, rim link
         └─ Cabin pivot: T(0, 11.5, 0) · Rz(−8° − i · 30°)     (counter-rotation keeps the floor level)
            ├─ suspension arm
            └─ Cabin: T(0, −1.8, 0)
               ├─ body, belt, 4 posts, seat
               └─ roof: T(0, 0.9, 0) · S(1, 0.45, 0.8) → drawCanopy
```

Parent test (key **H**): the translation in the first line of `MyZone::draw` changes by +3 m and the
whole wheel moves with it, with no other change. This is a visual hierarchy test; colliders remain
at their default positions. Press F8 before resuming the walking tour.

| Before | After |
|---|---|
| ![before](report/parent-before.png) | ![after](report/parent-after.png) |

## Screenshots and reproduction

All Phase 1 report images were regenerated on December 11, 2026 after the final layout, collider and
bonus commits. The evidence follows section 7 (pages 9–10) of
[the Phase 1 specification](../../docs/phases/phase1-build-the-plot.pdf): the labelled plan above,
gate view at 1.7 m eye height, aerial view, landmark close-up, matrix-order pair and parent test.
The bonus view below also shows the shear tower, recursive tree and a turned entrance column.

The captures are unedited CityLab renders saved with `--screenshot`, which uses the same
framebuffer-saving function as F12. Camera poses and diagnostic states are recorded in
[`report/README.md`](report/README.md). For example, reproduce the gate view interactively with
`python tools/citylab.py run team13 -- --fly --camera 230,1.7,-170,0,10 --time 11 --time-scale 0`,
then press **F12**. For the matrix and hierarchy comparisons, use **M**, **T** and **H** as
listed below; **F8** restores the default scene.

![From the gate at eye height](report/entrance.png)
![Landmark close-up](report/wheel.png)
![From above](report/overview.png)

![Shear tower, recursive tree and turned entrance column](report/bonus.png)

## Bonus

| # | Item | Where | Details |
|---|---|---|---|
| 1 | Display lists (3) | `MyZone::init`, `MyZone::draw`, key **L** | Static scenery (`drawPark`) and the Sky Wheel are each compiled once into a non-nested list; `draw()` only calls them. See the measurement below |
| 2 | `glMultMatrixf` shear (2) | `drawLeaningTower` | See the matrix below |
| 3 | Recursive tree (3) | `drawBranch`, `drawFractalTree` | Each branch draws itself, then 3 children in its own frame (`T(0, 0.9·length, 0) · Ry · Rz(35°)`, 0.72× length). Depth `kTreeDepth = 3`: 1 + 3 + 9 + 27 = 40 branches and 27 leaf spheres, **6,768 vertices**. Whole plot: **94,740** vertices, under 100 000 |
| 4 | Surface of revolution (2) | `drawTurnedColumn` | 11-point (radius, height) profile rotated about Y in 16 slices; every vertex is computed as `Ry(θ)·(r, y, 0) = (r·cosθ, y, −r·sinθ)`. 160 quads = 960 vertices per column, 2 columns at the gate |

Vertex counts were measured on December 11, 2026 with `python tools/citylab.py check team13`.
The complete plot emitted 94,740 vertices; temporarily disabling only the `drawFractalTree()`
placement in `drawLandscape` gave 87,972. The tree therefore contributes
`94,740 − 87,972 = 6,768` vertices. The placement was restored before the final check.

**Display-list measurement** (checker average over 90 frames per run; key **L** switches in interactive use):

| Lists | draw() |
|---|---|
| OFF | 15.98 ms (one run, 90 frames) |
| ON | 14.28 ms (one run, 90 frames) |

Measured on December 11, 2026 using `python tools/citylab.py check team13`, with the complete
scene in both runs. For OFF, only the initial `useLists_` value was temporarily set to `false`;
it was restored to `true` for ON and the final build. These are checker measurements, not F3
readings or temporary timing logs. The lists reduced the measured average by 1.70 ms (about
10.6 %); they reuse recorded drawing commands without reducing the 94,740 vertices.
One run per setting is indicative and subject to system load. Both averages exceed the
6 ms target on this machine; the final checker after refreshing the report images reports
**PASS with one performance warning** (12.84 ms average, 39.09 ms maximum). Lint passes.
See `report/validation.txt` for the measurement
record; `build/check/team13.json` contains the generated final report.

**Shear matrix** (column-major array passed to `glMultMatrixf`, `kLean = 0.18`):

```text
| 1  0.18  0  0 |     m[0]=1    m[4]=0.18  m[8]=0   m[12]=0
| 0  1     0  0 |     m[1]=0    m[5]=1     m[9]=0   m[13]=0
| 0  0     1  0 |     m[2]=0    m[6]=0     m[10]=1  m[14]=0
| 0  0     0  1 |     m[3]=0    m[7]=0     m[11]=0  m[15]=1
```

It maps `x' = x + 0.18·y`, so the eight floors above lean further with height.

## Keys

| Key | Action |
|---|---|
| M | show the math example (vertex proof) |
| T | swap the scale and the pivot order |
| H | move the Sky Wheel parent by 3 m |
| L | switch display lists on/off |
| F8 | restore the default scene |

## Contributions, sources and AI tools

The work below is attributed by commit authorship in the repository history.

- **Mahya Beheshti:** Initial Aurora Park models for four attractions, entrance and pedestrian layout; display-list setup, geometry-budget and ride-proportion fixes; landscaping,  validation and report screenshots.
- **Mahsa Kashani:** Fence and landscape collider fixes, bumper-car signage and boom barriers; shear tower, recursive tree and turned-column bonuses; picnic sets, fountain and direction signs; layout refinements, display-list toggle, final code fixes and README revision.
- **External sources:** none except the SDK prop `props::bench`. No external models, textures or images.
- **AI tools:** OpenAI Codex (design, code, report draft, running build/check/lint, screenshots) and
  Claude (review of the code against the phase specification and editing of this report).

## Phase 2 · Animate the Plot

The report above describes the submitted Phase 1 revision. Phase 2 keeps the same SP-4 + SP-5 site,
attractions, routes and themed details. Coral Run has climbable treads, a separate boarding
platform and a level stopping segment.

### Minimum requirements

| Requirement | Implementation | Code |
|---|---|---|
| At least 8 moving elements in at least 3 parts of the double plot | Eight distinct elements across the entrance, fountain plaza, west station and track, east carousel and rear landmark. Sky Wheel is visible from the street. | `MyZone.cpp`: `update`, `draw`; motion table below |
| 3 nested levels and 2 simultaneous joints, each at least 30° or 1 m | Sky Wheel axle and cabin suspension. Both joints change by 80° relative to their own parents over 8 seconds. The cabin floor stays upright. | `MyZone.cpp`, `drawAnimatedWheel` |
| 2 eased motions, at least 1 s each | **G** moves the gate leaves by 46° in 2 s. The boarding boom rises and lowers in 1.5 s portions of the train's timed dwell. | `RideMotion.h` / `GateMotion`, `RideMotion.cpp` / `BoardingBoom::angle` |
| 3+ cubic Bézier pieces, 30+ m, C1, forward-facing motion and debug toggle | 13 closed cubic pieces, about 99.91 m. Car-local +Z follows the curve derivative. **B** displays the curve, control polygon and hand-calculated marker. | `CoasterPath.cpp`: `build`, `atDistance`, `MyZone::drawAnimatedCoaster`, `drawCoasterPathProof` |
| 100+ simultaneous particles, Euler, gravity plus another acceleration, random emission and aging | 144 reused water droplets. Gravity, a mild drift and velocity-dependent drag. Random azimuth, speed and lifetime. Color and size change with age. | `FountainSpray.cpp`: `emit`, `advance`, `update`, `draw` |
| Phase 1 integration, reset and city limits | **F8** resets time, gate, ride state, water and diagnostic toggles. `update` advances the simulation. Display lists retain reusable geometry, with moving transforms applied outside the lists. | `MyZone::init`, `update`, `draw`, `reset` |

### Bonus features and where to find them

| Feature | How to inspect it | Implementation |
|---|---|---|
| Periodic motion | Compare the heights of horses 0, 3, 6 and 9. | `horseHeight`, `MyZone.cpp::drawAnimatedCarousel` |
| Constant speed | Press **V** to request a continuous 6 m/s lap. Press again to request the station cycle. Both changes take effect in the cruise section. | `MyZone.cpp` / `updateCoaster`, `CoasterPath.cpp` / `atDistance` |
| Catmull–Rom | Press **B** to see the converted cubic pieces. | `CoasterPath.cpp`: `CoasterPath::build` |
| External keyframes | Change a valid intermediate angle and relaunch without recompiling. | `MyZone::init`, `RideMotion.cpp`: `BoardingBoom::load`, `BoardingBoom::angle` |

### Moving elements

| Element and location | Purpose and motion | Parameters and trigger | Principle and code |
|---|---|---|---|
| Sky Wheel rim and spokes, back of park | Carry visitors around the axle. | 10°/s, continuous | Arcs. `drawAnimatedWheel` |
| Sky Wheel cabin suspensions | Pivot relative to the spokes to keep floors level. | `−(wheelAngle + spokeAngle)`, continuous | Two coordinated joints. `drawAnimatedWheel` |
| Carousel deck and canopy, east | Carry the horses around the center pole. | −21°/s, continuous | Arcs. `drawAnimatedCarousel` |
| Carousel horses | Rise and fall on their poles while the deck turns. | 0.30 m amplitude, 3.2 s period, 12 phase offsets, continuous | Staggered timing. `horseHeight` and `drawAnimatedCarousel` |
| Entrance leaves | Open or narrow the entrance around their hinges while leaving the central walk open. | 36° to 82°, 2 s, **G** | Slow in and slow out. `GateMotion::update` and `drawGateLeaves` |
| Coral Run train, west | Boards, starts, runs a lap and brakes at the platform. | 6 s dwell, 6 m/s cruise, 2.5 s acceleration and braking, 2.2 m car spacing. Timed cycle; **V** bypasses stops and ramps. | Arcs and smooth speed changes. `CoasterPath::travelDistance`, `MyZone::updateCoaster` |
| Boarding boom, west | Opens while the train is parked and lowers before departure. | Four editable keyframes at 0, 1.5, 4.5 and 6 s into the dwell. | Slow in and slow out, coordinated with the train. `BoardingBoom` |
| Fountain droplets, central plaza | Fly out from the spout and return to the basin. | 144 simulated drops from startup, continuous | Ballistic arcs and velocity-dependent elongation. `FountainSpray` |

### Coordinate tree and timing

```text
Plot
└─ Wheel root: T(kWheelX·scaleX + diagnosticShift, 0, kWheelZ·scaleZ) · S(w, w·scaleY, w)
   ├─ deck, stationary supports and sign
   └─ Rim assembly: T(0, 15.5, 0) · Rz(θ), θ = 8° + (10°/s · t mod 360°)
      └─ Spoke i: Rz(αᵢ), αᵢ = i · 30°
         └─ Suspension joint: T(0, 11.5, 0) · Rz(−θ − αᵢ)
            └─ Cabin: T(0, −1.8, 0), with its body, seat, posts and roof
```

The rim and the cabin pivot rotate simultaneously. For spoke 0, the rim goes from 8° to 88° in eight seconds while the pivot goes from −8° to −88° relative to its parent. The rotations add to `θ + αᵢ − θ − αᵢ = 0°`, so the cabin travels around the axle without tilting. The two spoke planes at `z = ±1.3 m` leave space for the cabins. **H** shifts the whole parent by 3 m.

### Carousel: periodic motion

Each horse inherits the deck rotation about Y, a placement angle of `30°·i` and the pole translation `(5.2, 0.6, 0)`. Its additional local height is `Δyᵢ(t) = 0.30 sin(2πt/3.2 + 2πi/12)` metres. At reset, horses 0, 3, 6 and 9 have offsets 0, +0.30, 0 and −0.30 m; horses 0 and 6 move in opposite vertical directions. A negative deck rate moves the horse at +X toward +Z, matching its head.

### Gate and boarding boom: easing

The easing function is `s(u) = 3u² − 2u³` with `u = clamp(elapsed / duration, 0, 1)`.
`s′(u) = 6u − 6u²`, so `s′(0) = s′(1) = 0`. Lerp combines the endpoint angles using
`s(u)`. A **G** command during travel samples the current angle and angular velocity. A cubic
Hermite term `T·v₀·u(1−u)²` carries that velocity into the new path and leaves zero velocity at the
new endpoint. The leaf geometry applies `T(p) · R · T(−p)` around its own hinge.

The boom reads [four textual keyframes](assets/coral-run-gate.txt) in `init` using `assetPath`.
The train clock selects the active pair. Changes to values take effect on the next launch.
The loader checks the whole table before replacing its defaults.

For a complete gate opening, `angle = 36° + 46°·s(u)` and `d(angle)/dt = (46°/2 s)·s′(u)`. Zero endpoint slopes mean zero angular velocity at both ends. At one second the angle is 59°. The Hermite correction is needed only if a new command interrupts the motion.

The boom uses `u = (t − t₀)/(t₁ − t₀)` within each keyframe pair. It rises during 0–1.5 s, stays up until 4.5 s and lowers by 6 s. The train then departs. In **V** mode the train passes through the station with the boom at the departure angle.

### Coral Run: math in code

Local knots in `CoasterPath.cpp` define a closed uniform Catmull–Rom spline. For a piece joining
`Kᵢ` to `Kᵢ₊₁`, the cubic Bézier control points are
`[Kᵢ, Kᵢ + (Kᵢ₊₁−Kᵢ₋₁)/6, Kᵢ₊₁ − (Kᵢ₊₂−Kᵢ)/6, Kᵢ₊₁]`.
The common endpoint is `Kᵢ₊₁` and both derivatives there are `(Kᵢ₊₂−Kᵢ)/2`.

The endpoint tangents of a cubic are `3(P₁−P₀)` and `3(P₃−P₂)`. Matching the first to `(Kᵢ₊₁−Kᵢ₋₁)/2` gives the factor 1/6; matching the second gives the other interior control. Indices wrap modulo 13.

**Piece 6 by hand.** The four knots are `K₅ = (−10.65, 2, 7.4)`, `K₆ = (−10.2, 3.8, −3)`, `K₇ = (−7.5, 7.2, −14)` and `K₈ = (0, 9.65, −20)`.

```text
P₀ = K₆
P₁ = K₆ + (3.15, 5.2, −21.4)/6 = (−9.675, 4.666667, −6.566667)
P₂ = K₇ − (10.2, 5.85, −17)/6  = (−9.2, 6.225, −11.166667)
P₃ = K₇
```

#### All control points and C¹ joins

Local coordinates in metres, rounded only for display. Each row ends at the start of the next row, including the seam.

| Piece | P₀ | P₁ | P₂ | P₃ |
|---|---|---|---|---|
| 0 | (6.5, 1.15, 16.2) | (5.616667, 1.121667, 16.55) | (6.041667, 1.15, 16.2) | (4.25, 1.15, 16.2) |
| 1 | (4.25, 1.15, 16.2) | (2.458333, 1.15, 16.2) | (-2.458333, 1.15, 16.2) | (-4.25, 1.15, 16.2) |
| 2 | (-4.25, 1.15, 16.2) | (-6.041667, 1.15, 16.2) | (-5.616667, 1.121667, 16.55) | (-6.5, 1.15, 16.2) |
| 3 | (-6.5, 1.15, 16.2) | (-7.383333, 1.178333, 15.85) | (-8.858333, 1.178333, 15.566667) | (-9.55, 1.32, 14.1) |
| 4 | (-9.55, 1.32, 14.1) | (-10.241667, 1.461667, 12.633333) | (-10.541667, 1.586667, 10.25) | (-10.65, 2, 7.4) |
| 5 | (-10.65, 2, 7.4) | (-10.758333, 2.413333, 4.55) | (-10.725, 2.933333, 0.566667) | (-10.2, 3.8, -3) |
| 6 | (-10.2, 3.8, -3) | (-9.675, 4.666667, -6.566667) | (-9.2, 6.225, -11.166667) | (-7.5, 7.2, -14) |
| 7 | (-7.5, 7.2, -14) | (-5.8, 8.175, -16.833333) | (-2.5, 9.65, -20) | (0, 9.65, -20) |
| 8 | (0, 9.65, -20) | (2.5, 9.65, -20) | (5.8, 8.175, -16.833333) | (7.5, 7.2, -14) |
| 9 | (7.5, 7.2, -14) | (9.2, 6.225, -11.166667) | (9.675, 4.666667, -6.566667) | (10.2, 3.8, -3) |
| 10 | (10.2, 3.8, -3) | (10.725, 2.933333, 0.566667) | (10.758333, 2.413333, 4.55) | (10.65, 2, 7.4) |
| 11 | (10.65, 2, 7.4) | (10.541667, 1.586667, 10.25) | (10.241667, 1.461667, 12.633333) | (9.55, 1.32, 14.1) |
| 12 | (9.55, 1.32, 14.1) | (8.858333, 1.178333, 15.566667) | (7.383333, 1.178333, 15.85) | (6.5, 1.15, 16.2) |

At every join, `P₃ = Q₀` and `3(P₃−P₂) = 3(Q₁−Q₀)` for successive pieces P and Q. For example, at 6 → 7 both differences before multiplying by three are `(1.7, 0.975, −17/6)`. The table uses unrounded controls.

| Join | End derivative | Next start derivative |
|---|---|---|
| 0 → 1 | (-5.375, 0, 0) | (-5.375, 0, 0) |
| 1 → 2 | (-5.375, 0, 0) | (-5.375, 0, 0) |
| 2 → 3 | (-2.65, 0.085, -1.05) | (-2.65, 0.085, -1.05) |
| 3 → 4 | (-2.075, 0.425, -4.4) | (-2.075, 0.425, -4.4) |
| 4 → 5 | (-0.325, 1.24, -8.55) | (-0.325, 1.24, -8.55) |
| 5 → 6 | (1.575, 2.6, -10.7) | (1.575, 2.6, -10.7) |
| 6 → 7 | (5.1, 2.925, -8.5) | (5.1, 2.925, -8.5) |
| 7 → 8 | (7.5, 0, 0) | (7.5, 0, 0) |
| 8 → 9 | (5.1, -2.925, 8.5) | (5.1, -2.925, 8.5) |
| 9 → 10 | (1.575, -2.6, 10.7) | (1.575, -2.6, 10.7) |
| 10 → 11 | (-0.325, -1.24, 8.55) | (-0.325, -1.24, 8.55) |
| 11 → 12 | (-2.075, -0.425, 4.4) | (-2.075, -0.425, 4.4) |
| 12 → 0 | (-2.65, -0.085, 1.05) | (-2.65, -0.085, 1.05) |

#### de Casteljau at t = 0.5

For piece 6, replace each adjacent pair A, B by `(A+B)/2` at each level, keeping full precision until display.

1. First midpoints: `(−9.9375, 4.233333, −4.783333)`, `(−9.4375, 5.445833, −8.866667)`,
   `(−8.35, 6.7125, −12.583333)`.
2. Second midpoints: `(−9.6875, 4.839583, −6.825)` and `(−8.89375, 6.079167, −10.725)`.
3. Final midpoint: **`(−9.290625, 5.459375, −8.775)`**. The gold sphere takes these independent constants.

`drawCoasterPathProof` places the marker independently of the runtime evaluator. The coaster origin in city coordinates is `(230 − 24·2, 0, −220 + 0.5) = (182, 0, −219.5)`. Adding the local midpoint puts the sphere at **`(172.709375, 5.459375, −228.275)`**. Press **B** and compare the sphere with the curve in the [close-up](report/phase2/bezier-detail.png).

The runtime point is `B(u) = (1−u)³P₀ + 3(1−u)²uP₁ + 3(1−u)u²P₂ + u³P₃`. Its unit tangent `f = B′(u)/‖B′(u)‖` supplies yaw `atan2(f.x, f.z)` and pitch `−asin(clamp(f.y,−1,1))`. These rotations align car-local +Z with the track. Each car samples its own tangent at a signed arc offset of −3.3, −1.1, +1.1 or +3.3 m from the center.

### Constant speed: distance versus time

Equal increments of the curve parameter cover unequal distances. `build` divides each piece into 64 intervals, accumulating chord lengths in 833 entries including zero. For a distance between entries `S[j]` and `S[j+1]`, `atDistance` finds the bracket by binary search and evaluates the curve at `q = (j + (s−S[j])/(S[j+1]−S[j]))/64`. The integer part selects the piece and the fractional part is its local parameter.

**Before and after distance remapping.** We evaluated one lap starting at knot 0 with 999 equal time intervals of `Δt = L/(6·999)` seconds. The speed estimate is the distance between successive positions divided by Δt. Both runs use the same knots and duration, without boarding. These are independent numerical calculations in double precision, not CityLab frame timings.

| Method | Minimum (m/s) | Mean (m/s) | Maximum (m/s) |
|---|---:|---:|---:|
| Uniform parameter, q = 13i/999 | 0.933 | 6.000 | 9.805 |
| Distance lookup, s = Li/999 | 5.980 | 6.000 | 6.017 |

The small residual variation comes from finite chord sampling and interpolation. The uniform-parameter baseline is a numerical comparison, **not** the default ride. Both interactive modes use the same distance lookup with `L ≈ 99.9075 m`.

- **Normal:** 6 s dwell, a 2.5 s acceleration covering 7.5 m, cruise for `L−15` metres and a 2.5 s braking ramp covering the last 7.5 m. Total: `6 + 2·2.5 + (L−15)/6 ≈ 25.15 s`.
- **V** advances by `s ← (s + 6·frame.dt) mod L`, measured from the boarding point. A lap takes `L/6 ≈ 16.65 s`. Both directions of the switch wait until `7.5 ≤ s ≤ L − 7.5`, where normal and continuous travel share the same position, speed and boom angle. On return, `updateCoaster` recovers the normal cycle time using `6 + 2.5/2 + s/6`. A second press before the switch cancels the request.

### Fountain: geometry and particles

`drawFountain` revolves 27 profile points around Y with 12 slices. The 26 quad strips and two cap fans submit `26·2·13 + 2·14 = 704` vertices for the solid fountain and water surfaces, excluding spray. The model and simulation share `kNozzleHeightM` and `kPoolSurfaceM`.

Each drop starts at `(0, 3.42, 0)` m in fountain-local coordinates. Azimuth is uniform on
`[0, 2π)`, horizontal speed spans 0.95–1.45 m/s, vertical speed spans 2.8–3.3 m/s, and lifetime
spans 1.12–1.40 s. An expired drop or one that reaches pool level 0.48 m is immediately reused.
A seeded generator and prefilled initial ages make reset reproducible. Rendering batches the
144 drops as colored tetrahedra.


`FountainSpray::reset` uses seed 1302. In `draw`, normalized age blends size from 0.052 to 0.022 m and color from light cyan toward deeper blue. Speed increases the vertical stretch. Each of the 144 droplets uses four triangles, or 1,728 submitted vertices in total.

#### Two velocity-first Euler steps

`update` accumulates `frame.dt` and runs fixed `1/120 s` substeps. `advance` uses **semi-implicit Euler**: compute acceleration from the old velocity, update velocity, then use the **new** velocity for position. Gravity and drift are in m/s²; the linear drag coefficient is 0.38 s⁻¹.

```text
aₙ   = (0, −9.81, 0) + (0.22, 0, 0) − 0.38 vₙ
vₙ₊₁ = vₙ + h aₙ
xₙ₊₁ = xₙ + h vₙ₊₁
```

For the hand calculation only, take `h = 0.1 s`, `x₀ = (0, 3.42, 0) m`, `v₀ = (1.2, 3, 0) m/s`.

```text
a₀ = (0.22 − 0.38·1.2, −9.81 − 0.38·3, 0) = (−0.236, −10.95, 0)
v₁ = (1.2, 3, 0) + 0.1 a₀                 = (1.1764, 1.905, 0)
x₁ = (0, 3.42, 0) + 0.1 v₁                = (0.11764, 3.6105, 0)

a₁ = (0.22 − 0.38·1.1764, −9.81 − 0.38·1.905, 0) = (−0.227032, −10.5339, 0)
v₂ = (1.1764, 1.905, 0) + 0.1 a₁                 = (1.1536968, 0.85161, 0)
x₂ = (0.11764, 3.6105, 0) + 0.1 v₂               = (0.23300968, 3.695661, 0)
```

### Controls and evidence

| Key | Action |
|---|---|
| G | Toggle the entrance leaves between the open and narrower angles |
| B | Show or hide the Coral Run curve, control polygon and proof sphere |
| V | Request a change between continuous 6 m/s travel and the boarding cycle. The change takes effect on the cruise section. |
| F8 | Return to normal mode and restore initial angles, train at the platform, initial spray and default diagnostic visibility |
| M / T / H / L | Phase 1 transform proofs, wheel-parent shift and display-list comparison |

| Wheel at the start | Wheel at about 8 s |
|---|---|
| ![Sky Wheel near reset](report/phase2/wheel-start.png) | ![Sky Wheel after approximately eight seconds](report/phase2/wheel-later.png) |

![Bézier route, control polygon and gold verification point](report/phase2/bezier-controls.png)
![Close view of the gold sphere at B(0.5)](report/phase2/bezier-detail.png)
![Fountain spray](report/phase2/fountain.png)
![Park entrance at 1.7 m eye height](report/phase2/entrance.png)

The six Phase 2 images were captured with **F12**. Both wheel captures use `249,14,-210,-45,3`, so the camera stays fixed while the cabin moves. The [capture guide](report/README.md#phase-2-captures) records the camera positions and scene controls. Checker, lint and motion test results are in [Phase 2 validation](report/phase2/validation.txt).

### Phase 2 contributions, sources and tools

- **Mahsa Kashani:** Coral Run path and normal ride cycle.
- **Mahya Beheshti:** velocity-first particle integration, carousel direction and wheel clearance corrections, tiered fountain and shared spray constants, constant-speed mode and report revision.
- **Sources:** CityLab SDK, Phase 2 specification and course lectures 14–17. The Phase 1 asset credits still apply.
- **AI assistance:** OpenAI Codex assisted with the initial implementation, mathematical examples, tests and captures. ChatGPT assisted with code review, fountain and coaster changes, independent numerical checks and revising this report.
