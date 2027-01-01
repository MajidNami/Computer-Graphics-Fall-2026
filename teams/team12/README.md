# team12 · Football Stadium

Amirabbas Entezari (40231006) and Mahan Zavari (40231027) built this football stadium on CityLab’s double plot SP-1 + SP-2 (160 × 100 m). The red-and-white shell surrounds three tiers of low-poly seat strips spelling **FC / BAYERN / MÜNCHEN**. The live scoreboard hangs from the east roof rim above the stands. Outside, the ticket office, football monument, walk-in fan shop and Arena Broadcast & VAR Control Center frame the pedestrian approach. A blue hatchback uses the marked road and the parking entry arm.

## Setup

Install Visual Studio Community with Desktop development with C++, the Windows SDK and CMake tools, and Python 3.8 or newer. From the repository root, run:

```powershell
python tools/citylab.py doctor
python tools/citylab.py run team12
python tools/citylab.py run team12 --time 20:30
python tools/citylab.py lint team12
python tools/citylab.py check team12
```

If PowerShell cannot resolve `python`, use `py`, `python3`, or the full path to your installed Python. With uv, use `uv python list --only-installed` to locate the executable. The [root setup guide](../../README.md#setup-method-1-visual-studio-windows-recommended) covers fresh installations.

The checker writes a JSON report and four screenshots under `build/check/`.

## Current scene

| Grandstand in daylight | Grandstand at 20:30 |
| --- | --- |
| ![Current three tiers of seats and pitch](report/current/bowl-day.jpg) | ![Current floodlit pitch, goals and three seating tiers](report/current/bowl-night.jpg) |

| Street approach | Spectator portal |
| --- | --- |
| ![Current frontage with the entrance, ticket plaza and all four flags](report/current/frontage-flags.jpg) | ![North stairs, upper floors and open ground-level portal](report/current/north-portal.jpg) |

| Fan shop at 20:30 | Broadcast & VAR Center at 20:30 |
| --- | --- |
| ![Warm fan shop windows, open entrance and displays at night](report/current/fan-shop-night.jpg) | ![Glazed VAR room, illuminated fascia and technical bay](report/current/broadcast-night.jpg) |

The frontage flags alternate between Germany and Bayern.

The blue hatchback waits at the reader, crosses under the raised arm, and parks in the south row. It reverses into the aisle and leaves via the inner lane.

![Three frames of the hatchback waiting at the reader, crossing the raised arm, and parked in the south row](report/current/parking-sequence.jpg)

## Controls

Team controls apply when SP-1 is the focused plot. Click to look around, use **W A S D** to move, and press **Tab** to cycle between places.

| Key | Action |
| --- | --- |
| **B** / **N** | Queue a Bayern or Barcelona attack. If play is active, the latest queued shot runs after the ball returns to midfield. |
| **J** / **K** / **L** | Queue a post hit, crossbar hit, or wide shot. |
| **T** | Open or close the ticket shutter. A second press while it moves reverses it from its current angle. |
| **Y** | Extend or retract the player tunnel hood. |
| **G** | Admit a spectator. The turnstile rotates 120° and its reader flashes. |
| **M** | Dispatch the parking hatchback, or queue the next trip while it is out. |
| **P** / **V** | Toggle the Spidercam’s Bézier path overlay / switch between ball tracking and 2 m/s cruise. |
| **H** | Toggle surface normals and the calculation markers, where visible. |
| **I** | Cycle the pitch spotlight through its standard, alternate aim, narrow cutoff, and higher exponent settings. The changes are visible at night. |
| **O** | Switch the seat strips and spectator positions between fine and coarse geometry. |
| **U** | Toggle Team 12’s projected shadows. |

| Viewer key | Action |
| --- | --- |
| **F1** / **F2** / **F3** / **F4** | Toggle help, plot borders, statistics, or the map. |
| **F5** / **F6** / **F7** | Cycle city-clock speed, pause or resume the city clock, or advance it by one hour. |
| **F8** | Reset the focused zone. With no focused zone, reset all zones. |
| **F9** / **F10** / **F11** | Cycle walk, fly, and orbit cameras, toggle the HUD, or toggle walking through objects. |
| **F12** | Save the current frame to the repository’s `screenshots/` directory. |

**F8** returns the match to kickoff, restores the score to **8–2** and the match clock to **88:00**, clears queued inputs, and restarts the automatic sequence. The car returns to the approach and the parking arm closes. The goalkeepers, turnstiles, ticket shutter, tunnel hood, flags and fountain return to their starting states. The Spidercam resumes ball tracking, and the satellite dish returns to zero azimuth and 59° tilt. It also restores fine seating, projected shadows and the standard spotlight, with normal display and the curve overlay turned off. The viewer camera and city clock have separate controls.

## Phase 1 report

The phase reports below preserve the original captures and benchmark checkpoints. For the present build, see [Current scene](#current-scene) and [Controls](#controls).

The [Phase 1 handout](../../docs/phases/phase1-build-the-plot.pdf) defines the requirements below. The [architecture note](ARCHITECTURE.md) records dimensions, paths and implementation checkpoints. The original frontage check measured 90,545 vertices. See [Current validation](#current-validation) for the integrated branch.

![Labeled plot plan showing the stadium, gate, ticket booth, billboard, monument, fan shop, and 12-space parking lot](report/plot-plan.jpg)

| Phase 1 minimum | Current scene | Implementation |
| --- | --- | --- |
| Ground and paths | Ground covers 160 × 100 m. Paved routes reach the stadium, booth, fan shop and parking lot. The current footprint sweep found no empty 20 × 20 m windows. | [`drawLandscape`](src/Landscape.cpp), [`makeStadiumLayout`](src/StadiumLayout.cpp) |
| Four main structures with at least eight components each, one taller than 8 m or with two storeys | The 24 m stadium, ticket office, fan shop and Broadcast & VAR Center each contain at least eight modeled components. | [`StadiumZone::draw`](src/MyZone.cpp), [`drawTicketOffice` and `drawFanShop`](src/Facilities.cpp) |
| Street-visible landmark at least 4 m tall, with at least five components | The football monument reaches 4.53 m above the plot and sits on a stepped plinth. | [`drawMonument`](src/Landscape.cpp) |
| Translation, rotation and scaling, including at least three nonuniformly scaled parts and a non-Y rotation | Each roof support uses explicit width, height and length. The stadium and fixtures use local translations and rotations. The entrance canopy rotates about X and the football rotates about Z. | [`drawStadiumRoof`](src/Roof.cpp), [`drawMonument`](src/Landscape.cpp) |
| Two rotations about off-center pivots | The entrance canopy rotates 12° about its X hinge. The Operations Center door rotates 65° about its Y hinge. | [`drawStadiumRoof`](src/Roof.cpp) |
| Three reusable models with at least five placements each | Six trees, ten promenade and parking lamps, and seven benches reuse their geometry with data-driven placements and rotations or scales. `drawObjects` applies placement, yaw and scale from the layout data. | [`makeGrounds` and `drawObjects`](src/Landscape.cpp) |
| Two closed hand-built meshes, one with at least ten faces | The monument football has 32 polygon panels. The dish closes its reflector with a back cone, using 128 triangles and a shared 16-step rim. | [`buildFootball`](src/Landscape.cpp), [`BroadcastDish::init`](src/Facilities.cpp) |
| Three nested frames and at least 12 leaf components | Stadium → tier → sector. Three decks contain four sectors each, with eight seat strips per sector and separate fascia and soffits. | [`StadiumZone::draw`](src/MyZone.cpp), [`drawSeatingBowl`](src/SeatingBowl.cpp) |

### Math in code

The football in [`drawMonument`](src/Landscape.cpp) uses the following model matrix for the assigned plot. OpenGL post-multiplies the current matrix, so a column vertex passes through the rightmost operation first.

```text
M = T(15, 0.02, 40) · S(1, 1, 1) · T(0, 4.19, 0) · Rz(18°) · S(0.75, 0.75, 0.75)
```

The inner scale sets the ball size, the Z rotation tilts its panels, and the inner translation raises the ball above the plinth. The outer scale adapts the monument's width and depth to the plot and equals the identity on SP-1 + SP-2. The outer translation places the monument beside the entrance.

Let φ = (1 + √5) / 2. In [`buildFootball`](src/Landscape.cpp), truncating one third of the way from (0, −1, φ) to (0, 1, φ) gives the panel vertex **v = (0, −1/3, φ, 1)**. Applying the five factors from right to left gives the following coordinates in metres.

| Operation | Position (x, y, z) |
| --- | --- |
| Scale by 0.75 | (0, −0.250000, 1.213525) |
| Rotate 18° about Z | (0.25 sin 18°, −0.25 cos 18°, 1.213525) = (0.077254, −0.237764, 1.213525) |
| Raise by 4.19 m | (0.077254, 3.952236, 1.213525) |
| Apply the unit monument scale | (0.077254, 3.952236, 1.213525) |
| Translate to plot coordinates | **(15.077254, 3.972236, 41.213525)** |

The experiment draws a pink sphere of radius 0.075 m at that plot coordinate in both captures. In the first capture it sits on the calculated panel corner. In the second, swapping the calls to `glTranslatef(0, 4.19, 0)` and `glRotatef(18, 0, 0, 1)` rotates the upward displacement as well, moving the vertex to **(13.782473, 3.767163, 41.213525)**. The sphere stays fixed at the original position. Both captures use the same camera. The two variants were built in a temporary copy for the report.

| Original order, T · R | Swapped order, R · T |
| --- | --- |
| ![Pink sphere on the computed football panel corner](report/transform-original.jpg) | ![Football shifted left of its original plot-local marker](report/transform-swapped.jpg) |

### Coordinate frames

```text
Plot
└── Stadium   T(stadiumCenter) · Ry(stadiumYawDegrees)
    └── Tier   T(0, tier.base, 0)
        └── Sector   T(sector.origin)
            ├── Eight seat strips with pans and backrests
            └── Fascia and soffit on the raised decks
```

Each grandstand sector inherits the stadium, tier and sector transforms. The same stadium transform parents the roof, façade and pitch. The stairs and handrails stay in stadium coordinates, with their stepped collision floor independent of the seat strips.

### Phase 1 screenshots

| Gate at visitor eye height | Aerial overview | Football monument |
| --- | --- | --- |
| ![View from the street into the gate, with the billboard on the left and the ticket booth on the right](report/gate.jpg) | ![Aerial view of the stadium, plaza and paved approaches](report/aerial.jpg) | ![Close view of the football and its plinth](report/landmark.jpg) |

![Street-facing شهر فرش billboard on two steel posts](report/billboard.jpg)

| Fan shop | Parking lot |
| --- | --- |
| ![Fan shop with an open entry between jersey and merchandise displays](report/fan-shop.jpg) | ![Overhead view of the 12 marked stalls and central aisle](report/parking.jpg) |

The scene and experiment images use CityLab's screenshot command with fixed camera poses. In the interactive viewer, **F12** saves the current view.

## Review benchmarks

These historical review runs used the original seat placements and a capped façade backing. The [stadium vertex budget pass](#stadium-vertex-budget-pass) records the current three-tier build.

| Release build | Checker vertices | Headroom | Mean draw time | Range of run averages |
|---|---:|---:|---:|---:|
| Before review fixes | 97,676 | 2,324 | 0.643 ms | 0.624–0.657 ms |
| Geometry changes with immediate rendering | 87,644 | 12,356 | 0.576 ms | 0.570–0.588 ms |
| Geometry changes with display lists | 87,644 | 12,356 | 0.320 ms | 0.002–0.559 ms |

Each row uses three CityLab checker runs on the same Windows MSVC/Ninja Release build configuration and RTX 3060 Laptop GPU. CityLab measures CPU time in `draw()`. Mean CPU draw time fell by about 50% from the local baseline, with substantial run-to-run variation after caching. All nine runs passed the 6 ms performance threshold. The course review measured 16.63 ms on its own setup. Geometry changes saved 10,032 vertices (10.3%). At that checkpoint the review's proposed 85,000-vertex target was 2,644 vertices away.

[`StadiumZone::init`](src/MyZone.cpp) compiles the static grounds, façade, roof, signs, bowl, interior decorations and pitch. [`DisplayList`](src/Geometry.h) calls each list under the same modelview transforms as immediate rendering and falls back to direct drawing if allocation fails. The dynamic materials and lights are applied at draw time in [`Architecture.cpp`](src/Architecture.cpp), [`Roof.cpp`](src/Roof.cpp) and [`MyZone.cpp`](src/MyZone.cpp). The historical 87,644-vertex checker count was the same in both rendering paths.

For future work, use a `team12` branch on the fork following the [course workflow](../../docs/workflow.md#once-per-team).

## Phase 2 · Allianz Arena Matchday

Ahead of kickoff, the broadcast rig sweeps the sideline, the cable camera tracks the pitch, and four entrance flags show the wind. A hatchback loops along the marked inbound and outbound lanes and parks in the south row. On the pitch, a demonstration shot strikes the goal net and briefly widens the plaza fountain spray. The Stadium Operations Center adds a fourth main structure with a paved public approach and keeps the original 12 parking spaces.

### Requirements

| Handout minimum | Scene and implementation |
| --- | --- |
| Eight moving elements in at least three areas, with one visible from the gate | At least eight distinct motions span the plaza, parking road, stadium and Broadcast Center. The four street flags count as one animation system. |
| Three nested frames and at least two simultaneously moving joints, each with a 30° range or 1 m travel | Four camera-crane frames. The turret pans between both ends of the pitch and the boom lifts through a 40° range as the ball moves. The head independently aims at the ball. [`BroadcastCamera::draw`](src/BroadcastCamera.cpp) |
| Two eased movements at least one second long, one keyed and one timed, including a 45° off-center rotation | The keyed shutter travels 70° and the timed entry barrier travels 90° in a 1.5-second eased lift. [`AnimatedFacilities::update`](src/AnimatedFacilities.cpp) |
| Three or more cubic Bézier segments, length at least 30 m, C¹ at each join, tangent alignment and a debug key | Six closed cubic segments totaling 122.133 m, a carrier aligned to the analytic derivative, and curve and control polygons on `p`. [`BezierPath::build`](src/BezierPath.cpp) and [`Spidercam::draw`](src/Spidercam.cpp) |
| At least 100 simultaneous particles with Euler integration, gravity and another acceleration, random emission and age-dependent visuals | 160 continuously recycled droplets receive gravity and wind. Direction, speed and lifetime vary, and each droplet changes size and color as it ages. [`ParticleFountain`](src/Particles.cpp) |
| Phase 1 integration, reset, code structure and CityLab compatibility | The fourth building, finished tunnel and fixed service-door pivot supplement the original stadium. F8 resets queued controls, moving poses, timers, fountain seed and debug display. [`StadiumZone`](src/MyZone.cpp) owns the lifecycle. |

### Moving elements

| Element | Area and purpose | Motion and trigger | Animation principle |
| --- | --- | --- | --- |
| Broadcast crane | Stadium sideline, operator framing | Turret pans toward the ball, boom lift eases with distance, and the head aims through the passes, shot and return. | Arcs at the boom hinge |
| Spidercam | Pitch overhead, tracking the ball | The carrier moves along a closed cubic route toward the active play. Its gimbal aims at the ball. `v` switches to 2 m/s cruise and back. `p` toggles the curve overlay. | Arcs along the cable route, slow in and slow out in tracking mode |
| Ticket window shutter | Gate plaza, serving spectators | `t` eases between 0° and 70° about the hinge. Repeated presses reverse from the current angle. | Slow in and slow out |
| Parking entry arm | North end of the inbound lane | A 90° hinge swing starts while the car waits at the reader. The arm stays raised until the car clears it. | Anticipation |
| Parking hatchback | Marked approach, south-row stall 3, and marked exit | Scheduled trip or **M**. The hatchback rolls its wheels by signed arc distance divided by wheel radius and turns along the path tangent. | Slow in and slow out |
| Entrance flags | Plaza frontage, showing wind | Four periodic cloth waves with a 2.45 s period and quarter-cycle phase offsets. The pole edge stays fixed. | Overlapping action along the cloth |
| Turnstile | Side entrance, single admission | `g` advances the rotor 120° using four file-driven angle keys. | Slow in and slow out between keys |
| Ball | Pitch, demonstrating a buildup and shot | Automatic play alternates Bayern and Barcelona. The ball rolls through two eased zigzag passes in 1.35 s and 1.65 s, takes a 1.2 s shot on an arc, then returns to midfield over 6.5 s after settling. The pass positions vary between attacks. | Arcs on the shot, slow in and slow out on the passes |
| Goal net | Pitch, following the ball's impact | The central net deflects after contact while its supports stay fixed. | Follow-through after impact |
| Fountain | Plaza, matchday decoration | Gravity and wind move 160 droplets. The spray widens briefly after a goal. | Secondary action during the celebration |

See [Controls](#controls) for the current keys and reset behavior.

### Crane coordinate frames

`Δ(t)` is the ball's stadium-local offset from the crane base at zone time `t`. `d(t)` is its horizontal length in metres on the assigned plot. `E` is the cubic easing function below, with its input clamped to `[0, 1]`.

```text
Stadium
└── Base                  T(origin) · S(plot scale)
    └── Turret            Ry(atan2(−Δz(t), Δx(t)))
        └── Boom          T(0, 1.26, 0) · Rz(6° + 40° E((d(t) − 20) / 28))
            └── Camera    T(4.35, −0.40, 0) · Rtrack(t)
```

`Rtrack(t)` aligns the head's +X axis with the ball in the boom's local frame and keeps the image upright. The yaw, lift and head orientation change together during play. Each matrix is local to its parent, so moving the base carries the complete sweep. The translations put the boom pivot at the turret hinge and the camera pivot below the boom tip.

### Easing

For the shutter and barrier, set `u = clamp((t − start) / duration, 0, 1)` and interpolate the angle as `a + (b − a)E(u)` with `E(u) = 3u² − 2u³`. Its derivative `6u − 6u²` vanishes at both endpoints, giving zero angular speed at the start and end. When the ticket key arrives mid-motion, the current angle becomes the new `a`. The angle is continuous across that reversal. The parking sequence uses the same easing to lift the arm while the hatchback waits. Once the car travels 8.5 m past its stop, the arm starts to close.

The turnstile reads [`turnstile-keyframes.txt`](assets/turnstile-keyframes.txt) through `ctx.assetPath()` in `init()`. It eases between the four time-angle pairs. Edit the asset and relaunch CityLab to change the timing without recompiling.

### Spidercam path and midpoint

Waypoints A through F are `(-26,12,0)`, `(-14,12,-10)`, `(14,12,-10)`, `(26,12,0)`, `(14,12,10)` and `(-14,12,10)` in stadium metres. Indices wrap around the closed loop. For segment `i` use `B₀=Pᵢ`, `B₁=Pᵢ+(Pᵢ₊₁−Pᵢ₋₁)/6`, `B₂=Pᵢ₊₁−(Pᵢ₊₂−Pᵢ)/6`, and `B₃=Pᵢ₊₁`. These are the cubic Bézier controls obtained from the uniform Catmull–Rom endpoint tangents.

The following control polygons list `(x,z)`, with every control at `y=12`.

| Segment | B₀ | B₁ | B₂ | B₃ |
| --- | --- | --- | --- | --- |
| AB | (−26, 0) | (−26, −10/3) | (−62/3, −25/3) | (−14, −10) |
| BC | (−14, −10) | (−22/3, −35/3) | (22/3, −35/3) | (14, −10) |
| CD | (14, −10) | (62/3, −25/3) | (26, −10/3) | (26, 0) |
| DE | (26, 0) | (26, 10/3) | (62/3, 25/3) | (14, 10) |
| EF | (14, 10) | (22/3, 35/3) | (−22/3, 35/3) | (−14, 10) |
| FA | (−14, 10) | (−62/3, 25/3) | (−26, 10/3) | (−26, 0) |

Both cubics evaluate to the same waypoint at each join. The two endpoint derivatives are `3(B₃−B₂)` on the incoming cubic and `3(B₁−B₀)` on the outgoing cubic. Substitution gives the matching vectors below, including the wrap from FA to AB.

| Join | Incoming derivative (x, y, z) | Outgoing derivative (x, y, z) |
| --- | --- | --- |
| A | (0, 0, −10) | (0, 0, −10) |
| B | (20, 0, −5) | (20, 0, −5) |
| C | (20, 0, 5) | (20, 0, 5) |
| D | (0, 0, 10) | (0, 0, 10) |
| E | (−20, 0, 5) | (−20, 0, 5) |
| F | (−20, 0, −5) | (−20, 0, −5) |

For AB at `u=0.5`, the first de Casteljau level averages adjacent controls to `(−26,−5/3)`, `(−70/3,−35/6)` and `(−52/3,−55/6)`. The second gives `(−74/3,−3.75)` and `(−61/3,−7.5)`. Their midpoint is **(−22.5, 12, −5.625)**. The debug draw uses this independently computed coordinate for the pink marker.

In tracking mode, the carrier searches the sampled curve in plan view for a point near the ball, with a penalty for travelling farther around the loop. It can reverse and limits its speed to 8 m/s and acceleration to 7 m/s². Its yaw turns toward the direction of travel at a bounded rate. The head uses a separate frame whose +Z axis points from the lens pivot to the ball. Its right axis is projected from the curve tangent's perpendicular onto the lens plane, which keeps the gimbal stable when the ball is directly underneath. Both cameras use the ball pose sampled earlier in the same update.

Press `v` to enter the constant-speed demonstration. After a short acceleration, the carrier advances its station by `2Δt` every update and points along the curve tangent. The same lookup table records cumulative chord lengths at 128 uniform Bézier parameter steps per segment. The code wraps the station around the loop, binary searches the table, and interpolates back to the local Bézier parameter. A full lap at 2 m/s takes about 61.066 s. A numerical comparison used the same lap duration for both methods and measured the distance between successive carrier positions.

| Sample interval | Uniform Bézier parameter speed | Arc-length table speed |
| --- | ---: | ---: |
| 0.1 s | 0.985–3.144 m/s | 1.997–2.002 m/s |
| 0.008 s | 0.983–3.144 m/s | 1.986–2.015 m/s |

All six numerical derivative mismatches were below 0.000002 m per unit parameter. A 7,200-pose sweep found no intersections between the four live cables and the checked roof membrane, fascia, liner, trusses, inner ring or light housings.

### Fountain integration and animation principles

[The particle update](src/Particles.cpp) uses explicit Euler with total acceleration `a = (0.65, −9.81, −0.25) m/s²`. It applies `pₙ₊₁ = pₙ + vₙΔt` before `vₙ₊₁ = vₙ + aΔt`. Using fountain-local metres and seconds, start at `p₀=(0,0.86,0)` with `v₀=(1,5,0)`. For the handout's illustrative 0.1 s step:

| Step | Position (m) | Velocity (m/s) |
| --- | --- | --- |
| 1 | (0.1, 1.36, 0) | (1.065, 4.019, −0.025) |
| 2 | (0.2065, 1.7619, −0.0025) | (1.13, 3.038, −0.05) |

In the runtime, 0.01 s Euler substeps keep the trajectory stable across frame rates. Each of the 160 fixed slots starts at a staggered age and is recycled continuously. The azimuth is uniform over a full turn, the initial horizontal speed is 0.55–1.01 m/s, and the lifetime is 0.98–1.24 s. The vertical speed is about 4.37–5.73 m/s, derived from the sampled lifetime so the drop ends at the water surface. Celebration adds up to 0.18 m/s horizontally. Including the largest droplet corner, the conservative radial bound is 2.118 m, inside the basin's 2.135 m apothem. The parking car's wheel rotation and entry-arm timing are coordinated. On the pitch, the ball takes a parabolic arc and the damped net follows through after contact. The delayed fountain response links the plaza event to the goal. Flag displacement follows `0.31u sin(2πu + 2πt/2.45 + φ)` metres, with phases `0, π/2, π, 3π/2` and `u=0` at each pole.

### Phase 1 integration

The Stadium Operations Center adds a foundation, walls, roof, structural posts, windows, fascia, two doorways and storage. Its public approach branches from the parking footpath, and a 2.1 m paved corridor separates the front wall from the service apron. The former service lane is a clear concrete apron. The finished player tunnel connects the pitch-side opening to the path west of the parking lot. The original stadium shell, scoreboard, dugouts, goals, spectator tiers and aisle routes remain in the scene. The Phase 1 review requested populated student identities, a team branch, fewer vertices and display lists for static geometry. Those changes are present in this branch. [Phase 1 review](https://github.com/MajidNami/Computer-Graphics-Fall-2026/pull/8#issuecomment-7260701315) · [Review follow-up](https://github.com/MajidNami/Computer-Graphics-Fall-2026/pull/14#issuecomment-7440167808)

The entrance canopy rotates a fixed 12° about its X hinge. The Operations Center door adds a fixed 65° rotation about Y around the building-local point `(−5.12, 0, 3.78)`. Both use explicit `T(p) · R · T(−p)`. A plan-view arrangement sweep found that every axis-aligned 20 × 20 m square intersects designed terrain, a path or a structure footprint. That Phase 2 build retained the original spectator placements and two pitch dugouts. [Canopy](src/Roof.cpp) · [Service door and tunnel](src/Facilities.cpp)

### Phase 2 capture archive

| Crane at 0.2 s after reset | Crane at 5.1 s after reset |
| --- | --- |
| ![Broadcast crane with raised boom](report/phase2-crane-a.jpg) | ![Broadcast crane with a lowered boom and panned head](report/phase2-crane-b.jpg) |

| Bézier curve and controls | de Casteljau verification |
| --- | --- |
| ![Cyan closed curve and orange control polygons above the pitch](report/phase2-spidercam-curve.jpg) | ![Pink sphere on the cyan curve at the independently calculated midpoint](report/phase2-spidercam-midpoint.jpg) |

| Fountain | Gate at 1.7 m eye height |
| --- | --- |
| ![Droplets over the plaza fountain basin](report/phase2-fountain.jpg) | ![View from the street into the gate with flags, turnstile and ticket office](report/phase2-gate.jpg) |

[Original Operations Center and service lane](report/phase2-operations.jpg) · [Gate at 21:30](report/phase2-night.jpg)

These images use the CityLab F12 capture handler, with scripted viewer input and fixed camera poses for reproducibility.

### Validation

The local Release runs used Mesa Intel Iris Xe Graphics on Linux. Draw times are CityLab's mean CPU callback times.

| Build | Checker-counted vertices | Mean draw time |
| --- | ---: | ---: |
| Fan shop and parking baseline | 90,545 | 7.16 ms |
| Baseline with seats batched by row | 90,545 | 0.71 ms |
| Initial Phase 2 build, normal display | 98,617 | 0.88–0.91 ms |
| Both camera rigs tracking the ball, normal display | 99,409 | 1.32 ms |
| Both camera rigs tracking the ball, peak with curve overlay and celebration | 99,955 | — |

The Phase 2 build used three textures and 392 colliders. CityLab detected moving geometry and passed the gate, plot bounds and OpenGL checks. The [regression check](extras/redesign-check.cpp) exercised both goals, the passes, both camera rigs and reset at 0.1 s and 0.008 s. It sampled the peak vertex count with the curve overlay and celebration active. The CityLab collision engine confirmed pedestrian access to the stadium, fan shop, Operations Center and player tunnel. The original Phase 2 service-cart sweep measured at least 0.502 m of barrier clearance. The current regression checks the hatchback against the entry arm and parked vehicles. The fountain maintained 160 live droplets over 120 simulated seconds.

### Contributions and tools

Mahan Zavari supplied the Phase 2 implementation plan and committed the baseline crane and Spidercam, the curve mathematics, timed facilities, flags, animated match, fountain, and verification material. Amirabbas Entezari committed the stadium redesign and goal celebration, including the scoreboard, lighting, entrance and parking refinements. The Phase 1 components are credited below. Codex assisted with C++ implementation, the ball and camera updates, numerical checks, capture automation and this report. The crane, camera, flags, facilities and particle geometry use original meshes and existing CityLab helpers. The stadium's visual reference and existing artwork sources are documented below.

## Entrance, facilities and goal celebration

The redesign adds the gate-aligned Allianz Arena plaza, ticket court, furnished fan shop, a parking lot with nine parked vehicles and a seven-second goal celebration. The match demonstration alternates Bayern and Barcelona automatically. Press **B** or **N** to choose the next attack. **J**, **K** and **L** end the same buildup with a post hit, crossbar hit or wide shot. Each attack begins at midfield and uses two passes to opposite sides of the pitch before shooting. On the assigned plot the passes end 5–8 m and 5–7 m from the pitch centreline, at 22–34% and 62–72% of the distance from midfield to the goal line. The latest keypress during play is queued until the ball returns. **F8** resets the ball, team order, pass random seed, shot queue and scoreboard.

[Implementation report, paired screenshots and verification](report/redesign/README.md)

[Targeted refinements, goal scoreboard and verification](report/refinements/README.md)

[Landscaping and placement corrections, with before-and-after views](report/landscaping/README.md)

## Sources and licences

Amirabbas built the stadium shell, roof, seating and grounds. Mahan implemented the pitch, goals, equipment and ticket booth. The [architecture note](ARCHITECTURE.md) records the remaining ownership and stages.

The project uses CityLab's template and SDK. Allianz Arena, Munich is the architectural reference. The ticket office sign uses Vazirmatn, and the billboard uses the supplied شهر فرش artwork. [Allianz Arena interior reference](https://allianz-arena.com/de/galleries/2018/bauarbeiten-sommer-2018_3) · [Bundled font licence](../../tools/staff/fonts/README.md) · [Billboard artwork](assets/shahr-farsh-billboard.png)

Codex assisted with bootstrapping, selected geometry, the ticket booth, entrance billboard, fan shop and parking lot, CityLab validation, and the Phase 1 report and transform captures.

## Phase 3 — Light the Plot

At night the entrance plaza and football monument share a warm light, the fan shop has a separate amber pool, and the floodlight and Spidercam light the pitch in cool white. The [current night view](#current-scene) shows the lighting on the three-tier bowl. See [Controls](#controls) for the normal, shadow and spotlight toggles.

| Phase 3 item | What to inspect | Implementation |
| --- | --- | --- |
| Normals | Flat outward face normals, smooth normals on curved surfaces and flags, reversed backs on thin cloth. **H** shows flat normals at face centers and smooth normals at the vertices. | [`drawMesh`, `addTriangle` and `addGrid`](src/Geometry.cpp), [`buildGrandstandSector`](src/SeatingBowl.cpp), [`AnimatedFlags::draw`](src/AnimatedFlags.cpp) |
| Revolution | Nine profile points and 24 angular slices on the fountain basin. The broadcast dish adds five radial samples and 16 slices. Both repeat the seam. | [`makeFountainBasin`](src/Surfaces.cpp), [`BroadcastDish::init`](src/Facilities.cpp) |
| Bicubic Bézier | Two joined patches, each sampled on a 10 × 10 grid. Both faces are drawn with back-face culling and opposite normals. | [`makeEntranceCanopy` and `samplePatch`](src/Surfaces.cpp) |
| Lights | Four at night, zero by day. Separate specular and ambient terms, distance attenuation, two spotlights and a moving parent. | [`applyStadiumLights`](src/Lighting.cpp) |
| Materials | Matte, semi-gloss, polished and emissive finishes. Scoped lighting state keeps a finish local to its component. | [`ScopedMaterial`](src/Materials.cpp), [seats](src/SeatingBowl.cpp), [benches](src/Plaza.cpp), [cars and fixtures](src/Facilities.cpp) |
| Shadows | The sun projects the stadium, buildings, trees, fixtures, moving parking car and turning rooftop dish. At night the plaza lamp projects nearby objects and the floodlight projects onto the pitch. Stencil limits blending to one application per light and pixel. | [`drawStadiumShadows` and `composite`](src/Shadows.cpp) |
| Textures | The plot uses 16 textures. All four entrance flags and the broadcast signage share the 512 × 1024 wayfinding atlas. | [`makeStadiumTextures`](src/Textures.cpp) |

The first Phase 3 budget check reported 78,379 vertices, 316 colliders and 7.3 MB after simplifying the seats, merging tread colliders and converting report images to JPEG. That build used 3 m seat strips. The current lower seat strips retain the four aisle cuts and player tunnel opening. A footprint sweep covered the 160 × 100 m plot with paths, gardens, buildings and an inset approximation of the stadium ellipse. It tested the full range of origins for axis-aligned 20 × 20 m squares and found that each square touches at least one designed footprint, excluding the base ground plane from the calculation.

### Lights and materials

All four lights fade in as `daylight` falls from 0.26 to 0.04. Each has ambient RGB at 7.5% of its diffuse RGB and specular at 80%. At distance $d$, attenuation is $A(d)=1/(1+d^2/D^2)$, where $D$ is the half-intensity distance. Spotlight cutoff and exponent further modulate the two spotlights.

| Light | Role | Half-distance | Quadratic coefficient | Mount |
| --- | --- | ---: | ---: | --- |
| `GL_LIGHT1` | Cool pitch floodlight, 78° cutoff and exponent 0.65 by default | 48 m | 1/2304 | Stadium-local roof fixture aimed 4.32 m toward the near touchline from midfield |
| `GL_LIGHT2` | Warm plaza light and night shadow caster | 16 m | 1/256 | Plot-local fixture at (18.5, 6.2, 32.2) m |
| `GL_LIGHT3` | White Spidercam follow-spot, 32° cutoff and exponent 5 | 15 m | 1/225 | Lens-frame position and forward axis. A minimum downward component keeps its pool on the pitch. |
| `GL_LIGHT4` | Amber fan shop entrance pool | 7 m | 1/49 | Plot-local, 2 m in front of the shop |

| Finish | Specular | Shininess | Examples |
| --- | ---: | ---: | --- |
| Matte | 0 | 0 | Paving, concrete panels, turf and cloth |
| Semi-gloss | 0.35 | 12 | Seats, benches and satellite reflector |
| Polished | 0.85 | 80 | Car paint, glazing and the monument football |
| Emissive | 0 | 0 | Entrance fixture, shop strips, roof lamp faces and broadcast displays. Emission increases with night strength. |

For the first upper-tier backrest segment, $a=0$ and $b=\pi/26$. The edge along the row gives $T=(-0.375,0,4.038)$ and the rise across the backrest gives $R=(0.212,0.669,0)$. Their cross product is $(-2.700,0.857,-0.251)$, which normalizes to $(-0.9494,0.3014,-0.0883)$. The backrest faces up and into the bowl. The flat pan normal is $(0,1,0)$.

For a nominal 0.70 paving sample at the monument court grid vertex $P=(20,0.109,29.714)$, the lamp offset is $(-1.5,6.091,2.486)$ and the distance is 6.748 m. The upward normal gives $N\cdot L=6.091/6.748=0.903$, and attenuation is $1/(1+6.748^2/256)=0.849$. With lamp diffuse RGB $(1.55,1.10,0.69)$, its diffuse contribution is approximately $(0.832,0.590,0.370)$ and its attenuated ambient contribution is $(0.069,0.049,0.031)$. Both calculations use the same 0.70 paving reflectance.

### Curved surfaces and textures

The fountain profile lists $(r,y)$ in metres from the outside bottom, over the lip and down toward the water.

```text
(2.26, 0.08)  (2.26, 0.16)  (2.35, 0.22)  (2.44, 0.50)
(2.45, 0.59)  (2.39, 0.65)  (2.22, 0.63)  (2.20, 0.46)  (2.20, 0.10)
```

The position and normal grid has 25 × 9 samples including the closing column. Eight profile spans × 24 slices × two triangles give 384 triangles and 1,152 submitted vertices. The normal comes from the profile tangent and the circular tangent. The seam closes with 10 whole texture repeats.

The left canopy patch uses the 16 control points below, in its portal-local frame. Each row increases $u$ and each column increases $v$.

| $u$ row | $v_0$ | $v_1$ | $v_2$ | $v_3$ |
| --- | --- | --- | --- | --- |
| $P_0$ | (−6.400, 3.95, 1.400) | (−6.400, 4.15, 0.467) | (−6.400, 4.09, −0.467) | (−6.400, 3.83, −1.400) |
| $P_1$ | (−4.267, 4.68, 1.400) | (−4.267, 4.88, 0.467) | (−4.267, 4.82, −0.467) | (−4.267, 4.56, −1.400) |
| $P_2$ | (−2.133, 5.18, 1.400) | (−2.133, 5.38, 0.467) | (−2.133, 5.32, −0.467) | (−2.133, 5.06, −1.400) |
| $P_3$ | (0, 5.18, 1.400) | (0, 5.38, 0.467) | (0, 5.32, −0.467) | (0, 5.06, −1.400) |

At $u=v=0.5$ both sets of Bernstein weights are $(1,3,3,1)/8$. The weighted sum is $S(0.5,0.5)=(-3.2,4.95125,0)$, or $(-3.2,9.30125,39.15)$ in plot coordinates. The normal uses the analytic $\partial S/\partial u\times\partial S/\partial v$. Each patch has 121 samples, 200 triangles per side and 1,200 submitted vertices across both sides.

For the joined patch, $Q_0=P_3$ and $Q_1=2P_3-P_2$ at all four columns. For example, the first column gives $Q_0=(0,5.18,1.4)$ and $Q_1=(2.133,5.18,1.4)$. The derivative across the join is $3(P_3-P_2)=3(Q_1-Q_0)$, so the join preserves the tangent. The two patches share one fabric image across the full width. [Canopy and midpoint marker](report/phase3/canopy-normals.jpg)

These seven images are generated by Team 12 code in `init()` as 256 × 256 RGBA images. They use linear magnification and trilinear minification. Mipmaps reduce shimmer on the pitch and paving at a distance. The fabric clamps at its outer seam and the other six repeat.

| Generated image | Surface | Mapping |
| --- | --- | --- |
| Staggered paving slabs | Gate approach, entrance spine, promenade and shop approach | 2 × 2 m per image. The gate approach alone is 11.7 m long. |
| Mown turf | Pitch | 4 × 4 m per image |
| Concrete panels | Fan shop and Operations Center walls | 3 × 3 m per image |
| Ribbed metal | Shop and Operations Center roofs | 2 × 2 m per image |
| Stone | Fountain basin | About 1.47 m around the seam × 1 m along the profile per image |
| Woven fabric | Joined entrance canopy | $u,v\in[0,1]$ across the complete canopy |
| Grass and clover | Exterior lawn | 4 × 4 m per image |

### Shadows and bonus demonstrations

Exterior shadow planes sit at $y=0.016$ m for lawn, $0.105$ m for gardens, $0.110$ m for the concourse and plazas, and $0.130$ m for raised paths and roads. The floodlight projects goal, dugout and broadcast camera proxies onto a plane 4 mm above the pitch markings, clipped to the field. For each plane $p=(0,1,0,-y)$, the code uses $M=(p\cdot L)I-Lp^T$ and divides by the resulting homogeneous $w$. The sun uses its plot-local direction with $w=0$. The lamp uses its position with $w=1$. The paved pass clips silhouettes to road, concourse and court footprints. The lamp pass clips to the warm pool around the monument and benches. The first stencil pass blocks overlapping silhouettes from darkening a pixel twice, and a covering quad resets the owned bit with color writes disabled.

At 14:00 the plot-local sun direction is approximately $(0.4339,0.8166,-0.3808)$. Projecting the top of the monument ball proxy $(24.5,4.53,29)$ onto the plaza plane uses $t=(4.53-0.110)/0.8166=5.413$, giving $(22.151,0.110,31.061)$. **H** marks the projected endpoint. The earlier [projected vertex screenshot](report/phase3/shadow-marker.jpg) shows the previous plaza layout.

- **Joined canopy.** The shared edge and matching derivatives appear above. [Canopy](report/phase3/canopy.jpg)
- **Transparent glass.** The two storefront panes and cabinet glass draw after scene geometry. The panes sort by distance from the eye, blend with depth testing on, and disable depth writes during their pass. [Shop glazing](report/phase3/shop-glass.jpg)
- **Spotlight.** At night, **I** cycles from the standard pitch beam to a target 16 m right, then to a 26° cutoff, then to exponent 22. Direction moves the beam, cutoff narrows its footprint, and exponent concentrates intensity around its axis. [Standard](report/phase3/spotlight-standard.jpg) · [Direction](report/phase3/spotlight-direction.jpg) · [Cutoff](report/phase3/spotlight-cutoff.jpg) · [Exponent](report/phase3/spotlight-exponent.jpg)

### Phase 3 comparison archive

The first four pairs use CityLab's automatic checker cameras, comparing the headroom build to the original Phase 3 scene. The fifth uses the same fixed F12 camera on the monument with **U** between shots.

| Comparison | Before or off | After or on |
| --- | --- | --- |
| Front | [Headroom build](report/phase3/before-front.jpg) | [Phase 3](report/phase3/after-front.jpg) |
| Aerial | [Headroom build](report/phase3/before-aerial.jpg) | [Phase 3](report/phase3/after-aerial.jpg) |
| Street | [Headroom build](report/phase3/before-street.jpg) | [Phase 3](report/phase3/after-street.jpg) |
| Night | [Headroom build](report/phase3/before-night.jpg) | [Phase 3](report/phase3/after-night.jpg) |
| Monument at night | [Shadow off](report/phase3/monument-shadow-off.jpg) | [Shadow on](report/phase3/monument-shadow-on.jpg) |

More F12 captures show the [night approach](report/phase3/gate-night.jpg), [stadium entrance](report/phase3/gate-west-night.jpg), [plaza and east path](report/phase3/gate-east-night.jpg), [wide street view](report/phase3/street-overview-night.jpg), [fountain profile](report/phase3/fountain.jpg), [parking finishes](report/phase3/parking-materials.jpg), and the original [cart shadow](report/phase3/cart-shadow.jpg) after [one city hour](report/phase3/cart-shadow-hour-later.jpg), before the hatchback replaced it.

Before the crowd and masts were added, the seat-strip build passed the Release checker with zero warnings. It reported 82,603 vertices, 1.63 ms average draw time, 316 colliders, nine textures and an 11.8 MB folder. The 10 m gate remained open. The strips save 8,106 vertices compared with the Phase 3 build that drew individual seats, leaving 17,397 vertices of headroom.

### Crowd, floodlight masts and seating comparison

The first crowd build placed 464 flat spectators in varied shirt colors across both tiers. They sit inside the ellipse spans used by the seats, leaving the aisles and tunnel open. Two roof-mounted lattice masts carry banks of six lenses. The near bank is centered on the existing pitch spotlight, and both banks glow at night. The monument keeps its black and white panel pattern with subdivided, smoothly shaded surfaces. The nearby bollards have round shafts and caps. That build used the existing collision layout.

In this earlier build, **O** compared 3 m and 6 m seat strips. In feedback measurements of the same night frame, the 3 m setting produced 90,349 vertices and the 6 m setting produced 86,197. The 6 m setting saved 4,152 vertices. At row height the longer segments are easier to see in the curves of the backrests. The pitch light pool looked similar in both wide views, so the shorter segments remain the default for the smoother silhouette.

| Fixed camera at 21:30 | 3 m strips | 6 m strips |
| --- | --- | --- |
| At row height | [Close view](report/phase3/seats-close-3m.jpg) | [Close view](report/phase3/seats-close-6m.jpg) |
| Across the pitch | [Wide view](report/phase3/crowd-strips-3m.jpg) | [Wide view](report/phase3/crowd-strips-6m.jpg) |

[Daylight spectators](report/phase3/spectators-day.jpg) · [Floodlight mast](report/phase3/floodlight-mast.jpg) · [Rounded monument](report/phase3/round-monument.jpg)

The build used for the screenshots passed CityLab with zero warnings. The checker measured 90,565 vertices, a 1.68 ms average draw, 316 colliders and a 12.5 MB folder. The gate stayed open, and the checker counted four team lights at night. The animation and walking regression passed and sampled a peak of 91,087 vertices during goal celebrations with the curve overlay enabled.

After integrating the revised parking approach, entry gate and plaza layout, the 3 m build passed CityLab at 95,065 vertices, 2.13 ms average draw time, 341 colliders and ten textures. The repeating seat silhouette texture works on both strip settings. The full concourse circuit and both vehicle lanes passed the route regression, which sampled a peak of 95,563 vertices during goal celebrations.

### Refinement branch

The revised pitch tints restore the mowing stripes. Local grids around the lit courts, concourse, shop frontage and runoff use the recovered lettering budget. The road and service lane share a procedural asphalt texture. The roof has a radially mapped membrane, the facade uses a cushion seam texture, and benches and counters use a wood grain. The 512 × 1024 wayfinding atlas uses two columns of sign cells with enlarged glyphs. A separate transparent atlas replaces the modeled letters on banners and LEDs. The existing billboard was supplied with the project. Its [asset note](assets/README.md) records that provenance.

The main entrance canopy slopes toward the street. The Bézier entrance portal carries its sign below the fabric, and the dugout shells have stitched edges. The shop doors share the sorted glass pass with the display panes. Enclosed car tires have ten tread segments, polished rims and low night emission from their lenses. The four corner flags share the entrance flags’ wind phase. The scoreboard runs from 88:00 to 90:00, the LEDs shimmer between goals, and the spectators move during a goal celebration. The goal net sags slightly and post strikes deflect sideways.

| Verification | Result |
| --- | --- |
| CityLab Release check | 96,148 vertices, 1.56 ms mean draw time, 15 textures, 329 colliders and zero warnings |
| Full-day regression with tunnel hood, curve and celebration | Peak of 97,984 vertices, sampled every two city minutes |
| Walking and match regressions | Gate, walkway circuit, parking routes, match and camera checks passed |

The refinement build above still used capped facade cushions, ten-segment tires and flat spectators. The final pass below changes those meshes.

[Pitch and live clock](report/phase3/refinement-pitch.jpg) · [Entrance canopies](report/phase3/refinement-canopies.jpg) · [Fountain and ripples](report/phase3/refinement-fountain.jpg) · [Night courts and monument](report/phase3/refinement-night-courts.jpg)

### Final geometry and lighting pass

| CityLab Release checkpoint | Vertices | Mean draw | Textures |
| --- | ---: | ---: | ---: |
| Before this pass | 96,148 | 1.56 ms | 15 |
| 1. Hidden geometry and dugout benches | 86,788 | 2.28 ms | 15 |
| 2. Fountain, normals, light grids and shadow receivers | 89,404 | 2.32 ms | 15 |
| 3. Lawn texture and dimensional details | 94,308 | 2.72 ms | 16 |
| 4. Final budget and daylight cleanup | 92,127 | 2.76 ms | 16 |

That checkpoint passed with zero failures, warnings or lint issues and reported a 13.6 MB team folder, 329 colliders and zero team lights by day and four at night. The 10 m gate passed the walking check. The full-day regression sampled a peak of 94,041 vertices with the hood, curve and goal celebration active, leaving 5,959 vertices below the limit. The 3 m bowl and its 83 dimensional spectators account for 15,915 vertices in feedback. The 6 m bowl uses 12,447 with the same crowd. Subtracting the fine bowl from the full-day peak gives the 78,126-vertex outside-bowl allowance used by `vertexBudget::seating`.

The lawn grid is finer near the light pools. The tree crowns, round goals, collars and vehicle lenses use geometry for their silhouette, and the final texture slot goes to the lawn. The shop adds raised jersey edges, mannequins, a wood floor and warm ceiling strips. Four portal cables anchor the canopy corners. That build added a timed cart beacon and moving shadow proxies. The current daytime shadows follow the hatchback, the parking entry arm and the broadcast camera. The scoreboard has a metal bezel and colored team bars. Celebration lighting on the roof and facade fades by day.

[Daylight portal and cables](report/phase3/final-portal.jpg) · [Night plaza](report/phase3/final-night.jpg) · [Fan shop](report/phase3/final-shop.jpg) · [Pitch and scoreboard](report/phase3/final-pitch.jpg) · [Fountain](report/phase3/final-fountain.jpg)

### Second polish pass

| CityLab Release checkpoint | Vertices | Mean draw | Textures |
| --- | ---: | ---: | ---: |
| Before the second pass | 92,127 | 2.76 ms | 16 |
| 1. Crowd density and texture reuse | 92,502 | 1.82 ms | 16 |
| 2. Night atmosphere and reader feedback | 92,502 | 1.79 ms | 16 |
| 3. Keepers and architectural details | 93,486 | 1.79 ms | 16 |
| 4. Final budget audit | 93,486 | 1.76 ms | 16 |

The crowd grew from 83 to 137 figures at 30 vertices per spectator. The fine bowl measures 16,290 vertices with the crowd, and the coarse bowl measures 12,822. A full-day sweep at one-minute intervals across four animation states sampled 96,084 vertices at 05:06. The peak leaves 3,916 vertices of headroom. The measured count outside the bowl was 79,794 vertices. The final checker passed with zero failures, warnings or lint issues. It measured 329 colliders and zero team lights by day and four at night. The 10 m gate passed.

The dugout seats reuse the cushion texture, the supporter panels reuse the neutral woven cloth, and the office walls and player route reuse concrete. The monument reuses the fountain stone. Window emission, lamp pools, the Spidercam beam and the reader flash draw per frame. The keepers track passes and dive on shots using elapsed time. **G** triggers the reader flash, **H** shows normals, and **F8** restores both keepers and the turnstiles.

### Stadium vertex budget pass

| CityLab Release checkpoint | Vertices | Mean draw |
| --- | ---: | ---: |
| Before the stadium update | 93,486 | 1.76 ms |
| Quick cuts | 84,570 | 1.77 ms |
| Three-tier single-sector prototype | 82,260 | 1.82 ms |
| Full bowl and seat atlas | 76,872 | 1.70 ms |
| Fascia, roof rig and hanging screen | 73,304 | 1.76 ms |
| Detail cuts and denser crowd | 71,789 | 1.84 ms |
| Final audit with hanging screen | 71,789 | 1.72 ms |
| Restored east scoreboard | 71,667 | 2.37 ms |
| Smaller scoreboard suspended from the roof rim | 71,575 | 2.37 ms |
| Eight low-poly seat rows per tier | 85,165 | 2.55 ms |
| Concrete base below the lower seat strips | 85,507 | 2.38 ms |
| Concrete backing behind the stairs and lower rows | 86,713 | 2.41 ms |
| Parking hatchback and service apron | 85,403 | 2.67 ms |

The full-day sweep sampled 74,279 vertices at 05:06 across four animation states, leaving 25,721 below the limit. In that build the fine bowl accounted for 8,922 vertices with the crowd and the coarse bowl for 8,568. With the smaller scoreboard suspended from the roof, the full-day regression peaked at 73,903 vertices. That build measured 64,981 vertices outside the bowl. F3 showed 2.07 ms at 15:30 and 2.69 ms at 20:30 in the fixed comparison view. Those snapshots and the checker mean measure CPU draw time on the local Intel Iris Xe setup.

The eight-row build peaked at 87,493 vertices before the concrete base was added. With the stair and seat backing in place, the full-day regression peaked at 89,041 vertices, leaving 10,959 below the limit. The walls meet the seat profile beside each passage and keep the portal route open. **O** switches between fine and coarse strips, and **F8** restores fine.

The 1,024 × 512 atlas wraps across the flat seat pans and slanted backrests. It still carries the aisle steps, vomitory doors and FC / BAYERN / MÜNCHEN lettering. The crowd uses 736 single-quad spectators. The street-facing stairs retain a 4.46 m landing and climbed a measured maximum riser of 0.29 m. The two higher seating decks sit above the walkable lower bowl. Two cables hang the smaller east scoreboard from the inner roof rim above the highest seat band. The curved display keeps its live clock, score and goal messages. Six hanging fixture bars replace the floodlight masts while the four OpenGL light positions stay fixed to their existing mounts and animation paths.

The gate, player tunnel, parking routes and main concourse passed the walking tests. The checker at that checkpoint passed with zero failures, warnings or lint issues. It counted 326 colliders and 16 textures, and measured the team folder at 14.2 MB with the report images. The scene uses zero team lights by day and four at night. The two Bézier grids, 24-slice fountain basin and lamp-receiver subdivisions retain their previous resolution. The fountain renders all 160 particles as triangles.

[Daylight grandstand](report/phase3/stadium-bowl-day.jpg) · [Night grandstand](report/phase3/stadium-bowl-night.jpg) · [Current layout and hierarchy](ARCHITECTURE.md)

### Parking animation

Press **M** to dispatch the hatchback immediately or queue the next trip. **F8** returns the car to the eastbound approach and closes the arm. The car starts near plot (13.5, 44.4), outside the pedestrian gate, and takes the outer lane to the reader. It parks in south-row stall 3 using zero-based numbering, reverses into the aisle and takes the inner lane out. The car and arm share elapsed simulation time, and the car has no static collider. The parking regression checks the car's swept footprint against the reader, arm and parked cars, plus wheel travel, reverse motion, dispatch and reset. The full-day audit sampled eight points in the trip and peaked at 87,831 vertices. The measured outside-bowl count is 63,771. CityLab measured 85,403 vertices, 326 colliders and a 2.67 ms mean draw time.

Existing team credits and visual references appear in the earlier report. Phase 3 uses the CityLab SDK, the course constraints in the Phase 3 plan supplied by Mahan, and procedural texture pixels. OpenAI Codex assisted with C++ implementation, image conversion and capture, verification, and the report. The earlier contributions and Phase 1 review links are recorded with their phase sections. Confirm individual shares for the latest work and any additional instructor feedback before submission.

## Arena Broadcast & VAR Control Center

The 12 × 8 m building remains at plot `(59, −41.7)` on SP-1 + SP-2. The public door and the 19 × 3.2 m service lane retain their positions. A separate paved apron leads from the lane into the open technical bay. The parked van has a sloped hood, translucent cab glazing, two seats, a dashboard and a steering wheel. The control room is visible from the pedestrian approach through its glazed front.

| Daylight exterior | Operator displays and van cabin |
| --- | --- |
| ![Broadcast Center in daylight with the rooftop dish](report/current/broadcast-day.jpg) | ![Close view of the tactical and score monitors and the van cabin](report/current/broadcast-cabin.jpg) |

| Feature | Implementation |
| --- | --- |
| Control room and bay | [`drawOperationsCenter`, `drawBroadcastVan`, `makeFacilities`, and `drawFacilitiesGround`](src/Facilities.cpp) render the shell, desk, monitor housings, rack, van, and service apron. Wall, van, and furniture colliders preserve a walkable lane beside the van. |
| Match data | [`StadiumZone::draw`](src/MyZone.cpp) passes the current ball, Spidercam lens position, Bayern and Barcelona scores, clock and celebration strength to [`drawBroadcastDisplays`](src/Facilities.cpp). The left screen plots a tactical view from simulation data. The right screen shares the stadium scoreboard’s score and clock and changes color during goals. |
| Materials and texture reuse | Concrete panels and the metal roof reuse the building textures. The screen numerals reuse the score font. Broadcast labels and both flag designs use the wayfinding atlas. The [artwork note](assets/README.md) records provenance. |
| Night rendering and shadows | Screens, room strip and title use emissive materials with daylight-dependent intensity. The broadcast center uses the existing four hardware lights. The translucent panes are drawn after opaque geometry with depth testing on and depth writes disabled. The roof and the dish cast daytime shadows. [`drawFacilityGlass`](src/Facilities.cpp) · [`drawStadiumShadows`](src/Shadows.cpp) |
| Animation and reset | [`broadcastDishFrame` and `BroadcastDish`](src/Facilities.cpp) share the same pose for rendering and the projected rim proxy. The reflector is compiled once in its local frame. The zone updates elapsed time from `Frame::time` and resets it to zero on **F8**. |

### Dish geometry and animation

The frame hierarchy is **plot → building → mast pivot → yaw → local tilt → reflector and feed**. In assigned-plot metres the mast pivot is `(61.55, 4.86, −40.05)`. For elapsed seconds `t`, yaw is `48 sin(0.27t)°` and tilt about the yaw frame’s local X axis is `59 + 10 sin(0.41t)°`. Reset sets `t = 0`. The fixed public door retains its explicit 65° off-center hinge rotation.

The reflector samples the profile `y = 0.29(r/1.02)²` at radii `0, 0.255, 0.510, 0.765, 1.020 m` and rotates it in 16 angular steps. Its smooth normal before normalization is `(−2·0.29 x/1.02², 1, −2·0.29 z/1.02²)`. The face has 112 triangles and the closing back cone has 16. The feed and mast use separate geometry. At reset the rim point `(1.02, 0.29, 0)` becomes approximately `(62.570, 5.009, −39.801)` in plot coordinates after local X tilt and mast translation. The projected shadow uses eight rim samples transformed by this same frame.

Codex assisted with the building, van, flag atlas, validation harnesses, screenshot captures and documentation. The supplied Bayern image was used as authored; the German flag uses procedural black, red and gold bands. The previous phase screenshots and calculations remain in the archive.

### Current comparison captures

Each pair uses the same camera pose. The normal, mipmap and ambient comparisons use scratch renderer variants that change one setting per pair. The checked release build uses smooth reflector normals, mipmapped procedural paving and nonzero ambient for each custom light.

| Comparison | First capture | Second capture |
| --- | --- | --- |
| Dish normals | [Face normals](report/current/dish-flat.jpg) | [Smooth vertex normals](report/current/dish-smooth.jpg) |
| Oblique road and paving | [Mipmaps disabled](report/current/paving-no-mips.jpg) | [Mipmaps enabled](report/current/paving-mips.jpg) |
| Nighttime custom ambient | [Team ambient disabled](report/current/ambient-off.jpg) | [Team ambient enabled](report/current/ambient-on.jpg) |
| Sun shadows five city hours apart | [10:00](report/current/shadows-morning.jpg) | [15:00](report/current/shadows-afternoon.jpg) |
| Broadcast Center day and night | [12:00](report/current/broadcast-day.jpg) | [20:30](report/current/broadcast-night.jpg) |

The [current overhead view](report/current/plot-plan.jpg) complements the labeled Phase 1 plan. The [normal overlay](report/current/broadcast-normals.jpg) was captured in the viewer after pressing **H**. The [F8 frame](report/current/broadcast-reset.jpg) shows the dish at its reset pose after exercising the viewer controls. The original comparison archive stays above for its historical checkpoints. For live defense, use the current floodlight settings in the light table and repeat the landmark shadow-marker and three-material viewpoint demonstrations on the integrated build.

## Current validation

| Check on the integrated branch | Result |
| --- | --- |
| Official CityLab Release checker | PASS, zero failures, warnings or lint errors |
| Official checker vertices and mean draw | 96,438 vertices, 5.16 ms mean in the final release check |
| Full-day regression | 99,699 peak vertices at 18:54 with the tunnel hood, curve overlay and celebration active |
| Lights, textures and colliders | 0 by day / 4 at night, 16 / 16 textures, 399 / 400 colliders |
| Team folder including evidence | 14.9 MB of 15 MB |
| Gate, bounds and moving geometry | Passed |
| Walking | Four portals, both elevated north floors, player tunnel, ticket office, fan shop, parking and the route from the service lane into the technical bay |
| Animation | Match outcomes, handoffs, score, net response and reset at 10, 60 and 125 Hz. Parking, crane and Spidercam regressions passed. |
| 20 × 20 m footprint evidence | A conservative 0.25 m point sweep over the current stadium, lane and building reservations, paths, beds and walks found a designed point in every square. The uniform base lawn was excluded. |

The full-day sweep is a sampled worst-case check. It leaves 301 vertices below the hard cap in the measured configuration. Rubric judgments such as realism, visual hierarchy, and original-work attribution remain subject to course review.
