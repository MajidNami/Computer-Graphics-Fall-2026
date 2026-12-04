# Team 13 — Aurora Park

| Member | Student ID | GitHub |
|---|---|---|
| Mahya Beheshti | 40131060 | mahya-beheshti |
| Mahsa Kashani | 40131034 | mahsa-kashani |

**Topic:** Amusement Park. **Plot:** SP-4, including SP-5, 160 × 100 m.
**Phase 1:** implemented in `src/MyZone.cpp`, C++17 and classic OpenGL.

Aurora Park uses coral, teal, warm cream, gold and dark navy as a consistent
visual identity. A tall entrance frames the Sky Wheel at the back. Visitors
follow the central promenade through a compass-pattern plaza, with Coral Run
on the left and the carousel and bumper-car pavilion on the right. A rear
food-and-games avenue, a ticket kiosk, shaded seating, gardens and perimeter
walks complete the site. All four attractions are custom models. Trees,
flowers, lamps and fences are also custom; only benches use SDK props.

## Layout and circulation

```text
                         -Z / rear
  +------------------------------------------------------+
  | ICE   GAMES    CAFE    FOOD    GIFTS    GAMES           |
  |================ rear food avenue ====================|
  |              SKY WHEEL              BUMPER CARS      |
  |                     |                     |          |
  |=============== cross promenade ======================|
  | CORAL RUN           |       garden        |          |
  | coaster             |------ link ----- CAROUSEL      |
  | station             |       garden        |          |
  |                  CENTRAL PLAZA ----- link |          |
  |================ front promenade =====================|
  | garden seats  TICKETS |           shaded cafe seats   |
  |                      |                               |
  |                   MAIN GATE                          |
  +----------------------   -----------------------------+
                         +Z / street
```

The layout maps design coordinates through `plot.width / 80` and
`plot.depth / 100`. Those divisors describe the design canvas, not assumed
plot bounds. `init()` obtains the actual dimensions and height from
`ctx.plot()`. Circular rides cancel the layout's horizontal stretch before
applying their own size; they remain circular on a double-width plot.
Their footprint scales are capped by the available width and depth.
The same transforms are applied to colliders. The framework's central
10 m street gate remains unobstructed. Fenced attractions have deliberate
front openings connected to the pedestrian network.

![Park overview](report/overview.png)

## Academic requirement checklist

Every function below is in `src/MyZone.cpp`.

| Requirement | Implementation and evidence |
|---|---|
| At least 3 structures; 4 for a double plot | `drawFerrisWheel`, `drawRollerCoaster`, `drawCarousel`, `drawBumperPavilion` |
| At least 8 separately modelled components per structure | Component inventories below; SDK props are excluded |
| Structure taller than 8 m | Sky Wheel reaches about 31.2 m on SP-4; carousel reaches 9.1 m |
| Landmark at least 4 m, at least 5 components | Sky Wheel: plinth, feet, legs, braces, axle, rims, spokes, cabins and details |
| Translation, rotation and scaling in multiple places | `box`, `beam`, `drawCabin`, `drawCarousel`, `drawPark`, `drawLandscape` |
| Nonuniform scaling in at least 3 components | Unit-box dimensions in `box`; ellipsoid foliage in `drawTree`; canopy in `drawCabin`; bevelled stall roofs in `drawFoodStall` |
| Rotation about an axis other than Y | Wheel and spokes rotate about Z; rim rotates about X; `beam` aligns to arbitrary structural directions |
| Two fixed, off-centre pivots | Left and right entrance leaves in `drawEntrance`; explicit `T(p)`, `R`, `T(-p)` comments |
| Three custom geometries, each reused at least five times | `drawTree`: 13; `drawParkLamp`: 10; `drawCabin`: 12; also `drawFoodStall`: 7, `drawHorse`: 12, `drawFlowerBed`: 27 |
| Reuse through varied transforms | Radial horse frames; tree rotation and height variation; rotated fences of varying length; cabin roof scales |
| Two handmade closed geometries | `drawCanopy`: scalloped polygonal roof; `drawPrismRoof`: bevelled six-sided roof profile, neither loaded from a model |
| At least one handmade geometry has 10+ faces | Canopy: 12 upper triangular faces plus 12 underside triangles; prism: 6 side quads plus 12 end-cap triangles |
| Correct raw primitives and normals | Both roof functions use `glBegin`/`glEnd`, upward initial normal, outward face normals and closed undersides/end caps |
| 3+ hierarchy levels and 12 terminal components | `drawFerrisWheel` → wheel frame → 12 radial spoke frames → suspended cabin frames → cabin details |
| Parent moves all children | H changes only the attraction's parent translation in `draw`; compare `report/parent-before.png` and `report/parent-after.png` |
| Whole-plot ground and circulation | `drawGround`: central spine, front/rear cross paths, perimeter walks, garden links and patterned plaza |
| Landscaping and facilities | `drawLandscape`, `drawFacilities`, custom lamps/trees/flowers, ticket booth, six rear stalls, umbrellas and SDK benches |
| Namespace and SDK compatibility | `namespace team13`, `citylab::Zone`, `CITYLAB_REGISTER_ZONE(team13::MyZone)` |
| Const drawing and one-time setup | `init` creates two sequential display lists and registers colliders; `draw` only renders; no time-dependent animation |
| Reset and reproducibility | Static default scene; F8 resets all optional demonstration toggles |
| Under 100,000 vertices | Actual checker count and full output are in `report/validation.txt` |
| Bounds, gate, stack balance, classic API | Actual `check` and `lint` results in `report/validation.txt` |
| Team-only implementation | Code, report and captures are confined to `teams/team13/`; framework/configuration unchanged |

### Individually modelled structure components

- **Sky Wheel:** base platform, four foundation blocks, four support legs,
  diagonal gold braces, two cross braces, central axle, four concentric rim
  rings, two spoke layers, twelve transverse rim links, suspension arms,
  twelve cabins, cabin bodies, window posts, seats, roof panels, hub, sign
  and safety enclosure. Each cabin has its own local coordinate system.
- **Coral Run:** ground pad, continuous inner and outer rails, cross ties,
  lower spine, paired vertical pillars, diagonal braces, concrete footings,
  station platform, two steps, station posts, handmade roof, sign, safety
  enclosure and four train cars with bodies, seats, restraint bars,
  couplers and wheel blocks. The periodic track has a flat station section
  and a rising/falling rear hill. Adjacent rail segments share endpoints,
  including the seam at 2π.
- **Carousel:** outer plinth, rotating deck, central column, six outer roof
  posts, twelve ride poles, twelve horses (body, neck, head, saddle, four
  legs, tail and ears), alternating roof panels, twelve eave ornaments,
  finial, entrance sign and fence.
- **Bumper Cars:** base, inset driving floor, six support columns, column
  caps, two roof slabs, six roof trim strips, enclosure and sign. Six cars
  each have a bumper, body, seat, steering stalk and overhead pickup pole.

## Transformations and mathematical evidence

### Two gate hinges

`drawEntrance` models a leaf in entrance coordinates. The left hinge is
`p = (-post, 0, 0)`, and the right hinge is `(post, 0, 0)`. The corresponding
rotations are +82° and −82° about Y. Each leaf's centre is 1.1 m inward
from its hinge before rotation. The matrix is:

`Mleaf = T(p) · Ry(angle) · T(-p)`.

Applying it to the hinge gives `T(p) · Ry(angle) · 0 = p`, so the hinge
stays fixed. The entrance parent then places the whole assembly at
`z = 45` in design coordinates. The leaves are stopped in their open pose.

### Math in code and hand-calculated vertex

Press **M** near the plot to show an optional roof proof in the front garden.
`drawMathExample` applies the following matrix to the handmade roof:

`M = D · T(-25, 0.8, 38) · T(p) · Rz(20°) · T(-p) · S(2, 1, 1.5)`

Here `p = (-1, 0, 0)` and `D = S(scaleX, scaleY, scaleZ)` is the layout-to-plot
mapping. The rightmost factor acts first. S changes the roof proportions;
the three middle factors turn it about the off-centre hinge; the outer
translation places it in the garden. D converts design metres to plot
coordinates. This diagnostic is off in the default scene.

Choose the raw front-cap vertex `v = (1, 0, 1, 1)` in `drawPrismRoof`.
With `cos(20°) = 0.93969262` and `sin(20°) = 0.34202014`:

1. `S v = (2, 0, 1.5)`.
2. `T(-p) S v = (3, 0, 1.5)`.
3. `Rz(20°) ... = (2.81907786, 1.02606043, 1.5)`.
4. `T(p) ... = (1.81907786, 1.02606043, 1.5)`.
5. Garden placement gives `(-23.18092214, 1.82606043, 39.5)`.
6. On SP-4, `D = S(2,1,1)`, giving plot coordinate
   **`(-46.36184428, 1.82606043, 39.5)`**.

The gold marker uses these independently calculated constants, rather than
the roof's matrix stack. Its centre coincides with that raw vertex.
City coordinates add `(230, 0, -220)` to the plot coordinate on SP-4.

### Transformation-order experiment

Press **T** to exchange the nonuniform scale and the pivot operation:

`M' = D · T(-25, 0.8, 38) · S(2,1,1.5) · T(p) · Rz(20°) · T(-p)`.

The same vertex passes through `(2,0,1)`, `(1.87938524,0.68404029,1)`,
`(0.87938524,0.68404029,1)`, then `(1.75877048,0.68404029,1.5)`.
After garden placement and D its plot coordinate is
**`(-46.48245904, 1.48404029, 39.5)`**. The position differs because a
nonuniform scale and a rotation do not commute. The marker switches to
this second independent result. Compare the two captures:

| Original order | Exchanged order |
|---|---|
| ![Original matrix](report/math-before.png) | ![Exchanged matrix](report/math-after.png) |

### Hierarchy

```text
Plot
└─ Ferris attraction: T(0,0,-29*scaleZ), uniform footprint scale
   ├─ platform / foundation / support legs / braces / fence
   └─ Wheel assembly: T(0,15.5,0) · Rz(8°)
      ├─ front and rear rims / hub
      └─ Radial spoke frame [12]: Rz(index*30°)
         ├─ front spoke / rear spoke / rim axle
         └─ Cabin frame: T(0,11.5,0) · Rz(-8°-index*30°)
            ├─ suspension arm
            └─ Cabin geometry: T(0,-1.8,0)
               ├─ body / belt / four window posts / seat
               └─ roof frame: T(0,0.9,0) · S(1,0.45,0.8)
                  └─ handmade panelled canopy
```

Counterrotation cancels the accumulated spoke rotation so cabin floors
remain horizontal. **H** adds `(3,0,0)` in plot metres at the attraction
parent only. Supports, rims, spokes and all twelve detailed cabins move
together. Its collider is intentionally left at the normal position for
this optional visual demonstration; use F8 to restore the normal scene.

## Running and validation

```powershell
py tools\citylab.py run team13
py tools\citylab.py check team13
py tools\citylab.py lint team13
```

On the implementation machine `py` reports `Requested Python version (3)
is not installed`, although `python` is available. The actual successful
commands use that installed interpreter:

```powershell
python tools/citylab.py run team13 -- --frames 3
python tools/citylab.py check team13
python tools/citylab.py lint team13
```

`--frames 3` closes the interactive smoke test automatically. Omit it to
walk around normally. The checker runs its own 90-frame test and captures
day, aerial, street and night views. Full final output is preserved in
`report/validation.txt`; the framework also generates
`build/check/team13.json` and `build/check/team13/*.png`.

| Key | Action |
|---|---|
| M | Show/hide the handmade-roof vertex proof |
| T | Show the proof and swap the scale/pivot order |
| H | Move the wheel parent three metres for the hierarchy test |
| F8 | Restore the default static park |
| F9 | Framework camera mode switch |
| F12 | Framework screenshot |

![Inside the entrance](report/entrance.png)
![Wheel detail](report/wheel.png)

## Scope, limitations and attribution

Rides are deliberately static for Phase 1. Lamps are modelled fixtures;
they do not add OpenGL lights or change the city's lighting. No textures,
downloaded models, shaders or third-party graphics dependencies are used.
Safety colliders conservatively block ride footprints; visitors explore
the paths and approach attraction entrances rather than boarding rides.
The proof and parent-offset controls are presentation aids, not animation.

All custom geometry and signage are procedural. SDK `props::bench` is
provided by this repository. The project PDF and SDK headers informed the
implementation. OpenAI Codex assisted with design, code, report drafting,
build/check/lint execution and screenshot capture. Images are unedited
CityLab renders. Team members should add their actual individual work
contributions before academic submission; this report does not invent
contributions on their behalf.
