# team15 · Railway Station

## Members

| Name | Student ID | GitHub login |
|---|---|---|
| Elena Hedayatshode | 40231054 | elenahedayat |
| Mobina Kavusi | 40231046 | Mobinaamk |

## Place

- Plot: TR-1, 160 × 100 m. Topic: Railway Station (`railway-station`).
- A pedestrian axis leads from the street through the central glazed terminal to a raised side platform. A compact tower sits beside the east wing, and the train is reached from the platform without crossing the track. Quiet lawn panels, flush paths and four trees frame the plaza. Perimeter walls connect to both terminal wings and enclose the platform side; the public walking route passes through the central hall.
- The four main modeled structures are the terminal, platform, control tower and passenger train.

## Phases

| Phase | Scope | Status |
|---|---|---|
| 1 | Four static railway structures and supporting site geometry | Completed |
| 2 | Animated scene, hierarchical motion, paths, easing and particle systems | Completed |

## Keys

Click to look around, use W/A/S/D or arrow keys to walk, F9 to switch camera mode, Q/E to descend/ascend in fly mode, F4 for the map, F10 to hide the HUD and F12 to save a PNG in `screenshots/`.

## Layout

```text
                              REAR (-Z)
    buffer =========== locomotive + 3 cars =========== buffer
              platform / boarding step / canopy
                            stairs  ramp
                     rear pedestrian apron
        lawns          MAIN TERMINAL        CONTROL TOWER
        lawns            entrance plaza         lawns
                              GATE
                             STREET (+Z)
```

| Position on TR-1 | Plot-local dimensions or coordinates |
|---|---|
| Entrance and circulation | 10 m gate at Z=50. Centre line X=0 passes through the concourse at Z=6. |
| Terminal | 116 × 22.4 m base, two storeys, about 9.25 m high, front facing +Z. |
| Control tower | Centre (69.2, 14) in XZ; 8 m lower shaft, 12.77 m to antenna top. |
| Platform | 132 × 11 m deck, centre Z=-28, deck height 0.95 m, 112 m canopy. |
| Train and rails | Axis Z=-35.3. Rail head Y=0.35. Nominal gap from the 3 m body to the platform edge is 0.30 m; the footboard reduces the gap at the open door. |

## Assignment coverage

| Requirement | Evidence |
|---|---|
| Whole plot, gate and circulation | `Ground.cpp`, `Layout.h`, `MyZone.cpp` cover the site and connect the entrance, terminal, tower, platform and first boarding vestibule. Verify appearance and open areas overhead in the native viewer. |
| Four main models with at least eight components each | Terminal has 424 window leaf boxes alone. Tower has 52 window leaf boxes. Platform has 16 canopy columns in addition to its roof, deck, access and fixtures. Train has 32 wheels, 16 axles and eight bogie frames before counting the body, nose, doors and windows. |
| Landmark | Facade clock backplate 4.27 m high, clock case diameter 4.14 m. 20 components include the backplate, side trim, housing, face, twelve hour marks, hands and hub. The housing independently exceeds 4 m in diameter. The assembly is mounted to the entrance facade and its backplate spans approximately Y=4.62–8.89 m. The existing official street screenshot shows the assembled design before the final contact fixes. |
| Basic transformations | `place` translates and rotates. `box` scales unit boxes. The deck, canopy crossbeam and facade clock backplate each use three unequal scale factors. Wheels and platform braces rotate about X. |
| Off-centre rotations | Terminal door uses Y rotation at 32 degrees and train door uses Y rotation at 78 degrees. Each uses `T(p) R T(-p)` and remains static. |
| Reusable composites | 169 CustomWindow instances (106 terminal, 13 tower, 50 train), six CustomLamp instances and six CustomBench instances. Windows vary in size and yaw, while lamps and benches vary in yaw. |
| Closed meshes | `Railway.cpp::canopy` has 16 sections and 66 closed-shell faces with inner and outer skins, end faces and eave closures. `nose` has 12 outward triangles across six panels. |
| Hierarchy | Terminal root → floor → window assembly → four rendered leaves. Train root → vehicle → bogie → wheel and axle assemblies. |
| Code and host | C++17, fixed-function drawing, balanced matrix stack, plot-relative placement, colliders registered in init, const draw. |

## Math in Code

### Architectural placement and scale

The two wings and central hall span 116 m, or 72.5% of the 160 m plot. The terminal takes its plot-space root from `drawStation`: `T(0,0.02,6) S(1,1,0.8)` on TR-1. The clock centre at terminal-local `(0,6.73,14.48)` therefore lies at plot coordinates `(0,6.75,17.584)`. CityLab supplies the plot-to-city transform. The clock cylinders rotate 90 degrees about X to face the forecourt along positive Z. The clock backplate scales a unit box by `(4.45,4.27,0.28)` before terminal depth scaling.

### Terminal entrance door

In `Station.cpp::terminalDoor`, the inner transform is `T(p) Ry(32°) T(-p)` where `p=(-0.95,0,0)` in the leaf frame. With column vectors the rightmost translation acts first. In homogeneous coordinates, the rotation rows are `[c,0,s,0]`, `[0,1,0,0]`, `[-s,0,c,0]`, and `[0,0,0,1]` where `c=cos(32°)` and `s=sin(32°)`. The terminal applies an architectural depth scale of 0.8 before the local door placement. These transforms give the leaf frame a plot-space origin of `(-2.97,1.59,17.176)`. The train's leaf has its own hinge at `(-0.65,0,0)`, with `Ry(78°)`.

For the transformation-order experiment, the door was captured with `swapDoorTransforms=false` and then with `swapDoorTransforms=true`. The alternate local composition is `Ry(32°) T(p) T(-p)=Ry(32°)`. In the normal order, the door rotates around its hinge at `(-0.95,0,0)`. In the swapped order, the translations cancel and the door rotates around its local origin instead. The two captures are included in `report/door-normal.png` and `report/door-swapped.png`. The source toggle is restored to `false`.

For a worked vertex take the handle-side top-front corner of the door slab, `v=(0.95,1.225,0.065,1)`. The translation matrices use identity axes with last columns `(-0.95,0,0,1)` and `(0.95,0,0,1)` for `T(p)` and `T(-p)`. Multiplying with the rotation above gives the local vertex `(-0.95+1.9c+0.065s,1.225,-1.9s+0.065c,1)`. Apply `T(0,.02,6) S(1,1,.8) T(-2.97,1.57,13.97)` to obtain plot coordinates `(-2.274264,2.815000,16.414621)`. With the swapped order the observed vertex is `(-2.129910,2.815000,16.817360)`. The CPU probe executed both actual render paths using a temporary copy of Station.cpp for the alternate order and detected the corresponding vertex in each run.
### Locomotive vertex

Take the actual nose vertex `v=(2,-1,-1.25,1)` in `Railway.cpp::nose`. Its transform on TR-1 is `T(-9.6,0,-35.3) T(-31,0,0) T(-11,2.65,0) Ry(180°)`. From right to left:

1. Rotation yields `(-2,-1,1.25,1)`.
2. Nose placement yields `(-13,1.65,1.25,1)`.
3. Locomotive placement yields `(-44,1.65,1.25,1)`.
4. Train placement yields `(-53.6,1.65,-34.05,1)`.

The verification marker was enabled temporarily in `Railway.cpp::drawRailway` to confirm the calculated plot coordinate. The resulting capture is available at `report/vertex-marker.png`. The source toggle is restored to `false`.

### Hierarchy

```text
Plot
  Terminal T(0,.02,6) S(1,1,.8)
    Floor T(0,2+4*floor,0)
      Window T(window centre) Ry(facade yaw)
        Frame / glass / two mullions T(leaf centre) S(leaf dimensions)
  Train T(-9.6,0,-35.3)
    Vehicle T(vehicle offset,0,0)
      Bogie T(bogie offset,0,0)
        Wheel T(wheel centre) Rx(90 degrees)
```

The central terminal path has three nested parent-to-child steps from the terminal root to the window leaf and four nodes counting both ends. The central block contributes 50 windows × four leaves = 200 window parts. The wings add 56 windows × four leaves = 224, giving 424 terminal window parts. Four trees share the same landscape definition. The six lamps use the shared lamp definition across the forecourt and platform.

## Architectural construction review

The front canopy columns sit outside the entrance stair footprint and have their own concrete plinths. The columns meet the canopy underside. The control tower cap bears on the shaft, and the clock face and hub slightly overlap their supporting parts to avoid visible seams.

The hour marks now overlap the clock face by 2.5 mm in the clock frame. The face ends at Z = 0.342 m and the rear of each marker sits at Z = 0.3395 m.

## Static site circulation

The plaza, hall and rear apron are on the official entrance axis. Wall sections continue from both wings to the plot limits, with returns along the sides and rear. Matching SDK colliders block bypasses in the standard walking mode. The tower entrance remains in the public forecourt. Flush bands and pavement joints break up the forecourt, apron and open ground at intervals of less than 20 m; review their appearance in the overhead view.

## Validation and report images

- Local CityLab check and lint both pass. The project builds, runs for 90 frames without exceptions, and satisfies the local geometry, performance and structural checks.
- Independent CPU audit of real SDK shape calls: 61,578 triangle corners, zero out-of-bounds vertices, 44 colliders and balanced matrix stack. The SDK collision probe confirmed that approaches around both wings and from beyond the side and rear boundaries were blocked in walking mode. The SDK collision solver verified routes through the gate and terminal, up the platform stairs and ramp, into the tower and into the train vestibule.
- The `report/` directory contains the project views, terminal door transformation captures and locomotive vertex marker verification. The source toggles used for the experiments are restored to their normal settings.

## Sources and contributions

Elena Hedayatshode implemented the railway geometry in `Railway.cpp`, developed the railway details in `Details.cpp` and declared their interfaces in `Details.h`. She defined the project layout in `Layout.h`, documented the railway geometry in `README.md`, and added the initial project screenshots to `report/`.

Mobina Kavusi implemented the station and site components in `Station.cpp`, `Ground.cpp` and `MyZone.cpp`, and added the reusable lettering implementation in `Lettering.cpp`. She also added `team.json` and `assets/README.md`, and revised `README.md` to document the architectural calculations and project provenance.

The initial team archive and official CityLab SDK/assignment supplied the starting point. OpenAI ChatGPT assisted with the initial draft, and OpenAI Codex assisted with code development and revisions. The project uses procedural geometry and original block lettering. ChatGPT also assisted with technical and design guidance, troubleshooting and debugging.

## Archived official checker views

These four original CityLab checker captures document the shared initial version before the architecture contact fixes.

[Front](report/front.png) · [Aerial](report/aerial.png) · [Street](report/street.png) · [Night](report/night.png)

# Phase 2 · Animate the Plot

Phase 1 is untouched: every Phase 1 source file is byte-identical except `MyZone.cpp`, which only gained the hooks `update`, `reset`, `onKey` and one extra call at the end of `draw`. All motion lives in new files and is driven by `frame.dt` / `frame.time` (never by counting frames). The plot now has life in every part: the front plaza, the platform, the roof and sky, the front gardens, and the freight yard behind the track. The forecourt is dressed like a real station square (benches, flower beds, trees, a kiosk, a taxi rank and the gate guard's booth); this dressing is static and lives in `Forecourt.cpp`.

## Keys

| Key | Action |
|---|---|
| `B` | Open / close the ramp barrier (a second press in the middle reverses it from where it is) |
| `P` | Show / hide the Bezier paths (orange curve, blue control polygon, square markers) |
| `F8` | Reset every motion to its start |
| `F3` | Draw time (must stay under 6 ms) |

(`W A S D Q E` belong to the camera; stand inside the plot for `B` and `P` to work.)

## Minimums (table 1)

| Row | Value in our plot | File / function |
|---|---|---|
| Moving elements | 13 kinds in 8 areas (see the table below); the plaza, fountains, shuttle and the crowd are seen from the gate | `Animations.cpp::Animations::draw` calls each one |
| Animated hierarchy | Radar: roof -> pedestal -> turntable (joint 1, 72 deg/s) -> panel (joint 2, 10..40 deg). Gantry crane: frame -> trolley (4.8 m along z) -> spreader (2.4 m up/down) -> container, two joints at once. Also drone -> arm -> rotor, person -> head/leg/arm, sprinkler -> head -> nozzle | `Radar.cpp`, `FreightYard.cpp::drawCrane`, `Drone.cpp`, `Crowd.cpp`, `Garden.cpp` |
| Interpolation + easing | Barrier (key B, 1.2 s, 80 deg about the hinge); semaphore (time cycle, 1.6 s, 45 deg about the pivot); service train (7 s drives); crane keyframes. All use smoothstep | `Easing.h`, `Barrier.cpp`, `Semaphore.cpp`, `FreightYard.cpp`, `Keyframes.cpp` |
| Bezier path | Shuttle loop: 6 cubic segments, 91.1 m, all joints C1 (also last -> first). Drone loop: 8 segments, 208.3 m. Passenger journeys, the guard's patrol and the pigeons: Catmull-Rom paths. The shuttle, the people and the birds face the derivative of the path. `P` shows the paths | `Shuttle.cpp::Shuttle::init`, `BezierPath.cpp` |
| Particle system | 11 emitters: 2 fountains, locomotive steam, 4 rotary sprinklers, 4 tree-leaf emitters. 846 slots, about 500 alive. Gravity + buoyancy + wind drag. Random direction, speed and life. Size and colour change with age | `Particles.cpp`, `Fountains.cpp`, `Steam.cpp`, `Garden.cpp` |
| Phase 1 plot | Phase 1 geometry and the 44 colliders unchanged; `F8` resets all motion; vertex count about 92 220 (limit 100 000, measured with a software copy of the checker that gives 61 578 for Phase 1) | `MyZone.cpp` |

## Moving elements

| Element | Meaning in a railway station | Motion and parameters | Start | Principle |
|---|---|---|---|---|
| Radar | Survey radar on the control tower | Turntable 72 deg/s (12 rpm); panel nods 25 +- 15 deg, period 8 s | always | Arcs |
| Ramp barrier | Closes the step-free ramp | 80 deg lift about the hinge, 1.2 s full travel, smoothstep | key `B` | Slow in / slow out |
| Semaphore | Track signal: level = stop, 45 deg down = proceed, lens follows | 6 s stop, 1.6 s move, 5 s clear, 1.6 s move | time | Slow in / slow out |
| Lanterns (6) | Hanging platform lamps in the breeze | pendulum T = 2 pi sqrt(0.75/9.81) = 1.74 s, amplitude 2..12 deg from the wind | always | Follow-through |
| Shuttle + 2 carts | Luggage and passenger shuttle in the forecourt | 6 m/s on the loop (eased start 3 s); carts 3.7 m and 7.0 m behind; wheels turn with the distance | always | Overlapping action |
| Fountains (2) | Forecourt water feature | 95 drops/s, 5.4..7.0 m/s, 12 deg cone, life 1.0..2.4 s, drops die at the water | always | Arcs |
| Drone | Inspection of canopy and train roofs | 5 m/s on a Catmull-Rom loop, banks into turns, rotors turn opposite ways | always | Arcs, anticipation (lean) |
| Steam | Heating steam of the idle locomotive | 24 puffs/s, 1.2..2.0 m/s, life 3.5..5.5 s, 0.18 -> 0.95 m, fades | always | Follow-through |
| Freight yard | A service train brings a flat wagon under a gantry crane; the crane swaps a container between wagon and pad, and the next run swaps it back | 43 s cycle: train waits 5 s, drives 24 m in 7 s (eased), crane works 24 s from the keyframe file, train drives out in 7 s | time | Slow in / slow out, staging |
| Passengers and staff (about 20) | Real journeys: departing = gate, station door, hall, rear exit, platform stairs, train door; arriving = the same way back in the other lane. They come alone, as couples, friends or a family with a child; some pull a suitcase, carry a duffel bag or wear a backpack. Others wait on the platform, sit on a bench or chat by the fountain. A guard stands at the gate booth, one at the station door (turns the head), one patrols the platform | 1.1..1.4 m/s; a trip of about 90 m, then 28 s out of sight (in the train or on the street); legs swing 28 deg, arms against legs, phase = distance / 1.5 m (shorter steps for the child) so feet do not slide; waiting people turn slowly | always | Overlapping action, secondary action |
| Pigeons (6) | Birds over the plaza and the two gardens | 7 m/s on three loops at 16..26 m, wings 2.4 Hz | always | Arcs |
| Sprinklers (4) | Lawn care in the two front gardens | head turns 45 deg/s, jet 32 deg up, 48 drops/s | always | Arcs |
| Leaves (4 emitters) | Leaves fall from the garden trees | 5 per second each, life 3..6 s, drag 3 /s, drift with the wind | wind | Follow-through |

The wind (`Wind.h`) is shared: it bends the steam, sets the lantern swing, and carries the leaves, so these parts move together. Wheel spin follows the distance driven (shuttle and train), and the people's legs follow the distance walked.

## Math in code

### Bezier control points and the C1 condition (shuttle loop)

Left lobe of the forecourt, centre (-34, 31), straight runs of 22 m, turn radius r = 7.5, handle h = 0.5523 r = 4.1421, y = 0.12 (`Shuttle.cpp::Shuttle::init`). Segment 2 (first quarter turn), (x, z):

`P0 = (-23, 23.5)`, `P1 = (-18.8579, 23.5)`, `P2 = (-15.5, 26.8579)`, `P3 = (-15.5, 31.0)`.

Next segment: `Q0 = P3 = (-15.5, 31)`, `Q1 = (-15.5, 35.1421)`. Then `P3 - P2 = (0, 4.1421) = Q1 - Q0`, so P3 is the midpoint of P2 and Q1 (C1). The same holds at all 6 joints, last to first included (`BezierPath::isC1`, printed in the log at start; test output lists all six pairs).

### B(0.5) by de Casteljau (segment 2)

Level 1: a = (-20.9289, 23.5), b = (-17.1789, 25.1789), c = (-15.5, 28.9289).
Level 2: d = (-19.0539, 24.3395), e = (-16.3395, 27.0539).
Level 3: B(0.5) = (-17.6967, 25.6967).
Derivative B'(0.5) = 3(0.25(P1-P0) + 0.5(P2-P1) + 0.25(P3-P2)) = (8.1434, 8.1434), so yaw = atan2(-8.1434, 8.1434) = -45 deg (rotation about y by a sends +x to (cos a, 0, -sin a)).
Check: set `showPathMarker = true` in `Shuttle.cpp`; the red sphere sits at (-17.70, 0.42, 25.70).

### Constant speed

`BezierPath::buildLengthTable` samples every segment 256 times and stores the cumulative arc length; `atDistance(s)` finds s in the table and interpolates t. Test result: steps of 0.1 m along the path are 0.0998..0.1001 m apart. Without it the speed would change a lot along the 22 m straights (handle 4.14 m).

### Catmull-Rom to Bezier (drone loop, segment 0)

For points `P7, P0, P1, P2`: `B0 = P0`, `B1 = P0 + (P1 - P7)/6`, `B2 = P1 - (P2 - P0)/6`, `B3 = P1`.
`P7 = (-28, 10.8, -39)`, `P0 = (-49.6, 9, -30)`, `P1 = (-26.4, 10.5, -21)`, `P2 = (0, 9.2, -19)` give `B1 = (-49.3333, 8.95, -27)` and `B2 = (-34.6667, 10.4667, -22.8333)`.
At the joint with segment 1: `B3 - B2 = (8.2667, 0.0333, 1.8333)` and `Q1 - Q0 = (P2 - P0)/6 = (8.2667, 0.0333, 1.8333)`: C1.

### Easing function

`s(u) = 3u^2 - 2u^3`, `u = clamp((t - t0)/D, 0, 1)`; position = A + (B - A) s(u).
`s'(u) = 6u(1-u)`, so `s'(0) = 0`, `s'(1) = 0` and `s'(0.5) = 1.5` (fastest point). The part starts at rest, speeds up, arrives at rest. Example: barrier at 0.6 s of 1.2 s: u = 0.5, s = 0.5, angle 40 deg. A second key press uses `EasedMove::retarget`, which starts from the current value and takes `1.2 s x remaining distance`, so nothing jumps.

### Crane keyframes (bonus 4)

`assets/crane_keyframes.txt` has rows `time trolley hoist grip` (10 rows, 24 s). `Keyframes.cpp` reads it in `init()` through `ctx.assetPath`, and between two rows it interpolates `v = v0 + (v1 - v0) s(u)` with the easing above. Editing the file changes the motion without compiling again (a missing or invalid file falls back to the same table built in). Even runs swap the container wagon -> pad, odd runs mirror the trolley value (1 - s) and swap it back, so the container never jumps at a cycle boundary.

### Particle system (Euler)

For each live particle (`Particles.cpp::ParticleSystem::update`):

```
a = (0, -g + buoyancy, 0) + drag * (wind * influence - v)      g = 9.81
v = v + a * dt
p = p + v * dt
age = age + dt   (dies when age >= life, or y < killBelowY)
```

Fountain: 95/s, 5.4..7.0 m/s, 12 deg cone, life 1.0..2.4 s, drag 0.25 /s, wind influence 0.6, capacity 170. Steam: 24/s, 1.2..2.0 m/s, 18 deg, life 3.5..5.5 s, buoyancy 10.4 m/s^2, drag 0.9 /s, capacity 130. Sprinkler: 48/s, 5.4..6.4 m/s, 3.5 deg cone, life 0.9..1.4 s, capacity 70 each (emitter axis re-aimed every frame). Leaves: 3.5/s, drag 3 /s (terminal speed about g/drag = 3.3 m/s), capacity 24 each. Dead slots are reused, so the total never exceeds 846.

Hand check, fountain drop at t = 0 with `dt = 0.1 s`, wind 2.90 m/s (1.74 m/s after influence), `p0 = (-28, 1.25, 31)`, `v0 = (0.8, 6.2, -0.5)`:
- Step 1: `a = (0.25(1.74-0.8), -9.81+0.25(0-6.2), 0.25(0+0.5)) = (0.235, -11.36, 0.125)`; `v1 = (0.8235, 5.064, -0.4875)`; `p1 = (-27.9176, 1.7564, 30.9513)`.
- Step 2: `a = (0.2291, -11.076, 0.1219)`; `v2 = (0.8464, 3.9564, -0.4753)`; `p2 = (-27.833, 2.152, 30.9037)`.

### Coordinate trees (section 2)

```
Radar:  Plot -> base T(towerX+3.3, 10.27, towerZ+3.3)
          -> pedestal T(0, 0.7, 0)
            -> turntable Ry(theta1), theta1 = 72 t mod 360               joint 1
              -> panel T(0, 1.8, 0) Rx(theta2), theta2 = 25 + 15 sin(2 pi t / 8)   joint 2
Crane:  Plot -> portal frame (fixed legs, end beams, two girders)
          -> trolley T(craneX, 7.75, z(s))     z = wagonZ + (padZ - wagonZ) s(t)   joint 1
            -> spreader T(0, -(hoist(t) + 0.9), 0)                               joint 2
              -> container (carried while grip = 1)
Drone:  Plot -> T(path(s)) Ry(yaw) Rz(pitch) Rx(bank) -> arm Ry(45+90 i) -> rotor T(1.1, 0.07, 0) Ry(+-9 t * 360)
Person: Plot -> T(path(s)) Ry(yaw) T(0,0,side) -> head Ry(scan), hip joints Rz(+-28 sin(phase)), shoulder joints Rz(-+22 sin(phase)); the suitcase hangs in the same frame
```

Example, radar at t = 2 s: theta1 = 144 deg, theta2 = 40 deg. Move the root transform and the whole radar moves with its motions. Barrier and semaphore use `T(p) R T(-p)` with p the hinge point in the part's own frame, commented in the code like Phase 1.

## Bonus items

1. Periodic motion: six lanterns, `x(t) = A(wind) sin(2 pi t / T + phi_i)`, T = 1.74 s, six phases (`Lanterns.cpp`).
2. Constant speed on the path: arc-length table, used by shuttle, drone, the crowd and the birds (`BezierPath.cpp`).
3. Catmull-Rom path: drone, passenger journeys, guard patrol and pigeons through given points, converted to Bezier segments (`BezierPath::fromCatmullRom`); control points of one segment and C1 above.
4. Keyframes from a file: the gantry crane (`assets/crane_keyframes.txt`, `Keyframes.cpp`).

## Phase 2 screenshots

The following screenshots document the final animated scene.

**1. Public gate — visitor eye-level view**

![Public gate](report/p2-gate.jpg)

**2. Radar animation — close-up view**

![Radar close-up view](report/p2-radar-a.jpg)

**3. Radar animation — wide view**

![Radar wide view](report/p2-radar-b.jpg)

**4. Shuttle Bezier path and control polygon**

![Bezier path](report/p2-bezier.jpg)

**5. Bezier evaluation marker**

![Bezier marker](report/p2-marker.jpg)

**6. Particle systems — fountains, steam and sprinklers**

![Particle systems](report/p2-particles.jpg)

**7. Freight yard — crane holding the container**

![Freight yard](report/p2-yard.jpg)

The complete team folder is 6.2 MB, within the 15 MB limit.

## Phase 2 contributions

Elena: `Easing.h`, `Wind.h`, `Particles.*`, `RailMotion.h`, `Barrier.cpp`, `Semaphore.cpp`, `Lanterns.cpp`, `Drone.cpp`, `Steam.cpp`, `Keyframes.*`, `FreightYard.*`, `assets/crane_keyframes.txt`.
Mobina: `BezierPath.*`, `PlazaMotion.h`, `Radar.cpp`, `Shuttle.cpp`, `Fountains.cpp`, `Crowd.cpp`, `Forecourt.cpp`, `Birds.cpp`, `Garden.cpp`, `Animations.*`, the hooks in `MyZone.cpp`.
AI tools: AI tools, including Claude, were used for technical and design guidance, as well as troubleshooting and debugging during the project.
