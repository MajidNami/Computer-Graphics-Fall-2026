# team02 · Science Museum

This folder belongs to your team alone. Do not change anything outside
`teams/team02/`; CI rejects a pull request that does.

## Members

| Name | Student ID | GitHub login |
|---|---|---|
| Delaraam Roohani | 40231026 | delaraamroohani |
| Mahdieh Tahami | 40231011 | TahamiMahdieh |

## Place

- Plot: CU-2
- Place from `city/places.json`: `science-museum`
- The idea in one paragraph:

  Science Museum is a place where visitors learn by walking through it and trying things. The gate opens onto a main axis leading to a museum building: physics exhibits at the front, a geology and fossil hall behind them, and a glass-roofed botanical hall upstairs. A planetarium and a café flank the axis, and an atom sculpture, the landmark seen from the street, faces a garden with a large tree and outdoor tables. Moving exhibits, water, butterflies and a visitor-controlled drone bring the place to life.

## Phases

| Phase | What we built | Status |
|---|---|---|
| 1 | Ground and paths, science museum, planetarium, café, garden and the atom landmark. | Done |
| 2 | Animated exhibits, automatic doors, drone, butterflies on Bézier loops, fountain and sprinkler particles, falling seeds. | Done |
| 3 | | Not started |

## Keys

| Key | What it does |
|---|---|
| `t` | Drone takes off; pressed again, it flies home and lands |
| `i` `k` `j` `l` | Steer the drone forward, back, left, right (at cruising height) |
| `b` | Show or hide the butterfly paths and control polygons |
| `F8` | Restart all motion |

The drone console stands on the flat roof of the physics wing.

# Phase 1 report

Coordinates are for an 80 m × 100 m plot. The plot size is read once in `init()`; `makeLayout` (`Layout.cpp`) places structures as fractions of the half-width and half-depth.

## Plot map

![Plan of the plot](report/plan.png)

1 gate, 2 atom sculpture (landmark), 3 planetarium, 4 café, 5 science museum, 6 physics wing, 7 garden and big tree, 8 drone pad. Blue dots are sprinklers. The top of the map is the back of the plot.

## Minimum requirements

| Requirement | In our plot | Implemented in |
|---|---|---|
| Ground and paths | Striped lawn, main axis, two side paths, plazas, kerbs; paths reach every structure | `drawGround` (`Grounds.cpp`) |
| Main structures | Planetarium, café and museum, each with more than 8 parts; the museum has two storeys under a glass vault (about 29 m) | `drawPlanetarium`, `drawCafe`, `drawMuseum` |
| Landmark | Atom sculpture, 9 parts, about 13 m tall | `drawAtomLandmark`, `Electrons::draw` (`Atom.cpp`) |
| Basic transforms | All three used throughout. Non-uniform scale: wall panels, windows, wedge canopy, crystals, rocks. Rotation about x or z: seat backs, atom orbits, crystals, joysticks | `drawWallBay`, `drawCaseSolid`, `drawSeat` |
| Rotation about a point | Planetarium door leaves, roof door leaves, seat backs, ball-track start gate | `drawDoorLeaves`, `drawSeat`, `PhysicsHall::drawBalls` |
| Reuse (our geometry) | Seat 49, crystal 44, stair tread 30, display case 22, wall bay 11, café chair 12, painting 7, table 6, bench 6, butterfly 5 | `kSeatRows`, `museumCaseSlots`, `kCafeTables`, `kGardenTables`, `makeBenches`, `kPaintings` |
| Hand-made shapes | Wedge (5 faces), crystal (18), stair tread (6), dome shell (140 quads), leaf, glass vault, butterfly wing, tapered branch, curved rail | `HandMade.cpp`, `drawTaper`, `drawRail` |
| Hierarchy | Planetarium: 3 levels, 44 parts in the last level | `drawPlanetarium`, `drawWallRing`, `drawWallBay` |

The wedge, crystal and stair tread are closed solids. The leaf and glass vault are deliberately open surfaces.

## Rotation about a point

`rotateAboutPoint` (`Helpers.cpp`) applies $T(p)\,R\,T(-p)$, with each call commented.

- **Door leaf:** $p = (\pm w/2, 0, 0)$ in the leaf frame ($w$ = leaf width) is the hinge on its outer edge. It turns about y by up to 75° (planetarium) or 80° (roof door). The café doors stand fixed at 65°.
- **Seat back:** $p = (0, -h/2, 0)$, $h = 0.85$, is its bottom edge. It reclines 18° about x.

## Hierarchy

```text
Level 1: planetarium             T(planX, 0, planZ)
 |-- Level 2: wall bay k=1..11   Ry(30k) * T(0, yMid, R)
 |    |-- Level 3: panel         S(bayW, H, t)
 |    |-- Level 3: left window   T(-0.21 bayW, 0, zw) * S(...)
 |    |-- Level 3: right window  T(+0.21 bayW, 0, zw) * S(...)
 |    `-- Level 3: fin           T(+0.5 bayW, 0, 0)
 |-- entrance
 |-- dome                        T(0, wallTop, 0)
 `-- interior                    T(0, floorY, 0)
```

$R = 10$ m, $yMid = 2.45$ m. Each level is defined only relative to its parent. Colliders and the moving doors read `layout_` separately, so to move everything together change `layout_.planX`.

## Code in math

The first crystal in the third display case on the museum's left wall (case index 12):

```math
M = T(0,0,-34)\; S(1.5)\; T(-16.98, 0.35, 5.6)\; R_y(90^\circ)\; T(-0.65, 1.10, 0)\; R_z(-8^\circ)\; S(0.20, 0.55, 0.20)
```

| Factor | Role | Function |
|---|---|---|
| $T(0,0,-34)$ | Places the museum on the plot | `drawMuseum` |
| $S(1.5)$ | Enlarges the whole museum | `drawMuseum` |
| $T(-16.98, 0.35, 5.6)$ | Places the case in the museum | `drawDisplayCases` |
| $R_y(90^\circ)$ | Turns the case to face the hall | `drawDisplayCases` |
| $T(-0.65, 1.10, 0)$ | Puts the crystal on the velvet riser | `drawCaseSolid` |
| $R_z(-8^\circ)$ | Leans the crystal | `drawCaseSolid` |
| $S(0.20, 0.55, 0.20)$ | Sets its width and height | `drawCaseSolid` |

## One vertex by hand

Vertex $v = (0.5, 0.7, 0)$, a top corner of a side face, multiplied from right to left:

| Step | Result (x, y, z) |
|---|---|
| $S(0.20, 0.55, 0.20)$ | (0.1000, 0.3850, 0) |
| $R_z(-8^\circ)$ | (0.1526, 0.3673, 0) |
| $T(-0.65, 1.10, 0)$ | (-0.4974, 1.4673, 0) |
| $R_y(90^\circ)$ | (0, 1.4673, 0.4974) |
| Case translation | (-16.98, 1.8173, 6.0974) |
| $S(1.5)$ | (-25.47, 2.7260, 9.1461) |
| Museum translation | (-25.47, 2.7260, -24.8539) |

A red sphere drawn at this point sits on the crystal's shoulder:

```cpp
glColor3f(1.0f, 0.0f, 0.0f);
glPushMatrix();
glTranslatef(-25.47f, 2.726f, -24.854f);
shapes::sphere(0.07f, 8, 6);
glPopMatrix();
```

![vertex](report/vertex.jpg)

## Order experiment

`drawWallRing` uses $R_y(30k)\,T(0,y,R)$: each bay moves out to radius $R$ and then turns about the building's centre, forming a ring facing outwards.

Swapped, $T(0,y,R)\,R_y(30k)$ turns each bay about its own centre and then moves all of them to the same point. The ring disappears and 11 bays cross each other at the entrance, because matrix multiplication is not commutative.

Before:

![before](report/order_before.jpg)

After:

![after](report/order_after.jpg)

## Screenshots

![gate](report/gate.jpg)
![top](report/top.jpg)
![atom](report/atom.jpg)
![museum](report/museum.jpg)

# Phase 2 report

## Minimum requirements

| Requirement | In our plot | Implemented in |
|---|---|---|
| Animated elements | 12, listed below, across the atom, roof, lawns, garden, café and museum | see next table |
| Animated hierarchy | Drone, 4 levels; body motion and tilt plus 4 spinning propellers | `Quadcopter::draw` |
| Interpolation and easing | Drone flight (key, 3.5 s take-off); ball return (timed cycle, 3.5 s); doors rotate 75° and 80° about their hinges in 1.2 s | `EasedValue` (`Motion.h`), `PhysicsHall::ballDistance`, `DoorMotion` |
| Bézier path | 5 closed loops of 6 cubic segments, 30.7 to 32.8 m, C1 at every join; key `b` | `Bezier.cpp`, `Butterflies.cpp` |
| Particle system | Fountain (pool 260) and 4 sprinklers (pool 90 each), about 200 live drops in each system | `ParticleSystem.cpp` |
| Phase 1 and reset | Phase 1 structures kept; `F8` restores all motion | `MyZone::reset` |

## Animated elements

| Element | Meaning | Motion and parameters | Start | Principle |
|---|---|---|---|---|
| Electrons (3) | Electrons orbiting a nucleus | 45, 60, 75 °/s | Always | Arcs |
| Drone | Flight demonstration | Climb 11 m in 3.5 s; 4 m steps in 1.6 s; rotors 900 °/s | Key | Anticipation (rotors spin up first), slow in and out |
| Console sticks | Controller follows the drone | Up to 32° | With drone | Follow-through |
| Automatic doors (4 pairs) | Welcome an approaching visitor | 1.2 s; opens at 10 m, closes at 11 m | Viewer distance | Slow in and out |
| Ball tracks (3) and gate | Race between a line, a Bézier curve and a cycloid | a = 5/7 g sin θ; gate 70° | Timed cycle | Gate moves before release |
| Newton's cradle | Momentum transfer | ±35°, half period π√(L/g) = 1.42 s | Cycle | Arcs |
| Tesla arcs | Electric discharge | Ends drift 25 °/s | Always | |
| Fountain water | Botanical hall fountain | Particles | Always | |
| Sprinklers (4) | Watering the lawn | Head 60 °/s, particles | Always | |
| Tree seeds | Seeds falling from the big tree | Terminal speed g/drag ≈ 1.2 m/s | Always | |
| Butterflies (5) | Life in the botanical hall | 5 s per segment, 5 wing beats/s | Always | Arcs |
| Fish and lava lamp | Café aquarium and decoration | Fish periods 8 to 14 s; bubbles 7 s | Always | |

Dependent pairs: rotors and climb (the drone climbs only at full rotor power); drone velocity and body tilt and sticks; ball gate and ball release; visitor and doors.

## Easing

`EasedValue` uses a cubic Hermite curve. Starting from rest:

```math
s(u) = 3u^2 - 2u^3, \quad s'(u) = 6u(1-u), \quad s'(0) = s'(1) = 0
```

The speed is zero at both ends, so motion starts and stops smoothly. If the target changes mid-motion, the term $v_0 T\,u(1-u)^2$ carries the current velocity $v_0$ over, so position and velocity do not jump.

## Animated hierarchy

```text
Level 1: body      T(x(t), y0 + h(t), z(t)) * Rx(pitch(t)) * Rz(roll(t))
 `-- Level 2: arm i=0..3     Ry(45 + 90i)
      `-- Level 3: motor     T(armLength, bodyH/2, 0)
           `-- Level 4: prop T(0, motorH + 0.02, 0) * Ry(±θ(t))
```

$\theta(t+\Delta t) = \theta(t) + 900°/s \cdot power(t) \cdot \Delta t$, with neighbouring propellers turning opposite ways. Pitch and roll follow 4° per m/s of velocity, limited to ±20°.

![drone taking off](report/drone_t1.jpg)
![drone hovering](report/drone_t2.jpg)

## Bézier path and C1 continuity

Each loop passes through 6 anchors $A_i$ with handles $A_i \pm T_i$, $T_i = (A_{i+1} - A_{i-1})/6$ (the Catmull-Rom form). Butterfly 0, in the upper-floor frame:

| Segment | P0 | P1 | P2 | P3 |
|---|---|---|---|---|
| 0 | (-1.600, 1.900, 5.300) | (-1.635, 1.987, 5.938) | (-3.910, 2.203, 6.726) | (-5.730, 2.160, 7.146) |
| 1 | (-5.730, 2.160, 7.146) | (-7.550, 2.117, 7.567) | (-10.992, 1.683, 8.130) | (-12.520, 1.640, 7.822) |
| 2 | (-12.520, 1.640, 7.822) | (-14.048, 1.597, 7.514) | (-14.882, 1.813, 6.152) | (-14.900, 1.900, 5.300) |
| 3 | (-14.900, 1.900, 5.300) | (-14.918, 1.987, 4.448) | (-14.188, 2.203, 3.041) | (-12.625, 2.160, 2.711) |
| 4 | (-12.625, 2.160, 2.711) | (-11.062, 2.117, 2.380) | (-7.357, 1.683, 2.887) | (-5.520, 1.640, 3.319) |
| 5 | (-5.520, 1.640, 3.319) | (-3.682, 1.597, 3.750) | (-1.565, 1.813, 4.662) | (-1.600, 1.900, 5.300) |

At each join the incoming velocity $3(A - P_2)$ equals the outgoing velocity $3(Q_1 - A)$ (values rounded):

| Join at | Last P2 | Next Q1 | Velocity on both sides |
|---|---|---|---|
| A0 | (-1.565, 1.813, 4.662) | (-1.635, 1.987, 5.938) | (-0.105, 0.260, 1.914) |
| A1 | (-3.910, 2.203, 6.726) | (-7.550, 2.117, 7.567) | (-5.460, -0.130, 1.261) |
| A2 | (-10.992, 1.683, 8.130) | (-14.048, 1.597, 7.514) | (-4.585, -0.130, -0.923) |
| A3 | (-14.882, 1.813, 6.152) | (-14.918, 1.987, 4.448) | (-0.053, 0.260, -2.556) |
| A4 | (-14.188, 2.203, 3.041) | (-11.062, 2.117, 2.380) | (4.690, -0.130, -0.991) |
| A5 | (-7.357, 1.683, 2.887) | (-3.682, 1.597, 3.750) | (5.513, -0.130, 1.295) |

**De Casteljau, B(0.5) of segment 0** (each step takes midpoints):

| Step | Points |
|---|---|
| 1 | (-1.6175, 1.9433, 5.6190), (-2.7725, 2.0949, 6.3320), (-4.8200, 2.1815, 6.9362) |
| 2 | (-2.1950, 2.0191, 5.9755), (-3.7962, 2.1382, 6.6341) |
| 3 | **(-2.9956, 2.0786, 6.3048)** |

The red sphere at this point lies on the path:

![Bezier paths](report/bezier.jpg)

The butterfly faces along the derivative $B'(t)$: yaw = atan2(-d.z, d.x), pitch = atan2(d.y, √(d.x² + d.z²)).

## Particle system

Explicit Euler, in this order:

```math
x_{n+1} = x_n + v_n\,\Delta t, \qquad v_{n+1} = v_n + (g + w - k\,v_n)\,\Delta t
```

| Parameter | Fountain | Each sprinkler |
|---|---|---|
| Gravity g (m/s²) | (0, -9.81, 0) | (0, -9.81, 0) |
| Wind w (m/s²) | (0.10, 0, 0.05) | (0.80, 0, 0.30) |
| Drag k (1/s) | 0.25 | 0.35 |
| Speed (m/s) | 3.4 to 4.2 | 5.5 to 7.0 |
| Elevation | 68° to 85° | 32° to 44° |
| Azimuth | 0° to 360° | arm direction ±5° |
| Life (s) | 1.2 to 1.7 | 0.9 to 1.4 |
| Rate (1/s) / pool | 150 / 260 | 45 / 90 |

Drops shrink and turn from pale to deep blue with age. Dead slots are reused, so the count never grows.

**Two steps by hand** ($\Delta t = 0.1$ s) for a fountain drop with speed 4, elevation 75°, azimuth 0:

| Step | Position (m) | Velocity (m/s) |
|---|---|---|
| 0 | (0, 1.7200, 0) | (1.0353, 3.8637, 0) |
| 1 | (0.1035, 2.1064, 0) | (1.0194, 2.7861, 0.0050) |
| 2 | (0.2055, 2.3850, 0.0005) | (1.0039, 1.7355, 0.0099) |

In the program each step is capped at 0.05 s (`kParticleMaxDt`), so $\Delta t = 0.1$ is used for this paper calculation only.

![particles](report/particles.jpg)

![view from the gate](report/gate.jpg)

# City compatibility

- Positions and sizes are kept in structs, arrays and named constants; drawing functions work in local frames.
- Static geometry is in a display list; moving parts are drawn each frame. State changes in `update()` and `reset()`; `draw()` is `const`.
- Transparent glass is drawn after solid objects, without writing depth.
- Z-fighting: ground layers use different heights.

Measured with `citylab.py check team02` on Linux with a software renderer:

| Check | Result |
|---|---|
| `check` | PASS, 0 failed |
| Warnings | 7: average `draw()` time (14.55 ms, software rendering) and six sign images scaled down to the 1024 px limit |
| `lint` errors | None (45 source files) |
| Vertex count (limit 100,000) | 99,241 |
| Folder size (limit 15 MB) | 9.5 MB |

# Bonus items

**Display list (Phase 1).** All static geometry is compiled once in `init()` (`MyZone::drawScenery`); each frame calls `glCallList(scenery_)`. This speeds up submission but does not reduce the vertex count.

| Version | `draw()` time |
|---|---|
| Without display list | 1.30 ms |
| With display list | 1.33 ms |

**Surface of revolution (Phase 1).** The dome rotates a quarter-circle profile about y (`domePoint`, `drawDomeShell` in `HandMade.cpp`):

```math
P(\phi,\theta) = R_y(-\theta)\,(r\sin\phi,\; r\cos\phi,\; 0)^T = (r\sin\phi\cos\theta,\; r\cos\phi,\; r\sin\phi\sin\theta)^T
```

**Periodic motion (Phase 2).** Five fish (`drawSwimmingFish`, `Cafe.cpp`) move as $z = A_z\cos(2\pi t/T + \varphi)$, $x = x_0 + A_x\sin(2\pi t/T + \varphi)$ with $A_z = 0.70$ m, $A_x = 0.08$ m, $T$ = 9, 12, 8, 11, 14 s and $\varphi$ = 0, 2.1, 4.0, 1.0, 5.2 rad (`kFish`).

**Catmull-Rom path (Phase 2).** Each butterfly loop passes through 6 given points, and `BezierLoop::build` (`Bezier.cpp`) converts every Catmull-Rom segment to Bézier form. The control points and C1 proof are in the Bézier section above.

# Contributions and AI tools

| Item | Details |
|---|---|
| Delaraam Roohani | Phase 1: museum's ground floor, atom, café. Phase 2: add big tree, helicopter seeds, make electrons move, add physics department, butterflies, three ball tracks. |
| Mahdieh Tahami | Phase 1: museum's upper floor, planetarium, overall layout. Phase 2: coffee machine and cup, lava lamp, aquarium, quadcopter, sprinklers, water fountain, Newton's cradle, Tesla coil |
| AI tools | Claude (Anthropic): coding, debugging, drafting this report and its screenshots. ChatGPT: coding |

# Sources and licences

- `painting1` — *The Great Wave off Kanagawa*, Katsushika Hokusai (c. 1830–32), [The Metropolitan Museum of Art](https://www.metmuseum.org/art/collection/search/45434). Public domain.
- `painting4` — *The Starry Night*, Vincent van Gogh (1889), [Museum of Modern Art](https://www.moma.org/collection/works/79802). Public domain.
- `info_botany_1` — [Diagram showing flower mature sporophyte](https://www.magnific.com/free-vector/diagram-showing-flower-mature-sporophyte_30159548.htm).
- `info_botany_2`, `sign_carnivorous`, `sign_flower`, `sign_cactus` — screenshots from Wikipedia.
- `info_botany_3`, `info_wildlife_1`, `info_wildlife_2` — Wikimedia Commons.
- `sign_tropical` — [Tropical Plants Database](https://tropical.theferns.info/).
