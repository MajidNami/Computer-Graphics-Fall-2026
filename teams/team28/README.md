# team28 · Car Factory

This folder belongs to your team alone. Do not change anything outside
`teams/team28/`; CI rejects a pull request that does.

## Members

| Name | Student ID | GitHub login |
|---|---|---|
| AmirHossein Motaghian | 40131043 | amirhossein2831 |
| Mobin Zaki | 40131017 | MobinZ16 |

## Place

- Plot: EN-4, Energy and Industry district, 80 × 100 m
- Place from `city/places.json`: `car-factory`
- The idea in one paragraph: The plot is an automobile production campus. Visitors enter through a marked loading canopy and follow a central road to the assembly hall. The paint shop, administration office, shipping crates, lamps, trees, a finished car and a robot landmark explain the production process at pedestrian scale.

## Phase 1 checklist

| Requirement | Implementation |
|---|---|
| Ground and paths | Full grass ground, central entry road, cross roads and service roads |
| Main structures | Assembly hall, paint shop and administration office |
| Landmark | 12-part robotic car display beside the entrance |
| Transformations | Translation, rotation, non-uniform scaling, and Z-axis arm rotations |
| Pivot rotation | Two car doors use explicit `T(-p)`, `R`, `T(p)` comments in `MyZone.cpp` |
| Reuse | `tree`, `lamp` and `crate` are each instanced six or eight times |
| Custom meshes | `carBody` is a closed 12-face hand-built mesh, and `sawRoof` is a second closed hand-built mesh |
| Hierarchy | Assembly hall uses root, bay and machine/window coordinate levels |

## Math in code

The entrance car body is placed with `T(0, 0, 31) · S(1.2, 1.2, 1.2)`. Each hinged door uses the local sequence `T(p) · R_y(±28°) · T(-p)`, where the hinge is at the side of the car body. The assembly hall uses a root translation, a bay translation, and local machine translations. This preserves the hierarchy when the root position changes.

## Validation status

`citylab.py lint team28` reports no source-rule violations. The local `check` passes all runtime checks when the repository is built with the required OpenGL/X11 packages. The repository currently has no `team28` record in `city/registry.json`, so staff must register team28 for the official checker to recognize EN-4. Until then, the checker uses free plot CO-6. The two member rows in `team.json` still need the real names, student IDs and GitHub logins.

## Phases

| Phase | What we built | Status |
|---|---|---|
| 1 | Car-factory campus, custom meshes, hierarchy and reusable parts | Implemented |
| 2 | | |
| 3 | | |

## Keys

| Key | What it does |
|---|---|
| | |

## Sources and licences

List every image or file you did not make yourselves, with its address and licence.

## Verified screenshots

- [Front view](report/front.png)
- [Aerial view](report/aerial.png)
- [Street view](report/street.png)
- [Night view](report/night.png)

## Local checker result

The checker completed with 0 failures. It measured 9,486 vertices per frame, 1.75 ms average draw time, all vertices inside the 80 × 100 m plot, an open gate, and balanced OpenGL state. It used free plot CO-6 because team28 has not yet been added to the staff registry.
