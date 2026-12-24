# team08 · Shopping Mall

This folder belongs to our team alone. Nothing outside `teams/team08/` is changed.

## Members

| Name | Student ID | GitHub login |
|---|---|---|
| Roza Ganjipour | 40131040 | rozagp |
| Bardia Sabagh | 40131411 | bardia1122 |

## Place

- Plot: **CO-2** (commercial district, 80 × 100 m, gate on +z)
- Place from `city/places.json`: `shopping-mall` (مرکز خرید)
- The idea in one paragraph: a modern shopping centre seen down one main axis.
  From the street gate a stone boulevard lined with trees and lamps leads
  past a round fountain plaza to the three-storey glass mall, with its shop
  signs on the ground floor and an entrance under a curved glass canopy. A
  glass dome on the mall roof is the landmark you see from the street. On the
  left, a driveway with a boom gate runs to a two-deck parking garage with a
  ramp; on the right is a food court with a vaulted roof, an awning and a
  terrace of tables and parasols. Gardens with trees fill the back corners.

## Phases

| Phase | What we built | Status |
|---|---|---|
| 1 | Mall with glass dome, food court, parking garage, boulevard, fountain plaza, gardens | done |
| 2 | Rooftop Ferris wheel (hierarchy), entrance doors and garage boom (easing), kiddie train on a Bezier loop, fountain jets (particles), a car's pick-up trip, swaying banners (bonus) | done |
| 3 | | |

## Keys

| Key | What it does |
|---|---|
| G | opens / closes the mall's entrance doors (eased; pressing again mid-way turns them back smoothly) |
| P | shows the train's Bezier path, its control polygons and the hand-computed B(0.5) sphere |
| O | order experiment: swaps R and T(p) of the garage barrier boom (visible while the boom is lifted) |
| V | shows the hand-computed awning vertex as a magenta sphere |
| F8 | (the city) puts every motion back to its start |

## Code map

| File | What it holds |
|---|---|
| `src/MallZone.cpp` | the zone: `init()` builds the dome mesh and the display list, adds colliders; `draw()` calls the list and the barrier |
| `src/Layout.h`, `src/Layout.cpp` | **state**: every position, angle and size as data (`SiteLayout`, `Placement`, `CarSlot`), derived from `ctx.plot()` |
| `src/CustomShapes.*` | hand-made shapes: `wedge`, `barrelVault`, `RevolvedDome` (surface of revolution) |
| `src/Parts.*` | reusable objects: tree, car, table set, lamp post, planter, facade bay, entrance bay |
| `src/Buildings.*` | the mall (hierarchy), the dome landmark, the food court, the garage, the barrier, building colliders |
| `src/Site.*` | ground, lawns, paths, driveway, pick-up turnaround, terrace, fountain, street furniture, site colliders |
| `src/Animation.*` | phase 2 maths: `easeInOut`, `EasedValue`, `CubicBezier` (Bernstein and de Casteljau), `BezierPath` (C1 splines, arc-length table, key-P drawing) |
| `src/FerrisWheel.*` | the moving hierarchy on the roof |
| `src/EntranceDoors.h` | the key-driven eased doors |
| `src/GarageTraffic.*` | the car's timed trip and the boom that lifts for it |
| `src/KiddieTrain.*` | the train on its closed Bezier loop |
| `src/FountainJets.*` | the particle system |
| `src/Banners.*` | the swaying banners (bonus: periodic motion) |

Drawing functions only draw in their own local frame; where an object
stands is data in `SiteLayout`. Plot sizes are read from `ctx.plot()`
(`halfWidth = plot.width / 2`, `halfDepth = plot.depth / 2`), never written as 40 or 50.

## Site plan

![Site plan with the name of every part](report/site-plan.jpg)

## Minimums (Table 1)

| Item | Our plot | Where |
|---|---|---|
| Ground and paths | whole plot designed: paving, 7 lawns, boulevard with inlays, mall plaza, fountain plaza, cross path, driveway with zebra crossing, wooden terrace. No plain area above 20 × 20 m (garage decks have painted bays and cars, the mall roof has the dome, skylights and AC units). Paths join the gate to the mall, the garage and the food court | `Site.cpp` `drawGround()`, `Layout.cpp` (lawns) |
| Main structures | 3: **mall** (3 floors, 13.5 m, 28 m with the dome; > 60 parts), **food court** (walls, 6 glass bays, roof slab, 3 vaults, awning, name board, 6 planters), **parking garage** (2 decks + ground, 15 columns, slabs, parapets, ramp, painted bays, 26 cars, lift tower 9.6 m) | `Buildings.cpp` `drawMall()`, `drawFoodCourt()`, `drawGarage()` |
| Landmark | the glass dome on the mall roof: plinth, drum, 12 pilasters, gilded ring, glass dome, lantern, lantern cap, spire (19 parts), top at 28 m, seen from the gate | `Buildings.cpp` `drawDomeLandmark()` |
| Basic transforms | translate, rotate and scale everywhere. Non-uniform scale: `scaledBox()` (`glScalef(w, h, d)` of a unit box, used for walls, slabs, glass, signs...), tree crowns `S(1, 1.3, 1)`, entrance canopy `S(1, 0.35, 1)`, awning `S(21, 0.3, 2.2)`, lantern cap. Rotations about axes other than y: awning `Rx(15°)`, barrier boom `Rz(70°)`, car wheels `Rz(90°)`, fountain bowl `Rx(180°)` | `Parts.cpp`, `Buildings.cpp`, `Site.cpp` |
| Rotation about a point | 3: mall door leaf about its hinge, garage barrier boom about its pivot, food-court awning about its top back edge; each marked `// T(p)`, `// R`, `// T(-p)` | `Parts.cpp` `drawEntranceBay()`, `Buildings.cpp` `drawBarrier()` and `drawFoodCourtBuilding()` |
| Reuse | `drawTree` ×32 (rows by a rule + array), `drawCar` ×26 (row data), `drawTableSet` ×6 (3 × 2 grid, yaw by index), `drawLampPost` ×10 (loop over z), `drawFacadeBay` ×52, `drawPlanter` ×6. Trees vary in scale and yaw; cars and side bays are turned | `Layout.cpp`, `Parts.cpp`, `Site.cpp` `drawEach()` |
| Hand-made shapes | `wedge` (closed prism, 5 faces: garage ramp, awning) and `barrelVault` (closed, 12 curved faces + base + 2 × 12 cap triangles = 37 faces: 3 food-court roof vaults, mall entrance canopy) | `CustomShapes.cpp` |
| Hierarchy | mall → floor (×3) → facade bays (16 per floor: 8 front, 4 + 4 on the sides), plus the roof frame → dome | `Buildings.cpp` `drawMall()`, `drawMallFloor()` |

Vertex budget: 77 742 of 100 000 per frame (`check`).

## Hierarchy (section 6)

```text
Plot frame
└── Mall frame               M_mall  = T(0, 0, -30) · Ry(0°)
    ├── Shell (body, roof slab, parapets, AC units, skylights)
    ├── Floor f frame        M_floor = T(0, 4.5·f, 0)          f = 0, 1, 2
    │   ├── Slab band                                            (f > 0)
    │   ├── Front bay b      M_bay   = T(-21 + 6·b, 0, 13.7)    b = 0..7
    │   │   └── mullions, glass, sign band  (or entrance doors on f = 0, b = 3, 4)
    │   ├── Left bay  s      M_bay   = T(-23.7, 0, -10.5 + 7·s) · Ry(-90°)
    │   └── Right bay s      M_bay   = T( 23.7, 0, -10.5 + 7·s) · Ry(+90°)
    ├── Entrance canopy      T(0, 4.6, 17) · Ry(90°) · S(1, 0.35, 1)
    └── Roof frame           T(0, 14, 0)
        └── Dome landmark: plinth, drum, pilasters, ring, dome, lantern, cap, spire
```

Each frame is defined only relative to its parent. The parent test: change
`mall` in `Layout.cpp` (for example `mall.x = 5` or `mall.yaw = 10`) and the
floors, bays, canopy and dome all move with it.

## Math in Code

The food-court awning (`Buildings.cpp`, `drawFoodCourtBuilding()`) is a unit
wedge, scaled, then tilted down about its hinge (the top back edge where it
meets the wall), then placed in the food-court frame:

```text
M = T(27, 0, 6) · T(0, 3.4, 8.1) · T(p) · Rx(15°) · T(-p) · S(21, 0.3, 2.2),    p = (0, 0.3, -1.1)
```

| Factor | Role | Code |
|---|---|---|
| `S(21, 0.3, 2.2)` | stretches the unit wedge to 21 m wide, 0.3 m thick, 2.2 m deep (non-uniform scale) | `glScalef(kAwningWidth, kAwningThickness, kAwningDepth)` |
| `T(-p)` | moves the hinge to the origin | `glTranslatef(0, -t, d/2)` |
| `Rx(15°)` | tilts the awning down by 15° | `glRotatef(kAwningTiltDegrees, 1, 0, 0)` |
| `T(p)` | puts the hinge back; it has not moved | `glTranslatef(0, t, -d/2)` |
| `T(0, 3.4, 8.1)` | the awning frame: 3.4 m up, its centre 1.1 m in front of the glass (z = 7 + 1.1) | `glTranslatef(0, kAwningY, D/2 + d/2)` |
| `T(27, 0, 6)` | the food-court frame in the plot (`layout.foodCourt`) | `glTranslatef(fc.x, fc.y, fc.z)` |

With `c = cos 15° = 0.9659`, `s = sin 15° = 0.2588`:

```text
        | 1  0   0  0 |
Rx(15°)=| 0  c  -s  0 |        M = | 21   0       0       27      |
        | 0  s   c  0 |            |  0   0.2898 -0.5694   3.1255 |
        | 0  0   0  1 |            |  0   0.0776  2.1250  13.9849 |
                                   |  0   0       0        1      |
```

### A vertex by hand

Vertex A of the unit wedge, the front bottom-left corner, is `(-0.5, 0, 0.5)`.

| Step | Result |
|---|---|
| `S(21, 0.3, 2.2)` | (−10.5, 0, 1.1) |
| `T(-p)` = T(0, −0.3, 1.1) | (−10.5, −0.3, 2.2) |
| `Rx(15°)`: y' = y·c − z·s, z' = y·s + z·c | y' = −0.2898 − 0.5694 = −0.8592; z' = −0.0776 + 2.1250 = 2.0474 → (−10.5, −0.8592, 2.0474) |
| `T(p)` = T(0, 0.3, −1.1) | (−10.5, −0.5592, 0.9474) |
| `T(0, 3.4, 8.1)` | (−10.5, 2.8408, 9.0474) |
| `T(27, 0, 6)` | **(16.5, 2.841, 15.047)** |

`MallZone.cpp` draws a small sphere at these hand-computed numbers (key
**V**), and at start-up it also logs the same product computed with glm:
`awning vertex by glm: (16.5, 2.84082, 15.0474), by hand: (16.5, 2.841, 15.047)`.
The sphere sits exactly on the corner of the awning:

![The sphere on the computed vertex](report/vertex-check.jpg)

## Order experiment

The garage barrier boom (`Buildings.cpp`, `drawBarrier()`, key **O**). In the
boom's frame the hinge is `p = (-L/2, 0, 0)`.

- Correct: `T(boom) · T(p) · Rz(70°) · T(-p)`. The boom turns about the hinge on the post.
- Swapped: `T(boom) · Rz(70°) · T(p) · T(-p)`. Now `T(p) · T(-p) = I`, so this is
  `T(boom) · Rz(70°)`: the boom turns about its own centre. Its left half
  swings down into the ground, and it is no longer attached to the post.

| Before (correct) | After (R and T(p) swapped) |
|---|---|
| ![before](report/order-before.jpg) | ![after](report/order-after.jpg) |

## Bonus: surface of revolution

`RevolvedDome::build()` in `CustomShapes.cpp`: a quarter ellipse profile
`(R cos φ, H sin φ, 0)`, φ from 0 to 90° in 12 stacks, is turned about y in
32 slices. Every vertex and normal is computed with the matrix `Ry(θ)`
written out (`glm::mat3` with the columns of Ry), once in `init()`. That gives
13 × 33 = 429 vertices, drawn with `GL_QUAD_STRIP` bands and a closing fan.
The same mesh is reused 3 times: the main dome, the gilded lantern cap
(scaled small) and the fountain bowl (turned 180° about x and flattened).

## Pictures

| | |
|---|---|
| ![From the gate, at eye height](report/gate.jpg) | ![From above](report/aerial.jpg) |
| ![The landmark close up](report/landmark.jpg) | ![Fountain plaza](report/fountain-plaza.jpg) |
| ![Food court and terrace](report/food-court.jpg) | ![Inside the garage](report/garage.jpg) |
| ![Entrance door turned about its hinge](report/entrance-door.jpg) | |

## Check

`py tools/citylab.py check team08`: PASS, 0 failures. Vertex budget
77 742 / 100 000, every vertex inside the plot, the gate is open, OpenGL
usage balanced, 76 colliders. The draw-time line must be measured on our own
computers (the run used for these pictures had no graphics card).

## Contributions, sources and AI tools

The work was split in two halves of about the same size; each member
committed their own half.

- **Roza Ganjipour**: the site and the building blocks.
  - `team.json`, `assets/`
  - `Layout.h/.cpp`: the site layout as data (positions, sizes, lawns, tree
    rows and groves, lamps, benches, terrace grid, parking spaces)
  - `CustomShapes.h/.cpp`: the hand-made `wedge` and `barrelVault`, and the
    surface of revolution `RevolvedDome` (bonus)
  - `Parts.h/.cpp`: the reusable tree, car, table set, lamp post, planter,
    facade bay, and the entrance bay with the door turned about its hinge
  - `Site.h/.cpp`: ground, lawns, paths, driveway, terrace, fountain and the
    site colliders
- **Bardia Sabagh**: the buildings, the zone and the report.
  - `Buildings.h/.cpp`: the mall and its hierarchy, the dome landmark, the
    food court with its awning, the parking garage, the barrier (order
    experiment) and the building colliders
  - `MallZone.cpp`: the zone (display list, keys, vertex check)
  - `README.md` and `report/`: this report, the hand calculation and the
    screenshots
- AI tools: Claude (Anthropic) helped draft code and the report text.
- Sources and licences: no external images or files; all geometry is our
  own code using the CityLab SDK. The benches and flower beds are the city's
  `props::bench()` and `props::flowerBed()`.

---

# Phase 2 · Animate the Plot

The mall comes alive. A small **Ferris wheel** turns on the roof beside the
dome, and its gondolas stay level. A **kiddie train** gives rides round the
fountain and up the boulevard on a closed Bezier loop, while the **fountain**
throws real jets of water (particles). The **entrance doors** open with a key.
A shopper's **car** pulls out of the garage on a timer: the **boom lifts** before
it arrives, it stops at the new **pick-up turnaround** by the street, then
comes back and reverse-parks into its bay. Sale **banners** sway on the lamp posts.

Every motion is advanced in `MallZone::update()` with `frame.dt` only. `draw()` is
`const` and only reads the state. Each motion is its own class with named
constants in real units, and `reset()` (F8) returns all of them to their start.

## Minimums (Table 1)

| Row | Our plot | File / function |
|---|---|---|
| 1 · Moving elements | 7 elements in 5 areas: Ferris wheel (roof), entrance doors (mall front), kiddie train and fountain jets (fountain plaza), banners (boulevard), car and boom (driveway and garage). The wheel, train, jets and banners are seen from the gate | `MallZone.cpp` `update()`, `draw()` |
| 2 · Moving hierarchy | Ferris wheel: base → wheel → 8 gondolas (3 levels). Joint 1 `Rz(θ)` and joint 2 `Rz(-(θ + 45k))` both turn a full 360° at the same time | `FerrisWheel.cpp` `FerrisWheel::draw()` |
| 3 · Interpolation and easing | Doors: key **G**, 0° ↔ 90° about the hinges in 1.8 s. Boom: by time, 0° ↔ 80° about its hinge in 2.0 s, twice per 47.3 s cycle. The car's three legs are eased too. Both rotations are about a point that is not the part's centre (commented `T(p) · R · T(-p)`) | `EntranceDoors.h`, `Animation.cpp` `EasedValue`, `Parts.cpp` `drawEntranceLeaves()`, `GarageTraffic.cpp` `boomAt()`, `Buildings.cpp` `drawBarrier()` |
| 4 · Bezier path | 6 cubic segments, 58.17 m, closed; every joint C1, including segment 5 → 0. The train faces `B'(u)`. Key **P** shows the curve and its control polygons | `KiddieTrain.cpp` `init()`, `draw()`; `Animation.cpp` `BezierPath` |
| 5 · Particle system | 360 particles alive at once; gravity plus drag towards the wind; random direction, speed and life; size and colour change with age | `FountainJets.cpp` |
| 6 · Phase 1 plot | All phase 1 minimums kept (see below); F8 resets every motion | `MallZone::reset()` |

Phase 1 changes, all for the motions: the boom moved 4 m inwards and the
turnaround was paved on part of the left corner lawn. The two fountain benches
moved 1.3 m out, clear of the train. The fountain's solid "jet" became
nozzles, since the jets are now particles. The entrance doors start closed:
they were fixed at 40° and are now opened with G. The garage boom and the
awning still turn about their hinges, so the phase 1 "rotation about a point"
minimum still holds.

## Moving elements

| Element | Meaning in a mall | Kind of motion | Parameters | Starts | Animation principle |
|---|---|---|---|---|---|
| Ferris wheel | a rooftop ride, the plot's attraction | hierarchy: wheel `Rz(θ)`, gondolas `Rz(-(θ+45k))` | 1.2 rpm (7.2 °/s), R = 6.5 m, 8 gondolas | always | the cabins hang level (each child cancels its parents' turn) |
| Entrance doors | shoppers going in | eased rotation about the hinges | 0 → 90°, 1.8 s | key G | slow in, slow out |
| Garage boom | access control for the car park | eased rotation about the hinge | 0 → 80°, 2.0 s, fully up 0.5 s before the car arrives | by time (from the car's timetable) | slow in, slow out |
| Shopper's car | a car leaving for the pick-up point and coming back | eased distance along three C1 Bezier legs | 4 m/s average (6 m/s peak) forward, 1.6 m/s reversing; 4 s pick-up stop; 47.3 s cycle | by time | slow in, slow out; **follow-through** (the body dips when braking) |
| Kiddie train | children's rides round the plaza | closed Bezier loop, equal steps in u | 2.0 m/s on average (1.1 to 3.3 m/s), 3 cars | always | **arcs** |
| Fountain jets | the water feature | particles, Euler | 360 particles, g = 9.81 m/s², k = 0.35 1/s, wind (0.8, 0, 0.4) m/s | always | arcs (parabolas) |
| Sale banners | advertising that moves in the wind | periodic rotation about the top edge | A = 9°, T = 3.4 s, φ = 0.12 rad/m along the boulevard | always | (bonus 1) |

**Coordinated pairs:**

- car ↔ boom: the boom's lift times are computed from the car's own timetable in `GarageTraffic::init()`.
- train wheels ↔ train speed: the wheels turn by s / r.
- carriages ↔ engine: they stay 2.75 m and 5.30 m behind it along the curve.
- gondolas ↔ wheel.
- car wheels ↔ car speed, and steering ↔ path curvature: `δ = atan(wheelbase · κ)`.

## Moving hierarchy (section 2)

```text
Plot frame
└── Mall frame        T(0, 0, -30)                                (phase 1, applyMallFrame)
    └── Roof frame    T(0, 14, 0)
        └── Base      T(16.5, 0, -2.5)                            platform, 2 A-frames, axle
            └── Wheel T(0, 9.3, 0) · Rz(θ(t)),   θ(t) = 7.2°/s · t     joint 1 (rims, spokes, hub)
                └── Gondola k   Rz(45k) · T(6.5, 0, 0) · Rz(-(θ(t) + 45k)),   k = 0..7    joint 2
```

The total turn of a gondola is θ + 45k − (θ + 45k) = 0, so the cabin stays
upright, while its joint turns a full 360° relative to the wheel. Changing
`layout.mall` moves the wheel and all its motion with the mall. The rigid parts
(base, wheel, each gondola style) are display lists; only the transforms
between them change each frame.

## Math in Code

### The Bezier path (section 4)

Each segment is built from two knots `K` and their tangents `T`:
`P0 = K_i, P1 = K_i + T_i/3, P2 = K_i+1 − T_i+1/3, P3 = K_i+1`. Quarter
circles use `|T| = 1.65685 r` (r = 6.5 m round the fountain, 3.5 m for the
U-turn). Control points (x, z), plot frame, y = 0.05:

| Segment | P0 | P1 | P2 | P3 | Length |
|---|---|---|---|---|---|
| 0 | (3.500, 27.000) | (3.500, 25.067) | (6.500, 17.590) | (6.500, 14.000) | 13.38 m |
| 1 | (6.500, 14.000) | (6.500, 10.410) | (3.590, 7.500) | (0.000, 7.500) | 10.21 m |
| 2 | (0.000, 7.500) | (−3.590, 7.500) | (−6.500, 10.410) | (−6.500, 14.000) | 10.21 m |
| 3 | (−6.500, 14.000) | (−6.500, 17.590) | (−3.500, 25.067) | (−3.500, 27.000) | 13.38 m |
| 4 | (−3.500, 27.000) | (−3.500, 28.933) | (−1.933, 30.500) | (0.000, 30.500) | 5.50 m |
| 5 | (0.000, 30.500) | (1.933, 30.500) | (3.500, 28.933) | (3.500, 27.000) | 5.50 m |

Total length 58.17 m. C1 at every joint: P3 = Q0, and P3 − P2 = Q1 − Q0.

| Joint | P3 − P2 | Q1 − Q0 |
|---|---|---|
| 0 → 1 | (0, −3.590) | (0, −3.590) |
| 1 → 2 | (−3.590, 0) | (−3.590, 0) |
| 2 → 3 | (0, 3.590) | (0, 3.590) |
| 3 → 4 | (0, 1.933) | (0, 1.933) |
| 4 → 5 | (1.933, 0) | (1.933, 0) |
| 5 → 0 (closing) | (0, −1.933) | (0, −1.933) |

At start-up the zone also logs `largest C1 mismatch at a joint 0 m`.

**B(0.5) of segment 0 by de Casteljau, by hand:**

| Round | Points (midpoints, since t = 0.5) |
|---|---|
| 1 | A = ½(P0+P1) = (3.500, 26.034); B = ½(P1+P2) = (5.000, 21.328); C = ½(P2+P3) = (6.500, 15.795) |
| 2 | D = ½(A+B) = (4.250, 23.681); E = ½(B+C) = (5.750, 18.562) |
| 3 | **B(0.5) = ½(D+E) = (5.000, 21.121)** |

Check with Bernstein: (P0 + 3P1 + 3P2 + P3) / 8 = (5.000, 21.121). The code
logs `B(0.5) Bernstein (5, 21.1213), de Casteljau (5, 21.1213)`. Key P draws
a magenta sphere at the hand-computed (5.000, 21.121), which sits on the curve.

The train's parameter advances by equal steps:
du/dt = 6 · 2.0 / 58.17 = 0.206 segments/s. Its speed
|B'(u)| · du/dt is therefore continuous (C1), and it is lowest in the tight
U-turn. Its heading is `yaw = atan2(B'x, B'z)`.

### Easing function

`e(u) = 3u² − 2u³`, `u = elapsed / duration ∈ [0, 1]`, value = from + (to − from) · e(u).

`e'(u) = 6u − 6u²`, so **e'(0) = 0** and **e'(1) = 0**: the part starts with
zero speed and arrives with zero speed (slow in, slow out). A plain linear
interpolation has a constant e' = 1, so it would start and stop with a jolt.
The largest speed is e'(0.5) = 1.5, i.e. 1.5 times the average. If G is pressed
mid-motion, `EasedValue::retarget()` starts the new motion from the current
value, so there is no jump.

For the car, the distance along a leg is `s(t) = L · e(t/T)`, with
`s'' = L · e''(u) / T²` and `e'' = 6 − 12u`. That acceleration drives the body pitch
(1.2° per m/s², followed with a 0.25 s lag: follow-through).

### Particle system

Per particle and sub-step `h ≤ 1/60 s` (`FountainJets::step()`):

```text
a  = (k (w_x − v_x),  −g − k v_y,  k (w_z − v_z))     g = 9.81 m/s², k = 0.35 1/s, w = (0.8, 0, 0.4) m/s
p ← p + h v
v ← v + h a
```

| | Central jet | 8 rim jets |
|---|---|---|
| Particles | 160 | 8 × 25 = 200 |
| Start | (0, 2.47, 0), the nozzle in the bowl | radius 3.7 m, y = 0.75 |
| Speed | 6.0–7.0 m/s | 4.3–4.9 m/s |
| Direction | within 5° of +y | towards the centre ± 3°, 52–60° above horizontal |
| Life | 1.2–1.6 s | 0.6–1.0 s |

A particle is re-emitted when its life ends or when it falls into the water,
so the pool stays at 360. With age, its size shrinks from 0.11 to 0.04 m, its
colour goes from foam white to water blue, and its alpha from 0.9 to 0.45.

**Two Euler steps by hand**, Δt = 0.1 s, for a droplet of the central jet with
p0 = (0, 2.47, 0) and v0 = (0.3, 6.5, 0):

| Step | a | p | v |
|---|---|---|---|
| 1 | (0.35·0.5, −9.81 − 0.35·6.5, 0.35·0.4) = (0.175, −12.085, 0.140) | p0 + 0.1 v0 = (0.030, 3.120, 0) | v0 + 0.1 a = (0.3175, 5.2915, 0.0140) |
| 2 | (0.35·0.4825, −9.81 − 0.35·5.2915, 0.35·0.386) = (0.1689, −11.6620, 0.1351) | (0.0618, 3.6492, 0.0014) | (0.3344, 4.1253, 0.0275) |

### Car trip and boom

Three C1 Bezier legs in the plot frame (`GarageTraffic::init()`):

- **A**: from the bay to the pick-up point, 51.57 m, 12.89 s.
- **B**: round the island and back into the aisle, 43.69 m, 10.92 s.
- **C**: reversing into the bay, 12.78 m, 7.99 s. Its tangents point the way the car moves, and the nose points the other way.

The cycle is 47.3 s: 5 s parked, A, 4 s at the pick-up, B, 1.5 s, C, then 5 s
parked. Since it starts and ends parked in the same pose, repeating it never
jumps. The boom's windows come from scanning the timetable for the moments the
car's footprint crosses the boom line. The boom is fully up 0.5 s before each
crossing and starts down 0.6 s after it.

## Bonus 1 · Periodic motion (`Banners.cpp`)

Ten sale banners hang from brackets on the boulevard lamp posts. Each one turns
about its top edge (`T(p) · Rz(angle) · T(−p)`) with

`angle_i(t) = 0 + 9° · sin(2π t / 3.4 s + φ_i)`,  `φ_i = 0.12 rad/m · (50 − z_i)` (+ 0.6 rad on the east side).

That gives 10 different phases, so a gust seems to travel from the gate towards the mall.

## Pictures (F12)

Taken at 12:00 with `--fixed-dt 0.0333333`. The two wheel pictures are 10 s apart, so the wheel has turned 72°. The path pictures are 14.5 s in, with P on, while the train is on the west side.

| | |
|---|---|
| ![Ferris wheel, moment 1](report/p2-wheel-1.jpg) | ![Ferris wheel, moment 2](report/p2-wheel-2.jpg) |
| ![Bezier path and control points (key P)](report/p2-path.jpg) | ![Fountain jets](report/p2-fountain.jpg) |
| ![From the gate at eye height](report/p2-gate.jpg) | ![B(0.5) sphere on the path (key P)](report/p2-b05.jpg) |

## Check (phase 2)

`py tools/citylab.py check team08`: PASS, 0 failures, 0 warnings.

- `draw()`: 0.06 ms on average, 0.08 ms at most (limit 6 ms).
- 94 884 of 100 000 vertices per frame.
- Every vertex is inside the plot, and the gate is open.
- `moving geometry`: geometry moves over time.
- lint: no rule broken.

## Contributions, sources and AI tools (phase 2)

<!-- TODO: fill in who did what -->

- AI tools: Claude (Anthropic) helped design and draft the phase 2 code and this report.
- No external files; all motion is our own code on the CityLab SDK. No GLM curve or spline functions are used.
