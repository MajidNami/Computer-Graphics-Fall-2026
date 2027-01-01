# Sadykheir Art Gallery · گالری هنر

Phase 1 · Build the Plot · `team06` · Culture & Education · `CU-6` · 80 × 100 m

| Member | Student ID | GitHub |
|---|---|---|
| Arian Kheirandish | 40231413 | `ArianKheir` |
| Sadra Shadmehry | 40231062 | `sadrashadmehry` |

Sadykheir Art Gallery is a campus for art made by bending material and perception. From the street, *Unfolding* frames the Exhibition Hall entrance. Inside, a red-curtained lounge and an uncanny bare tree occupy the left side, while a warped checkerboard destabilizes the right side beneath a faceted copper-and-ivory ceiling. The west path leads past a walk-on star mosaic to the Print Room, with a roller press and proofs drying on a rack. The east side contains a Backrooms installation: a sparsely furnished yellow maze with low tiled ceilings and fluorescent-looking panels. It replaces the pottery studio and ceramic basin. Copper and sage maples tie the outdoor spaces together.

![Current site plan showing the buildings, maze layout, paths, gate, and sculpture](report/site-plan.png)

The current plan includes the enlarged Backrooms footprint and its street-facing exterior entrance. No physical hallway connects it to the hall. our initial intent was to use a teleport system to use the black and white hallway as an etrance to the backrooms but it stalled due to the restrictions of camera movement api.

## Surreal Exhibition Hall

[`surrealInterior()`](src/MyZone.cpp) replaces the central paper sails and small indoor paintings while retaining the hall's entrance, roof hierarchy, and two reusable benches. All installations inherit the hall's local frame.

- **Far left:** closed pleated red curtains cover the full left wall and the lounge's rear wall. One upholstered chair backs onto the left curtain wall; two adjacent chairs back onto the rear curtain wall, with a small table in front and a faceted statue behind the pair.
- **Near left:** a closed, tapered bare tree has angular branches and an irregular fleshy head. Opposite the chairs, the near wall contains an actual circular opening and a 3.4 m-deep checkerboard funnel. The colored mesh twists, tapers, and darkens toward a closed black end; no image texture is used for the vortex. The wall and canopy are cut around the recess, and the former blue upper wall is replaced with neutral plaster.
- **Center rear:** the supplied David Lynch portrait is centered behind the two benches, replacing the small abstract paintings.
- **Above:** `facetedCeiling()` builds 60 closed panels with low, off-center apexes, creating copper, rust, gold, and ivory triangular facets. Six small turned downlight housings sit at selected apexes. These are luminous-looking surfaces, not additional scene lights. The original exterior roof and its hierarchy remain intact above the new ceiling.
- **Right:** a flat checkerboard uses nonlinear vertex spacing and a shaded trough to suggest a downward bend. A continuous black-and-ivory zigzag ceiling sags toward a small red door. Both striped inner walls taper toward the end door, inside a separate straight black enclosure. A separate straight black partition meets the near and rear walls, with a short return closing the lining's front edge and a side doorway retaining access. The floor remains level and walkable; overlapping colliders follow the walls and ceiling.
- **No portal:** the wall beside the red door is plain black. The Backrooms installation is accessed through its exterior entrance; no camera or core changes are made.

The geometry is implemented in [`SurrealInterior.cpp`](src/SurrealInterior.cpp) and [`MyZone.cpp`](src/MyZone.cpp) using classic OpenGL only. Curtains, furniture, sculpture, vortex, ceiling panels, and branches are original meshes. The David Lynch portrait is the only imported image, loaded once at 657 × 1024 pixels. Three original 128 × 128 textures for wallpaper, carpet, and ceiling tiles are generated in `makeBackroomsTexture()` and uploaded through `Context::createTexture()` during `init()`. Texture state is scoped. The Phase 1 installation was static and used original meshes and the city's lights.

## Backrooms installation

`backrooms()` in [`MyZone.cpp`](src/MyZone.cpp) occupies x = 16.4…34.8 m and z = -4…39 m. A seeded depth-first traversal creates a connected 4 × 9 maze. Every partition is drawn and registered as a collider from the same data. The installation has yellow diamond-pattern wallpaper, worn carpet, skirting, a low tiled ceiling, and 33 fluorescent-looking panels; three positions are deliberately left dark. Twelve wooden chairs, wardrobes, and drawer cabinets sit near cell edges; two are upside down and two intersect a wall. The front entrance near x = 23.35 m, z = 39 m connects to the forecourt with paving. Collision-path testing reached all 36 maze cells from this entrance.

The pottery studio, kiln, wheels, shelves, and basin are removed. Trees, beds, and one bench that overlapped the enlarged footprint are also removed. No connecting hallway remains.

![Red-curtained lounge and chevron floor](report/red-room.png)
![Warped checkerboard and narrowing frames](report/optical-corridor.png)
![Uncanny tree near the entrance](report/uncanny-tree.png)
![David Lynch portrait behind the benches](report/lynch-portrait.png)
![Recessed checkerboard vortex in the near wall](report/wall-vortex.png)
![Straight partition and optical-room side doorway](report/corridor-entry.png)
![Faceted main-hall ceiling](report/faceted-ceiling.png)
![Yellow maze interior](report/backrooms.png)
![View through the maze's exterior entrance](report/backrooms-entry.png)

## Phase 1 coverage

| Brief requirement | Implementation |
|---|---|
| Complete ground and paths | [`grounds()` and `gardens()`](src/MyZone.cpp) cover the site with a 9 × 11 landscape grid, a paved forecourt, three connecting approaches, a rear loop, and planted beds. The gate approach uses the plot’s actual frontage and gate width. |
| Three main structures, eight parts each, one over 8 m | [`exhibitionHall()`](src/MyZone.cpp) rises to about 11.6 m and has 18 façade fins after clearing the vortex opening. `printRoom()` pairs 11 roof fins with an off-center entry and a wide window. `backrooms()` contains 24 internal maze partitions, exterior walls, skirting, a ceiling, and 33 panel fixtures. All three public entrances face the street. |
| Street-visible landmark with five parts and height ≥ 4 m | [`ribbonCourt()`](src/MyZone.cpp) assembles the 11 m-tall *Unfolding* from a closed ribbon, three plinth layers, two mounts, and a two-piece plaque. |
| Translation, rotation, nonuniform scale and a non-Y rotation | [`Placement::apply()` and `block()`](src/GalleryGeometry.cpp) place objects and scale the unit box. The mullions, façade fins, and canopy rafters each use three different scale factors. The relief folds, sign strokes, and branches rotate about Z. |
| Two rotations about an off-center point | [`openDoor()`](src/MyZone.cpp) swings the two door leaves by ±65° about their respective outer jambs. The three pivot calls are labeled in place. |
| Three reusable multi-part geometries, five placements each | [`artwork()`, `seat()`, and `bollard()`](src/GalleryGeometry.cpp) are reused 6, 11, and 14 times. Each object type has a distinct placement rule or table with varying yaw or scale. |
| Two closed handmade meshes with at least ten faces in one | [`ribbon()`](src/GalleryGeometry.cpp) emits 192 quads around a closed swept section. `galleryDoor()` and `foldedRoof()` use closed polygon extrusions. `ceramicVessel()` closes both the base and the interior bottom of the revolved profile. |
| Three nested local frames and twelve leaf-level parts | [`exhibitionHall() → hallRoof()`](src/MyZone.cpp) nests the hall, roof assembly, and individual roof bays. Each bay owns 14 separate mullions and a folded roof leaf. |
| City contract and static discipline | [`FoldGallery`](src/MyZone.cpp) loads the portrait and creates three procedural material textures plus the mirror map, compiles static geometry, and registers colliders during `init()`. Draw calls use classic OpenGL and the SDK. The plot uses zero additional lights and zero moving objects. No core or camera code is changed. |

## Math in code

The left door starts at `c = (−2, 0.18, 12.2)` in hall space. Its outer hinge is `p = (−1, 0, 0)` in leaf space. The hall origin is `h = (0, 0, −25)` in plot space. With homogeneous column vectors, the calls in `exhibitionHall()` and `openDoor()` give the following product.

```text
M = T(h) · T(c) · T(p) · Ry(−65°) · T(−p)
```

Read from right to left. Move the hinge to the origin, rotate the leaf about Y, restore the hinge in leaf coordinates, then place the leaf in the hall and the hall in the plot. As a check, applying the three pivot factors to `p` gives `p` back.

Use the front vertex at the upper-right chamfer in the mesh from `galleryDoor()`, where `v = (1, 2.50, 0.075, 1)`. For `Ry(θ)`, `x′ = cos(θ)x + sin(θ)z` and `z′ = −sin(θ)x + cos(θ)z`. Here `cos(−65°) ≈ 0.422618` and `sin(−65°) ≈ −0.906308`.

| Step | Position in metres, rounded to six decimals |
|---|---|
| `T(−p) · v` | `(2, 2.500000, 0.075000, 1)` |
| `Ry(−65°)` | `(0.777263, 2.500000, 1.844312, 1)` |
| `T(p)` | `(−0.222737, 2.500000, 1.844312, 1)` |
| `T(c)` | `(−2.222737, 2.680000, 14.044312, 1)` |
| `T(h)` | `(−2.222737, 2.680000, −10.955688, 1)` |

In an evidence build, a magenta sphere of radius 0.105 m was drawn directly in plot coordinates at the calculated position. It sits on the chamfer vertex. [Vertex verification image](report/door-vertex.jpg)

### Transform order experiment

The evidence build swapped `T(p)` and `Ry(−65°)` for the left leaf only. The faulty product becomes `Ry(−65°) · T(p) · T(−p) = Ry(−65°)` in leaf space. That rotates around the center of the bottom edge. The hinge shifts by approximately `(+0.5774, 0, −0.9063)` m and the leaf pulls away from its jamb. Both photographs use the same camera and time. The submitted scene uses the original order.

| Correct pivot | Swapped calls |
|---|---|
| ![The leaf is attached to the jamb](report/door-correct.jpg) | ![The leaf is displaced after the calls are swapped](report/door-swapped.jpg) |

### Hall hierarchy

```text
Plot coordinates
└─ Exhibition Hall       T(0, 0, −25)
   └─ Roof assembly       T(0, 8.35, −0.65)
      └─ Bay i (0–2)      T(18(i−1), 0, 0)
         ├─ Folded panel  S(17.7, 3.25, 24.8)
         ├─ Glazing, bronze ridge, end trim  T(local center) · S(part size)
         └─ Mullion j (0–13)
                          T(9.17, 1.42, 1.78(j−6.5)) · S(0.15, 2.48, 0.13)
```

All child placements use their immediate parent's coordinates. Change `kHall` to move the entire assembly, including furniture and colliders. Nonuniform scale occurs at the part level.

## Bonus techniques

### Static display list

`FoldGallery::init()` records the architecture and fixed props once using `GL_COMPILE`. `draw()` replays that list, with a direct-drawing fallback for allocation failure. The later mirror sculpture is drawn separately because its reflection coordinates depend on the viewer; its fixed vertices and normals are cached during initialization. The historical display-list performance experiment below predates this addition and does not establish full display-list bonus coverage for the mirror revision.

On the same Apple M5, the median of three 90-frame checker averages was 2.730 ms with direct submission and 2.604 ms with the display list, a reduction of about 5%. These timings were recorded before the foliage reduction; current checker measurements are listed below.

Before the final taped-frame removal, the Windows Release build with Ninja and g++ 13.2 passed `check team06` and lint on 2026-12-05. That Intel UHD Graphics run measured 73,956 vertices per frame, four textures, and 203 colliders, with an average `draw()` time of 5.28 ms and zero failures or warnings. The subsequent frame removal was not rebuilt or tested at the user's request; these measurements describe the preceding revision.

### Canopy shear

`pavilionCanopy()` applies a shear to the Print Room awning using `glMultMatrixf()`. With `k = +0.23`, a point at depth `z` slides by `+0.23z` along X. The two posts under the awning are placed using the same rule.

```text
    ⎡ 1  0  k  0 ⎤
A = ⎢ 0  1  0  0 ⎥
    ⎢ 0  0  1  0 ⎥
    ⎣ 0  0  0  1 ⎦

OpenGL column-major array
[ 1,0,0,0,   0,1,0,0,   k,0,1,0,   0,0,0,1 ]
  indices 0–3   4–7       8–11      12–15
```

The shear coefficient is at index 8. Only X uses Z; Y, Z and w pass through.

### Recursive plant

`gardenTree()` calls `branch()` at depth 3. Each nonterminal branch places two shorter branches on its curved centerline and rotates them about Y and Z. The result is seven tapered branches and four terminal sprays of nine folded leaves per tree. Leaves follow a golden-angle spiral and attach to the branch by stems. Each tree submits `56 + 6 × 44 + 36 × (24 + 2) = 1,256` immediate-mode vertices, or 1,728 triangle corners and line endpoints after expanding the bark strips and caps. The site contains eight recursive outdoor trees, plus the separate bare-tree sculpture inside the hall.

### Surface of revolution

`ceramicVessel()` uses nine `(radius, height)` samples and nine angular slices for the six small downlight housings in `facetedCeiling()`. Each is scaled and turned upside down to form a metallic reflector. The function computes `Ry(θ) · (r, y, 0) = (r cos θ, y, −r sin θ)` for every ring and joins successive rings with quads. The final samples roll inward across the rim and descend to the inside floor. The inner and outer bottoms are capped with triangles. Small white disks at the openings suggest lamps without adding OpenGL lights.

## CityLab views

The current interior PNGs above use CityLab's `--screenshot` command at fixed noon camera poses. Current gate and aerial PNGs come from the checker. Original F12 images remain as historical evidence for the unchanged door experiment, Print Room, ribbon, and mosaic.

- [Current gate at a visitor’s eye height](report/gate-current.png)
- [Current aerial view](report/aerial-current.png)
- [Close view of *Unfolding*](report/ribbon.jpg)
- [Red Room interior](report/red-room.png)
- [Optical corridor](report/optical-corridor.png)
- [Uncanny tree](report/uncanny-tree.png)
- [David Lynch portrait](report/lynch-portrait.png)
- [Print Room interior](report/print-room.jpg)
- [Faceted main-hall ceiling](report/faceted-ceiling.png)
- [Backrooms installation](report/backrooms.png)
- [Mosaic Terrace](report/mosaic-terrace.jpg)

## Contributions and sources

With sadra shadmehry as the main innovative architect, Both members worked together in pair throughout the project and share equal responsibility for all implementation, design, documentation, and validation.

| Member | contribution |
|---|---|
| Arian Kheirandish | Main-hall architecture and hierarchy; Print Room,  outdoor grounds and reusable props, portrait and mirror sculpture; pivot transformations and mesh documentation. |
| Sadra Shadmehry | Backrooms maze and furniture; Red Room, landmark, faceted ceiling, optical corridor, site plan, integration and validation documentation. |

The zone uses CityLab SDK primitives and original geometry, plus the user-supplied David Lynch portrait listed in [`assets/README.md`](assets/README.md). There are no imported 3D models.

For the surreal interior revision, the team used visual references to the Red Room and tree in David Lynch and Mark Frost's *Twin Peaks*, optical checkerboard-floor and vortex photographs, a striped room/ceiling photograph, a faceted metallic ceiling, and Backrooms-like yellow interiors. These guided the original geometry. The bundled portrait is David Lynch (1990), photographed by Alan Light and sourced from Wikimedia Commons under CC BY 2.0. It is resized to 657 × 1024 pixels and converted to PNG. The statue and furniture use original geometry. [Asset attribution](assets/README.md)

## Latest local revision: daytime validation (2026-12-06)

The optical corridor again tapers symmetrically toward its red end door; its outer black partition stays straight. Twelve simple brown wooden furniture pieces (chairs, wardrobes, and drawer cabinets) have been added at maze-cell edges. Two are mounted upside down, and two cabinets intersect the outside wall.

The updated Ninja/g++ build and lint passed. A daytime-only variant of the checker, kept outside the submitted source, reported PASS with 79,032 vertices, four textures, and 236 colliders. Bounds, gate access, static geometry, daytime lights, and OpenGL usage passed. Average draw time was 7.81 ms, producing one performance warning. Collision-path tests reached all 36 maze cells, and noon screenshots confirmed the upright and upside-down chairs render. Nighttime execution and captures were explicitly skipped. The stock checker and all core files are unchanged; the daytime report is in `build/check-daytime/team06.json`.

## Mirror sculpture (2026-12-06)

`MirrorSculpture.cpp` adds an original closed, swept U-shaped sculpture with two tapered tips, on a plinth in front of the Lynch portrait. It uses 48 longitudinal sections and eight sides, with capped ends: 2,340 triangle corners. The sculpture stays fixed; only reflection coordinates respond to the viewer. Its collider leaves routes around the plinth.

`makeMirrorMap()` traces one CPU ray per pixel into an analytical room envelope during initialization, producing a 512 × 256 environment texture. It samples a chevron/checker floor, pleated red curtains, a faceted ceiling approximation, neutral/black walls, and the actual portrait pixels. `mirrorSculpture()` computes reflected view directions from each vertex normal and maps them to this texture, including longitude-seam handling. It uses classic immediate-mode OpenGL, with no shaders, VBOs, framebuffer objects, camera changes, extra lights, or imported models.

This is a static, single-origin ray-traced environment-map approximation, not full real-time scene ray tracing. It excludes self-reflections, exact per-point parallax, exact ceiling facets, and individual furnishings; the room map does not update with time of day. Geometry and normals are cached in `init()`; the per-frame work is limited to the view-dependent reflection coordinates and drawing.

The rebuilt scene passed daytime-only checking and lint: 81,408 vertices, five textures, 238 colliders, and no bounds or OpenGL errors. Average draw time was 6.10 ms, producing one timing warning. Collision-path checks still reached all 36 maze cells. Night checks were skipped as requested. Earlier timings and screenshots describe earlier revisions.

![Curved reflective sculpture in front of the portrait](report/mirror-sculpture.png)


## Final rubric audit and renamed facade (2026-12-06)

The facade now reads **SADYKHEIR ART GALLERY**, replacing FOLD. Internal `FoldGallery` class names retain their implementation identity.

![Renamed main-building sign](report/gallery-name.png)

| Rubric row | Points | Evidence and verification |
|---|---:|---|
| Design and complete plot | 15 | Three structures with more than eight parts each; hall height 11.6 m; 11 m landmark with more than five parts; designed landscape and approaches. Gate-to-interior collision paths pass for all three buildings and all 36 maze cells. Design quality remains an instructor judgment. |
| Translation, rotation, scale | 10 | All three occur in placements; mullions, facade fins and rafters have three unequal scale factors. Sign strokes and branches rotate about Z. |
| Rotation about a point | 5 | Two door leaves use labeled `T(p) R T(-p)` calls. Report gives local hinges, complete matrix product, numerical vertex and sphere image, and transform-order comparison. Independent GLM calculation agrees within 0.00001 m. |
| Reuse | 10 | Three original multipart types: six artworks, eleven seats and fourteen bollards, placed by tables/rules with rotation or scale variation. |
| Handmade meshes | 10 | Closed ribbon: 192 quads. Closed chamfered door body: eight triangles plus six quads (14 faces). An independent capture of the actual emitted vertices verifies every edge appears twice with opposite directions and positive signed volume for both meshes. |
| Hierarchy | 10 | Hall -> roof -> bay, with fourteen mullions per bay. Translating the hall frame by (2,0,1) translates its measured bounds by exactly that offset and leaves its vertex count unchanged. |
| Code and city compatibility | 30 | Release Ninja/g++ build with warnings as errors passes; lint passes. Daytime checker: PASS, zero failures, zero warnings, 83,244/100,000 vertices, five/16 textures, 238/400 colliders, draw average 4.64 ms on this machine. All measured bounds and GL balance pass. Only team06 files are changed. Night validation is deliberately excluded. |
| Report | 10 | Member records, paired equal contributions, idea, labeled site plan, minima table, math, hierarchy, transform-order experiment, vertex image and scene views are included. Portrait attribution identifies Alan Light, Wikimedia Commons, CC BY 2.0 and the resize/PNG conversion. Historical experiment images are identified above. |

Latest measurements supersede earlier revision counts. The outdoor geometry accounts for 4,176 ground, 2,148 landmark, 1,500 mosaic, 1,368 exhibit, 3,528 furniture and 17,028 garden vertices; hall 34,398, Print Room 7,584, Backrooms 9,168, the portrait quad (six additional corners when its texture is loaded) and separate mirror draw 2,340 bring the frame total to 83,244. These are expanded triangle corners and line endpoints, matching the checker.

Fresh gate and aerial views accompany this audit. Evidence harnesses stay outside the submitted repository; no camera or core edits are included. Performance depends on hardware. The full stock checker (including night), final submission/ZIP and each member's oral defense are not established by this local audit. Optional bonus eligibility, especially full display-list coverage after the mirror addition, is not guaranteed.

## Reflection optimization check (2026-12-08)

Static architecture already uses a display list. The mirror now computes reflection coordinates once for each of its 392 shared vertices, instead of repeating the calculation for 1,572 face corners every frame. Face-specific longitude seam correction is retained. A numerical guard also prevents a slightly negative floating-point `sin(pi)` from producing invalid tip coordinates through a fractional power.

An external comparison harness verified UV agreement within 0.000001, with identical positions and normals, at five camera locations including a coincident vertex; both reference and optimized calculations used the corrected tip formula. The rebuilt scene and lint pass. The final daytime-only checker reports 83,244 vertices, five textures, 238 colliders, zero failures and one timing warning (8.16 ms average draw). Before optimization the same checker measured 7.65 ms; timings vary, and this does not demonstrate a whole-scene speedup. Isolated mirror-draw medians were approximately 0.173 ms before and 0.170 ms after, a small difference that may be noise. No claim is made that the instructor's performance warning is eliminated. Night checks remain excluded.

## Phase 2 · Animate the Plot

*Counterform* is an abstract ribbon sculpture that folds through two unequal loops. The folds alternate copper and ivory, with charcoal inlays that recall the gallery's optical room. Its open silhouette changes as it circles *Unfolding*, revealing alternating views of the sky and courtyard through the ribbon. The fountain sits east of the entrance walk at plot coordinates `(9.5, 0, 40)`, with its 2.8 m outer radius clear of the 10 m gate approach. Inside, the door and curtains cue entry and reveal, and the tree, checkerboard, and inverted chair animate the surreal exhibits.

Press **P** at the plot to toggle the Bézier curve, control polygons, and midpoint marker. **O** toggles the entrance hold-open control. **F8** restores *Counterform* to its starting pose, resets the seeded fountain and indoor animations, clears the door hold, and hides the path guide. The entrance responds to proximity again on the following update.

### Required minimums

| Brief requirement | Team 6 implementation |
|---|---|
| At least six moving elements across three areas, with one visible from the street gate | Seven distinct elements across the forecourt, hall entrance, exhibition hall, and Backrooms. Each pair of door leaves or curtain panels counts once, and the full fountain counts once. *Counterform* and the fountain are visible from the gate. |
| Three nested levels with two simultaneous joints, each moving at least 30° or 1 m | Fixed base, turning trunk and turning crown. The two Y joints have respective amplitudes of 34° and 38° and a seven-second period. `uncannyTree()` in [SurrealInterior.cpp](src/SurrealInterior.cpp). |
| Two eased motions of at least one second, including a key-triggered off-center rotation of at least 45° | The **O** entrance control uses a 65° swing in 1.4 s at each outer jamb. The portrait curtains run automatically and take 2.4 s for each opening or closing transition. Reversal uses the current door angle as its new start. `openDoor()`, `updateDoor()` and `drawPortraitCurtains()` in [MyZone.cpp](src/MyZone.cpp). |
| At least three cubic Bézier pieces, 30 m of path, a forward-facing traveler, C¹ continuity, and a guide key | Four cubics form a 75.438 m loop with an equal derivative at every join. The sculpture's front faces along +Z and follows the analytical tangent. **P** shows the route, handles, and measured midpoint. `CourtyardSculpture` in [CourtyardAnimation.cpp](src/CourtyardAnimation.cpp). |
| At least 100 simultaneous particles with Euler integration, two acceleration terms, randomized emission, and an age-dependent appearance | 192 simultaneous drops use fixed Euler substeps accumulated from `frame.dt`, with gravity and linear drag. Azimuth, tilt, launch speed and lifetime are sampled separately. Drop width and color vary with age. `CourtyardFountain` in [CourtyardAnimation.cpp](src/CourtyardAnimation.cpp). |
| Phase 1 integration, reset, and city compatibility | The hall, Print Room, Backrooms pavilion, landmark, paths and reusable structures remain part of the plot. `FoldGallery` in [MyZone.cpp](src/MyZone.cpp) separates updates from the const draw. The stock checker detects moving geometry and verifies gate access. |

### Moving elements

| Element and area | Purpose | Trigger and parameters | Animation principle |
|---|---|---|---|
| *Counterform*, forecourt | Pairs the material of *Unfolding* with the optical corridor's black-and-ivory palette. The ribbon reveals a different silhouette as it moves. | Automatic at 4.0 m/s, one circuit in 18.86 s with up to 18° of roll about the route tangent. | Motion on an arc. Pitch and heading follow the tangent, and the gradual roll exposes both sides of the ribbon. |
| Fountain, east forecourt | Gives the courtyard basin a continuous water feature visible from the street. | 192 drops launch automatically at 5.9–7.2 m/s. | Arcs and follow-through. Gravity pulls the crest down, and the older drops narrow and darken. |
| Museum entrance leaves | Opens the central passage for arriving visitors. | Proximity or **O** triggers a 65° outward swing around each jamb over 1.4 s. | Slow in and out. The two leaves mirror one shared eased state. |
| Uncanny tree, Red Room | Makes the tree read as a jointed sculpture with an independently turning crown. | Automatic seven-second cycle with 34° trunk and 38° crown amplitudes. | Overlapping action. The crown inherits the trunk turn, with its own phase offset. |
| Portrait curtains, exhibition hall | Stages and frames the portrait reveal. | Automatic ten-second loop with 2.4 s transitions and 3.5 s fully open. | Squash and stretch across the fabric width as each set of pleats gathers at its fixed outer edge. |
| Checkerboard floor, optical room | Supports the illusion of a receding floor as the visitor approaches the red door. | Forward movement past 5 m sets the target to camera speed plus 5 m/s. A 0.18 s response smooths acceleration and braking. | Follow-through. Gray inlays move with the rows as the floor gathers speed and settles. |
| Inverted chair, Backrooms | Defies gravity as a kinetic installation among the still furniture. | Automatic 12 s loop with a 7.65 s anticipation hold, a 0.92 m fall over 1.18 s, a 0.20 m rebound, then a 1.70 s return. | Anticipation and follow-through. The drop, rebound, and return meet without a position or speed jump. |

### Math in code

#### Bézier loop

The four cubic control polygons are specified in plot-local metres as `(x, y, z)`.

| Segment | P₀ | P₁ | P₂ | P₃ |
|---|---|---|---|---|
| 0 | (0, 7, 38) | (6, 7.5, 38) | (11, 7.5, 32) | (11, 8, 25) |
| 1 | (11, 8, 25) | (11, 8.5, 18) | (6, 9, 12) | (0, 8.5, 12) |
| 2 | (0, 8.5, 12) | (−6, 8, 12) | (−11, 8, 18) | (−11, 7.5, 25) |
| 3 | (−11, 7.5, 25) | (−11, 7, 32) | (−6, 6.5, 38) | (0, 7, 38) |

At each join the two endpoint positions are equal. The derivative leaving the preceding segment is `3(P₃ − P₂)`, and the derivative entering the next is `3(Q₁ − Q₀)`. The equality holds numerically at all four joins, including the loop seam.

| Join | Shared endpoint | Derivative on both sides, metres per unit parameter |
|---|---|---|
| 0 → 1 | (11, 8, 25) | (0, 1.5, −21) |
| 1 → 2 | (0, 8.5, 12) | (−18, −1.5, 0) |
| 2 → 3 | (−11, 7.5, 25) | (0, −1.5, 21) |
| 3 → 0 | (0, 7, 38) | (18, 1.5, 0) |

At `u = 0.5` on segment 0, de Casteljau takes the adjacent midpoints `(3, 7.25, 38)`, `(8.5, 7.5, 35)`, and `(11, 7.75, 28.5)`. The second round gives `(5.75, 7.375, 36.5)` and `(9.75, 7.625, 31.75)`. Their midpoint is **(7.75, 7.5, 34.125)**, marked by the magenta sphere in the route photograph.

`CourtyardSculpture::init()` accumulates chord lengths with 160 intervals per cubic. Each frame, `setPose()` binary-searches the distance table for `(4.0 × time) mod 75.4382` and interpolates the neighboring parameter values. It evaluates the cubic with de Casteljau and calculates the analytic derivative
`3[(1−u)²(P₁−P₀) + 2(1−u)u(P₂−P₁) + u²(P₃−P₂)]`.
The normalized derivative becomes the model-space +Z axis in its orientation matrix. An 18° sinusoidal roll about that axis reveals the two faces without affecting the route or forward direction. The ribbon's own sweep is closed, with its crossing separated in depth. Its varying width and twist produce the two openings, and a slight crown in the surface catches the city lighting. At the same lap duration, advancing uniformly in the route parameter gives approximately 3.730–4.465 m/s. With the distance table, sampled 60 Hz speeds over two laps were 3.998–4.003 m/s.

#### Easing

`smoothstep()` clamps `u` to [0, 1] and computes `s(u) = 3u² − 2u³`. Its derivative `6u − 6u²` evaluates to zero at both `u = 0` and `u = 1`, giving the doors and curtains a soft start and stop. A full door swing reaches 32.5° after 0.70 s. On a target change, `updateDoor()` interpolates from the current angle. `openDoor()` applies the commented `T(p) Ry(θ) T(−p)` transform in each leaf's local frame.

#### Particle system

Each drop starts at basin-local `(0, 0.93, 0)`. Its azimuth is uniform over [0°, 360°), tilt is 8–15° from vertical, launch speed is 5.9–7.2 m/s, and assigned lifetime is 1.10–1.58 s. The seed and staged initial ages reproduce a fully populated plume after **F8**. An expired drop or one that reaches the water at `y = 0.32 m` respawns in the same slot. Width tapers from 0.031 m to 0.015 m in half-width and the tint shifts from pale blue to deeper cyan over the assigned lifetime.

`CourtyardFountain::update()` accumulates `frame.dt` and advances explicit Euler in 1/120 s substeps. With position `p` in metres and velocity `v` in m/s, the acceleration is `a = (0, −9.81, 0) − 0.30v` in m/s². Each step computes `p′ = p + v Δt` and `v′ = v + a Δt`, using the old velocity in both updates. For the requested hand calculation with `Δt = 0.1 s`, start at `p₀ = (0, 0.93, 0)` with `v₀ = (1.2, 6.6, 0)`.

| Step | Acceleration used (m/s²) | Resulting position (m) | Resulting velocity (m/s) |
|---|---|---|---|
| 1 | (−0.36, −11.79, 0) | (0.1200, 1.5900, 0) | (1.16400, 5.42100, 0) |
| 2 | (−0.3492, −11.4363, 0) | (0.2364, 2.1321, 0) | (1.12908, 4.27737, 0) |

#### Tree hierarchy

```text
Plot
└─ Hall     T(0, 0, −25)
   └─ Fixed base    T(−18.4, 0.18, 5.6) · Ry(−12°)
      └─ Trunk      Ry(34° sin(2πt/7))
         └─ Crown   T(p) · Ry(38° sin(2πt/7 − 0.85)) · T(−p)
                     p = (−0.05, 2.8, 0) in tree coordinates
```

The trunk pivots at the fixed base origin. Its transform carries the crown pivot as well as the lower branches. The crown then rotates around its own pivot. The two frames below were taken at 1.75 s and 5.25 s. Their local joint angles are approximately `(+34°, +25.08°)` and `(−34°, −25.08°)`.

### F12 evidence

| Tree at 1.75 s | Tree at 5.25 s |
|---|---|
| ![Tree with the trunk and crown turned toward the lounge](report/phase2-tree-a.jpg) | ![Tree with the trunk and crown turned the other way](report/phase2-tree-b.jpg) |

![Bézier loop in cyan, brown control polygons and handles, and a magenta midpoint marker](report/phase2-route.jpg)

![Fountain plume and basin on the east edge of the entrance court](report/phase2-fountain.jpg)

![Visitor-height view from the street gate with Counterform and the fountain](report/phase2-gate.jpg)

![Counterform beside Unfolding, showing the curved copper and ivory ribbon](report/phase2-sculpture.jpg)

### Validation and contributions

The stock `check team06` and `lint team06` passed. A separate 24-second run with the route guide on and the floor scrolling captured 180 poses, with at most 72,696 vertices and zero outside the plot. It verified that **P** adds and removes the guide and that **F8** restores the displayed geometry. A separate 180-second mixed-step simulation held 192 active drops throughout and measured a maximum drop radius of 2.157 m inside the 2.54 m water surface.

Sadra Shadmehry contributed the original tree, curtains, Backrooms chair, checkerboard floor and entrance animations. Arian Kheirandish directed the courtyard additions and Phase 2 completion, including the kinetic sculpture, fountain placement, and report. [Contributions and sources](#contributions-and-sources)
