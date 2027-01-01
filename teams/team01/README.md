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
| Street-visible landmark, at least 4 m tall and five parts | The solar system sculpture reaches approximately 12.3 m above its terrace and has a stepped pedestal, a Sun, eight planets, eight orbit rings and three support spokes. The gate, aerial and solar garden captures show the enlarged sculpture; the labeled concept plan predates this refinement. See `Site.cpp` → `drawSolarSystemSculpture` and `drawOrbitingPlanets`. |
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

- Codex assisted (only assissted, everything was under our control) with the Phase 1 geometry, site layout, runtime checks, screenshots and this report. Confirm each member's individual contributions before submitting.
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
| Observatory mount and barrel | Continuous 24 s tracking pass. Root heading −35° to +15°, child elevation axis tilts the tube 40° to 72° from vertical. The slit follows the mount. The objective traces an arc around the bearing. | Observatory.cpp, drawTracking |
| Shutters, telescoping objective and hinged rim vent | Press **V** while in the plot. Opening begins on arrival. The six-second sequence first separates the leaves, then extends the objective sleeve by 9.4 local metres and raises the tube. Closing retracts the sleeve before either leaf crosses the aperture. The rim vent pivots 58° around its lower edge. A second press restarts easing from its current angle. | Flight::toggle / drawTracking |
| Solar garden orrery | Eight planets travel around the fixed Sun on their original rings. One Earth orbit takes 10 seconds, with all other speeds set by their relative orbital periods. | Site.cpp, drawOrbitingPlanets |
| Lobby aurora | Nineteen vanes lean ±5° about anchored feet, period 8 s, phase 2πi/18. The purple side and turquoise front read differently from the doorway and aisle. | PlanetariumDetails.h, drawAurora |
| Optical projector and sky scan | Head aims before the scan (anticipation). The scan moves from left to right at 4–10 s. Stars brighten as it passes. Links grow at 10–15 s, hold until 20 s and fade by 24 s. | drawTheaterShow, Flight::tilt |
| Instrument carrier | Asymmetric capsule follows the rear service rail at 2.4 m/s, nose aligned with the curve derivative. **B** shows the curve, control polygons and midpoint marker. | Flight.cpp and Exhibits.cpp |
| Campus visitors | Eight visitors follow seven walking routes at 1.16–1.42 m/s, slowing on the indoor stairs. They visit the grounds, ticket counters, observatory exhibits, pavilion, outdoor and rooftop telescopes, and planetarium theater. | Visitors.cpp |
| Comet chamber | Right rear exhibit in the observatory gallery. A steady jet releases 128 finite-life grains from the nucleus. | Flight::spawn / drawDust |

**F8** resets time, planetary phases, aperture, rail distance, guides, phase-one demonstrations, seeded particles and visitor routes. The orrery advances using frame.dt on its own clock, which continues across the theater loop. Static geometry and five rigid tracking assemblies are cached separately. The optical show is visual. The course SDK exposes no sound playback interface.

### Solar garden orrery

The sculpture uses circles and constant angular speeds, with the original tilted plane and display-scale orbit radii. For a planet with orbital period of P Earth days, one lap takes T = 10 × P / 365.2 seconds. Its angle is the original placement plus 360° × (elapsed time mod T) / T. Every planet uses the same clock, so the ratio of angular speeds is the inverse ratio of their orbital periods. The inner planets visibly pass one another, while the outer planets take minutes to complete an orbit. Planet sizes were reduced for clearance at conjunction, and Saturn's ring follows its body.

The periods are from the [NASA NSSDC Planetary Fact Sheet](https://nssdc.gsfc.nasa.gov/planetary/factsheet/).

The [two views from the same camera](report/solar-orbits.jpg) are 2.25 seconds apart. Earth (blue, third ring) moves through about 81° in that interval.

### Mathematics and verification

All six rail segments have y=8 m, giving the carrier 1.27 m of clearance above the pavilion ridge. The cyclic stations in (x,z) are (−23,−46), (−14,−47), (14,−47), (23,−46), (14,−45), (−14,−45). For segment i from A to D, the handles are B=A+(D−previous)/6 and C=D−(next−A)/6. At each join the incoming and outgoing derivatives both equal half the vector between the adjacent stations. In station order those derivative pairs are **(0,−1), (18.5,−0.5), (18.5,0.5), (0,1), (−18.5,0.5), (−18.5,−0.5)**. This includes the closing seam.

Segment zero has controls (−23,−46), (−23,−46⅓), (−20⅙,−46⅚), (−14,−47). At t=½ the first midpoint row is (−23,−46⅙), (−21 7/12,−46 7/12), (−17 1/12,−46 11/12). The second row is (−22 7/24,−46⅜), (−19⅓,−46¾). The last midpoint is **(−20.8125,8,−46.5625)** in 3D, marked by the gold sphere in guide mode. Uniform parameter steps on this first segment would change the derivative magnitude from 1 to about 18.51; on the second segment the same parameter interval covers much more ground. The implemented alternative accumulates 64 chord lengths per segment, looks up travelled metres with binary search, and interpolates the parameter. Total sampled length **92.52 m**, lap time approximately **38.55 s**.

Both the flap and projector use E(u)=3u²−2u³ on [0,1]. E′(u)=6u−6u² vanishes at both ends. The projector angles are read at init from **assets/projector-tilt.txt** (seconds, degrees); edit an interior angle and relaunch without rebuilding. For the tracking hierarchy let k=(1−cos(2πt/24))/2. The barrel frame is **T(building) Ry(−35+50k) T(0,24.4,0) Rx(40+32k) S(1.28,1.32,1.28)**. This formula describes the fully deployed state. During stowage the tube tilts to 73° and the mount returns to −35°. The bearing is fixed to the rotating mount.

Particles use a seeded source. Initial velocity components in m/s are x in [0.34,0.72], y in [0.18,0.48], z=0.11 cos(random azimuth). Lifetime is 0.55–1.20 s. With a=(0.16,−0.58,0), each step uses explicit Euler p←p+vΔt (old velocity) and v←v+aΔt. An illustrative grain starting at the origin with v=(0.5,0.3,0) reaches p=(0.0500,0.0300,0), v=(0.516,0.242,0) after 0.1 s, then p=(0.1016,0.0542,0), v=(0.532,0.184,0) after 0.2 s. Radius decreases from 0.019 to 0.007 m. Expired grains recycle in place, carrying unused frame time into the new lifetime.

### Views and authorship

[Gate](report/p2-gate.png) · [Early tracking](report/p2-tracking-a.png) · [Late tracking, same camera](report/p2-tracking-b.png) · [Rail guides](https://github.com/0alimo0/Computer-Graphics-Fall-2026/blob/c8ee15faafea4dc3d75422a6fa7f175ad492e49a/teams/team01/report/f12-rail.png) · [Comet chamber](report/p2-dust.png) · [Court alignment](report/p2-court.png) · [Lobby aurora](report/p2-aurora.png) · [Ceiling show](report/p2-show.png).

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
| Continuity and reset | Uses the phase-one buildings, walks and seating. F8 resets time, planetary phases, aperture, rail, marker toggles and seeded emission. | MyZone.cpp, reset; Flight.cpp, reset; Site.cpp, drawOrbitingPlanets |

**Actual F12 evidence.** The verification driver sent F12 to CityLab's normal input handler in a headless OpenGL context. [Gate at eye height](report/f12-gate.png), [Original orrery animation](https://github.com/0alimo0/Computer-Graphics-Fall-2026/blob/c8ee15faafea4dc3d75422a6fa7f175ad492e49a/teams/team01/report/f12-orbits.png), [tracking at 7 s](report/f12-mount1.png), [tracking at 12 s](report/f12-mount2.png), [complete Bézier route and handles](https://github.com/0alimo0/Computer-Graphics-Fall-2026/blob/c8ee15faafea4dc3d75422a6fa7f175ad492e49a/teams/team01/report/f12-rail.png), [gold B(0.5) marker](https://github.com/0alimo0/Computer-Graphics-Fall-2026/blob/c8ee15faafea4dc3d75422a6fa7f175ad492e49a/teams/team01/report/f12-guides.png), [comet particles](report/f12-dust.png).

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

## Visit Cygnus Observatory

The observatory contains three indoor levels and a public sky terrace at 17.2 m. The main shell is approximately 36 m across. Follow the brass floor line from the entrance gallery to the main staircase in the eastern atrium. Two stone flights with timber soffits, bronze nosings and brass handrails connect each level. The upper floor slabs open onto the atrium and share the stair openings with the collision layout. At the top, exit the roof lobby and follow the brass line around the research dome to the public viewing stations.

| Level | Visitor activity |
| --- | --- |
| Ground · tickets and sky gallery | Enter through the front door. Collect tickets at the reception counter, then explore Saturn, TRAPPIST-1, Andromeda and M51. The comet particle exhibit is on the east side. |
| First · optics lab | Compare refracting and reflecting optics, and examine the prism bench and absorption spectrum. Press **L** near the bench to switch its ray diagram on or off. |
| Second · imaging studio | Compare Hubble’s visible-light and Webb’s infrared views of the Pillars of Creation on paired workstations. The wall also displays Webb’s Cosmic Cliffs in Carina. |
| Roof · public sky terrace | Visit the refractor, Dobsonian reflector, binocular station and dedicated solar scope. Stand on a round floor marker and press **T** to open or close its labeled archive view. The stations preview the Moon, M51, Carina and the Sun. They use archival imagery for the simulated eyepiece exhibit. |

**F9** cycles camera modes. Use walking mode to see the stairs and landings at visitor height. **F8** resets the prism and eyepiece controls as well as the earlier animations. The entrance, stair route, interiors, rooftop instruments and lunar view are shown in the [observatory walkthrough](report/observatory-tour.jpg).

### Observatory image credits

| Exhibit or station | Image source |
| --- | --- |
| Saturn | [The Day the Earth Smiled](https://science.nasa.gov/photojournal/the-day-the-earth-smiled/) · NASA, JPL-Caltech, SSI |
| TRAPPIST-1 | [TRAPPIST-1 System, 2018 artist’s illustration](https://science.nasa.gov/asset/hubble/trappist-1-system-artists-illustration-feb-2018/) · NASA, JPL-Caltech, R. Hurt and T. Pyle (IPAC) |
| Andromeda | [Hubble’s high-definition panorama of Andromeda](https://science.nasa.gov/resource/hubbles-high-definition-panoramic-view-of-the-andromeda-galaxy/) · NASA, ESA and the PHAT team |
| Whirlpool Galaxy | [Hubble Messier 51](https://science.nasa.gov/image-detail/hubble_m51/) · NASA, ESA, S. Beckwith (STScI), Hubble Heritage Team (STScI/AURA) |
| Cosmic Cliffs | [Carina Nebula, NIRCam](https://science.nasa.gov/asset/webb/cosmic-cliffs-in-the-carina-nebula-nircam-image/) · NASA, ESA, CSA and STScI |
| Pillars of Creation | [Hubble and Webb side by side](https://science.nasa.gov/asset/webb/pillars-of-creation-hubble-and-webb-images-side-by-side/) · NASA, ESA, CSA, STScI, J. DePasquale and A. Koekemoer |
| Moon | [LRO Moon mosaic](https://science.nasa.gov/resource/moon-mosaic/) · NASA and the Lunar Reconnaissance Orbiter team |
| Sun | [Handle-Shaped Prominence, PIA03149](https://science.nasa.gov/photojournal/handle-shaped-prominence/) · ESA, NASA and SOHO |

The posters and comparison screens are classroom exhibit layouts with resized imagery, credits and original summaries. The optics and spectroscopy diagrams are schematics.

## Phase 3 · Observatory after dusk

Start at the street gate in walking mode. Follow the limestone promenade to the warm observatory entrance or the cyan planetarium approach. The tilted solar sculpture is the first prominent object on the west side. The two-patch copper canopy covers the last stretch to the planetarium. The observatory's indoor stair still leads past the optics lab and imaging studio to the roof terrace. The service carrier now has a moving lamp on its front.

### Observatory reception and galleries

The reception wing adds approximately 290 m² of covered ground floor. Two low glazed bays and a raised central roof frame the approach to the existing observatory tower. The open lobby gives a direct view of the **TICKETS** counter on the left and the visitor map and three-seat bench on the right. Two terminals and a lower counter section serve visitors. Floor markings and a low belt guide the ticket queue. The central passage enters **Meridian Hall**, where the brass floor line turns toward the existing indoor stairs.

| Level | Visitor experience |
|---|---|
| Ground floor | The reception and waiting bays open onto the main hall. A moving Foucault pendulum demonstrates the changing swing plane with an accelerated bearing. The sky gallery and comet exhibit are beyond the pendulum. |
| First floor | Low partitions frame the optics bench and separate it from the instrument worktables. Press **L** near the prism to toggle the light path. |
| Second floor | Partitions separate the image tables from the large comparison screen. Press **C** within 4.75 m of the screen to compare Hubble's visible-light Pillars of Creation image with Webb's near-infrared image. |
| Roof | Low red markers and a dark-adaptation panel guide visitors to the four public telescope stations. Press **T** at a station marker to inspect its eyepiece view. |

Thirteen visitors follow eight routes with staggered starts. Observatory visitors stop at one of two marked places at the desk before continuing into the gallery or toward the upper floors. The planetarium uses its own reception and theater. The character models include ponytails, buns and loose hair with bows. A shared knee ring joins the trouser mesh, the support foot stays planted during straight steps, and the soles track the observatory stair treads. Distant visitors use simpler trouser and shoe meshes.

The working pendulum takes its cue from the [Griffith Observatory Foucault Pendulum](https://griffithobservatory.lacity.gov/exhibits/w-m-keck-foundation-central-rotunda/foucault-pendulum/). The roof lighting and public telescope stations take their cue from the [Lowell Observatory Open Deck](https://lowell.edu/campus/giovale-open-deck-observatory/). The comparison screen reuses the credited images in the existing Pillars of Creation poster.

From the repository root, `python3 tools/citylab.py run team01 --time 21:30` starts the night visit. On Windows use `py tools\citylab.py`. Press **F6** to hold the city clock, **F7** to advance it an hour and **F8** to reset the plot's animations and diagnostics.

| Key | Phase 3 control |
|---|---|
| **N** | Draw sample normals on the beacon, canopy, observatory shell and tracking dome, planetarium dome, and folded pavilion roof |
| **J** | Switch the two new curved assemblies between smooth vertex normals and triangle face normals |
| **U** | Compare trilinear mipmapping on the promenade with linear minification at the base level |
| **I** | Toggle the ambient component of the four plot lights |
| **K** | Mark the first patch's midpoint and the daylight projection of the canopy's southeast corner |
| **P** | Cycle the cyan spotlight through the normal setting, wide cutoff, tilted direction and high exponent |

### Minimum requirements

| Requirement | Implementation | Location |
|---|---|---|
| Unit normals and consistent faces | Custom planar faces use the normalized edge cross product. Sharp roof folds and arc-wall caps retain their own normals. Shed and dome skins use analytic normals, including the inward dome skin. **N** exposes sampled directions. | `CampusGeometry.h` (`faceNormal`, `ArcWall`), `Observatory.cpp`, `Planetarium.cpp`, `Grounds.cpp`, `PhaseThreeSurfaces.cpp` |
| Revolved and Bézier surfaces | Turned bronze beacon uses 8 profile points and 18 angular steps. Copper canopy uses two joined bicubic patches with 10 × 10 cells each. | `PhaseThreeSurfaces.cpp` (`revolution`, `patch`) |
| Lights and moving source | Four attenuated positional sources at night, zero by day. One point follows the Bézier service carrier and one is a spotlight. | `PhaseThree.cpp` (`setLights`, `carrierLamp`) |
| Ambient components | Each plot light has its own positive ambient RGB below its diffuse RGB. **I** changes only these four ambient terms. | `PhaseThree.cpp` (`applyLight`) |
| Night readability | Warm observatory entrance, amber Sun and beacon, cool planetarium portal, bright canopy edge and quieter inlaid path markers. The subdivided canopy paving shows the cyan spot. | `PhaseThree.cpp` (`drawWayfinding`, `texturedWalk`), `PhaseThreeSurfaces.cpp` (`drawCanopyLighting`), `Site.cpp` |
| Materials | Stone, lacquered walnut, polished bronze, coated steel and emissive fittings. The three spheres at the solar garden compare stone, walnut and bronze in the same point light. | `PhaseThree.h` (material constants), `PhaseThreeSurfaces.cpp` (`materialSpecimen`) |
| Shadows | The observatory, planetarium, canopy and moving service carrier cast directional shadows on the ground. The garden lamp casts the bronze beacon's night shadow. | `PhaseThreeShadows.cpp` |
| Textures | Four original procedural images, including two on the new curved shapes. The 28.9 m front approach repeats limestone courses in 2 m modules. | `PhaseThree.cpp` (`loadTextures`, `texturedWalk`), `PhaseThreeSurfaces.cpp`, `Site.cpp` |
| Phase 1–2 compatibility | Observatory tracking, vent, rail, orbital ratios, constellation alignment, sky projection, stairs and telescopes remain live. Visitors now stop at the observatory ticket desk. The canopy supports, beacons, direction signs, entrance bollards and specimen case have collision geometry. All three entry lanes stay clear. | `MyZone.cpp`, `ObservatoryVisit.cpp`, `Visitors.cpp`, `PhaseThree.cpp` (`addWayfindingColliders`), `PhaseThreeSurfaces.cpp` (`addApproachColliders`) |

### Lighting, materials and textures

All coordinates are in plot-local metres. Each row uses unit constant attenuation and the listed linear and quadratic terms. Half-distance is the positive root of `q d² + l d = 1`. For the spotlight it describes radial attenuation only, measured along the spotlight axis. All four sources fade in as `frame.daylight` drops from 0.55 to 0.15, using smoothstep. The city owns its sun and sky lights and the zone host restores their state.

| Light | Position and role | Ambient RGB | Diffuse RGB | Specular RGB | Linear, quadratic | Half-distance |
|---|---|---|---|---|---|---|
| GL_LIGHT1 | (−12.4, 7.1, 40.5), fixed garden wash | (.11, .058, .024) | (1, .65, .30) | (1, .83, .52) | .036, .012 | 7.75 m |
| GL_LIGHT2 | (−19.5, 8.6, 13.65), fixed warm observatory facade | (.105, .080, .044) | (.93, .74, .48) | (1, .90, .72) | .018, .0065 | 11.10 m |
| GL_LIGHT3 | (20, 3.70, 4.30), cool spot beneath the canopy | (.06, .11, .15) | (.35, .78, 1) | (.60, .84, 1) | .046, .024 | 5.57 m |
| GL_LIGHT4 | Carrier point + 0.90 m along the instantaneous track tangent + 0.52 m up | (.042, .08, .082) | (.37, .90, .83) | (.64, .96, .91) | .032, .012 | 7.89 m |

| Material | Ambient RGB | Diffuse RGB | Specular RGB | Emission RGB | Shininess | Use |
|---|---|---|---|---|---|---|
| Limestone | (.31, .30, .27) | (.77, .73, .64) | (0, 0, 0) | (0, 0, 0) | 0 | Paths, canopy footings, test sphere |
| Walnut | (.15, .085, .046) | (.29, .17, .09) | (.34, .28, .22) | (0, 0, 0) | 12 | Specimen shelf and sphere |
| Bronze | (.20, .135, .075) | (.61, .39, .20) | (.96, .86, .80) | (0, 0, 0) | 76 | Revolved western beacon, canopy, sphere |
| Enamel | (.08, .16, .20) | (.19, .44, .56) | (.30, .39, .45) | (0, 0, 0) | 10 | Canopy legs and edges, sign frame, eastern beacon |
| Cyan lamp | (.15, .19, .20) | (.32, .46, .49) | (0, 0, 0) | (.20, .79, .91) × dusk | 0 | Canopy inlays and moving carrier lamp |
| Sun casting | (.56, .31, .071) | (.99, .67, .16) | (.15, .12, .05) | (.86, .36, .044) × 0.69 × dusk | 9 | Solar sculpture's stationary Sun |

Limestone's red diffuse coefficient is 0.77 / 0.29 ≈ 2.66 times walnut's. The same geometry in the three-sphere display makes it easier to compare diffuse brightness and highlight shape.

| Image | Source and permissions | Size | Mapping and scale | Filtering |
|---|---|---|---|---|
| Limestone courses | Original procedural RGB image in `texel`, generated for this project | 128 × 128 | World-space x/z divided by 2.0 m. Blocks are 1.0 × 0.50 m in staggered courses. | Repeat, linear magnification, trilinear minification for the long walk |
| Brushed bronze | Original procedural RGB image in `texel` | 128 × 128 | Three repeats per revolution and one per 0.85 m vertically. Repeating u makes the two seam UVs equivalent. | Repeat, linear magnification, trilinear minification |
| Copper inlay | Original procedural RGB image in `texel` | 128 × 128 | `(u,(part+v)/2)` across the full 6.2 × 6.5 m canopy. Both patches meet at v-texture 0.5. | Clamp, linear magnification, trilinear minification for shallow views |
| Quarter-sawn walnut | Original procedural RGB image in `texel` | 128 × 128 | Box face UVs repeat at 1.25 cycles per metre. | Repeat, linear magnification, trilinear minification |
| Campus gate sign | Existing team-created English graphic [gate-en.png](assets/observatory/gate-en.png) | 1024 × 256 | Clamped UVs project the sign onto a 2.38 × 0.596 m front panel. | Linear magnification, trilinear minification |

The four procedural patterns are uploaded as RGBA images during `init()` via `ctx.createTexture`. They use no external image sources. The team sign is reused as additional wayfinding, outside the four original texture examples. Previous astronomy exhibit image credits remain in [assets/README.md](assets/README.md).

### Math in code

**Face and light.** Choose the upward face of the western beacon's 0.70 m square bronze base in `turnLantern`. Three consecutive vertices are A=(−10, 0.20, 38.75), B=(−9.30, 0.20, 38.75), C=(−9.30, 0.20, 38.05). (B−A) × (C−A) = (0, 0.49, 0), so N=(0, 1, 0). At A, the garden light direction before normalization is (−2.40, 6.90, 1.75). Its length is 7.512 m and max(N·L,0) = 6.90/7.512 = 0.9185. At full night `1/(1+.036d+.012d²)=0.5134`. Multiplying by the bronze and lamp RGB components gives an ambient contribution of (0.01130, 0.00402, 0.00092) and a diffuse contribution of (0.28768, 0.11955, 0.02830), before the sky light and specular term.

**Revolution.** The profile (radius, height) in metres is (0.35, 0), (0.35, 0.12), (0.26, 0.23), (0.18, 0.43), (0.138, 1.18), (0.17, 1.64), (0.26, 1.73), (0.25, 1.88). Per-ring tangents come from a monotone cubic interpolation through the profile. The smooth normal is the normalized vector `(y′ sin θ, −r′, y′ cos θ)`. The 18 angular steps give 144 unique side vertices, 152 samples including the duplicated UV seam, and 252 side triangles. The small top cap and separate square plinth are additional. The wrapped index evaluates the last slice at the same angle as the first, while their texture coordinates differ by an integer repeat.

**Bicubic patches.** For both patches the four x coordinates are −3.10, −1.033333, 1.033333 and 3.10. Each table row gives the four height coordinates at the same z. The table lists every control point. Patch 0 uses the first four rows and patch 1 uses the final four rows.

| z | y at x₀ | y at x₁ | y at x₂ | y at x₃ |
|---|---:|---:|---:|---:|
| −3.250000 | 4.95 | 4.12 | 3.98 | 5.08 |
| −2.166667 | 4.68 | 3.88 | 3.76 | 4.90 |
| −1.083333 | 4.37 | 3.70 | 3.74 | 4.67 |
| 0.000000 | 4.28 | 3.59 | 3.83 | 4.52 |
| 1.083333 | 4.19 | 3.48 | 3.92 | 4.37 |
| 2.166667 | 4.52 | 3.78 | 4.05 | 4.62 |
| 3.250000 | 5.12 | 4.16 | 4.38 | 5.37 |

At u=v=1/2, each Bernstein vector is [1,3,3,1]/8. The four unnormalized inner height sums for patch 0 are [34.33,32.50,31.36,31.06]. Hence the height is (34.33+3·32.50+3·31.36+31.06)/64 = 4.01515625. **S(0.5,0.5)=(0,4.01515625,−1.625)** relative to the canopy, or (20,4.01515625,1.975) on the plot. The [midpoint capture](report/p3-midpoint.jpg) shows the gold marker at that sample. The 10 × 10 grid yields 121 samples and 200 triangles per patch skin. The upper normal is normalize(Sᵥ × Sᵤ) for the x-then-z parameter ordering, with reversed winding and normals on the underside.

**C1 bonus.** Along the shared edge, both patches use the z=0 row. The next control row is twice the shared row minus the preceding control row. Across its four points the y differences in the direction of increasing z are [−.09,−.11,.09,−.15] on each side, and the z difference is 1.083333 m on both sides. Multiplying by three gives equal cross-edge derivative control vectors. The derivative along the shared row is identical as well. The original, unrounded values are used in `patch`.

### Projected shadows

The renderer samples silhouettes of the two facades and dome roofs, the canopy's four architectural corners and the rail carriage. It projects the current samples onto a horizontal ground receiver y=0.058 (18 mm above the paving) and clips the resulting convex hull to the lot. With sun vector s pointing *toward* the sun the projection is Q − s (Qᵧ−0.058)/sᵧ. The moving carrier uses its instantaneous Bézier position and tangent. The lamp at L casts away from its own position, giving L + (Q−L)(Lᵧ−0.058)/(Lᵧ−Qᵧ). The beacon is entirely below the garden light. Day opacity falls near the horizon and the day pass is off below it. The night shadow fades with the light. The silhouettes cover the ground and paving. The approximation omits self-shadowing and projection onto walls and upper floors.

At 12:00 on CU-1 (plot yaw 180°), the local solar direction rounds to (0,0.906308,−0.422618). The canopy's outer vertex Q=(23.10,5.37,6.85) lies on the front edge of the second patch. Its ground shadow is approximately **(23.10,0.058,9.327)**. The [shadow-corner capture](report/p3-shadow-corner.jpg) marks that location. A soft perimeter and translucent blue-grey fill preserve visible ambient light.

### Visual comparisons and captures

Each comparison uses the same fixed camera on both sides. The live CityLab F12 path produced the stills. The capture driver supplies the clock, camera and the documented key presses. English labels were added to the comparisons after capture.

| Comparison | Evidence |
|---|---|
| Smooth vertex normals and per-triangle normals | [Beacon surface](report/p3-compare-normals.jpg) |
| Trilinear mipmapping and base-level linear minification | [Oblique promenade](report/p3-compare-mip.jpg) |
| Plot light ambient enabled and disabled | [Night materials display](report/p3-compare-ambient.jpg) |
| Daylight shadows, 09:00 and 14:00 | [Five hours apart](report/p3-compare-shadows.jpg) |
| Day and night from the same view | [Campus overview](report/p3-compare-day-night.jpg) |

| F12 view | Evidence |
|---|---|
| Visitor-height street approach at night | [Gate view](report/p3-gate-night.jpg) |
| **N** on the canopy and legacy geometry | [Normal directions](report/p3-normal-guides.jpg) |
| Carrier lamp on its nighttime route | [Moving light](report/p3-carrier-light.jpg) |
| Stone, walnut and bronze under the garden source | [Three materials](report/p3-materials.jpg) |
| Beacon shadow opposite the garden point light | [Night shadow](report/p3-point-shadow.jpg) |
| Open lobby from the entrance | [Ticket counter and visitor guide](report/p3-lobby-open.jpg) |
| Visitor models during a walk, at the counter and climbing stairs | [Three visitor poses](report/p3-visitor-poses.jpg) |

**Glass bonus.** The specimen case has a tinted front glass pane with source-alpha blending. The renderer draws the opaque interior and its three spheres first, then draws the pane with depth testing on and depth writing disabled. This keeps nearer opaque objects in front and transmits the specimen colors behind the pane. The pane is distinct from the original opaque window panels.

**Spotlight bonus.** GL_LIGHT3 defaults to a 39° half-angle, normalized direction (0,−1,−.29), and exponent 3.5. **P** widens the cutoff to 64°, shifts the direction by adding +.82 to x before normalization, and raises the exponent to 18 in separate comparisons. The cutoff controls the footprint boundary, direction moves the pool, and exponent concentrates intensity toward the axis. [Four spotlight states](report/p3-spotlight.jpg) show these changes with the other lights unchanged.

### Contribution and validation

The Phase 3 work was directed by Elnaz Baharvand (blep555). ChatGPT Codex implemented the curved surfaces, lighting, procedural textures, diagnostic controls, shadow projection, reception wing and visitor refinements, and assisted with rendering, testing and documentation. Ali Mohammadi's Phase 1 structures and Phase 2 rail clearance, vent transforms and report revisions remain part of the project. Original astronomy image references are documented in the asset credits. The Phase 3 geometry, texture math and color treatment were produced for CityLab.

The final 90-frame CityLab check passed with 31,918 recorded vertices on software OpenGL, 16 textures out of 16, 399 colliders, zero plot lights by day and four at night. The native Windows check also passed and recorded 77,596 vertices on Intel UHD Graphics 620. Both counts are within the 100,000-vertex budget. The earlier audit also checked the gate, terrace, theater, canopy and observatory lobby with diagnostics enabled. Switching from noon to night and back restored zero active plot lights in every view.

Optimizations reuse mesh display lists for the orbiting sculpture, cache static shadow footprints, and simplify distant vegetation, track and visitor geometry. The last visitor mesh refinement reduced the software checker count by 480 vertices. Two Windows runs averaged 6.40 ms and 5.35 ms. The latter passed without warnings. The software OpenGL result is included in the submission archive. [Native Windows checker report](report/p3-windows-check.json).

The collision replay exercised all eight visitor routes across 15,272 movement samples with zero blocked or unsupported segments. It also checked three clear entry lanes, access to both sides of the open lobby, and collision with the counter and queue belt. The surface check compared 101 paired samples along the canopy seam, verified matching revolution seam normals, and checked the evaluated Bézier midpoint against the hand calculation. It also checked daylight and point-light projections, plot clipping, the twilight fade and spotlight parameter states. [Canopy at night](report/p3-canopy-night.jpg) and [indoor atrium](report/p3-atrium.jpg).
