# Team 19 · Hospital campus

[Phase 3 report and controls](#phase-3--light-the-plot)

Phase 1 — Build the Plot

| Name | Student ID | GitHub login |
|---|---|---|
| Mustafa Sadiqi | 40131436 | itsmustafa119 |
| Mustafa Qasimi | 40231449 | mustafaqasimi |

## Idea and site plan

We designed plot `SV-1` as an 80 × 100 m hospital campus. The gate frames the three-floor main hospital and leads directly into a pedestrian promenade. A coral emergency department and ambulance forecourt sit to the visitor's left. A teal outpatient clinic sits on the opposite side, reached by the same crosswalk. The medical-cross beacon identifies the campus from the street. Small gardens, shelters, benches, ramps, and marked parking bays make the grounds legible at walking scale.

```text
              BACK OF PLOT (−z)
 ┌────────────────────────────────────────────┐
 │             Tree-lined rear edge           │
 │   Garden     A. Main hospital     Garden   │
 │                    │                       │
 │ B. Emergency      walk      C. Outpatient  │
 │    department      │           clinic      │
 │ ─ Ambulance bay ─ Crosswalk ─ Clinic plaza │
 │   Parking          │      D. Beacon / bays │
 │   Garden           │            Garden    │
 └─────────────────  GATE  ──────────────────┘
               STREET / TRAM (+z)
```

![Aerial view locating the three buildings and pedestrian crosswalk](report/aerial.png)

## Table 1 coverage

All functions listed below are in [src/MyZone.cpp](src/MyZone.cpp).

| Requirement | Campus implementation | Where to look |
|---|---|---|
| Designed ground and routes | Full plot surface, central promenade, crosswalk, three approach ramps, parking, garden pockets and perimeter planting. The ground is broken up by walks, beds, building footprints, and rows of trees. | `drawGround`, `drawGardens`, `entrance` |
| Three main structures, eight pieces each, one at least two floors or over 8 m | Main hospital with three floors and an 11.1 m shell, plus the emergency department and outpatient clinic. For each annex, the shell supplies six shapes, the entry supplies more than eight, and the four windows supply 16 more. | `mainHospital`, `annex`, `shell`, `entrance` |
| Street-visible object at least 4 m tall, five pieces | 5.08 m medical beacon with eight pieces: plinth, pedestal, column, sign panel, two cross arms, cap, and chamfered badge. | `beacon`, `medicalCross`, `badge` |
| Translation, rotation, nonuniform scaling and non-Y rotation | `box` translates and sizes every box from unit geometry. Example three-axis scales include the main hospital shell (38.4, 11.1, 25), its façade band (36.9, 0.38, 0.48), and the lamp head (0.49, 0.18, 0.25). The emergency canopy turns about X, and the ambulance wheels turn about Z. | `box`, `annex`, `ambulance` |
| Two off-centre rotations | The clinic door turns −32° about its left hinge at (−0.62, 0, 0). The raised parking barrier turns 57° about its pin at (−1.30, 1.4, 0). Both explicitly use `T(p) R T(−p)`, with fixed angles. | `fixedDoorLeaf`, `raisedBarrier` |
| Three own geometries, five or more instances each | 40 four-piece window modules (including rotated hospital side windows), 20 multi-piece planter modules, and 10 five-piece lamp modules. The planter and lamp instances vary in yaw and scale. | `windowModule`, `planterModule`, `lampModule`, `drawGardens`, `drawForecourt` |
| Two closed handmade shapes, one with ten or more faces | The chamfered prism has eight side faces and two caps (20 rendered primitives: eight quads and 12 cap triangles). The entry ramp is a five-face closed wedge. Both use explicit vertices, outward winding, and face normals. | `chamferedPrism`, `rampMesh` |
| Hierarchy of at least three levels and 12 leaf components | The main hospital's three floor frames contain 24 façade window modules, each with four leaf shapes. Moving its building frame moves the floors and their windows together. | `drawBuildings`, `hospitalFloor`, `windowModule` |

## Math in code

### Calculating a vertex by hand

The beacon is placed at plot-local `(9.2, 0, 32.5)`, and the badge uses the following transform in `badge()`. Coordinates are metres and column vectors multiply on the right:

```text
M = T(9.2, 0, 32.5) · T(0.88, 4.30, 0.46) · Ry(90°) · S(0.46, 0.90, 1.30)

v      = (0.50, 0.50, 0.30, 1)       top corner of the prism
S v    = (0.23, 0.45, 0.39, 1)       size the badge
Ry S v = (0.39, 0.45, −0.23, 1)      turn it in the XZ plane
T Ry S = (1.27, 4.75, 0.23, 1)       offset it in the beacon frame
M v    = (10.47, 4.75, 32.73, 1)     place it in the plot frame
```

The report build draws a small magenta sphere at the independently calculated position. The sphere sits on the badge's top corner in the original transform order.

![Original order with the magenta sphere on the badge corner](report/transform-before.png)

### Swapping rotation and translation

Swapping the badge translation and rotation gives `T(beacon) · Ry(90°) · T(offset) · S`. The rotation now also acts on the offset. The same vertex moves to plot-local `(10.05, 4.75, 31.39)` while the magenta reference stays at `(10.47, 4.75, 32.73)`. The camera and all other geometry are held fixed across the two captures. `kReportMode` selects the before (1) and after (2) views. The submitted default (0) uses the original transform and hides the marker.

![Swapped order with the magenta sphere still at the original position](report/transform-after.png)

### Main hospital model hierarchy

```text
Plot-local frame
└─ Main hospital: T(structure.x, 0, structure.z)
   ├─ Ground floor: T(0, 1.97, front + 0.14)  [6 window bays]
   ├─ Middle floor: T(0, 5.70, front + 0.14)  [9 window bays]
   └─ Upper floor:  T(0, 9.34, front + 0.14)  [9 window bays]
      └─ Window bay: T(bay × 3.75, 0, 0)
         ├─ Frame:      T(0, 0, 0)           · S(2.65, 1.90, 0.14)
         ├─ Left pane:  T(−0.64, 0, 0.085)  · S(1.15, 1.64, 0.06)
         ├─ Right pane: T( 0.64, 0, 0.085)  · S(1.15, 1.64, 0.06)
         └─ Sill:       T(0, −1.0, 0.12)    · S(2.85, 0.11, 0.37)
```

## Walkthrough views

![Visitor-eye view from the street gate](report/gate.png)

![Close-up of the medical-cross beacon](report/beacon.png)

The aerial view is under **Idea and site plan**. The gate, aerial, and beacon images were captured in CityLab with F12. The transform comparison images use CityLab's scripted screenshot option.

To reproduce the comparison, select report mode 1 or 2 and run the following command. Change the filename for the second capture, then restore mode 0.

```powershell
rtk python tools\citylab.py run team19 --camera "-93.5,5.8,101,146,-13" --time 14 --time-scale 0 --frames 3 --screenshot teams/team19/report/transform-before.png
```

## Verification

From the repository root:

```powershell
rtk python tools\citylab.py run team19
rtk python tools\citylab.py check team19
```

The checker verified the entrance, plot boundaries, static geometry, and balanced OpenGL calls. The scene uses four collision boxes and no texture files or zone-owned lights. The modeled campus covers exterior routes and building façades.

## Contributions and sources

- Mustafa Sadiqi confirmed the team assignment, supplied the course brief and team registration details, and directed the Phase 1 hospital implementation and report.
- Mustafa Qasimi reviewed the hospital site layout.
- OpenAI Codex assisted with the Phase 1 design, C++ implementation, report, and CityLab verification. Both members should review the code and be prepared to explain the transforms during the course demonstration.
- CityLab supplied its SDK, shared city scenery, and the plot gate. The team's geometry is procedural and uses no external models, images, or textures.

## Phase 2 — Animate the Plot

The ambulance turns through a dedicated lane in front of Emergency. Its wheels roll with distance and the ER doors open as it approaches. A medical helicopter passes over the roofs. At the gate, a camera scans the entrance, signs swing on the lamp posts and a fountain runs beside the beacon. The central pedestrian route stays clear.

![F12 at 1.65 m inside the street gate, looking towards the main hospital](report/p2-gate.png)

### Run and controls

From the repository root, run `python tools/citylab.py run team19`. Stay on or near SV-1 for letter keys. On Windows, `py` or `python` works with a configured Python installation.

| Key | Action |
|---|---|
| B | Raise or lower the striped barrier at the left parking bays. Press again during travel to reverse. |
| P | Show or hide the ambulance curve, control polygons and the pink midpoint. |
| F8 | Restore initial poses, close the barrier, hide guides, clear pending keys and restart the seeded spray. |
| F10 / F12 | Toggle CityLab's display / save a screenshot. |

For a close view of the road, run `python tools/citylab.py run team19 --camera "-59,23,103,180,-62.45"` and press **P**. The report images for this phase are CityLab F12 captures with the display hidden.

### Table 1 coverage

[M](src/Motion.h) denotes the motion calculations. [Z](src/MyZone.cpp) denotes zone integration and rendering. Coordinates are plot-local metres, time is in seconds and angles are in degrees unless specified.

| Minimum | Result on SV-1 | Implementation |
|---|---|---|
| 6 distinct elements across 3 areas, one visible at the gate | Entrance camera, signs and fountain, emergency drive and parking arm, main doors and airborne medevac. Repeated signs count once. | Z · `drawForecourt`, `drawGardens`, `drawBuildings`, `medevac` |
| 3 nested levels, 2 simultaneous joints, each ≥30° or ≥1 m | Mast → pan yoke → tilt head → lens. Pan spans 116°, tilt spans 38°. | M · `Motion::advance`, Z · `securityCamera` |
| 2 eased motions ≥1 s, one by key, one timed, one ≥45° off centre | B drives a 78° arm in 2 s. The main doors ease open and shut in 2 s each. | M · `Barrier`, `DoorTrack`, Z · `raisedBarrier`, `entrance` |
| ≥3 cubic pieces, ≥30 m, C¹, forward orientation and key display | 6 pieces, 60.497 m closed road. Analytic tangent, P overlay. | M · `Cubic`, `Loop::atDistance`, `kRoad`, Z · `place`, `roadGuides` |
| ≥100 live particles, Euler, gravity plus another force, variation and aging | 200 recycled drops with gravity and drag. Random azimuth, speed and lifetime. Size and colour evolve. | M · `Fountain`, Z · `gardenFountain` |
| Phase 1, code structure, reset and city limits | Three buildings, ramps, beacon and gate retained. The [Phase 1 review](https://github.com/MajidNami/Computer-Graphics-Fall-2026/pull/35#issuecomment-7646497312) requested no fixes. | Z · `HospitalZone::init`, `update`, `draw`, `onKey`, `reset` |

### Moving elements

| Element and function | Motion and parameters | Trigger | Animation principle |
|---|---|---|---|
| Ambulance on the emergency drive | Follows 6 cubic pieces at 5 m/s, one lap in about 12.10 s | Continuous | Arcs, tangent alignment |
| Wheel hubs | Roll about local X through distance / 0.43 radians | Travelled distance | Secondary action synchronized with the van |
| ER entrance | Each panel moves 1.42 m, starts within 10 m of the bay, fully open within 3 m | Ambulance proximity | Anticipation before arrival |
| Main entrance | Two panels slide apart and return in an 8 s cycle | Timed file track | Slow in and slow out |
| Parking barrier | Turns 0–78° about its mounting pin in 2 s | B | Slow in and slow out along an arc |
| Security camera | Pan ±58° over 9 s, tilt 3–41° over 5 s | Continuous | Overlapping action, arcs |
| Medical signs | Four pendulums, ±12°, period 3.2 s | Continuous | Staggered timing |
| Medical helicopter | 6 waypoints, 9 m/s, 15–23 m centre height | Continuous | Arcs, tangent alignment |
| Rotor assemblies | Main 310 rpm, tail 1550 rpm about a perpendicular axle | Continuous | Linked timing, 5 to 1 ratio |
| Garden fountain | Ballistic spray from a fixed nozzle | Continuous | Arcs and size change |

The derivative of the road controls the van's heading while the integrated distance controls its wheel angle. The same van position drives the ER doors using `ease((10 − distance)/7)` with distance measured from (−25.2, 0, 19.5). These dependencies keep the two actions synchronized even when frame times vary. The lane goes around the new planting island. The former left seating area is farther back from the bend and the parking arm is clear of the lane.

### Camera coordinate tree

The axes below are local to the parent. Products act on column vectors from right to left. The mast carries the rotating yoke. The yoke carries the pitch axle, so the lens follows both joints.

```text
Plot
└─ Mast         T(−6.3, 0, 38)
   └─ Pan yoke  T(0, 4.03, 0) Ry(α)
      └─ Head   T(0, 1.02, 0) Rx(β)
         └─ Lens T(0, 0, 0.67) Rx(90°)

α(t) = 58° sin(2πt/9)
β(t) = 22° + 19° sin(2πt/5)
```

The two frames below use the same viewpoint. The direction of the yoke changes as the head lifts.

| First pose | Later pose |
|---|---|
| ![Camera tilted down towards the entrance](report/p2-camera-a.png) | ![Camera turned with its lens raised](report/p2-camera-b.png) |

### Easing and interruption

For an interval of duration D starting at t₀, take u = clamp((t − t₀)/D, 0, 1). The value is a + (b − a)s(u), where s(u) = 3u² − 2u³. Its derivative s′(u) = 6u − 6u² gives s′(0) = 0 and s′(1) = 6 − 6 = 0. Multiplying by (b − a)/D gives zero physical velocity at both ends.

The arm uses T(p) Rz(θ) T(−p) with p = (−1.30, 1.40, 0) in the parking frame. Reversing halfway stores 39° as the new start. After one more second the angle is 19.5° and after two it reaches 0°. The position stays continuous.

| B and P active | After F8 |
|---|---|
| ![Raised arm and visible curve](report/p2-barrier.png) | ![Lowered arm and hidden curve](report/p2-reset.png) |

### Math in code — emergency route

Each row lists the four (x, z) controls of a cubic at y = 0. The cyan overlay sits 0.19 m above the road datum for visibility. For each join the end point D equals the next start A′. The last column gives **both** D − C and B′ − A′. Multiplying either vector by three gives the same derivative, including the last-to-first join.

| Piece | A | B | C | D | Matched handle at exit |
|---|---|---|---|---|---|
| 0 | (−27.5, 19.5) | (−24.5, 19.5) | (−17.5, 19.5) | (−14.5, 19.5) | (3, 0) |
| 1 | (−14.5, 19.5) | (−11.5, 19.5) | (−9, 22) | (−9, 25) | (0, 3) |
| 2 | (−9, 25) | (−9, 28) | (−11.5, 30.5) | (−14.5, 30.5) | (−3, 0) |
| 3 | (−14.5, 30.5) | (−17.5, 30.5) | (−24.5, 30.5) | (−27.5, 30.5) | (−3, 0) |
| 4 | (−27.5, 30.5) | (−30.5, 30.5) | (−33, 28) | (−33, 25) | (0, −3) |
| 5 | (−33, 25) | (−33, 22) | (−30.5, 19.5) | (−27.5, 19.5) | (3, 0) |

With v = 1 − u, the implementation evaluates v³A + 3v²uB + 3vu²C + u³D. The derivative is 3[v²(B − A) + 2vu(C − B) + u²(D − C)]. The van faces local +Z, so yaw = atan2(tangent.x, tangent.z).

**Independent de Casteljau calculation for piece 1 at u = 0.5.** Each step averages neighbouring points.

```text
First  (−13, 19.5)     (−10.25, 20.75)     (−9, 23.5)
Second (−11.625, 20.125)     (−9.625, 22.125)
Final  (−10.625, 21.125)
```

The pink sphere is placed at the hand-computed point. It falls on the first bend of the cyan curve. White marks the joins and gold shows the handles and their polygon.

![Ambulance route and midpoint near the top right of the lane](report/p2-drive.png)

### Fountain integration

`Fountain::emit` places each drop at (0, 1.04, 0) relative to (8.7, 0, 39). Its velocity is (r cos φ, h, r sin φ). Draw φ uniformly from 0 to 2π radians, r from 0.55 to 1.52 m/s, h from 5 to 7.8 m/s and lifetime from 1.15 to 1.70 s. Each of the 200 slots is reused on expiration or contact with the basin at y = 0.5. Seed 19 and two seconds of warm-up reproduce the full spray after F8.

The update accumulates `frame.dt` and consumes it in 1/120 s Euler steps, retaining the fractional remainder. Drag opposes the old velocity. With relative age f = age / lifetime, radius shrinks from 0.073 to 0.036 m and colour shifts from blue towards white.

```text
aₙ = (0, −9.8, 0) − 0.25 vₙ
pₙ₊₁ = pₙ + Δt vₙ
vₙ₊₁ = vₙ + Δt aₙ
```

For the requested hand calculation use Δt = 0.1 s, r = 1, φ = 0 and h = 6. The example uses coordinates relative to the fountain base.

| Step | Position (m) | Velocity (m/s) | Acceleration for next step (m/s²) |
|---|---|---|---|
| 0 | (0, 1.04, 0) | (1, 6, 0) | (−0.25, −11.3, 0) |
| 1 | (0.1, 1.64, 0) | (0.975, 4.87, 0) | (−0.24375, −11.0175, 0) |
| 2 | (0.1975, 2.127, 0) | (0.950625, 3.76825, 0) | — |

![Fountain near the hospital beacon with blue and white drops](report/p2-water.png)

### Bonus implementations

**1. Periodic motion.** M · `wave` and `Motion::advance`, Z · `signedLamp`. The lamp frame places the hanger at (0.77, 3.43, 0) and cancels the lamp yaw so the medical crosses face the street. Each rotates about X by θᵢ(t) = 0° + 12° sin(2πt/3.2 + iπ/2). The four phases 0, π/2, π and 3π/2 give a quarter-cycle delay between neighbours.

**2. Constant speed.** M · `Loop` and `Loop::atDistance`. With equal time per piece, a 12.099 s lap would spend 2.017 s on each piece. A 13 m straight would average 6.45 m/s and an 8.624 m bend 4.28 m/s. Even on a straight the derivative magnitude varies from 9 at the ends to 15 at the middle. Instead, accumulate 128 chord lengths per piece once. Search the resulting distance table for (5t mod 60.497), interpolate the parameter within its sample interval, then evaluate the exact curve and tangent. A 120 s test sampled at 60 Hz measured 4.9905–5.0057 m/s from consecutive positions. The small error comes from discrete length samples and measuring chords.

**3. Catmull–Rom flight.** M · `flightRoute`, `kFlight`, Z · `medevac`. The helicopter follows a closed 173.83 m route. For cyclic points Kᵢ use hᵢ = (Kᵢ₊₁ − Kᵢ₋₁)/6. Cubic i has controls Kᵢ, Kᵢ + hᵢ, Kᵢ₊₁ − hᵢ₊₁, Kᵢ₊₁. Thus both derivatives at Kᵢ equal 3hᵢ, including the wraparound joint.

| i | Kᵢ (x, y, z) | Common handle hᵢ |
|---|---|---|
| 0 | (−24, 18, 8) | (−4, 1, −7) |
| 1 | (−24, 21, −22) | (4, 5/6, −7) |
| 2 | (0, 23, −34) | (8, 0, 0) |
| 3 | (24, 21, −22) | (4, −5/6, 7) |
| 4 | (24, 18, 8) | (−4, −1, 7) |
| 5 | (0, 15, 20) | (−8, 0, 0) |

For piece 0, the four controls are (−24, 18, 8), (−28, 19, 1), (−28, 121/6, −15), (−24, 21, −22). Yaw and pitch follow the tangent. The fuselage carries a vertical mast and a tail boom. The main rotor turns about local Y and the tail rotor turns about the boom's transverse axle.

![Medevac over the emergency department](report/p2-flight.png)

**4. External keyframes.** Z · `HospitalZone::init` resolves [assets/entry.txt](assets/entry.txt) with `ctx.assetPath`. M · `DoorTrack::load` and `offset` read six (seconds, metres per leaf) pairs, wrap at the last time and ease between adjacent values. The doors wait until 1 s, open through 3 s, hold until 5 s, then close by 7 s. The cycle restarts at 8 s. For a shorter opening, change both 1.42 entries to 1.10 and relaunch with `python tools/citylab.py run team19 --no-build`. Keep the first and last offsets equal.

### Verification and credits

The hook `onKey` queues requests. Only `update` advances the simulation, using elapsed seconds for the paths and periodic motion and delta time for the barrier and spray. The const draw pass reads the resulting poses. The checker detected motion, an open gate and balanced OpenGL calls. A local run used 79,668 vertices with guides hidden and averaged 0.58 ms per draw. The team folder is approximately 5.5 MB. Recheck from the repository root with `python tools/citylab.py check team19` and `python tools/citylab.py lint team19`.

### Team contributions and responsibilities

We worked together using Codex to extend the Phase 1 hospital. The sections below divide responsibility for reviewing and demonstrating the jointly developed features. Both members are responsible for understanding the complete plot.

#### Mustafa Sadiqi

I supplied the phase brief and specified the scope, including all four bonuses and keeping the work inside our team folder. My review and demonstration cover the emergency drive, ambulance orientation and wheels, ER doors, gate camera, helicopter and rotors. I am responsible for explaining the Bézier joins, midpoint calculation, constant-speed lookup, Catmull–Rom conversion, joint transformations and integration with the Phase 1 site.

#### Mustafa Qasimi

My review and demonstration cover the parking barrier, main hospital doors, hanging signs and fountain. I am responsible for explaining the easing derivative, mid-motion reversal, external keyframes, periodic phase offsets, particle recycling and Euler calculations. My verification topics include the F8 reset, the screenshot comparisons and the CityLab performance limits.

### Tools and sources

- We used OpenAI Codex to propose the animation design, generate the C++ implementation and keyframe data, run CityLab and numerical tests, capture the F12 views, and draft the calculations and report.
- The course's CityLab SDK provides the shared environment, primitive shapes, OpenGL context and screenshot function. The Phase 2 brief supplied the mathematical requirements. The models, keyframes and motion calculations are local to this team. No additional third-party models, textures or animation libraries were used.

## Phase 3 — Light the Plot

We used the night view from the street to decide where the light should go. The cool cross by the fountain marks the gate. Short ceramic light strips trace the main walk to the warm canopy. The emergency bay stays cool white, with a moving pool of light ahead of the ambulance. Daylight turns off our four lamps and fades the signs and window illumination.

![Visitor's view at 21:00 from the gate at eye height 1.65 m](report/p3-gate.jpg)

### Walkthrough

From the repository root, run `python tools/citylab.py run team19 --time 20:30`. Stand on or near SV-1 to use the letter keys. Restart at noon with `python tools/citylab.py run team19 --time 12 --time-scale 0` for the shadow calculation. The clock speed setting holds the sun still while the animation continues.

| Key | What to look for |
|---|---|
| N | Pink outward normals on the handmade meshes, fountain and roof |
| F | Compare face and smooth vertex normals on the two curved surfaces |
| M | Switch between mipmapped and linear-only texture sampling |
| I | Suppress or restore only the ambient components of our own lights |
| L | Cycle the ambulance beam through default, direction, cutoff and exponent examples |
| K | Show the hand-calculated canopy midpoint and, at noon, the shadow corner |
| B / P | Reverse the parking barrier / show the ambulance route, as in Phase 2 |
| F6 / F7 | Pause the city clock / advance it by one hour |
| F8 | Restore the animations, normal lighting and default display options |
| F10 / F12 | Hide the city overlay / save the current view |

### Table 1 coverage

The code references below use [MyZone.cpp](src/MyZone.cpp) for the scene, [Surfaces.h](src/Surfaces.h) for the meshes, [Lighting.h](src/Lighting.h) for lights and images, and [Shadows.h](src/Shadows.h) for projection.

| Brief | Result on the hospital plot | File and entry point |
|---|---|---|
| Outward unit normals and display | Separate hard edges, face normals from physical vertex positions and 0.32 m lines on the curved meshes | MyZone.cpp · `face`, `chamferedPrism`, `rampMesh` and Surfaces.h · `NormalLines` |
| Turned surface and bicubic patch | 10 profile points × 40 sectors. Two 12 × 12 bicubic grids with analytic normals | Surfaces.h · `basinMesh`, `roofPoint`, `roofMesh` |
| Light count and motion | 0 by day, 4 at night, including a moving spot and three attenuated point lights | Lighting.h · `nightLights`, `enableLight` |
| Ambient component | Each lamp has explicit ambient, diffuse and specular RGB values. The default ambient is 18% of diffuse | Lighting.h · `enableLight` |
| Night entrance | Gate to lobby and both annexes, landmark cross, lit wards, entrance signs, lamp heads, fountain and headlamp pool | MyZone.cpp · `render`, `drawGround`, `lightBox`, `windowModule`, `sign` |
| Four materials | Matte concrete, satin enamel, polished steel, emissive signs. The first three meet at the two lobby posts | Lighting.h · `material` and MyZone.cpp · `lobbyPosts` |
| Shadows | Three buildings, beacon and moving ambulance under the sun. Lobby posts and canopy supports under the point light | Shadows.h · `ground`, `cast`, `hull`, `clip` |
| Four distinct textured surfaces | Six generated images with UVs, including the tiled basin, ribbed canopy and 65 m walk | Lighting.h · `Textures::pixel`, `Textures::init` and MyZone.cpp · `tiled`, `canopy`, `gardenFountain` |
| Earlier work | All three buildings have exterior collision boxes. Six colliders total, open gate, timed doors, particles, camera, signs, vehicle and flight loops | MyZone.cpp · `HospitalZone::init`, `update`, `reset` and [Motion.h](src/Motion.h) |

### Light settings

Positions use local metres. At full night the table gives the diffuse RGB **D**. For every row, ambient **A** = 0.18D and specular **S** = 0.85D. We scale all three by 1 − `frame.daylight` and leave the lights disabled at full daylight. The half-distance is measured on the beam axis for the spotlight and applies to its distance term alone.

| Slot and purpose | Type and position | D | A | S | Constant, linear, quadratic | Half-distance |
|---|---|---|---|---|---|---|
| 1 · lobby | Stationary point (0, 4, −10) | (1.60, 1.21, 0.79) | (.288, .218, .142) | (1.360, 1.029, .672) | 1, .05, .01 | 7.81 m |
| 2 · ER | Stationary point (−25.2, 3, 16.9) | (1.28, 1.58, 1.85) | (.230, .284, .333) | (1.088, 1.343, 1.573) | 1, .045, .015 | 6.80 m |
| 3 · fountain | Stationary point (8.7, 2.4, 39) | (.40, 1.39, 1.78) | (.072, .250, .320) | (.340, 1.182, 1.513) | 1, .055, .023 | 5.51 m |
| 4 · headlights | Spot (0, 1.32, 2.99) in the ambulance frame | (3.60, 3.55, 2.68) | (.648, .639, .482) | (3.060, 3.018, 2.278) | 1, .05, .023 | 5.60 m |

For distance d, attenuation is 1/(1 + ld + qd²). Setting it equal to 0.5 gives qd² + ld − 1 = 0, so d = (√(l² + 4q) − l)/(2q). For the lobby this gives (√0.0425 − 0.05)/0.02 = 7.808 m. The headlight receives the same translation and yaw as the ambulance before any road is drawn. The 40 × 22 road grid lets OpenGL sample the beam at closely spaced vertices.

### Material choices

With colour material enabled, `glColor` sets both ambient and diffuse reflectance. The table gives representative RGB values before the texture and lighting calculation. A scalar specular value means equal R, G and B. `kMatte`, `kSatin`, `kChrome` and the named colours keep the settings repeatable.

| Finish and example | Ambient and diffuse | Specular | Shininess | Emission at night |
|---|---|---:|---:|---|
| Matte · post plinth | (.76, .75, .67) | 0 | 0 | 0 |
| Matte · road | (.30, .34, .36) | 0 | 0 | 0 |
| Satin · teal post shaft | (.08, .47, .48) | .38 | 12 | 0 |
| Polished · steel cap | (.52, .59, .62) | .94 | 84 | 0 |
| Emissive · canopy trim | (.99, .98, .91) | .38 | 12 | .87 × (.36, .85, 1) |
| Emissive · ward panels | (.14, .34, .43) | .38 | 12 | .14 or .78 × warm (1, .70, .34) or cool (.36, .85, 1) |

The ivory body panels (.92, .92, .84) have more than twice the diffuse reflectance of asphalt (.30, .34, .36) in every channel. At the lobby, compare the flat stone base with the wider, softer highlight on the painted shaft and the narrow highlight on the polished cap.

![Three finishes on the same entry post under the lobby light](report/p3-materials.jpg)

### Texture choices

We generated the following original 256 × 256 RGBA images in C++ from seeded noise, periodic functions and grid coordinates. All six are team assets with no third-party image licence. `HospitalZone::init` calls `Textures::init` once. Each image has two uploads for the M comparison, for a total of 12 texture objects. The default uses repeating UVs, trilinear minification with mipmaps and linear magnification. This keeps fine joints and grain from shimmering at a distance. The comparison copy uses linear filtering without mipmaps.

![One tile each, left to right in table order](report/p3-textures.png)

| Image | Surface | Size of one copy | Mapping decision |
|---|---|---|---|
| Lawn | Ground | 3 × 3 m | Repeating grass grain and alternating bands |
| Road | Parking and ER loop | 3 × 3 m | Fine aggregate at the same scale on both surfaces |
| Paving | Promenade and plazas | 3.2 × 3.2 m | 0.8 × 0.4 m staggered blocks, anchored in plot coordinates |
| Wall | Hospital and annexes | 2 × 2 m | One facade panel per 2 m width and two courses per copy |
| Mosaic | Fountain rim | 20 wraps around the circumference, 0.9 m along the profile per vertical copy | U = 20j/40. V uses accumulated profile distance. At r = 2.87 m each repeat spans about 0.90 m |
| Roof | Both canopy patches | 2 × 2 m in the horizontal projection | U = 3(patch + v), V = 2.5u. The ribs line up along the join |

### Math in code — ramp and point light

Use the high left corner of the main ramp at P = (−1.70, .328, −13.70). The sloped face in `rampMesh` starts with edges (0, −.30, 3.50) and (3.40, −.30, 3.50). Their cross product is (0, 11.90, 1.02). Dividing by its length gives the outward unit normal N = (0, .99635, .08540). We compute the normal after applying the physical dimensions so the ramp's slope is represented correctly.

For the warm lobby point light at full night, the displacement is (1.70, 3.672, 3.70), d = 5.4830 m and L = (.31005, .66970, .67481). Thus max(N·L, 0) = .72489 and attenuation f = 1/(1 + .05d + .01d²) = .63501. With the matte ramp colour K = (.48, .47, .43) and component-wise products we get

```text
Ambient     f × K × .18D          = (.0878, .0650, .0388)
Diffuse     f × K × D × .72489    = (.3535, .2618, .1564)
This lamp's total                  = (.4413, .3268, .1952)
```

This isolates a single light. The city adds sky, moon and global ambient terms and the other lamps contribute separately.

### Curved surfaces and the continuous join

In `Surfaces.h`, `basinMesh` revolves a stone profile around the vertical axis through (8.7, 0, 39). From the outside foot over the rim to the inner wall, the (radius, height) pairs in metres are

```text
(2.86, .04)  (3.04, .12)  (3.10, .22)  (3.06, .35)  (2.96, .47)
(2.94, .57)  (2.87, .64)  (2.72, .64)  (2.63, .56)  (2.59, .42)
```

At θ = 2πj/40 we use (r cos θ, y, r sin θ) relative to the centre. We normalize the difference between adjacent profile neighbours, using a one-sided difference at each end. For this unit tangent (dr, dy), the outward normal is (dy cos θ, −dr, dy sin θ). It turns inward on the inner wall. The 40 sectors are 9° each. Column 40 reuses column 0's angle and normal exactly, with U increasing to 20. This gives 400 distinct positions, 410 grid vertices including the seam and 9 × 40 × 2 = 720 triangles.

The canopy uses two bicubic Bézier patches in `roofPoint` and `roofMesh`. The table gives all 16 control points of **each** patch. Read each point as (column x, cell y, row z) in metres from the wall origin (0, 0, −13.7). The left patch uses x = −6 through 0 and the right patch uses x = 0 through 6.

| z / x | −6 | −4 | −2 | 0 shared | 2 | 4 | 6 |
|---|---:|---:|---:|---:|---:|---:|---:|
| 0 | 3 | 3 | 4.4 | 4.4 | 4.4 | 3 | 3 |
| 5/3 | 3.3 | 3.3 | 4.7 | 4.7 | 4.7 | 3.3 | 3.3 |
| 10/3 | 2.75 | 2.75 | 4.15 | 4.15 | 4.15 | 2.75 | 2.75 |
| 5 | 3 | 3 | 4.4 | 4.4 | 4.4 | 3 | 3 |

Parameter u runs from wall to street and v runs left to right. We evaluate S(u,v) = Σᵢ Σⱼ Bᵢ(u) Bⱼ(v) Pᵢⱼ with cubic Bernstein weights ((1−t)³, 3t(1−t)², 3t²(1−t), t³). Differentiating one basis at a time gives the tangents. The smooth normal is normalize(∂S/∂u × ∂S/∂v). Each patch has 12 × 12 cells, 169 sampled vertices and 288 triangles.

**Bonus 1 · C¹ continuity.** Label the two control grids A and B. For each row i, Aᵢ₃ = Bᵢ₀ and Aᵢ₃ − Aᵢ₂ = Bᵢ₁ − Bᵢ₀. In the three centre columns the row heights are respectively 4.4, 4.7, 4.15 and 4.4. For example, on row 1, (0, 4.7, 5/3) − (−2, 4.7, 5/3) = (2, 4.7, 5/3) − (0, 4.7, 5/3) = (2, 0, 0). All four rows give the same difference. Both cross-edge derivatives are therefore 3(2, 0, 0) = (6, 0, 0) everywhere along the join. The shared boundary curve supplies the same along-edge derivative on both sides.

**Midpoint check.** For the left patch at u = v = 0.5 both sets of weights are (1, 3, 3, 1)/8. Hence x = (−6 − 12 − 6 + 0)/8 = −3, z = (0 + 5 + 10 + 5)/8 = 2.5. The base height is (3 + 9 + 13.2 + 4.4)/8 = 3.7. The row adjustment is (0 + .9 − .75 + 0)/8 = .01875. Adding the wall origin gives **(−3, 3.71875, −11.2)**. K places a pink sphere using this independently calculated position.

![Midpoint marker on the left canopy patch](report/p3-roof.jpg)
![N shows smooth vertex normals across the join](report/p3-normals.jpg)

### Projected shadows

In `Shadows.h`, `ground` supplies the light and caster transforms to `cast`. For a point P above ground and a local direction s toward the sun, the ray P − ts reaches y = 0 at t = P.y/s.y. The projected point is **Q = P − (P.y/s.y)s**. For a finite lamp at L, replace s by L − P to obtain **Q = P − P.y(L − P)/(L.y − P.y)**. A nearby lamp spreads the shadow outward from the source. The lamp must be higher than the caster.

For the three buildings, gate beacon and moving ambulance we project the eight corners of a box. The ambulance uses its current position and yaw. We take the convex hull, clip it to |x| ≤ 39.97 and |z| ≤ 49.97, and blend one triangle fan per caster. Drawing at y = .055 m lifts the shadow above the paths. The solar shadow fades near the horizon and disappears at sunset. At night the lobby lamp casts the post and support shadows. This approximates silhouettes on level ground. It omits self-shadowing, shadows on walls and small details such as mirrors. Separate overlapping casters can darken the same ground twice.

**Noon check.** SV-1 is rotated 180° in the city. At noon the plot-local `frame.sunDirection` is approximately (0, sin 65°, −cos 65°) = (0, .90631, −.42262). The main building's top front corner is P = (19.2, 11.1, −13.7). Its shadow keeps x = 19.2 and moves to z = −13.7 + 11.1 × .42262/.90631 ≈ −8.524. K marks **(19.2, .055, −8.524)** at noon, including the small drawing offset.

| Noon corner marker | Shadow from the lobby point light at 21:00 |
|---|---|
| ![Calculated corner on the solar shadow](report/p3-corner.jpg) | ![Shadow extends away from the warm lamp](report/p3-shadow.jpg) |

### Five comparisons from matched cameras

Each row holds the camera fixed. Open the full-size images to inspect fine lines in the paving and shading on the rim.

| Test | First view | Second view | Observation |
|---|---|---|---|
| F · basin | ![Smooth](report/p3-pool.jpg) Smooth | ![Flat](report/p3-flat.jpg) Face normals | The highlight follows the rolled lip smoothly with vertex normals. Individual bands stand out with face normals. |
| M · walk | ![Trilinear](report/p3-mip.jpg) Mipmaps | ![Linear only](report/p3-raw.jpg) No mipmaps | The distant paving joints become more even with mipmaps. Linear-only sampling leaves broken fine lines at this low angle. |
| I · lobby | ![Ambient on](report/p3-lobby.jpg) Ambient on | ![Ambient off](report/p3-ambient.jpg) Ambient off | Shaded faces around the entry lose some warm fill. City lighting remains active in both views. |
| Sun · six hours | ![Morning](report/p3-early.jpg) 09:00 | ![Afternoon](report/p3-late.jpg) 15:00 | Building shadows switch sides as the sun moves. |
| Whole plot | ![Day](report/p3-day.jpg) 13:00 | ![Night](report/p3-night.jpg) 21:00 | The path strips, signs, fountain and warm entrance take over as daylight fades. |

### Bonus 2 · Transparent glass

In `MyZone.cpp`, `Scene::render` draws opaque walls, lit window interiors, frames and paving before `glassPass`. We keep depth testing on, disable depth writes for the glass and draw the farther entrance windbreak before the nearer one. With `GL_BLEND` and `glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA)`, the colour becomes α × pane + (1 − α) × background. The tint fades from α = .47 at the foot to .24 at the top. Drawing the background later would overwrite the tint, or a pane writing depth could hide objects behind it. The scoped state restores depth writes and blending after the pass.

![The path and entrance are visible through both windbreaks](report/p3-glass.jpg)

### Bonus 3 · Moving spotlight

`Lighting.h` attaches `GL_LIGHT4` to the ambulance in `nightLights`. In the vehicle's coordinates +z points forward. The lamp follows the turn into the emergency bay.

![Moving headlamp illuminates the road by the emergency entrance](report/p3-moving.jpg)

The four views below use the same camera and start pose. Each example changes one parameter from the default. Press L four times to return to the original beam.

| Setting | Beam at the start of the drive | Effect |
|---|---|---|
| Default | ![Reference beam](report/p3-beam.jpg) | Direction (0, −.31, 1), cutoff 34°, exponent 6. The spot points forward and down. |
| L · `GL_SPOT_DIRECTION` | ![Beam turned sideways](report/p3-turn.jpg) | (.64, −.31, 1) swings the pool sideways toward the ambulance's local +x. |
| L twice · `GL_SPOT_CUTOFF` | ![Narrower cone](report/p3-cutoff.jpg) | Reducing the half-angle to 15° removes light outside a narrower cone. |
| L three times · `GL_SPOT_EXPONENT` | ![Concentrated beam](report/p3-exponent.jpg) | At 55 the cosine power falls off faster away from the axis, concentrating brightness near the centre within the same 34° cone. |

### Verification, contributions and sources

Run `python tools/citylab.py lint team19` and `python tools/citylab.py check team19` from the repository root. The geometry checks covered normal lengths, triangle orientation, both sides of the fountain seam, the canopy midpoint and 101 positions along the canopy join. The 22 views in this section are CityLab F12 captures saved as 1280 × 720 JPEGs.

**Joint contribution.** We (Mustafa Sadiqi and Mustafa Qasimi) used Codex together to extend our Phase 2 hospital. Our shared work covers the curved meshes, lighting, materials, texture mapping, shadows, bonus demonstrations, checks and report. We used the same assistant for these tasks and have recorded them jointly.

**Proposed demo split.** Both members should be ready to explain the entire plot.

- **Mustafa Sadiqi** — demonstrate the normal display, basin, Bézier join, light calculations and moving shadows.
- **Mustafa Qasimi** — demonstrate the materials, texture scale and filtering, transparent glass, spotlight settings and matched views.

**AI use.** We used OpenAI Codex to design and generate the C++ changes, run checks, drive CityLab's F12 capture process and draft the calculations and report.

**Sources.** The course's Phase 3 brief supplied the requirements. CityLab supplies the SDK, city environment and existing primitives. The six images come from our local `Textures::pixel` function. We used no third-party images, models or extra rendering libraries.
