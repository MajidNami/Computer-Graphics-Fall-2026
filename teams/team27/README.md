# Team 27 · Water Treatment Plant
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

The experiment and timing captures below show the earlier colours. The geometry and transforms are unchanged.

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

Run from the repository root. There are no custom keys.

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
| [Direct calls](report/direct.png) | 0.88 ms | 1.61 ms | 1.71 ms | 70,506 |
| [Display list](report/compiled.png) | 0.00 ms | 0.02 ms | 0.00 ms | 70,506 |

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