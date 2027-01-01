# Team 21 · City Hall and Clock Tower

| Member | Student ID | GitHub |
|---|---|---|
| Amirreza Daneshvar | 40231017 | AmirrezaDaneshvar |
| Amin Rezaeeyan | 40231023 | AminRezaeeyan |

## Phase 2 · Animate the Plot

At the SV-3 gate, look above the main walk. Three pigeons cross the path, climb past the fountain and turn in front of the clock tower. The four dials show the computer's local time. The outdoor museum case is on the right as you enter, beside the pavilion.

~~~sh
python3 tools/citylab.py run team21
python3 tools/citylab.py lint team21
python3 tools/citylab.py check team21
python3 tools/citylab.py pack team21 --phase 2
~~~

### Controls

Step inside the plot before pressing a letter. Press **F8** to reset the scene, then **M** to see the exhibit immediately.

| Key | What to watch |
|---|---|
| **P** | Toggle the cyan flight path, orange control polygon and red midpoint marker. Look up from the gate. |
| **O** | Open or close both palace doors. Press again halfway to reverse them. |
| **M** | Start the museum show during its closed interval. During opening or rotation, arm a hold at the end of the turn. Press again to release. |
| **F** | Switch the eight outer jets between a simultaneous pulse and a travelling wave. Allow one second for the transition. |
| **T** | Switch between local time and CityLab time. Follow the red second hand. |

![View from the gate at 1.7 m, with the flock crossing the approach](report/phase2-gate.png)

All five Phase 2 views were captured with F12 in CityLab. The two wing views use a moving viewpoint to keep the lead pigeon in frame.

### Requirements and implementation

| Brief | Result | File and function |
|---|---|---|
| 1. Motion across the plot | 8 groups across the entrance, paths, fountain, museum and palace. Birds and flag visible from the gate. | [MyZone.cpp](src/MyZone.cpp) · `CivicSquareZone::update` and `draw` |
| 2. Hierarchy | 3 levels per wing, with simultaneous shoulder and wrist sweeps of 72° and 50° at full flap | [Flight.cpp](src/Flight.cpp) · `Flight::draw`, `wing` |
| 3. Eased transitions | Keyed 85° door swing in 2 s and timed 100° case opening in 2 s | [Motion.h](src/Motion.h) · `PalaceDoors::update`, [Palace.cpp](src/Palace.cpp) · `drawPalaceDoors`, [CivicBuildings.cpp](src/CivicBuildings.cpp) · `Exhibit::update` |
| 4. Bézier path | 9 cubic segments, 9 C1 joins, 122.22 m closed loop, 3 tangent-aligned pigeons, **P** overlay | [Flight.cpp](src/Flight.cpp) · `Flight::init`, `update`, `drawGuide` |
| 5. Particles | 288 drops from 9 nozzles, gravity, wind and drag, random launch and lifetime, age-dependent width and colour | [Fountain.cpp](src/Fountain.cpp) · `Fountain::emit`, `update`, `draw` |
| 6. Integration | 3 buildings on the original 80 × 100 m plot, 40 m ceiling, 10 m gate, 4 night lights, F8 reset | [MyZone.cpp](src/MyZone.cpp) · `CivicSquareZone::init`, `reset`, `onKey`, `update`, `draw` |

`onKey` queues input. The next update applies it and advances motion in seconds using `frame.dt` and `frame.time`. The clock also samples local time to correct drift. Reset closes the doors, restarts the flock and exhibit, restores local time, clears controls and primes the fountain with seed 21. The const draw method reads these states. Four static display lists cover day and night at two detail levels. The distant view starts beyond 82 m and switches back within 74 m to avoid flickering at the threshold.

The Phase 2 CityLab check passed with zero warnings. It reported 25,116 vertices, 95 colliders and 3.38 ms average draw time on our test machine. The team folder including the report measured 7.9 MB against the 15 MB limit.

For an additional budget test, we disabled face culling in a temporary build, placed the camera near the centre at night and enabled the path overlay. Across 63 samples over 21 s, the highest count was **95,935 of 100,000 vertices** with zero outside the plot. This is a sampled stress test. The normal CityLab check uses its own camera and reports a lower count.

### What moves

Repeated instances count once. The trees and flowers share one row because they respond to the same gusts.

| Element and purpose | Motion and scale | Trigger | Animation principle |
|---|---|---|---|
| Tower dials tell public time | Four sets of hands sweep clockwise at 1/120, 0.1 and 6 degrees per displayed second | Always, **T** selects time source | Timing and circular arcs |
| Flag marks the civic entrance | Travelling cloth wave at 5.2 rad/s, displacement scaled by 0.42 m and distance from the pole | Wind | Follow-through at the free edge |
| Pigeons lead the eye up to the tower | 7.5 m/s, 2.4 m spacing, 3.6 wingbeats/s with gliding intervals | Continuous | Arcs and overlapping action |
| Fountain cools the forecourt | Ballistic drops, 4 s pulse, 0.64 s impact rings | Continuous, **F** changes pattern | Arcs and secondary action |
| Palace doors welcome visitors | Mirrored hinge rotations through 85° in 2 s | **O** | Slow in and slow out |
| Museum case reveals a miniature | Lid, 0.72 m lift and 360° turn over a 20 s cycle | Automatic after 6 s, **M** for inspection | Anticipation and staging |
| Trees and flowers show wind along the paths | 0.85° tree sway over 5 s, flower tips move 0.055 m at 3 rad/s, both scaled by wind | Continuous | Overlapping action with position offsets |
| Six hanging lanterns mark the walk | Pendulum motion of ±6° every 3.6 s, adjacent phases differ by 60° | Continuous | Arcs and staggered timing |

Two coordinated sequences are easiest to see from the forecourt. The case lid clears the model before the lift rises, and the lift returns before the lid closes. The same gust factor `W(t) = 1 + 0.28 sin(0.81t) + 0.14 sin(1.73t)` bends the flag, stirs the planting and pushes the spray sideways.

### Wing hierarchy

[Flight.cpp](src/Flight.cpp) implements the parent transforms from Lecture 14. Both wings inherit the body's orientation. The five feathers on each side inherit both joint rotations. Translations below are in metres, rotations in degrees and side σ is −1 or +1.

~~~text
Body       T(path position) Ry(yaw) Rx(pitch) Rz(bank)
├── Left shoulder   T(−0.055, 0.035, 0) Rz(−shoulder)
│   └── Left wrist  T(−0.185, 0, 0) Rz(−wrist) → feathers
└── Right shoulder  T(+0.055, 0.035, 0) Rz(+shoulder)
    └── Right wrist T(+0.185, 0, 0) Rz(+wrist) → feathers
~~~

For bird i = 0, 1, 2, let L be the loop length, s = (7.5t − 2.4i) mod L, c = 2πs/L, b = 2π·3.6t + 1.9i and f = ease(clamp((sin(2c + i) + 0.65)/0.8, 0, 1)). With unit tangent d, the beak points along local +z.

- Yaw = atan2(d.x, d.z) and pitch = −asin(d.y), converted to degrees. Bank = 17° + 9° cos(3c).
- Shoulder = 8° + 36° f sin(b). Wrist = −8° + 25° f sin(b − 1.1). The wrist trails the shoulder by about 49 ms. When f approaches zero the wings settle into a glide.

| Raised wing | Downstroke |
|---|---|
| ![Lead pigeon with raised wrist and feathers](report/phase2-up.png) | ![Same pigeon later in the stroke](report/phase2-down.png) |

### Math in code · flight path

**Catmull–Rom conversion (3 bonus points).** We chose nine points the flock must pass through, including a low pass over the fountain. In `Flight::init`, indices wrap around the loop. For segment i, A = Kᵢ, D = Kᵢ₊₁, B = A + (D − Kᵢ₋₁)/6 and C = D − (Kᵢ₊₂ − A)/6. These are the uniform Catmull–Rom tangents from Lecture 16 divided by three for cubic Bézier handles.

For segment 0, B = (0,5,37) + (−21,0,0)/6 = (−3.5,5,37). C = (−10,11,32) − (−16,7,−18)/6 = (−22/3,59/6,35).

`Segment::point` evaluates Q(u) = (1−u)³A + 3(1−u)²uB + 3(1−u)u²C + u³D. The last column checks Lecture 15's C1 condition at **each row's A**. The previous D equals A and both endpoint derivatives have the listed value. For the closing join, 3[(0,5,37) − (3.5,5,37)] = 3[(−3.5,5,37) − (0,5,37)] = (−10.5,0,0). Coordinates are plot-local metres, rounded for display.

| i | A | B | C | D | 3(A − previous C) = 3(B − A) |
|---|---|---|---|---|---|
| 0 | (0, 5, 37) | (-3.5, 5, 37) | (-7.33333, 9.83333, 35) | (-10, 11, 32) | (-10.5, 0, 0) |
| 1 | (-10, 11, 32) | (-12.6667, 12.1667, 29) | (-15.75, 12.6667, 22.5) | (-16, 12, 19) | (-8, 3.5, -9) |
| 2 | (-16, 12, 19) | (-16.25, 11.3333, 15.5) | (-13.1667, 6.5, 13.6667) | (-11.5, 7, 11) | (-0.75, -2, -10.5) |
| 3 | (-11.5, 7, 11) | (-9.83333, 7.5, 8.33333) | (-7.91667, 12.6667, 5.16667) | (-6, 15, 3) | (5, 1.5, -8) |
| 4 | (-6, 15, 3) | (-4.08333, 17.3333, 0.833333) | (-3, 20.8333, -2.16667) | (0, 21, -2) | (5.75, 7, -6.5) |
| 5 | (0, 21, -2) | (3, 21.1667, -1.83333) | (9, 17.5, 0.833333) | (12, 16, 4) | (9, 0.5, 0.5) |
| 6 | (12, 16, 4) | (15, 14.5, 7.16667) | (18.1667, 12.8333, 12.3333) | (18, 12, 17) | (9, -4.5, 9.5) |
| 7 | (18, 12, 17) | (17.8333, 11.1667, 21.6667) | (14, 12.1667, 28.6667) | (11, 11, 32) | (-0.5, -2.5, 14) |
| 8 | (11, 11, 32) | (8, 9.83333, 35.3333) | (3.5, 5, 37) | (0, 5, 37) | (-9, -3.5, 10) |

**De Casteljau at u = 0.5.** Starting with row 0, average each neighbouring pair, keeping full precision between levels.

1. AB, BC, CD give (−1.75,5,37), (−5.416667,7.416667,36), (−8.666667,10.416667,33.5).
2. The next two midpoints are (−3.583333,6.208333,36.5) and (−7.041667,8.916667,34.75).
3. Their midpoint is **Q(0.5) = (−5.3125,7.5625,35.625)**. The red sphere left of the tower in the view below uses the independent Bernstein evaluation in `Flight::drawGuide`.

![P overlay showing the cyan route, orange handles and red midpoint above the fountain side of the walk](report/phase2-guide.png)

**Constant speed (3 bonus points).** `Flight::init` sums 64 chord lengths per cubic. `Flight::update` advances distance by 7.5 dt, uses `upper_bound` on 577 cumulative distances and interpolates the local parameter between adjacent samples. `Segment::tangent` supplies the analytic direction. A lap takes about 16.30 s. Sampling the same lap at 60 Hz and dividing consecutive chord lengths by 1/60 s gave **4.61–10.16 m/s** for equal parameter increments and **7.47–7.53 m/s** for distance lookup. The small remaining variation comes from the finite table and chord measurement.

### Easing, keyframes and periodic motion

[Motion.h](src/Motion.h) uses **ease(u) = 3u² − 2u³** for elapsed fraction u in [0,1]. Its derivative 6u(1−u) vanishes at both ends, so the moving part starts and finishes at rest. A door's angle is start + (target − start) ease(u). Reversing saves the current angle as the new start so the leaf stays in place at the keypress. `drawPalaceDoors` applies T(p) Ry(σ·angle) T(−p) about the outer jamb at x = σ·1.4 m.

**File keyframes (2 bonus points).** [CivicBuildings.cpp](src/CivicBuildings.cpp) reads [exhibit.txt](assets/exhibit.txt) through `ctx.assetPath` in `Exhibit::init`. Each line stores seconds, lid degrees, lift metres and turn degrees. `Exhibit::update` finds the surrounding rows and eases each channel between them.

| Time (s) | 0 | 2 | 4 | 10 | 12 | 14 | 20 |
|---|---|---|---|---|---|---|---|
| Lid (°) | 0 | 100 | 100 | 100 | 100 | 0 | 0 |
| Lift (m) | 0 | 0 | 0.72 | 0.72 | 0 | 0 | 0 |
| Turn (°) | 0 | 0 | 0 | 360 | 360 | 360 | 360 |

The last pose matches the first because 360° and 0° coincide. To test a data-only change, reduce both 0.72 values to 0.60 and restart CityLab without rebuilding.

**Periodic motion (2 bonus points).** In [SquareGarden.cpp](src/SquareGarden.cpp), `GardenMotion::draw` gives lantern i = 0…5 the angle 0° + 6° sin(2πt/3.6 + 2πi/6). Each lantern repeats exactly after 3.6 s, with a 0.6 s phase offset between successive lamps.

### Fountain simulation

![Central jet and eight inward streams with spray and landing rings](report/phase2-water.png)

[Fountain.h](src/Fountain.h) fixes the pool at 96 central drops plus 24 per outer jet. In [Fountain.cpp](src/Fountain.cpp), `emit` uses a horizontal radial unit vector and adds independent velocity jitter of ±0.09 m/s on x and z and ±0.16 m/s on y. For jet j = 0…8 the pulse is S = sin(2πt/4 + pattern·j·2π/8), with pattern moving between 0 and 1.

| Emitter | Start relative to basin centre | Radial speed (m/s) | Vertical speed (m/s) | Lifetime (s) |
|---|---|---|---|---|
| Centre | y = 2.093 m, random azimuth 0–2π | 0.82 to 1.22 outward | 8.25 + 0.32 S | 1.55–2.05 |
| Outer | radius 2.58 m, y = 0.570 m, azimuth (j−1)π/4 | −1.32 to −1.16 along the outward radius | 4.9 + 1.1 S | 1.08–1.48 |

At y ≤ 0.518 m or at expiry, the same slot emits a new drop. Selected impacts start rings in a 14-slot buffer. For age fraction r, the drop radius is 0.034 − 0.017r metres and the red channel rises from 0.46 to 0.85 before night scaling.

**Two Euler steps by hand.** Following Lecture 17, `Fountain::update` advances velocity first. In SI units, a = (0.23W, −9.81, 0.07W) − 0.12v, v′ = v + ha, p′ = p + hv′. Take W = 1, p₀ = (0,2.093,0), v₀ = (1,8.25,0) and h = 0.1 s.

| Step | Acceleration at start | Updated velocity | Updated position |
|---|---|---|---|
| 1 | (0.11, −10.8, 0.07) | (1.011, 7.17, 0.007) | (0.1011, 2.810, 0.0007) |
| 2 | (0.10868, −10.6704, 0.06916) | (1.021868, 6.10296, 0.013916) | (0.2032868, 3.420296, 0.0020916) |

For example, y₂ = 2.810 + 0.1 × (7.17 − 0.1 × 10.6704) = 3.420296 m. In CityLab the same rule splits each 0.1 s into twelve steps of 1/120 s for stability. Holding W fixed gives heights of 2.85971 and 3.51972 m at the same two times.

---

## Phase 1 · Build the Plot

This section records the original static submission. The Phase 2 section above describes the current build.

On CityLab plot **SV-3** (`city-hall`, 80 × 100 m), the tram boulevard opens onto a paved civic square. The main axis leads to Tabriz Municipality Palace, whose straight wings turn at distinct corners to frame the forecourt. The roof silhouettes break at low connecting sections, with raised sheet-metal seams, ridge caps, and rooftop vents. Four clock faces under curved brows, a tall arched window gallery, corner urns, a balustrade, and an octagonal lantern identify the landmark. The two-storey museum pavilion and citizen services office frame the entry with the palace’s stone cornices, arched window bays, and standing-seam roofs. The museum has a copper-roofed lantern and an outdoor exhibit. The services office has a raised entrance pediment. A two-tier fountain, bronze sundial, mature trees, and paved seating bays make up the forecourt. Visitors explore the grounds and approach each building from outside.

```sh
python3 tools/citylab.py run team21
python3 tools/citylab.py lint team21
python3 tools/citylab.py check team21
python3 tools/citylab.py pack team21 --phase 1
```

In Phase 1 all geometry was static and the clocks showed 10:10. The optional night presentation switches on automatically with the city clock. Three plot-local floods and an overhead fill use one warm-white tint on the tower, palace wings, and grounds. The pavilion eaves, clock details, bollards, and path lamp lenses use that same tint. Soft ground pools show where the path fixtures and fountain lights reach the paving. The night presentation uses classic OpenGL and stays within CityLab’s four team-light slots.

![Labeled site plan from directly above](report/site.png)

## Phase 1 requirements

| Requirement | Measured or modeled result | Code |
|---|---|---|
| Ground and paths | Designed the whole 80 × 100 m plot with paving, lawn, garden loops, and planted courts. The 10 m street gate joins the 8 m central approach. The transverse walk reaches the museum and services office, and the central path continues to the palace steps. A quarter-metre plan audit found a largest plain lawn square of 8.00 m and paved square of 9.75 m per side, within the 20 × 20 m limit. | `drawSquare` in [MyZone.cpp](src/MyZone.cpp) and `drawSquareGarden` in [SquareGarden.cpp](src/SquareGarden.cpp) |
| Three main structures with eight or more drawn parts each | **Palace** has three levels, two wings, a central entrance, and the tower. **Museum** and **services office** each have two levels and have the common wall, plinth, belt course, cornice, roof, entry bay, and 16 flank and rear window assemblies before their roof and doorway details. All three entries face plot +z. | `drawPalace` in [Palace.cpp](src/Palace.cpp) and `pavilion` in [CivicBuildings.cpp](src/CivicBuildings.cpp) |
| Street-visible landmark | Sa’at Tower has over five parts, including its shaft, four dials, window gallery, cornices, lantern, corner urns, and flag. Its roof is 34.95 m above grade. Its flagpole brings the total height to 39.60 m. | `tower`, `clockFace`, and `roofFlag` in [Palace.cpp](src/Palace.cpp) |
| Translation, rotation, and nonuniform scale | The placements use local translation and rotation. Three examples with unequal scale factors are the pavilion wall (14, 6.46, 9), the services pediment cap (4.27, 0.19, 2.61), and the exhibit pedestal (1.55, 0.8, 0.78). The display lid and clock disks rotate about x. | `scaledBox` in [Geometry.h](src/Geometry.h), `pavilion`, `servicesPediment`, and `outdoorDisplay` in [CivicBuildings.cpp](src/CivicBuildings.cpp) |
| Two off-center pivots | The display lid tilts 30° at its front hinge. One services door leaf is fixed at 35° about its side hinge. Each pivot has explicit `T(p)`, `R`, and `T(−p)` calls. | `outdoorDisplay` and `serviceDoor` in [CivicBuildings.cpp](src/CivicBuildings.cpp) |
| Three reused geometries with at least five instances each | 169 arched window assemblies, 10 pilasters, and 6 custom lamps. The windows are scaled for different bays and turned to face their parent walls. Lamps rotate toward the path and the inner pair is shorter. | `wing` and `drawStoneOpening` in [Palace.cpp](src/Palace.cpp), `pavilion` in [CivicBuildings.cpp](src/CivicBuildings.cpp), and `plazaLamp` in [SquareGarden.cpp](src/SquareGarden.cpp) |
| Two closed hand-built meshes, one with at least ten faces | Each clock brow arch trim has 66 quads. The museum exhibit lid has six closed faces. The fountain basin is a further closed mesh generated from a 2D section. | `archCap` in [Palace.cpp](src/Palace.cpp), `museumLid` in [CivicBuildings.cpp](src/CivicBuildings.cpp), and `revolvedBasin` in [SquareGarden.cpp](src/SquareGarden.cpp) |
| Hierarchy with three nested levels and at least 12 leaves | Palace → tower → dial → hour numeral or minute mark. Each dial has 12 numerals and 60 minute marks, with the hands and hub as additional leaves. | `drawPalace`, `tower`, `clockFace`, and `dialMarks` in [Palace.cpp](src/Palace.cpp) |

### Plot limits

| Constraint | Result |
|---|---|
| Plot extent | x = −40 to +40 m, z = −50 to +50 m. The ground dimensions and frontage come from `ctx.plot()`. |
| Building heights | Palace flagpole 39.60 m, museum lantern finial 11.20 m, services pediment 9.26 m. Every building stays below 40 m. |
| Vertex limit | Full checks with culling disabled counted 94,692 triangle corners by day and 94,980 at night, both below 100,000. The final normal daytime view reported 37,641 with back-face culling. |
| Gate and access | CityLab’s gate walks passed at all three sample positions. The central and transverse paths reach the three entrances. |
| Static geometry and OpenGL | All object positions and clock hands are fixed. The built-in lights and appearance respond to the city clock. `lint` and the OpenGL usage check passed. Only `teams/team21/` is part of the change. |

## Math in code

In `outdoorDisplay`, the lid’s pivot is `p = (0, 0, 0.5)` in its own frame. For column vectors, the plot-space transform is

```text
M = T(-17, 0, 35.5) · T(0, 1.13, 0) · T(p) · Rx(30°) · T(-p)
```

From right to left, `T(-p)` brings the hinge to the origin, `Rx(30°)` rotates the lid, and `T(p)` returns the hinge to its original position. The next translation raises the lid and the final one places the exhibit in the plot. OpenGL builds the product in the order shown. The vertex experiences the factors from right to left.

The table traces the upper back corner `v = (-1, 0.1, -0.5, 1)` of `museumLid` through the transform.

| Operation | Position (m) |
|---|---|
| `T(-p)v` | `(-1, 0.1, -1)` |
| `Rx(30°) T(-p) v` | `(-1, 0.1 cos 30° + sin 30°, 0.1 sin 30° − cos 30°) = (-1, 0.58660, -0.81603)` |
| Translate back from the origin | `(-1, 0.58660, -0.31603)` |
| Raise to the pedestal and place the display | `(-18, 1.71660, 35.18397)` |

The red sphere in [the vertex check](report/vertex-check.png) is centered at that calculated point independently of the lid transform. It overlaps the upper back corner. For the order experiment, swap `Rx(30°)` and `T(-p)`. The pivot translations then cancel, so the lid tilts about its origin and drops past the original hinge, and the rear supports protrude. The same corner moves to `(-18, 1.46660, 35.11699)`. The report images use identical camera parameters. The marker and swapped transform were temporary and the final build uses the hinge sequence above.

| Correct hinge order | Swapped order |
|---|---|
| ![Lid tilts about the front hinge and meets its supports](report/order-before.png) | ![Lid shifts when the transform order is swapped](report/order-after.png) |

### Tower hierarchy and parent-frame test

```text
Plot
└── Palace · translate (0, 0, -13)
    ├── Wings · paired cross-sections in palace coordinates
    │   └── Window bays and pilasters · translate to bay midpoint, then rotate to facade normal
    └── Tower · translate (0, 0, 2.25)
        └── Dial i · rotate Y by 90° × i, then local translations to the face and dial at (0, 27.1, 3.615)
            ├── Rim · T(0, 0, -0.115) · Rx(90°)
            ├── Disk · T(0, 0, 0.03) · Rx(90°)
            ├── Numeral i · upright at (1.19 sin(30° × i), 1.19 cos(30° × i))
            ├── Minute mark j · radial stroke oriented at 6° × j
            ├── Hands · rotate Z about the dial center
            └── Hub · T(0, 0, 0.095) · Rx(90°)
```

For the parent-frame test, I changed only the palace root translation from `(0, 0, -13)` to `(3, 0, -13)`. Both wings, the tower, and all dial details moved together while the square and pavilions stayed in place. The normal root transform and collision geometry were restored after capture.

![Palace parent transform test](report/hierarchy.png)

## Bonus work · 10 available points

### Static geometry display list · 3 points

`CivicSquareZone::init` in [MyZone.cpp](src/MyZone.cpp) compiles the full static scene into a daytime list and a nighttime list. Both use the same modeling functions. Each frame calls one complete list, with the time of day selecting which one. The daytime list contains no lighting sublist calls. The night list records the emissive trim and ground-light effects, and the four night lights are set in `draw()` in the current camera frame.

Each arched opening now draws its arch glazing in one triangle fan and its lower glazing, trim, sill, and mullions in one quad batch. That reduces the number of primitive batches per opening from six to two while preserving the modeled surfaces. See `archedOpening` in [Palace.cpp](src/Palace.cpp).

Both 90-frame measurements used Mesa llvmpipe with two worker threads (`LP_NUM_THREADS=2`) at the same CityLab check settings.

| Rendering mode | Average draw | Maximum draw | Daytime triangle corners with culling |
|---|---:|---:|---:|
| Direct geometry calls | 7.35 ms | 16.66 ms | 37,641 |
| Static geometry list | 6.70 ms | 15.16 ms | 37,641 |

The original display list reduced submission time and left the geometry count unchanged. The F3 overlay shows an individual frame, so the 90-frame checker is used for the timing comparison. [F3 with direct calls](report/stats-direct.png) · [F3 with the original display list](report/stats-compiled.png)

In two matched follow-up runs on Mesa llvmpipe, the original list averaged 4.64 ms and the revised lists averaged 4.23 ms. The revised runs both passed without warnings, each counted 37,641 daytime triangle corners, and all four checker screenshots matched pixel for pixel.

### Custom matrix for the rain canopies · 2 points

`entranceCanopy` in [CivicBuildings.cpp](src/CivicBuildings.cpp) calls `glMultMatrixf` to shear y as a function of local z. The support at the wall stays high and the leading drip edge falls toward the square. For column vectors, the matrix is

```text
S = | 1    0    0     0 |
    | 0    1   -0.31  0 |
    | 0    0    1     0 |
    | 0    0    0     1 |

OpenGL array, in column order
  [0..3]   = {1, 0, 0, 0}
  [4..7]   = {0, 1, 0, 0}
  [8..11]  = {0, -0.31, 1, 0}
  [12..15] = {0, 0, 0, 1}
```

The embedded coefficient is array index 9, row y and column z. The resulting local height is `y′ = y − 0.31z`. The 1.82 m canopy falls about 0.56 m from its back edge to its front edge. Each face keeps its intended x and z position. [Museum canopy](report/museum.png)

### Recursive plane trees · 3 points

`recursiveBranch` in [SquareGarden.cpp](src/SquareGarden.cpp) draws each of the two trees flanking the forecourt. The recursion depth is **2 below the trunk**. Each internal branch translates to its tip, forks in two local directions, and calls the same function for its children. Each child has 0.57 times its parent’s length and 0.62 times its radius. Leaves appear at the four terminal tips.

A tree draws 7 uncapped six-sided branch strips and four leaf lobes. Each seven-sided lobe has two latitude bands of quads and two triangular caps. The total is `7 × 6 × 6 + 4 × 7 × (2 × 6 + 2 × 3) = 756` triangle corners per tree, or 1,512 for the pair before back-face culling. [Recursive trees](report/trees.png)

### Fountain surface of revolution · 2 points

`revolvedBasin` in [SquareGarden.cpp](src/SquareGarden.cpp) defines 15 points `(r, y)` from the underside axis through the foot, rim, inner wall, and back to the axis. For each of 24 angular samples, it explicitly multiplies `(r, y, 0)` by the y-axis rotation matrix

```text
Ry(θ) = |  cos θ   0   sin θ |
        |    0     1     0   |
        | −sin θ   0   cos θ |

Ry(θ) · (r, y, 0) = (r cos θ, y, −r sin θ)
```

Adjacent rotated profiles form 14 × 24 quads. The surface closes at both axis endpoints, and each normal comes from the perpendicular to the corresponding profile segment, rotated by the same matrix. [Revolved basin](report/fountain.png)

## Site views

| At the gate, from visitor height | Close to the landmark |
|---|---|
| ![Main axis, plaza and palace from just inside the gate](report/gate.png) | ![Two clock faces, the tower crown and the arched facade](report/landmark.png) |

| Museum pavilion | Citizen services office |
|---|---|
| ![Museum pavilion with stacked stone bays and a copper roof lantern](report/museum.png) | ![Services office with a zinc pediment and open door leaf](report/services.png) |

| Civic square at night | Clock tower crown at night |
|---|---|
| ![Matching warm-white lighting on the tower and palace wings](report/night.png) | ![Illuminated clock brow, arched window gallery, and roof lantern](report/crown.png) |

The [oblique aerial view](report/wings.png) shows the roof seams and the turn in each wing. The [dial close-up](report/dial.png) shows the Roman numerals and carved surround. The [courtyard day view](report/yard.png) shows the sundial and flower islands. The [courtyard night view](report/courtyard.png) shows the illuminated route through the square. The gate, overhead, and landmark views were captured with F12 from fixed camera poses. The overhead view was cropped and labeled after capture. The other views show details under day and night lighting.

## Team contributions

### Phase 2

- **Amin Rezaeeyan** implemented the clock, flag, flock, doors, exhibit, garden motion and fountain simulation, tuned rendering performance, checked the integrated scene and prepared the report.
- **Amirreza Daneshvar** refined the pavilion façades and pilasters, palace windows and entrance columns, planting colours, planters, paving rings, fountain architecture and seating.

### Phase 1

- **Amin Rezaeeyan** modeled the Sa’at Tower, municipal palace, and civic pavilions, developed the square’s lighting, and assembled the Phase 1 report and screenshots.
- **Amirreza Daneshvar** refined the side paths, roof seams, and clock numeral spacing, reorganized the flower, tree, and fountain geometry, and updated the palace and garden collision bounds.

## AI tools

We used OpenAI Codex to interpret the project brief, assist with writing and refactoring the C++ and OpenGL modeling code, run CityLab verification and investigate draw performance, and help prepare the README. For Phase 2, Codex also helped implement animation and particle logic, review the merged geometry, calculate the numerical examples and capture the five F12 views.

## Sources

- [Tabriz Municipality Palace, Contemporary Architecture of Iran](https://www.caoi.ir/en/projects/item/940) supplied the architectural reference and historical tower height. Its site plan helped establish the wing layout. The team’s overhead photo informed the planting and flag proportions.
- [Sa’at Tower photograph by Milad Farshbaf](https://commons.wikimedia.org/wiki/File:Sa%27at_Tower_also_known_as_Tabriz_Municipality_Palace.jpg), CC BY-SA 4.0, supplied a façade reference.
- The team supplied a separate nighttime reference photograph marked “hatif azimi ©”. It informed the tower crown and the placement of facade lighting.
- All submitted images are renders of our CityLab scene. The geometry is hand-built or drawn with the course SDK primitives and bench prop.
