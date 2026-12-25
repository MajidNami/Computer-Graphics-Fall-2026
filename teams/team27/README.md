# Team 27 · Water Treatment Plant
[Jump to Phase 2 · Animate the Plot](#phase-2--animate-the-plot)

**CityLab · Phase 1 · Build the Plot**  
Wasiq Barat · 9931116 · [wasiqbarat](https://github.com/wasiqbarat) · solo project  
**EN-3** Energy & Industry · 80 × 100 m · تصفیه‌خانه‌ی آب

From the gate, the water drop on the storage tower identifies the plant. The main walk runs between the tower and five pumps, then between the circular settling tanks, ending at the control hall. From the sides of each tank, a visitor can follow the overhead pipe to the filter beds. Marine blue identifies water equipment against graphite steel and grey concrete. Safety orange highlights handrails, pipe collars and hinged covers. Warm lamp lenses mark the main walk at night.

![Overview of the plant on EN-3](report/overview.png)

## Site plan and visitor views

The plan uses local metres as seen from the street. The city rotates EN-3 by 180° about its world centre (350, 140) in x and z. The zone receives this transform automatically. The labels below use left and right from the gate.

~~~text
                         REAR (−z)
    ───────────────────────────────────────────────────
    Left filter bank     Control hall     Right filter bank
      (−22,−24)            (0,−36)           (22,−24)
          ║                   │                  ║
    ──────╫───────────────────┼──────────────────╫─────
    Left clarifier ───────────┼────────── Right clarifier
       (−20,7)                │               (20,7)
    ──────────────────────────┼────────────────────────
    Water tower ──────────────┼────────── Pump station
       (−14,32)               │               (19,32)
    ──────────────────────────┼────────────────────────
                         10 m gate (+z)
             Single line = walk    Double line = pipe
~~~

![Overhead view of EN-3](report/aerial.png)

| Gate at 1.7 m eye height | Landmark close-up |
|---|---|
| ![Entrance](report/gate.png) | ![Tower with raised droplet](report/tower.png) |

## Table 1 · Minimum requirements

Counts refer to individual SDK shapes or handmade solids. No city props are included. The function names below refer to [MyZone.cpp](src/MyZone.cpp) unless [Geometry.h](src/Geometry.h) is indicated.

| Requirement | Evidence in the plant | Function |
|---|---|---|
| Ground and paths | Full plot lawn, six equipment pads, 10 m main walk, four cross paths and six links. No empty 20 × 20 m square. | `grounds` |
| At least 3 main structures, 8 parts each, one tall or two-storey | Two clarifiers (112 parts each), two filter banks (76 each), pump station (26), two-storey hall (148). Each floor is 3.9 m high. | `clarifier`, `filterBeds`, `pumpStation`, `controlHall` |
| Street landmark, 5 parts and 4 m high | Tower reaches 21.1 m. Its 15 parts include eight ribs, a tank, bands and a raised drop. | `waterTower` |
| Translation, rotation and non-uniform scaling | Box dimensions include the hall wall (21,3.9,16), canopy (4,0.2,2) and bridge (24,0.32,1.45). Pipes turn about z, lids about x and bridges about y. | Geometry.h `beginAt`, `box` and MyZone.cpp `filterBeds`, `pumpStation`, `clarifier` |
| Two off-centre pivots | Five covers rotate −55° about their rear edges. The three calls are labelled in the loop. | `pumpStation` |
| Three composite models used at least five times each | 33 window bays facing three directions, 76 railing modules around two circles, 20 conifers at three scales, 12 lamps and 8 branching trees. | `windowBay`, `railPost`, `tree`, `lamp`, `branch` |
| Two closed custom shapes, one with at least 10 faces | Pitched lid with two triangular ends and three quads. Tank with 360 triangles. | Geometry.h `lid`, `vessel` |
| Three nested frames with at least 12 leaf parts | Hall → storey → bay → four boxes. The two storeys contain 16 and 17 bays, giving 132 window parts. | `controlHall`, `windowBay` |

The Phase 1 experiments below use the static plant from commit `efe0b83` with its final colours. Separate test builds isolate the vertex marker, transform order, hall placement and display-list comparison. The [Phase 2 section](#phase-2--animate-the-plot) covers the animated version.

## Math in code · the middle pump

In `scenery`, the pump station starts at **s = (19,0,32)**. The middle iteration of `pumpStation` adds **q = (0,0.5,0)** to stand on the slab. The closed lid origin **c = (0,1.2,2)** sits on the housing. Its hinge **p = (0,1.2,1)** is one metre behind that origin in the pump frame.

~~~text
M = T(s) · T(q) · T(p) · Rx(−55°) · T(−p) · T(c)
~~~

OpenGL appends matrices on the right. For a column vector, apply the rightmost factor first. T(c) positions the closed lid. T(−p) puts the hinge on the rotation axis. Rx raises the front edge. T(p) restores the hinge position. Finally T(q) and T(s) take the point into the plot. Every point on the hinge has zero y and z relative to p, so rotating around x leaves that edge fixed.

### Checking a vertex by hand

The right front corner is `b + dx` in Geometry.h. Its homogeneous coordinate is (1,0,1,1). The last component stays 1 throughout.

| Operation | Result in metres |
|---|---|
| Add c | (1,1.2,3) |
| Subtract p | (1,0,2) |
| Rotate about x | (1,−2 sin(−55°),2 cos(−55°)) ≈ (1,1.6383,1.1472) |
| Add p | (1,2.8383,2.1472) |
| Add q | (1,3.3383,2.1472) |
| Add s | **(20,3.3383,34.1472)** |

A temporary red sphere of radius 0.12 m was placed at that result directly in the plot frame, outside the pump transforms. Its centre coincides with the corner in the left image.

### Transform order experiment

| Original hinge order | Swapped rotation and inverse translation |
|---|---|
| ![Marker on the lid corner](report/vertex.png) | ![Lid detached from its housing](report/swapped.png) |

After the swap, T(p) · T(−p) cancels. The lid rotates about the pump origin, so its rear edge separates from the housing and its front corner misses the fixed marker. Both captures use the same EN-3 camera. The normal build restores the hinge order and removes the marker.

## Control hall hierarchy

In `controlHall`, every floor gets its own origin. A bay on a side wall rotates after its local frame has been placed. The four boxes in `windowBay` therefore face the correct direction without separate geometry for the side walls.

~~~text
Hall · T(0,0,−36)
├── Floor f · T(0,3.9f,0), f = 0 or 1
│   ├── Wall and slab · T(local centre) S(dimensions)
│   └── Window bay · one of the following placements
│       Front · T(3i,1.95,8), i = −3…3, skip i = 0 on the ground floor
│       Side  · T(10.5s,1.95,3i) Ry(90°s), s = ±1, i = −2…2
│       ├── Frame   · T(0,0,0)       S(2.8,2.35,0.2)
│       ├── Glass   · T(0,0,0.12)    S(2.57,2.1,0.1)
│       ├── Mullion · T(0,0,0.2)     S(0.09,2.1,0.08)
│       └── Shade   · T(0,1.2,0.25)  S(2.9,0.12,0.7)
├── Door · T(0,1.2,8.1) S(2.6,2.4,0.2) and centre strip
├── Canopy · T(0,3,8) H T(0,0,1) S(4,0.2,2)
└── Roof units · T(6.5i,8.5,0), i = −1,0,1, with paired fans
~~~

**Parent test.** Changing the hall constant from (0,0,−36) to (0,0,−32) moved both storeys, all 33 bays, the entrance and the roof equipment 4 m towards the camera. Compare the door with the two fixed lamps. The collider uses the same hall constant. The original position was restored.

| Original | Parent moved 4 m |
|---|---|
| ![Original hall](report/hall.png) | ![Moved hall](report/moved.png) |

## Code structure and CityLab checks

The C++17 zone lives in `namespace team27`. Named layout constants and the loops in `scenery` and `grounds` place objects in metres. Ground dimensions come from `ctx.plot()`. Each structure draws in its own frame. In Geometry.h, `beginAt` pushes the matrix and translates the origin. Each matching `glPopMatrix` restores the parent. A box is centred on its origin and a cylinder starts at its base.

Run from the repository root. Phase 1 used only the CityLab controls. The current version adds L and B in Phase 2.

~~~sh
python tools/citylab.py run team27
python tools/citylab.py lint team27
python tools/citylab.py check team27
~~~

**Local result on EN-3 — PASS, 0 failures, 1 registration warning.** The 90-frame run stayed within the 80 × 100 m plot and height limits. The checker counted 70,506 of 100,000 vertices, 11 colliders, an open 10 m gate and balanced OpenGL calls. It detected no motion. Lint passed.


## Bonus work

### 12.1 · Static display list

`MyZone::init` records the entire scene once between `glNewList` and `glEndList`. The const `draw` method calls only `glCallList`. For comparison, the direct build called `scenery(ctx.plot())` in every draw. Both versions used EN-3 and the same geometry. The F3 captures use the same gate camera at 10:00.

| Draw method | Checker mean | Checker maximum | F3 sample | Vertices |
|---|---:|---:|---:|---:|
| [Direct calls](report/direct.png) | 2.22 ms | 5.06 ms | 1.07 ms | 70,506 |
| [Display list](report/compiled.png) | 0.00 ms | 0.00 ms | 0.00 ms | 70,506 |

F3 reports one frame from a separate interactive run. The checker averages 90 frames. A displayed 0.00 ms reflects rounding. Replaying the recorded commands reduces CPU submission time while preserving the vertex count.

### 12.2 · Custom shear matrix

In `controlHall`, `glMultMatrixf(slope)` slopes the orange canopy towards the street. In the canopy frame, y′ = y − 0.15z. The centre plane at the wall stays at 3 m and the edge 2 m forward drops to 2.7 m. OpenGL stores columns consecutively, so the coefficient in row 1, column 2 occupies zero-based index 9.

~~~text
H                         Array indices
1   0    0     0          0  4   8  12
0   1   −0.15  0          1  5   9  13
0   0    1     0          2  6  10  14
0   0    0     1          3  7  11  15
~~~

### 12.3 · Recursive trees

In `grounds`, eight entrance trees start with `branch(2, 2.1f)`. Each branch moves the origin to its tip, turns the fork plane by 90° and draws two children tilted ±32° at 72% of its length. At depth zero a crown ends the recursion.

Depth 2 gives 1 + 2 + 4 = 7 boxes and 4 crowns per tree. A box submits 24 vertices. Each sphere submits 4 strips × 2 × (6 + 1) = 56 vertices. The total is 7 × 24 + 4 × 56 = **392 raw vertex calls per tree**, or **3,136 across eight trees**. The checker counts vertices after OpenGL assembles primitives.

### 12.4 · Surface of revolution

`waterTower` supplies radius-height profiles to `vessel` in Geometry.h. The helper `ringPoint` evaluates a y rotation directly for θ = 10° × i.

~~~text
Ry(θ) · (r,h,0) = (r cos θ, h, −r sin θ)
~~~

Each pair of nonzero rings contributes two triangles per sector. At either endpoint the profile meets the axis, so one triangle closes each sector without a degenerate second triangle. The seven-point tank profile gives 36 × (1 + 2 + 2 + 2 + 2 + 1) = **360 triangles**. The drop uses the same algorithm with a different profile. Both meshes and the lid use outward winding and face normals from cross products.

## Phase 2 · Animate the Plot

The plant now runs a sampling cycle. From the entrance, look right for the five pressure gauges, then follow the drone over the settling tanks. The left bridge carries a probe that dips into the water and lifts clear. At the rear, five nozzles wash the first bed in the right filter bank.

![F12 at the gate, camera height 1.7 m, drone crossing the main walk](report/p2-entry.png)

Run `python tools/citylab.py run team27` from the repository root. While focused on EN-3, press **L** to close or reopen the middle pump lid. Press it again during the stroke to reverse. **B** toggles the flight path, handles and midpoint marker. **F8** restores the original poses, clock, random sequence and hidden guides. **F3** shows the timings. For the overhead view, use the following command and press **B**.

~~~sh
python tools/citylab.py run team27 --fly --camera "350,57,135,180,-87" --time 10 --time-scale 0
~~~

### Table 1 · Minimum requirements

| Section | Evidence on EN-3 | Implementation |
|---|---|---|
| 1 · Range and quality | Nine groups of moving parts across the entrance, process tanks, filter beds and airspace. The motion table describes their purposes. | [MyZone.cpp](src/MyZone.cpp) · `MyZone::draw` |
| 2 · Hierarchy | Left bridge yaw, shoulder, elbow and probe. Both arm joints sweep 40° together as the base turns. | [Mechanisms.h](src/Mechanisms.h) · `Mechanisms::update`, MyZone.cpp · `bridge`, `samplingArm` |
| 3 · Interpolation | Manual 55° hinge over 2 s and automatic 55° strokes over 2 s. The sampling arm also eases over 4 s. | Mechanisms.h · `ManualCover`, `CoverCycle`, `ease`, MyZone.cpp · `pumps` |
| 4 · Bézier path | Six cubic segments, about 153.82 m, C¹ at all six joins. The drone faces the derivative. B displays the construction. | [Inspection.h](src/Inspection.h) · `Cubic::point`, `Patrol`, `drawGuides` |
| 5 · Particles | 320 recycled drops, randomized launch and lifetime, gravity, wind and drag, shrinking and lightening with age. | [Backwash.h](src/Backwash.h) · `emit`, `advance`, `update`, `draw` |
| 6 · Integration | Phase 1 structures, paths, tower and colliders retained. Time drives animation, F8 resets all systems, the gate stays open. | MyZone.cpp · `init`, `update`, `draw`, `reset`, `onKey` |

### Motion by element

Repeated units count once. The orange nose identifies the drone's front and the pale tips show the rotor sweep.

| Element and function | Motion and parameters | Trigger | Animation principle |
|---|---|---|---|
| Clarifier bridges carry the sweep apparatus around the tanks | Opposite y rotations at 3°/s, starting at ±27° | Continuous | Circular motion and staging |
| Shoulder lifts the sampler | 10° to 50° over 4 s, then back over 4 s | 12 s cycle | Slow in and slow out |
| Elbow extends the probe away from the hub | −100° to −60° and back, relative to shoulder | Same lift interval | Coordinated parent and child motion |
| Central service lid gives manual access | Rear hinge from −55° to 0° or back in 2 s | L | Easing and reversal from current pose |
| Four outer covers close for a timed service interval | Two 2 s strokes with closed and open holds | File clock | Timing and holds |
| Five pressure gauges indicate changing line pressure | Needles swing ±48° about the dial centres, 4 s period | Continuous | Overlapping action, 72° phase offset |
| Inspection drone surveys the tanks and filters | Closed patrol at 10 m altitude and 5 m/s | Continuous | Arcs and tangent alignment |
| Four propellers provide lift | Opposite pairs spin at 4 turns/s in the drone frame | Continuous | Secondary motion |
| Filter backwash rinses the bed | Five jets with speeds of 4.5–5.6 m/s | Continuous | Ballistic arcs and staggered lifetimes |

### Sampling arm · frame tree

| Probe at the water | Probe lifted from the same camera |
|---|---|
| ![F12 sampler at the surface](report/p2-sample.png) | ![F12 sampler above the tank](report/p2-lift.png) |

In [MyZone.cpp](src/MyZone.cpp), each indentation below inherits the matrix above it. Distances are local metres and angles are degrees. The bridge turns the working plane with it. The fixed 90° turn aims the boom across the water, perpendicular to the deck.

~~~text
Plot
└─ Left bridge   T(−20,1.2,7) Ry(−27° − 3°t)
   └─ Shoulder   T(0,3,0) Ry(90°) Rz(10° + 40°h)
      └─ Elbow   T(3.2,0,0) Rz(−100° + 40°h)
         └─ Head T(3.19,0,0) Rz(−90°)
~~~

For time τ = t mod 12, h = S((τ−1)/4) − S((τ−7)/4), with S clamped as below. The arm rests low for the interval around the loop boundary, rises during seconds 1–5, holds through second 7 and lowers through second 11. At h = 0 the two joint angles sum to −90°. The probe tip reaches y = 1.2 + 3 + 3.2 sin(10°) − 3.19 − 0.4 ≈ 1.166 m, just inside the 1.15–1.18 m water layer. At h = 1 the forearm points 10° below horizontal.

The deck now spans 22.6 m. Even its corners stay within √(11.3² + 0.725²) ≈ 11.32 m of the axis. The fixed torus starts at radius 11.58 m. The feed riser moved outside the rim and enters the wall below the deck. No collision boxes move.

### Easing, keyframes and pressure gauges

| Initial pump poses | Middle lid closed with L |
|---|---|
| ![F12 pump station at reset](report/p2-open.png) | ![F12 manual lid at closed position](report/p2-shut.png) |

For a stroke from a to b, compute u = clamp((t−start)/duration, 0, 1) and angle = a + (b−a) S(u). In [Mechanisms.h](src/Mechanisms.h), S(u) = 3u² − 2u³. Its derivative 6u − 6u² gives S′(0) = S′(1) = 0. The stroke starts and finishes at rest. With L pressed one second into closing, u = 0.5 and the new opening stroke begins at −27.5°. Reversal preserves position and restarts the easing clock.

The lid still uses T(p) Rx(angle) T(−p) T(c) with p = (0,1.2,1) and c = (0,1.2,2) in the pump frame. Its rear edge stays fixed.

**File keyframes.** `MyZone::init` resolves [assets/covers.txt](assets/covers.txt) with `ctx.assetPath`. Each row gives seconds and degrees. The outer lids follow (0,−55), (2,0), (5,0), (7,−55), (12,−55). `CoverCycle` eases between consecutive rows and wraps at the last time. To lengthen the closed hold, change the third row to `6 0` and the fourth to `8 -55`, then relaunch without rebuilding. The loader keeps its built-in cycle if the file is absent or invalid.

**Periodic motion.** The five needles represent pressure fluctuations as the pumps share the load. For gauge i = 0…4 from left to right, `Mechanisms::update` sets θᵢ(t) = 48° sin(2πt/4 − 2πi/5). Each needle swings 48° either side of vertical, with a 4 s period and a 0.8 s delay between neighbours. In `MyZone.cpp`, `pressureGauge` draws a fixed dial. The `pumps` function translates to its centre (0,3.05,−0.23) in the pump frame, then rotates the needle about local +z. The readings are illustrative.

### Inspection route · Catmull–Rom to cubic Bézier

![F12 flight path in cyan, orange control polygons, yellow midpoint on the first segment](report/p2-route.png)

[Inspection.h](src/Inspection.h) uses six knots K₀…K₅ in a closed loop. The table gives (x,z) in metres. All y coordinates are 10. For segment i, the Catmull–Rom tangent at Kᵢ is (Kᵢ₊₁ − Kᵢ₋₁)/2. A cubic Bézier endpoint derivative is three times the handle vector, so the handle uses one sixth of the knot difference. With indices wrapping at six,

~~~text
P₀ = Kᵢ                         P₃ = Kᵢ₊₁
P₁ = P₀ + (Kᵢ₊₁ − Kᵢ₋₁)/6       P₂ = P₃ − (Kᵢ₊₂ − Kᵢ)/6
~~~

| Segment | P₀ | P₁ | P₂ | P₃ | P₃−P₂ = next P₁−P₃ |
|---|---|---|---|---|---|
| 0 | (0,24) | (46/6,24) | (115/6,119/6) | (23,14) | (23,−35)/6 |
| 1 | (23,14) | (161/6,49/6) | (161/6,−33/6) | (23,−11) | (−23,−33)/6 |
| 2 | (23,−11) | (115/6,−99/6) | (46/6,−19) | (0,−19) | (−46,0)/6 |
| 3 | (0,−19) | (−46/6,−19) | (−115/6,−99/6) | (−23,−11) | (−23,33)/6 |
| 4 | (−23,−11) | (−161/6,−33/6) | (−161/6,49/6) | (−23,14) | (23,35)/6 |
| 5 | (−23,14) | (−115/6,119/6) | (−46/6,24) | (0,24) | (46,0)/6 |

Every P₃ equals the following P₀, including segment 5 back to 0. Multiplying both sides of the last column by three gives equal incoming and outgoing derivatives. For example, the first join has derivative (11.5,−17.5) on both sides. Thus the cubic path is C¹.

**Midpoint by hand.** In `Cubic::point`, each de Casteljau level interpolates adjacent points with A + u(B−A). At u = 0.5 the three levels for segment 0 reduce to simple averages.

~~~text
Level 1    (3.833333,24)   (13.416667,21.916667)   (21.083333,16.916667)
Level 2    (8.625,22.958333)       (17.25,19.416667)
Level 3    (12.9375,21.1875)
~~~

The yellow sphere in the F12 view marks **B(0.5) = (12.9375,10,21.1875)**. The tangent is three times the last edge, (25.875,0,−10.625). The aircraft faces local +z, so yaw = atan2(tangent.x, tangent.z), converted to degrees. Its nose follows the tangent even through the loop seam.

![F12 drone with orange nose, camera and four propellers](report/p2-drone.png)

**Constant speed.** `Patrol` sums 100 short chord lengths per segment once, for 600 intervals and about 153.824 m. At time t, `update` searches the cumulative lengths for (5t mod total length), interpolates the local parameter inside that interval, then evaluates the actual cubic. The table approximates distance. It never replaces the curved flight path with straight flight segments.

For a numerical comparison, keep the same 30.765 s lap and divide each 0.1 s displacement by 0.1 over 307 intervals. Advancing the parameter uniformly gave 3.942–5.657 m/s. Inverting the distance table gave 4.995–5.002 m/s. The drone now passes the ends of the tanks at nearly the same speed as the straighter stretches.

### Backwash · particle integration

![F12 spray rising from the right filter bank](report/p2-spray.png)

[Backwash.h](src/Backwash.h) assigns 64 drops to each nozzle. The five x coordinates in the filter frame are −8.1, −4.1, −0.1, 3.9 and 7.9 m. Launch tilt from vertical is 13–22°, with azimuth within 12° of +z or −z. Speed is 4.5–5.6 m/s and lifetime 1.05–1.35 s. A drop returns to its nozzle at expiry or when it reaches y = 1.06 m. The radius falls from 0.085 to 0.040 m and the colour approaches white. Reset seeds the generator with 27 and staggers the ages so the first frame already contains a full spray.

Explicit Euler uses the old velocity for both updates. Wind and gravity contribute a constant acceleration in m/s² and the linear drag coefficient is 0.35 s⁻¹.

~~~text
aₙ = (0.25,−9.81,0) − 0.35 vₙ
pₙ₊₁ = pₙ + Δt vₙ
vₙ₊₁ = vₙ + Δt aₙ
~~~

**Two hand steps with Δt = 0.1 s.** Take a new drop from the middle nozzle in plot coordinates with v₀ = (0,4.8,1.4) m/s. Then a₀ = (0.25,−11.49,−0.49) and a₁ = (0.24125,−11.08785,−0.47285).

| Step | Position (m) | Velocity (m/s) |
|---|---|---|
| 0 | (21.9,2.42,−11.6) | (0,4.8,1.4) |
| 1 | (21.9,2.9,−11.46) | (0.025,3.651,1.351) |
| 2 | (21.9025,3.2651,−11.3249) | (0.049125,2.542215,1.303715) |

At runtime `Backwash::update` accumulates `frame.dt`, integrates in 0.01 s steps and saves the remainder. This reduces the dependence on render rate. For the same example, 20 smaller steps give p ≈ (21.90465,3.16621,−11.32912) at 0.2 s. The difference comes from updating gravity and drag ten times per 0.1 s interval.

### Integration and checks

The Phase 1 section records the original static version. In Phase 2, the display list keeps buildings, basins, fixed rails, pump housings, gauge faces and landscaping. The moving assemblies are drawn separately once per frame. `update` advances the simulation, `onKey` sets the manual target or visibility, and the const `draw` reads the resulting poses. The clock comes from `frame.time` and `frame.dt`.

- **EN-3, Windows Release.** CityLab check passed 90 frames with 89,766 expanded vertices, 11 colliders, moving geometry, an open gate, balanced OpenGL state and no out-of-bounds vertices. Mean draw time was 0.29 ms. [F3 at the gate](report/p2-stats.png) shows a separate 0.26 ms draw sample. Lint passed. The sole warning was that Team 27 was absent from the local registry, so CityLab previewed the declared place.
- **Timing.** At the overhead camera above, 1120 × 630 screenshots after `--fixed-dt 0.1 --frames 20` and `--fixed-dt 0.008 --frames 250` differed at one pixel after the same two seconds.
- **Controls.** L was tested during a stroke and at rest. F8 restored the pump poses and hid the B overlay. The nine Phase 2 images are F12 captures from the running city.

## Contributions, sources and AI use

- **Contributor:** Wasiq Barat (studentID: 9931116). 
- **Sources:** Computer Graphics course materials, project specifications,
  CityLab documentation and SDK.
- **AI tools:** OpenAI Codex were used as coding assistance. 