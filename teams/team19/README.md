# Team 19 · Hospital campus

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
