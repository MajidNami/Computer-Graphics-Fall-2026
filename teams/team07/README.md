# Team 07 · Twin Office Towers

**Paper After Hours** · Office Tower · CO-1 · 80 × 100 m

![The plaza from the main path, with the North and South lobbies, crane and passing light](report/walknight.jpg)

| Name | Student ID | GitHub |
|---|---|---|
| Moein Enayati | 40231039 | moeinEN |
| Amirhossein Aghighi | 40231038 | AmirhosseinAghighi |

The first floor sells paper. On the second, rain falls beyond a station bench. Two flights higher, a sword glows in a bonfire. On the fifth, green code runs down the walls. Outside, a sheet of paper becomes a flying courier and a folded crane turns above eight jets of water. The courier connects the offices to the parked executive jet. At night its blue light crosses the brass lines of the walkway. Cool window bays identify the North Tower on the left and amber bays identify the South Tower on the right.

## Visit

From the repository root, run `python3 tools/citylab.py run team07 --walk --time 20:30`. Walk through the city's sign and climb the wide steps. For a clear view of both entrances, stop on the top landing. The left stair lights lead to North, the right ones to South. At street level the B1 door to the left opens into the maze. Follow the exit signs to come back through the same door.

| Key inside CO-1 | Action |
|---|---|
| F | Use the nearest marked object on your floor. A small prompt appears on the object when you are close enough. |
| L | Fold or reopen the four South Tower sunshades. Press again during travel to reverse. |
| B | Show the cyan courier route, orange controls and pink midpoint of the first arc. |
| N | Show green normals on the aircraft, folded paper, basin and canopies. |
| P | Start or stop the 40 s ride from inside the jet. Leaving the cabin also ends the ride. |
| 1 | Mark the +x wing vertex, canopy midpoints and in-bounds projected tower corners. |
| 2 | Swap the shade's hinge translation and rotation for the transform experiment. |
| 3 / 4 / 5 | Toggle face normals on curved surfaces, base-level paving filtering, or removal of local ambient light. |
| 6 | Cycle courier spotlight through normal, tilted, narrow and concentrated settings. |
| F6 / F7 | Pause the city clock or advance an hour. The mechanical animations keep running. |
| F8 | Reset motion, random seed, ride, interactions and comparison keys. |
| F9 / F10 / F12 | Change camera mode, hide the HUD or save a screenshot. |

Use the marked steps on the jet's left side to board. The cabin and its colliders stay still as the local scenery moves past. The left tower retains its open, unfurnished floors. Both have six switchback climbs. The right tower's directory reads from the lobby upward.

| Floor | Interior | Things to try with F |
|---|---|---|
| 1 | [Dunder Mifflin](report/scranton.jpg) | Turn left off the stairs through the doorway. Raise Michael’s blinds, [poke the jelly](report/prank.jpg) between the sales monitors, or [print the sales chart](report/copier.jpg) at the copier under the clock. |
| 2 | [Hollow Knight](report/tears.jpg) | Ring the station bell by the entrance to send ripples through the air. Rest at the bench to release a spiral of light. Both effects are visual. |
| 3 | [Portal](report/phase-lab.jpg) | Approach the red button to power the circuit. Lock it to [levitate the cube](report/lifted.jpg) while you walk away. Press again to lower the cube. The fields are visual effects. |
| 4 | [Dark Souls I](report/shrine.jpg) | Approach the sword to [kindle the bonfire](report/kindled.jpg). Press again to bring the flames back down. |
| 5 | [The Matrix](report/relay.jpg) | Stand to the left or right of the terminal to pick the red or blue capsule. The code changes colour and direction. Choose the same one again to clear it. |
| 6 | [Luna Residence](report/projector.jpg) | Walk to the telescope by the far window and [zoom in on the moon](report/lunar.jpg). Press again to return to the wide view. |

### Inside the South Tower

| Scranton reception | Jim and Dwight’s desks | Michael’s office |
|---|---|---|
| ![Reception and teapot](report/scranton.jpg) | ![Solitaire and the stapler prank](report/bullpen.jpg) | ![Dundies and the office painting](report/manager.jpg) |

| City of Tears | Test chamber | Firelink Shrine |
|---|---|---|
| ![Bench and lanterns](report/tears.jpg) | ![Cube and proximity switch](report/phase-lab.jpg) | ![Sword and bonfire](report/shrine.jpg) |

| The Matrix | Luna Residence |
|---|---|
| ![Code curtains](report/relay.jpg) | ![Night City from the telescope](report/projector.jpg) |

At the [1725 entrance](report/south.jpg), the tenant board and concrete panels identify Scranton Business Park. The canopy, upper floors and stairs retain the twin-tower structure. The branch layout adapts the supplied model and [RoomSketcher floor plan](https://www.roomsketcher.com/blog/american-the-office-floor-plan/) to the available floor plate. Pam’s curved counter faces the waiting area. Michael’s office and the conference room line the aisle past two groups of sales desks. Follow it to the kitchen and the smaller annex. Look for the candy bowl, turquoise teapot, Dundies, World’s Best Boss mug, parking-lot painting and birthday banner.

`Interactions::update` checks height and horizontal distance, then selects the nearest object. `onKey` handles F. The timers advance in seconds and F8 clears them along with the switch and telescope settings. The clock above the copier follows the city clock. All prompts use the existing directory texture and remain in world space.

`Sanctuaries.cpp` builds stone arches from strips with separate front, back and underside normals. The panoramas are on recessed planes behind the columns. Rain, the swinging lamps, bell clapper, embers and fire flicker follow `frame.time`. The glowing motes use small camera-facing quads with additive blending and depth writes off. Translucent pools and textured floor reflections approximate local illumination. The exterior keeps its four city light slots. From the stairs the renderer omits small objects on neighbouring floors to stay within the vertex budget.

## Phase 1 · Build the plot

| Street gate at eye height | Plan from above | [South entrance](report/south.jpg) |
|---|---|---|
| ![Gate](report/gate-day.jpg) | ![Aerial view](report/air.jpg) | ![Right tower canopy](report/south.jpg) |

The model uses metres, with +z toward the street. The raised plaza at y = 2.94 lets the walker explore B1 while keeping both roofs below the city limit. The towers' narrow ribs and single antenna reference the original World Trade Center. The upper shells are opaque. Inside, the floor and the stair landings determine which rooms need drawing.

```text
              rear gardens and crossing paths       −z
       ┌────────────────────────────────────────┐
       │  trees     NORTH                       │
       │           antenna       SOUTH          │
       │             ↓        paper offices     │
       │         paved court       ↓            │
       │  seats     ┌─────────┬──────────┐      │
       │   crane    │ central │  seats   │      │
       │  fountain ─┤  walk   ├── stairs → jet  │
       │            │         │          apron  │
       ├──── B1 ────┴─ steps ─┴─────────────────┤
       └──────────────  gate  ──────────────────┘
             street at y = 0                       +z
```

| Requirement | Result and implementation in `src/` |
|---|---|
| Ground and routes | `Garden.cpp · drawGarden` splits the lawns with cross paths, paved courts, 17 planted trees and an apron. `LowerLevel.cpp · drawPodium` connects the street. |
| Three main models | Two 16 m square towers with seven accessible levels, roofs at 35.81 and 35.64 m, and a jet with hull, two wings, tail, two engines, three gear sets, stairs and cabin. See `Towers.cpp · drawTower` and `Aircraft.cpp · drawAircraft`. |
| Landmark | The crane reaches 7.05 m above the plaza. Mast, body, tail, neck, beak, two shoulders and two tips are visible from the approach. See `Paper.cpp · crane`. |
| Transforms | `Geometry.h · drawBlock` places and scales unit boxes for fascia, handrails and seats. Stair rails use X or Z rotation. |
| Two off-centre pivots | `Garden.cpp · bench` tilts each backrest −12° about its lower rail. `Towers.cpp · shades` rotates about the top hinge. Both code paths mark T(p), R and T(−p). |
| Reuse | `Garden.cpp` instances 17 trees with changing scale and yaw, seven benches facing three directions and ten rotated bollards. |
| Two closed handmade shapes | `Aircraft.cpp · drawWing` joins four airfoil profiles with 12 side quads and two end caps. `drawTail` closes the swept fin with four sides and two caps. Each paper fold in `Paper.cpp` has four outward triangular faces. |
| Hierarchy | `Towers.cpp · drawTower → drawTowerFace` places four faces, nine panel rows per face and 18 independently coloured bays per row. Moving the tower root moves all children. |
| Integration | `OfficePlot.cpp · init/draw` and `Towers.cpp · compileSouthLists` cache the gardens, apron, aircraft exterior and static parts of the South Tower in display lists with a direct-draw fallback. `ScrantonOffice.cpp` builds the office with primitives and shared partition dimensions. No mesh file is loaded. |

### Transforms in the scene

Column vectors are multiplied from the right. For the tower skin, the tree of frames is

```text
T(tower position)
  ├─ T(0, floor × 3.34, 0) → desks, walls and landing features
  └─ Ry(side × 90°) T(0, 0, 8)
       └─ T(0, 3.34 + row × story, 0)
            └─ 18 pane quads at the bay offsets, z = 0.016
```

Here `story = (roofHeight − 3.34) / 10` describes exterior bands. The six walkable upper floors use 3.34 m spacing.

For an explicit vertex calculation, `Aircraft.cpp · sectionProfile` puts the leading corner of the outer wing section at local (8.07, 2.35, −2.99). Its offset from the station origin is (0, 0, 0). The station placement is evaluated in the vertex formula, and `drawAircraft` applies the translation on the matrix stack. On CO-1 the composite placement is

```text
M = T(0.273 × 80, 2.94, 0.234 × 100) T(8.07, 2.35, −2.99)
  = T(21.84, 2.94, 23.40) T(8.07, 2.35, −2.99)
M (0,0,0,1)ᵀ = (21.84+8.07, 2.94+2.35, 23.40−2.99, 1)ᵀ
              = (29.91, 5.29, 20.41, 1)ᵀ
```

The pink sphere on the [wingtip](report/wing.jpg) is drawn independently of the airfoil mesh. For the shade experiment let p = (0, .65, 0) and θ be the opening angle. The first shutter uses `T(12.48,2.94,−6) T(−5.9,4.95,8.16) T(p) Rx(−θ) T(−p)`. A slat then applies its local translation and nonuniform box scale. The normal order keeps p fixed. Swapping the first hinge translation with the rotation cancels the translations and swings the frame through the middle of the window.

| Hinge fixed | Key 2, centre fixed |
|---|---|
| ![Top hinge](report/hinge.jpg) | ![Reordered transforms](report/swapped.jpg) |

## Phase 2 · Animate the plot

All new outdoor motion uses `Motion.cpp · Motion::update`. Times are seconds, angles in the rotation calls are degrees. Coordinates below are relative to the plaza, so add 2.94 to y for plot coordinates.

| Requirement | Implementation |
|---|---|
| Six moving elements in three areas | Fountain terrace, entrance path, South façade and airspace. The table below counts each group of copies once. |
| Three nested levels, two simultaneous joints | `Paper.cpp · crane` turns the body through 94°, shoulders through 68° and tips through 46°. |
| Two eased movements | `Towers.cpp · shades` uses a keyed 1.65 s rotation. `maintenanceLift` uses the timed 12 s strokes in [lift.txt](assets/lift.txt). |
| Closed C1 path | `Motion.cpp · init/fly/drawRoute` builds six cubics, about 125.20 m. `Paper.cpp · drawCourier` aligns the nose to the derivative. Press B. |
| Particle system | `Motion.cpp · emit/spray` updates 256 live drops with wind and gravity. `Paper.cpp · jetSpray` changes colour and length with age. |
| Continuity and reset | `OfficePlot.cpp · reset` restores the Phase 1 ride and all controls. `Motion::reset` seeds the spray and sets the starting pose. The host resets the shared elapsed time. |

| Element and role | Motion and trigger | Animation principle |
|---|---|---|
| Plaza crane, rotating public artwork | Always on, 16 s turn and 4 s wing stroke | Wingtip follows the shoulder with a delay, so the two folds flex in sequence. |
| Fountain jets around the mast | Eight nozzles, 6.1–7.2 m/s, continuous | Gravity bends each arc. Shortening strokes break up the water near impact. |
| Four hanging Team 07 banners | Always on, 9° amplitude and 4.8 s period | A phase offset of .94 radians per banner carries the breeze down the path. |
| South office shades | L, 0–76° about each top hinge | Slow start and stop, with continuous position on reversal. |
| Window maintenance cradle | Automatic, y = 8–27 m, two 4 s pauses | The cables shorten exactly as the platform rises. The pause suggests a work stop. |
| Paper courier between offices and apron | Continuous loop at 7 m/s, one lap in about 17.89 s | Curved flight, tangent-aligned body and a night spotlight travelling with it. |
| Passenger experience | P in the cabin, 40 s | `Aircraft.cpp · flyover` accelerates the runway and eases the climb and descent, coordinated with the cabin display. |

### Kinetic sculpture

```text
T(−12, 0, 17)                       basin and mast
  T(0, 4.5, 0) Ry(12 + 47 sin(2πt/16))       body
    T(.43s, 0, .2) Rz(s(18 + 34 sin(2πt/4)))       shoulder
      T(2.12s, 0, .24) R(axis, s(8 + 23 sin(2πt/4 − .8)))   tip
```

Here s is −1 or +1. The wrist axis (0, .24, −1.57) runs along the shared crease, keeping the two corners joined. The final tip position follows from the parent matrices.

| At 0.02 s | At 1 s | Fountain spray |
|---|---|---|
| ![Crane opening](report/crane-a.jpg) | ![Crane raised](report/crane-b.jpg) | ![Drops](report/spray.jpg) |

### Easing and keyframes

For a transition of duration D, `u = clamp(elapsed/D, 0, 1)`, `E(u) = 3u² − 2u³` and `value = from + (to − from) E(u)`. The derivative `6u(1 − u)` is zero at both endpoints. When L reverses a shade, the next update saves its current angle as the new start. The cradle uses five (time, height) pairs, (0,8), (12,27), (16,27), (28,8), (32,8). The two equal-height intervals hold the car. Editing the text file and restarting reloads the timings through `ctx.assetPath`. Invalid or non-looping data parks it at 8 m and logs a warning.

### Courier mathematics

![B shows the curve, control polygon, control points and midpoint](report/curve.jpg)

Each row starts at K and ends at the next row's K, wrapping at the bottom. The final column gives the derivative **at K**, computed both as three times the incoming handle difference and three times the outgoing difference. The table rounds coordinates displayed as decimals.

| K | First control | Second control | Incoming = outgoing |
|---|---|---|---|
| (0,10,31) | (−7,9.8333,31.6667) | (−14,12.6667,31.6667) | (−21,−.5,2) |
| (−18,13,28) | (−22,13.3333,24.3333) | (−26,12.5,12.8333) | (−12,1,−11) |
| (−24,12,9) | (−22,11.5,5.1667) | (−12.5,10,5) | (6,−1.5,−11.5) |
| (−6,10,5) | (.5,10,5) | (10,11.3333,5.8333) | (19.5,0,0) |
| (15,12,9) | (20,12.6667,12.1667) | (26.5,14.3333,20.3333) | (15,2,9.5) |
| (24,14,24) | (21.5,13.6667,27.6667) | (7,10.1667,30.3333) | (−7.5,−1,11) |

For uniform Catmull–Rom the tangent at Kᵢ is (Kᵢ₊₁ − Kᵢ₋₁)/2. The first Bézier handle is Kᵢ plus one third of that tangent. The second is Kᵢ₊₁ minus one third of its tangent. On arc zero these are (0,10,31) + (−42,−1,4)/6 and (−18,13,28) − (−24,2,−22)/6. At the loop closure the incoming tangent is 3[(0,10,31) − (7,61/6,91/3)] = (−21,−.5,2), equal to the outgoing tangent. The same construction gives all six C1 joins above.

De Casteljau at u = .5 takes pairwise averages of the first row's four points.

```text
First pass   (−3.5,9.9167,31.3333)   (−10.5,11.25,31.6667)   (−16,12.8333,29.8333)
Second pass  (−7,10.5833,31.5)       (−13.25,12.0417,30.75)
B(.5)        (−10.125,11.3125,31.125)
```

The pink sphere uses the independent Bernstein evaluation in `Cubic::point`. A uniform parameter step over one 17.89 s lap gives speeds of about 4.39–10.33 m/s over 384 chords. Instead, the code stores their cumulative lengths once. It finds `7t mod length` with binary search and interpolates within that chord to recover u. The final point and derivative come from the cubic. For unit tangent D, `Ry(atan2(Dx,Dz)) Rx(−asin(Dy))` aims local +z along D.

### Droplet calculation

A new drop starts .64 m above the plaza on a radius of 1.22 m. The emitter chooses one of eight azimuths, adds a uniform deviation within ±.09 radians, tilts .12–.17 radians from vertical and chooses speed 6.1–7.2 m/s and life 1.38–1.50 s. It recycles a drop at expiry or on reaching the water at .55 m. The colour moves from blue to white. The initial two seconds of simulation distribute the seeded drops over their arcs.

Forward Euler uses `p' = p + hv` then `v' = v + h(.46,−9.81,0)`. For a sample from the +x nozzle, start with p = (1.22,.64,0), v = (1,6.5,0). Two hand steps at the assignment's h = .1 give

| Time | Position | Velocity |
|---|---|---|
| .1 | (1.32,1.29,0) | (1.046,5.519,0) |
| .2 | (1.4246,1.8419,0) | (1.092,4.538,0) |

The running simulation accumulates `frame.dt` and uses h = 1/120 s to limit integration error. Substituting n = 24 into `pₙ = p₀ + nhv₀ + n(n−1)h²a/2` gives (1.42882,1.75198,0) at .2 s with the same final velocity. The smaller steps incorporate gravity into position sooner.

## Phase 3 · Light the plot

| Day | Night |
|---|---|
| ![Plaza by day](report/day.jpg) | ![Same position at night](report/night.jpg) |

| Requirement | Implementation |
|---|---|
| Unit normals and display | `Aircraft.cpp · quad` and `Paper.cpp · fold` compute cross products for sharp edges. `Paper.cpp · drawMesh` uses smooth vertex normals. N draws 29 cm green lines. |
| Two curved surfaces | `Paper.cpp · rim` rotates eight points through 48 steps. `sheet` evaluates two joined bicubic patches, each with 12 × 12 cells. |
| Point and moving lights | `Lighting.cpp · illuminate` sets three point sources and a travelling spotlight. The checker sees zero local lights in full daylight and four at night. |
| Ambient light | `Lighting.cpp · light` gives each local source 19% of its diffuse RGB as ambient. Key 5 disables only this contribution for comparison. |
| Night legibility | `LowerLevel.cpp · drawPodium` marks the stair edges. `Garden.cpp · drawPromenade` outlines the route. `Towers.cpp` lights door frames, canopies, crowns and occupied windows. The terrace lantern lights a 1.25 m paving grid. |
| Four finishes | `Geometry.h · material` sets specular colour, shininess and emission. Compare the paving, wooden benches and curved metal rim. |
| Shadows | `Lighting.cpp · drawShadows` follows the sun for both towers, aircraft and courier, and the terrace lantern for two benches after dusk. |
| Texture placement and filtering | `Interiors.cpp · Finishes::init`, `CellConcrete.cpp` and `OfficePlot.cpp · init` create or load 16 textures. `Garden.cpp · pavement` and `Paper.cpp · drawMesh` supply metric and parametric UVs. |
| Continuity | `addTowerColliders`, `addAircraftColliders`, `addPodiumColliders`, `addScrantonColliders` and `addGardenColliders` share the walking space. Local material, blend and texture changes are scoped. CityLab restores the zone lights. |

| Gate at night, eye height | Green vertex normals | Three finishes | Lantern shadows |
|---|---|---|---|
| ![Night approach](report/gate-night.jpg) | ![Normals](report/normals.jpg) | ![Stone, cedar and metal](report/materials.jpg) | ![Seat shadows](report/bench.jpg) |

### Lights and materials

Let N = 1 − `frame.daylight`. Each source is enabled when N > 0, and has diffuse RGB D = tint × intensity × N, ambient RGB .19D and specular RGB .86D. The sources are positioned under the podium translation before drawing receivers. Positions in the following table are relative to the plaza. The last column gives `1/√q` because `1/(1 + qd²) = .5` there. This is the distance term alone for the spotlight.

| Light and attachment | Position | Tint × intensity | Constant, linear, quadratic | Half distance |
|---|---|---|---|---|
| 1 · point, left banner lantern | (−5.4,5.6,13) | (1,.70,.37) × 2.3 | 1,0,.036 | 5.27 m |
| 2 · point, North canopy | (−12.48,2.78,−6.67) | (.40,.81,1) × 1.8 | 1,0,.070 | 3.78 m |
| 3 · point, South canopy | (12.48,2.78,4.33) | (1,.68,.34) × 1.8 | 1,0,.070 | 3.78 m |
| 4 · spot, paper courier | Current B(u), starts at (0,10,31) | (.22,.76,1) × 4.3 | 1,0,.017 | 7.67 m |

The camera sees the spot pass over the paving as the plane flies by. Key 6 changes one parameter at a time, always relative to the first setting. The default direction is (0,−1,0), cutoff 29° and exponent 5. Tilting toward +x shifts the pool. Narrowing the cutoff shrinks its boundary. Increasing the exponent dims the outer part inside the same cone.

| Moving light, default | Direction (.46,−1,0) | Cutoff 14° | Exponent 64 |
|---|---|---|---|
| ![Courier light](report/spot.jpg) | ![Tilted](report/aim.jpg) | ![Narrower cone](report/cone.jpg) | ![Concentrated centre](report/focus.jpg) |

| Local ambient on | Local ambient off |
|---|---|
| ![Bounce at night](report/ambient.jpg) | ![Direct only](report/direct.jpg) |

`GL_COLOR_MATERIAL` sets equal ambient and diffuse RGB. In the table a single specular number applies to all three channels. The pavement's red reflectance .66 is three times the apron's .22. The dark feet under the benches, broad highlights on wood and sharper glint on bronze share the same sun.

| Finish and use | Ambient = diffuse | Specular | Shininess | Emission |
|---|---|---|---|---|
| Matte paving | (.66,.64,.57) | 0 | 0 | 0 |
| Matte asphalt | (.22,.25,.26) | 0 | 0 | 0 |
| Satin cedar | (.54,.29,.14) | .38 | 14 | 0 |
| Polished bronze rim | (.86,.43,.12) | .94 | 88 | .09 N × (1,.59,.19) |
| Satin lamp lens | (.66,.64,.57) | .38 | 14 | N × (1,.59,.19) |
| Satin water | (.055,.39,.50) | .38 | 14 | .29 N × (.12,.82,1) |
| Lit window bays | Blue-grey gradient set in `drawTowerFace` | .38 | 14 | N × (.59 + .094 × (row mod 4)) × North (.56,.85,1) or South (1,.71,.34) |

### A lit vertex by hand

A paving cell in `Garden.cpp` begins at P = (−6,.022,12.5). Its edges to the second and fourth submitted vertices are (1.25,0,0) and (0,0,−1.25). Their cross product is (0,1.5625,0), giving n = (0,1,0). For light 1 at full night the vector toward the source is (.6,5.578,.5), length 5.6324. Thus max(n·L,0) = 5.578/5.6324 = .99034 and attenuation f = 1/(1+.036 × 5.6324²) = .46684.

With paving colour C = (.66,.64,.57) and D = (2.3,1.61,.851), componentwise products give ambient `f × C × .19D = (.13465,.09140,.04303)` and diffuse `f × C × D × .99034 = (.70182,.47638,.22426)`. Their sum is (.83647,.56778,.26729) before texture modulation, other lights and clamping.

### Folded roofs and turned bronze

The fountain profile uses (radius, height) in metres, in this order.

```text
(3.74,0) (3.82,.12) (3.83,.38) (3.96,.51)
(3.92,.64) (3.73,.68) (3.56,.62) (3.54,.51)
```

For angle θ = 2πi/48, `Ry(θ)(r,y,0) = (r cosθ,y,−r sinθ)`. With profile difference (Δr,Δy), the normal is the unit vector along (Δy cosθ,−Δr,−Δy sinθ). The last column uses the exact first angle. There are 384 distinct positions, 392 grid entries including the seam, 672 triangles and 2,016 submitted triangle corners. The ring has a separate water disk. Press 3 to compare a constant cross product per triangle with the profile normals.

| Face normals | Vertex normals |
|---|---|
| ![Faceted rim](report/flat.jpg) | ![Smooth rim](report/rim.jpg) |

The entrance roof starts at each tower's front wall. Each cell below is a control point (x,y,z) in that frame. Rows 0–3 form the first patch and 3–6 the second.

| Row | v₀ | v₁ | v₂ | v₃ |
|---|---|---|---|---|
| 0 | (−4.5,3.47,0) | (−4.5,3.40,1.2) | (−4.5,3.72,2.4) | (−4.5,3.96,3.6) |
| 1 | (−3,2.59,0) | (−3,2.48,1.2) | (−3,2.71,2.4) | (−3,2.83,3.6) |
| 2 | (−1.5,3.78,0) | (−1.5,3.55,1.2) | (−1.5,3.85,2.4) | (−1.5,4,3.6) |
| 3 | (0,3.78,0) | (0,3.55,1.2) | (0,3.85,2.4) | (0,4,3.6) |
| 4 | (1.5,3.78,0) | (1.5,3.55,1.2) | (1.5,3.85,2.4) | (1.5,4,3.6) |
| 5 | (3,2.59,0) | (3,2.48,1.2) | (3,2.71,2.4) | (3,2.83,3.6) |
| 6 | (4.5,3.47,0) | (4.5,3.40,1.2) | (4.5,3.72,2.4) | (4.5,3.96,3.6) |

Row 3 is shared. For all four columns j, `P₃ⱼ − P₂ⱼ = P₄ⱼ − P₃ⱼ = (1.5,0,0)`. Both cross-boundary derivatives are (4.5,0,0), so the join is C1. The upward normal is normalize(Sᵥ × Sᵤ) because u increases along x and v along z.

At .5, cubic Bernstein weights are (1,3,3,1)/8. Averaging the first four rows across v gives heights 3.59875, 2.62375, 3.7475, 3.7475. The same weighted average across u gives 3.3075. The linear x and z coordinates give **S(.5,.5) = (−2.25,3.3075,1.8)**. At South, adding (12.48,2.94,2) yields (10.23,6.2475,3.8), shown by the [pink marker on the canopy](report/patch.jpg).

### Shadow geometry

`Lighting.cpp` projects onto the flat receiver at h = .044 above the plaza, just above paving and trim. For a vertex P and unit plot-local sun direction S, the shadow is `P − (P.y − h) S/S.y`. It fades near the horizon and disappears for S.y ≤ 0. At night use `S = lamp − P` for every vertex, with h unchanged. The two bench silhouettes therefore spread away from their lantern. The courier outline follows its current tangent frame. Polygons are clipped against all four bounds before drawing with translucent blue-black and depth writes off.

At noon CO-1 faces 180°, so S ≈ (0,.906308,−.422618). In plot coordinates the North front-right roof corner is (−4.48,35.81,−9) and the receiver height is 2.984. Its projected z is −9 + (35.81−2.984) × .422618/.906308 = 6.307. Press 1 to see the [corner at (−4.48,2.984,6.307)](report/shadow-alt.jpg). Near the horizon a projected corner may fall outside the plot, in which case its marker is hidden.

| 10:00 | 15:00 |
|---|---|
| ![Morning shadows](report/morning.jpg) | ![Afternoon shadows](report/afternoon.jpg) |

The shadows approximate silhouettes. The aircraft uses its body and wings, the towers use their main envelopes and the benches use seats and backs. They cover flat ground only. Overlapping translucent shadows can darken twice. The method does not model self-shadowing, reflections or cast shadows on walls.

### Textures and glazing

All active images are original project artwork or generated from code as listed below. No separate licence was supplied for the project artwork. All use trilinear mipmap minification and linear magnification. Repeating materials keep consistent spacing across adjacent faces. Bounded art is clamped to avoid opposite-edge bleed. The apartment and flight layers that scroll use repeat.

| Image or source | Pixels | Use and scale | Wrap |
|---|---|---|---|
| `levels.png` | 1024 × 1024 | 4 × 8 sign atlas for the lab, lifts, apartment, aircraft and lower floor | Clamp |
| `south.png` | 1024 × 1024 | 4 × 8 sheet for the 1.79 m directory, office props, banners and luminous particles | Clamp |
| `ashlar.jpg` | 1024 × 1024 | Stone walls and floors on levels 2 and 4, 2.4 m repeat | Repeat |
| `vistas.jpg` | 1024 × 1024 | Two stacked panoramas, 9.9 m per gallery, inset UVs to separate them | Clamp |
| `moonrise.png` | 1024 × 320 | Cropped across a 10.79 × 2.9 m window | Clamp |
| `neon-district.png` | 1024 × 320 | One scrolling skyline across the front pane, 1.18 across the side | Repeat |
| `onyx.png` | 512 × 512 | 2.4 m concourse floor repeat, 1.72 m on columns | Repeat |
| `stream.png` | 1024 × 1024 | About 4.17 × 4.22 m per code sheet | Repeat |
| `skyline.png` | 1024 × 512 | 32 × 16 m per cabin scenery face | Repeat |
| `Interiors.cpp · directoryAtlas` | 512 × 1024 | Two 4.16 m tower names and fourteen interaction prompts | Clamp |
| `pattern · Paper` | 512 × 512 | B1 wallpaper, 1.85 m across | Repeat |
| `pattern · Panel` | 512 × 512 | 2.4 m paving repeat with two 1.2 m tiles per axis. Canopy UV spans 4 × 2 repeats over 9 × 3.6 m in plan. | Repeat |
| `pattern · Ceiling` | 512 × 512 | 4.2 m fluorescent grid in B1, 2.4 m office ceiling | Repeat |
| `pattern · Carpet` | 512 × 512 | Office and B1, 2.4 m per repeat | Repeat |
| `pattern · Wood` | 512 × 512 | Office desks and apartment furniture, 1.5 m | Repeat |
| `CellConcrete.cpp · createCellConcrete` | 128 × 128 | Podium perimeter, 3 m | Repeat |

| Trilinear mipmaps | Linear base level only, key 4 |
|---|---|
| ![Filtered pavement](report/mip.jpg) | ![Base level](report/linear.jpg) |

Look at the distant seams in the full-size images. The mip chain averages fine lines as their projected size falls below a pixel. `drawFirstFloorFacade` draws interiors and opaque frames before the [recessed glass](report/glass.jpg). The panes use source alpha .21, one minus source alpha, depth tests on and depth writes off. The destination colour must already contain the room behind the glass for the blend to keep it visible. Distant windows use simpler opaque panes.

## Checks and contributions

Run `python3 tools/citylab.py lint team07` and `python3 tools/citylab.py check team07` from the repository root. The Linux software-rendered release build passed the 90-frame exterior check with no warnings. It drew 30,878 vertices and averaged 4.62 ms after the South Tower refit. The previous version drew 31,718 vertices and averaged 4.59 ms. Driver startup and machine load affect timing.

The separate South Tower check walks all six switchbacks and visits the sales desks, copier, manager’s office and kitchen. It exercises F at all ten targets and outside the building, then resets the zone. It samples 350 views across the lobby, stairs, interiors and façade edges, including a night pass with the diagnostic overlays enabled. The peak was 98,816 vertices. The plot uses 16 textures and 393 colliders.

After a Linux Makefiles build, use the same CityLab objects and a virtual display for this test.

```sh
c++ -O2 -std=c++17 -Icore -Isdk/cpp -Icore/external/glm \
  teams/team07/extras/south-check.cpp build/CMakeFiles/team07_zone.dir/teams/team07/src/*.cpp.o \
  build/libcitylab_core.a build/libcitylab_sdk.a -lGL -lX11 -o /tmp/team07-south-check
xvfb-run -a /tmp/team07-south-check
```

The motion check runs without opening a window. After a Linux build, run

```sh
c++ -std=c++17 -Iteams/team07/src -Isdk/cpp -Icore/external/glm \
  teams/team07/extras/motion-check.cpp teams/team07/src/Motion.cpp \
  build/libcitylab_sdk.a -lGL -o /tmp/team07-motion-check
/tmp/team07-motion-check
```

The test covers C1 continuity, lap speed, droplet bounds, restart, shade reversal, invalid lift data and equal elapsed time at two frame steps. The gallery includes CityLab screenshots and views of the active interactions rendered through the CityLab zone host. The comparison photographs are CityLab F12 captures saved as JPEGs. Matching pairs use the same camera and simulation time.

| Contributor | Scope |
|---|---|
| Moein Enayati | Right / South Tower, original themed-floor work and project direction for the extension. |
| Amirhossein Aghighi | Left / North Tower. The interior floor plates remain available for his design. |
| OpenAI Codex | Assisted with the Phase 1 geometry and performance revisions, replacement office, Phase 2 and 3 implementation, tests, calculation checks, screenshot automation and report. |

## Sources and licences

The interiors are original designs inspired by *The Office*, *Hollow Knight*, *Portal*, *Dark Souls*, *The Matrix*, *Cyberpunk: Edgerunners* and the Backrooms. See [South Tower artwork and generation prompts](assets/README.md) for the original graphics in `south.png` and the ImageGen textures in `ashlar.jpg` and `vistas.jpg`. The signs and terminal graphics in `levels.png`, the apartment panorama in `moonrise.png` and `neon-district.png`, and the flight backdrop in `skyline.png` are original artwork generated for the fixed-function renderer. The concourse uses original procedurally generated marble in `onyx.png` and a tiled glyph sheet in `stream.png`. The lettering uses DejaVu Sans, DejaVu Serif and DejaVu Sans Mono. The wallpaper, panel seams, concrete and fluorescent ceiling patterns are generated in code.

The tower shells use original OpenGL geometry. The Scranton entrance draws on [the filming location exterior](https://fotospot.com/guides/must-visit-la-sitcom-locations). Architectural references include the [National September 11 Memorial & Museum’s World Trade Center history](https://www.911memorial.org/learn/resources/world-trade-center-history), [behind-the-scenes footage of the set for *The Platform*](https://www.youtube.com/watch?v=pqVz1A9ZKoU), [Jeff Beck’s Scranton set drawings](https://www.officetally.com/the-office-blueprints), [RoomSketcher’s floor plan](https://www.roomsketcher.com/blog/american-the-office-floor-plan/), and [photos of the official *Office Experience* recreation](https://www.timeout.com/chicago/news/take-a-look-inside-of-the-office-experience-pop-up-in-chicago-101421).

The original `scranton-floor.txt` was converted from the supplied `dunder.skp`, credited to “d man”. The three `scranton-model-*.jpg` images came from the same file. They have no separate licence statement. These original files remain in the folder for provenance. The active office uses hand-built OpenGL geometry, generated textures and project signs. It loads none of the four supplied files.
