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

All report images were regenerated on December 11, 2026 after the final layout, collider and
bonus commits. The evidence follows section 7 (pages 9–10) of
[the Phase 1 specification](../../CG_Project_Phase1_BuildThePlot.pdf): the labelled plan above,
gate view at 1.7 m eye height, aerial view, landmark close-up, matrix-order pair and parent test.
The bonus view below also shows the shear tower, recursive tree and a turned entrance column.

The captures are unedited CityLab renders saved with `--screenshot`, which uses the same
framebuffer-saving function as F12. Camera coordinates and diagnostic states are recorded in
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

- **Mahya Beheshti:** Initial Aurora Park models for four attractions, entrance and pedestrian layout; display-list setup, geometry-budget and ride-proportion fixes; landscaping,  validation and report screenshots (commits `a8cb3fb`, `1f6b551`, `9656bdd`).
- **Mahsa Kashani:** Fence and landscape collider fixes, bumper-car signage and boom barriers; shear tower, recursive tree and turned-column bonuses; picnic sets, fountain and direction signs; layout refinements, display-list toggle, final code fixes and README revision (commits `ead3239` through `adb3e45`).
- **External sources:** none except the SDK prop `props::bench`. No external models, textures or images.
- **AI tools:** OpenAI Codex (design, code, report draft, running build/check/lint, screenshots, commit-history review and final vertex/timing measurements) and
  Claude (review of the code against the phase specification and editing of this report).
