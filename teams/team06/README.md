# Fold Gallery · گالری هنر

Phase 1 · Build the Plot · `team06` · Culture & Education · `CU-6` · 80 × 100 m

| Member | Student ID | GitHub |
|---|---|---|
| Arian Kheirandish | 40231413 | `ArianKheir` |
| Sadra Shadmehry | 40231062 | `sadrashadmehry` |

Fold Gallery is a campus for art made by bending and shaping flat material. A copper-colored ribbon stands in the street sightline, framing the entrance to the Exhibition Hall as visitors pass through the gate. The paved court carries visitors around either side of the sculpture and past outdoor reliefs to the terracotta Print Room, the teal Making Studio, or the main hall. A pair of shallow ceramic basins, groves of copper and sage maples, and a path around the back make the outdoor space part of the exhibition. The folded maple leaves carry the geometry of the exhibition into the gardens.

![Dimensioned site plan showing the buildings, gate, ribbon and basins](report/site-plan.png)

## Phase 1 coverage

| Brief requirement | Implementation |
|---|---|
| Complete ground and paths | [`grounds()` and `gardens()`](src/MyZone.cpp) cover the site with a 9 × 11 landscape grid, a paved forecourt, three connecting approaches, a rear loop, and planted beds. The gate approach uses the plot’s actual frontage and gate width. |
| Three main structures, eight parts each, one over 8 m | [`exhibitionHall()`](src/MyZone.cpp) rises to about 11.6 m and has 22 façade fins alone. The Print Room has 11 roof fins. The Making Studio has 11 canopy rafters. Both pavilions use [`pavilion()`](src/MyZone.cpp), with different roofs, façades and workbenches. All three entrances face the street. |
| Street-visible landmark with five parts and height ≥ 4 m | [`ribbonCourt()`](src/MyZone.cpp) assembles the 11 m-tall *Unfolding* from a closed ribbon, three plinth layers, two mounts, and a two-piece plaque. |
| Translation, rotation, nonuniform scale and a non-Y rotation | [`Placement::apply()` and `block()`](src/GalleryGeometry.cpp) place objects and scale the unit box. The mullions, façade fins, and canopy rafters each use three different scale factors. The relief folds, sign strokes, and branches rotate about Z. |
| Two rotations about an off-center point | [`openDoor()`](src/MyZone.cpp) swings the two door leaves by ±65° about their respective outer jambs. The three pivot calls are labeled in place. |
| Three reusable multi-part geometries, five placements each | [`artwork()`, `seat()`, and `bollard()`](src/GalleryGeometry.cpp) are reused 44, 10, and 14 times. Each object type has a distinct placement rule or table with varying yaw or scale. |
| Two closed handmade meshes with at least ten faces in one | [`ribbon()`](src/GalleryGeometry.cpp) emits 192 quads around a closed swept section. `galleryDoor()` and `foldedRoof()` use closed polygon extrusions. `ceramicVessel()` closes both the base and the interior bottom of the revolved profile. |
| Three nested local frames and twelve leaf-level parts | [`exhibitionHall() → hallRoof()`](src/MyZone.cpp) nests the hall, roof assembly, and individual roof bays. Each bay owns 14 separate mullions and a folded roof leaf. |
| City contract and static discipline | [`FoldGallery`](src/MyZone.cpp) compiles static geometry and registers colliders during `init()`. Draw calls use classic OpenGL and the SDK. The plot uses zero textures, zero additional lights, and zero moving objects. |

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

`FoldGallery::init()` records the full site once using `GL_COMPILE`. `draw()` replays the list, with a direct-drawing fallback for allocation failure. For the performance experiment, the same scene was built with display-list allocation bypassed and the two builds were checked in alternation.

On the same Apple M5, the median of three 90-frame checker averages was 2.683 ms with direct submission and 2.570 ms with the display list, a reduction of about 4%. Both modes measured 92,056 vertices per frame.

### Canopy shear

`pavilionCanopy()` applies a shear using `glMultMatrixf()`. For the Print Room, `k = +0.23`, so the canopy at depth `z` slides by `+0.23z` along X. The studio uses `k = −0.23`. The posts under both canopies are placed using the same rule.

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

`gardenTree()` calls `branch()` at depth 3. Each nonterminal branch places two shorter branches on its curved centerline and rotates them about Y and Z. The result is seven tapered branches and four terminal sprays of 18 folded leaves per tree. Leaves follow a golden-angle spiral and attach to the branch by stems. Each tree submits `56 + 6 × 44 + 72 × (24 + 2) = 2,192` immediate-mode vertices, or 2,664 triangle corners and line endpoints after expanding the bark strips and caps. The site contains 24 trees.

### Surface of revolution

`ceramicVessel()` uses nine `(radius, height)` samples and 18 angular slices. It computes `Ry(θ) · (r, y, 0) = (r cos θ, y, −r sin θ)` for every ring and joins successive rings with quads. The final samples roll inward across the rim and descend to the inside floor. The inner and outer bottoms are capped with triangles.

## CityLab views

Captured through CityLab’s F12 screenshot command.

- [Gate at a visitor’s eye height](report/gate.jpg)
- [Aerial view](report/aerial.jpg)
- [Close view of *Unfolding*](report/ribbon.jpg)
- [Exhibition Hall interior](report/interior.jpg)
- [Print Room interior](report/print-room.jpg)

## Contributions and sources

| Member | Confirmed contribution |
|---|---|
| Arian Kheirandish | Supplied the assignment and confirmed both member records. Individual implementation contributions are pending confirmation. |
| Sadra Shadmehry | Individual contributions are pending confirmation. |

The zone uses CityLab SDK primitives and original geometry. The exhibits use procedural meshes and colors; there are no imported models, images, or textures. Complete the brief’s tooling disclosure and individual contributions before submission.
