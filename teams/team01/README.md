# team01 · Observatory & Planetarium

| Name | Student ID | GitHub login |
| --- | --- | --- |
| ali mohammadi | 40231048 | 0alimo0 |
| elnaz baharvand | 40231009 | blep555 |

**Plot CU-1 · Culture & Education · 80 × 100 m.** From the street gate, the promenade passes between a solar system garden and a constellation court. The pale observatory and dark blue planetarium anchor the campus. The path between them leads to an open stargazing pavilion, and the rear loop connects two outdoor telescopes. Bronze, blue and stone repeat throughout the site, from the sundial and plaza furniture to the two domes.

![Labeled plan of the astronomy campus](report/campus-map.png)

## Phase 1 requirements

| Brief requirement | What to inspect |
| --- | --- |
| Entire plot designed, with paths to the main structures and no uniform empty 20 × 20 m lawn | The central walk, cross paths and perimeter loop divide the grounds. The two courtyards, three structures, two pads and 20 planted islands occupy the spaces between the paths. See `Site.cpp` → `drawCampusPaths` and `Grounds.cpp` → `drawPlantings`. |
| Three themed structures with at least eight parts each, including one over 8 m | The observatory has two 12-window rings, a dome and a telescope. The planetarium has six distinct shell and foyer elements before counting its fascia, windows, dome or theater. The pavilion has a plinth, folded roof, six column assemblies, two beams and a marked meridian. See `drawBuilding`, `drawPlanetarium` and `drawMeridianPavilion`. |
| Street-visible landmark, at least 4 m tall and five parts | The solar system sculpture reaches approximately 12.7 m above its terrace at the top of Neptune’s orbit and has a stepped pedestal, a Sun, eight planets, eight orbit rings and three support spokes. The gate, aerial and solar garden captures show the enlarged sculpture; the labeled concept plan predates this refinement. See `Site.cpp` → `drawSolarSystemSculpture`. |
| Translation, rotation and nonuniform scaling in at least three components | The seat banks translate each seat to a tier, vary its heading by position and vary its width by row. All 40 seats use nonuniform scale. Further examples are the tree silhouettes, Earth exhibit and observatory tube. The planetarium shade and telescope tilt about X. |
| Two off-center pivots | `Observatory.cpp` → `drawEntrance` turns the door about the hinge at `(-0.84, 0, 0)` in door-local coordinates. `Planetarium.cpp` → `drawLobby` tilts the shade about its upper edge at `(0, 0.55, 0)`. Both mark `T(p)`, `R` and `T(-p)` in code. |
| Three original reusable assemblies with at least five instances each | 24 observatory window assemblies in two rotated rings, 40 multi-part theater seats with varied rotation and scale, and 30+ multi-part trees with varied scale and heading. Each assembly is defined in one function. |
| Two closed hand-built meshes, at least one with ten faces | The chamfered shade has ten faces. The planetarium dome is a closed two-surface shell with its base annulus joining the two skins. The pavilion also has a closed folded roof with upper panels, soffit, fascia and end caps. See `drawShadePanel`, `drawDome` and `drawPavilionRoof`. |
| Three nested coordinate frames and at least 12 leaves | The observatory → window ring → individual window hierarchy has 12 independently placed windows per ring. Every window contains a frame, glazing and mullion. The dome and telescope also inherit the parent placement. |

### Observatory coordinate tree

```text
Plot
└── Observatory     T(observatoryX, 0, observatoryZ)
    ├── Lower ring  T(0, 4.45, 0)
    │   └── Window i, i = 0…11  Ry(15° + 30°i) · T(0, 0, 15.63)
    │       ├── Frame    I
    │       ├── Glazing  T(0, 0, 0.23)
    │       └── Mullion  T(0, 0, 0.28)
    ├── Upper ring  T(0, 10.90, 0), same leaves with headings 30°i
    └── Telescope assembly  Ry(-35°), then local mount, pivot, tube tilt and scale
```

Changing the observatory placement in `PlotLayout` moves the drawing and its colliders together. The parent placement does not change the local window offsets. Use the same position data for the corresponding entrance path.

## Math in code

The planetarium shade is a solid chamfered panel. At plot CU-1, `drawPlanetarium` begins at **B = (20, 0, −18)**. In `drawShade` the local shade anchor is **A = (4.72, 3.03, 16.37)**, and its hinge point is **p = (0, 0.55, 0)**. For column vectors, the OpenGL call sequence yields

```text
M = T(B) · T(A) · T(p) · Rx(−30°) · T(−p)
```

The rightmost translation first takes the hinge to the local origin. The rotation tilts the panel around that origin, the next translation restores the hinge, and the two outer translations place it on the building and plot.

Take the visible lower corner **v = (1.31, −0.55, 0.065)** from the hand-built outline. Multiply one step at a time:

```text
v − p                      = (1.31, −1.10, 0.065)
Rx(−30°)(v − p)            = (1.31, −0.92012794, 0.60629165)
p + Rx(−30°)(v − p)        = (1.31, −0.37012794, 0.60629165)
A + p + Rx(−30°)(v − p)    = (6.03, 2.65987206, 16.97629165)
Mv                         = (26.03, 2.65987206, −1.02370835)
```

The orange marker is drawn from the hand-computed coordinates while the panel follows the transform sequence independently. Swapping `T(p)` and `R` puts both hinge translations next to each other, so they cancel. The alternate panel turns about its own origin instead of its upper edge. Its lower corner moves to approximately **(26.03, 2.58619, −1.29871)**. The marker stays on the intended hinge-correct position.

| Correct hinge order | Swapped order |
| --- | --- |
| ![Lower shade corner touching the orange marker](report/transform-pivot.png) | ![Lower shade corner displaced from the same marker](report/transform-swapped.png) |

| Key | Action |
| --- | --- |
| **M** | Show or hide the calculated vertex marker while focused on the plot. |
| **O** | Switch the planetarium shade between the correct and swapped transform orders. |
| **F8** | Reset the demonstration to the static Phase 1 view. |

## Campus views

| View | Capture |
| --- | --- |
| Visitor eye level at the main gate | [Gate](report/gate.png) |
| Plot and circulation from above | [Aerial](report/aerial.png) |
| Close-up of the solar system landmark and fountain | [Solar garden](report/solar-garden.png) |
| Star map and outdoor exhibit panels | [Constellation court](report/constellation-court.png) |
| Observatory interior | [Exhibit gallery](report/observatory-gallery.png) |
| Planetarium interior | [Theater seating](report/planetarium-theater.png) · [Constellation ceiling](report/planetarium-ceiling.png) |
| Rear covered stargazing area | [Meridian pavilion](report/meridian-pavilion.png) |

## Checks and next phases

The default scene is static. Run `python3 tools/citylab.py check team01` for current budget and bounds results. The submitted scene records **94,389 of 100,000 vertices** with the demonstration marker hidden. The static campus is compiled into one OpenGL display list in `MyZone.cpp`. On this machine the measured draw average dropped from 6.38 ms in the pre-cache check to 2.57 ms after caching, with the same vertex count. Route checks using CityLab's collision engine cover the gate and gallery, the theater stairs and center aisle, the solar garden and sundial, the constellation court, and the full rear loop.

Phase 2 will add time-based motion. Phase 3 will add lighting, materials and textures once their course briefs are published.

## Team contributions, sources and tools

- The team's starting repository contained the observatory exterior, telescope, boundary, paved approaches and solar garden.
- Codex assisted with the Phase 1 geometry, site layout, runtime checks, screenshots and this report. Confirm each member's individual contributions before submitting.
- The pale observatory dome uses the [Keck Maunakea Summit gallery](https://keckobservatory.org/maunakea-summit/) as a visual reference. The mesh was written in C++ and the report reproduces no Keck image.
- The constellations are schematic geometry drawn in the project. All photographs of the scene are original CityLab captures.

## Planetarium refinement

The existing theater and lobby have been extended with a static optical projector on the stage, a geometric entrance sign, a tabletop orbital exhibit and eleven acoustic wall panels. The two existing buildings, their layout, and the campus pathways remain unchanged.

- `src/PlanetariumDetails.h`: the projector has a pedestal, tilted optical head and seven repeated lens assemblies. The head frame is a child of the projector frame; each lens has its own local rotation and translation. The acoustic panel is reused eleven times with radial placement and varied height scaling.
- `src/Planetarium.cpp`: connects these assemblies to the existing planetarium, adds stage and projector collision boxes, closes the upper theater opening above the lobby roof and separates the overlapping lobby and theater floor heights by 0.02 m to prevent z-fighting.
- The entrance lettering is assembled from local geometric strokes, not textures or imported models. The orbital exhibit uses static tilted rings, a central sphere and small planet spheres.

| Updated view | Capture |
| --- | --- |
| Entrance facade | [Planetarium front](report/planetarium-front-updated.png) |
| Lobby exhibit | [Orbital exhibit](report/planetarium-lobby-updated.png) |
| Theater and optical projector | [Theater](report/planetarium-theater-updated.png) |
| Dome constellations | [Ceiling](report/planetarium-ceiling-updated.png) |

On the Windows development machine (Intel UHD Graphics 620), the post-refinement official check returned PASS with 0 failures and 0 warnings: 94,389 vertices, 163 colliders, 5.62 ms average draw time, and 90 frames without exceptions. The geometry is static, the plot bounds and entry checks pass, and lint reports no rule violation. Timing varies with machine load. The earlier display-list timing comparison above is historical.

The refinement used ChatGPT to assist with C++ geometry, integration, debugging, screenshot capture and documentation. Existing commits and authorship were preserved. Ali Mohammadi (0alimo0) authored the existing campus and initial planetarium implementation, including the enlarged solar sculpture. Elnaz Baharvand (blep555) requested and directed the AI-assisted planetarium refinement, integration, and validation described above. Both members should verify the contribution summary before submission.

The independent route test used CityLab CollisionWorld with the actual team-registered collision boxes. Six checks passed: gate to planetarium lobby and theater aisle, theater to gate, gate to observatory, promenade to pavilion, access to constellation court, and blocking entry into the projector collider. This tests team collision data, not a full manual walkthrough of every location.

## Phase 2 · Finding Cygnus

Start at CU-1. From the bronze floor mark in the constellation court (eye at plot-local **22, 1.70, 40.2**, facing −z), seven brass beads and split wing strokes align into the Northern Cross. Step sideways to separate the depths. In the planetarium, watch the same seven-star pattern appear on the existing dome. The design reuses the team's schematic Cygnus coordinates in Constellations.h.

**Quick tour.** Enter CU-1 and watch the observatory slit clear the objective. Walk to the bronze eye in the court and look through its brackets, then follow that pattern into the planetarium. The nineteen folded aurora blades stand on the right-hand lobby counter. Their violet and turquoise faces meet along a ridge, and a pale highlight travels from blade to blade. Take the central aisle and look up for one full 24-second projection. Finish in the observatory gallery at the comet chamber, then follow the instrument carrier along the rear boundary.

| Element | Action, timing and controls | Source |
|---|---|---|
| Entrance orrery | The eight planets model orbital motion in the tilted garden sculpture. From Mercury to Neptune their exhibition periods are 18, 28, 40, 52, 70, 90, 112 and 135 seconds. Each angle advances by 360° per period, with Saturn's ring following its parent. The orbits run continuously from arrival and reset with F8. | Site.cpp, drawOrbitingPlanets and MyZone.cpp, update |
| Observatory mount and barrel | Continuous 24 s tracking pass. Root heading −35° to +15°, child elevation axis tilts the tube 40° to 72° from vertical. The slit follows the mount. The objective traces an arc around the bearing. | Observatory.cpp, drawTracking |
| Shutters, telescoping objective and hinged rim vent | Press **V** while in the plot. Opening begins on arrival. The six-second sequence first separates the leaves, then extends the objective sleeve by 9.4 local metres and raises the tube. Closing retracts the sleeve before either leaf crosses the aperture. The rim vent pivots 58° around its lower edge. A second press restarts easing from its current angle. | Flight::toggle / drawTracking |
| Lobby aurora | Nineteen vanes lean ±5° about anchored feet, period 8 s, phase 2πi/18. The purple side and turquoise front read differently from the doorway and aisle. | PlanetariumDetails.h, drawAurora |
| Optical projector and sky scan | Head aims before the scan (anticipation). The scan moves from left to right at 4–10 s. Stars brighten as it passes. Links grow at 10–15 s, hold until 20 s and fade by 24 s. | drawTheaterShow, Flight::tilt |
| Instrument carrier | Asymmetric capsule follows the rear service rail at 2.4 m/s, nose aligned with the curve derivative. **B** shows the curve, control polygons and midpoint marker. | Flight.cpp and Exhibits.cpp |
| Comet chamber | Right rear exhibit in the observatory gallery. A steady jet releases 128 finite-life grains from the nucleus. | Flight::spawn / drawDust |

**F8** resets the planet orbits, time, aperture, rail distance, guides, phase-one demonstrations and seeded particles. Animation advances in update using frame.dt. Static geometry and five rigid tracking assemblies are cached separately. The optical show is visual. The course SDK exposes no sound playback interface.

### Mathematics and verification

All six rail segments have y=8 m, giving the carrier 1.27 m of clearance above the pavilion ridge. The cyclic stations in (x,z) are (−23,−46), (−14,−47), (14,−47), (23,−46), (14,−45), (−14,−45). For segment i from A to D, the handles are B=A+(D−previous)/6 and C=D−(next−A)/6. At each join the incoming and outgoing derivatives both equal half the vector between the adjacent stations. In station order those derivative pairs are **(0,−1), (18.5,−0.5), (18.5,0.5), (0,1), (−18.5,0.5), (−18.5,−0.5)**. This includes the closing seam.

Segment zero has controls (−23,−46), (−23,−46⅓), (−20⅙,−46⅚), (−14,−47). At t=½ the first midpoint row is (−23,−46⅙), (−21 7/12,−46 7/12), (−17 1/12,−46 11/12). The second row is (−22 7/24,−46⅜), (−19⅓,−46¾). The last midpoint is **(−20.8125,8,−46.5625)** in 3D, marked by the gold sphere in guide mode. Uniform parameter steps on this first segment would change the derivative magnitude from 1 to about 18.51; on the second segment the same parameter interval covers much more ground. The implemented alternative accumulates 64 chord lengths per segment, looks up travelled metres with binary search, and interpolates the parameter. Total sampled length **92.52 m**, lap time approximately **38.55 s**.

Both the flap and projector use E(u)=3u²−2u³ on [0,1]. E′(u)=6u−6u² vanishes at both ends. The projector angles are read at init from **assets/projector-tilt.txt** (seconds, degrees); edit an interior angle and relaunch without rebuilding. For the tracking hierarchy let k=(1−cos(2πt/24))/2. The barrel frame is **T(building) Ry(−35+50k) T(0,24.4,0) Rx(40+32k) S(1.28,1.32,1.28)**. This formula describes the fully deployed state. During stowage the tube tilts to 73° and the mount returns to −35°. The bearing is fixed to the rotating mount.

Particles use a seeded source. Initial velocity components in m/s are x in [0.34,0.72], y in [0.18,0.48], z=0.11 cos(random azimuth). Lifetime is 0.55–1.20 s. With a=(0.16,−0.58,0), each step uses explicit Euler p←p+vΔt (old velocity) and v←v+aΔt. An illustrative grain starting at the origin with v=(0.5,0.3,0) reaches p=(0.0500,0.0300,0), v=(0.516,0.242,0) after 0.1 s, then p=(0.1016,0.0542,0), v=(0.532,0.184,0) after 0.2 s. Radius decreases from 0.019 to 0.007 m. Expired grains recycle in place, carrying unused frame time into the new lifetime.

### Views and authorship

[Gate](report/p2-gate.png) · [Early tracking](report/p2-tracking-a.png) · [Late tracking, same camera](report/p2-tracking-b.png) · [Rail guides](report/f12-rail.png) · [Comet chamber](report/p2-dust.png) · [Court alignment](report/p2-court.png) · [Lobby aurora](report/p2-aurora.png) · [Ceiling show](report/p2-show.png).

These images were generated using CityLab's screenshot path with a headless OpenGL context. The phase-one credit above describes the inherited work. Elnaz Baharvand (blep555) directed the original Phase 2 animation and Codex implemented and tested it. Ali Mohammadi (0alimo0) directed the later orbit animation, rail clearance fix and vent hinge documentation with Codex assistance. Design references: Griffith Observatory's Gottlieb Transit Corridor (an instrument at architectural scale) and Rice University's Twilight Epiphany (framing and colour). The scene contains original procedural geometry.

### Opening the observatory

[Closed](report/shutter-closed.png) · [Aperture opening](report/shutter-opening.png) · [Tracking](report/shutter-observing.png). All three captures use the same camera. F8 restarts the opening sequence. V reverses the requested state from any point in the transition. Each formed leaf travels 4.55 m. The objective starts extending only after the leaves reach their outer stops.

### Visitor details · viewing the Northern Cross

Follow the eye inlaid in the court floor. Stand over its pupil, facing the opening between the two brass brackets; step sideways to break the alignment. The viewing mark and side view were inspired by the Exploratorium's *Size and Distance* exhibit. In the theater, amber strips mark the aisle edges. Each detected star briefly blooms; the wing strokes then follow the dome curvature, staying visible from an oblique seat. The rigid optical head is compiled once and rotated at runtime. Three new captures show the [floor mark](report/p3-medallion.png), [alignment](report/p3-sight.png) and [completed projection](report/p3-wings.png).

## Phase 2 · delivery checklist

| PDF Table 1 item | Implemented measurement | File and entry point |
|---|---|---|
| Moving elements | Entrance orrery, tracking mount and barrel, retracting shutters, hinged vent, aurora, projector head, capsule and dust chamber, spread across the entrance sightline, lobby, theater, rear rail and gallery. Repeated vanes count once. | MyZone.cpp, ObservatoryZone::draw |
| Moving hierarchy | Rotating observer frame → elevation bearing → extending objective. Over a fully deployed 24 s pass the first two axes sweep 50° and 32° simultaneously. | Observatory.cpp, drawTracking |
| Easing | V reverses the six-second shutter sequence. The 58° flap rotates about its lower edge. The projector interpolates its timed poses over intervals of at least four seconds. | Flight.cpp, toggle / update / tilt |
| Bézier | Six cubic pieces, six C1 seams, 92.52 m, derivative-oriented carriage. B toggles the curve, handles and midpoint. | Flight.cpp, Cubic::point / tangent; Exhibits.cpp, drawFlight |
| Particles | 128 recycled grains, explicit Euler using frame.dt, downward gravity and a sideways air jet, random launch velocity and lifetime, shrinking radius and evolving colour. | Flight.cpp, spawn / advance; Exhibits.cpp, drawDust |
| Continuity and reset | Uses the phase-one buildings, walks and seating. F8 resets time, aperture, rail, marker toggles and seeded emission. | MyZone.cpp, reset; Flight.cpp, reset |

**Actual F12 evidence.** The verification driver sent F12 to CityLab's normal input handler in a headless OpenGL context. [Gate at eye height](report/f12-gate.png), [Animated orrery](report/f12-orbits.png), [tracking at 7 s](report/f12-mount1.png), [tracking at 12 s](report/f12-mount2.png), [complete Bézier route and handles](report/f12-rail.png), [gold B(0.5) marker](report/f12-guides.png), [comet particles](report/f12-dust.png).

**Transform tree.** Coordinates are plot-local metres. Each row inherits its parent transform.

| Parent | Child | Local transformation |
|---|---|---|
| Plot | Observatory | Translate to (−20, 0, −18) |
| Observatory | Rotating mount and slit | Rotate about y by the tracking heading |
| Rotating mount | Left and right shutters | Slide in opposite directions from the dome base |
| Rotating mount | Elevation bearing | Translate to the axle, then rotate about x |
| Elevation bearing | Tube and sliding objective | Scale the tube and extend its lens along local y |
| Rotating mount | Vent | Translate to the bottom hinge, yaw 30°, then rotate by the vent angle |

**Hierarchy during deployment.** Let h be the flap angle divided by 58 and d=E(clamp((h−0.55)/0.45,0,1)). The building translates to its plot position. Its rotating frame applies Ry(−35+50kd). The bearing translates to (0,24.4,0) and applies Rx(73+(40+32k−73)d); the barrel inherits that transformation. Its objective slides along local y by −9.4(1−d) before full extension. The shutters share the root heading and travel oppositely along x by 4.55 E(clamp(h/0.55,0,1)). This ordering keeps the lens retracted until the opening is clear. The projector aims before scanning; stars brighten in scan order and the wing strokes then grow. These two pairs demonstrate coordination. The telescope objective follows an arc, while the projector gives the viewer anticipation.

**Bonus verification.** The 19 aurora vanes use different phases (the first and last meet after a full wave). Over one 38.55 s lap, sampling both algorithms at the same 1,800 equal time intervals gave chord speeds of 0.156–5.098 m/s for uniform parameter increments and 2.359–2.439 m/s with the arc-length lookup (target 2.4 m/s). All six derivative seams were tested, including closure. The file-based animation was independently initialized with the 10-second test key changed from 48° to 27°; the evaluated pose changed to 27° using the same binary. The delivered key remains 48°. Reversing the vent mid-travel produced no positional jump. Reset restored all initial particle positions exactly.
