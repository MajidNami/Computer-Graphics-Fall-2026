# Team 18 Project Architecture and Spatial Conventions

This reference summarizes the known Team 18 bus-terminal design. It is not a substitute for reading the current source. Before changing code, inspect the actual files and update this reference if the project architecture has materially changed.

## 1. Project identity

- Team: `team18` (two-person team).
- Plot: `TR-6`.
- Theme: modern bus terminal.
- Known plot dimensions from the Phase 1 implementation summary: 80 m × 100 m. Always read the current `ctx.plot` dimensions rather than assuming these values in code.
- The project is built inside the course CityLab repository and uses `tools/citylab.py`.

## 2. Coordinate convention to verify against the SDK

The Phase 1 brief and prior implementation notes use this convention:

- Plot origin `(0, 0, 0)` is the centre of the plot at ground level.
- `+y` is up.
- When looking toward the plot from its street/front side, `+x` is right.
- The front gate is on the `+z` edge and is centred around `x = 0`.
- The direction into the plot from the front is `-z`.
- The gate opening is 10 m wide and must remain unobstructed.

**Verify these conventions using the current SDK/template and actual scene.** Do not infer the bus model's local forward direction from the plot axes. Inspect the bus geometry and test it visually before deriving yaw, steering, or wheel axes.

For bounds, obtain half extents from the context (for example, `plot.width / 2` and `plot.depth / 2`, using the actual SDK member names). Avoid hardcoded `40` or `50` in reusable layout code.

## 3. Known Phase 1 structures

The earlier Team 18 implementation report described the following scene. Confirm each item still exists in the current branch:

- Two-storey main terminal building, reported height approximately 9.2 m.
- Main entrance with glass doors.
- Ground-floor interior intended to be walkable, including ticket-selling counters, staff, information desk, ATM, vending machine, waiting seats, and departure information display (the interior was added after the initial exterior implementation; inspect the current version).
- Covered boarding platform/canopy.
- Two static coach buses.
- Ticket/information kiosk and waiting pavilion.
- Terminal sign pylon, reported height approximately 6.5 m.
- Bus access/parking lanes, road markings, and a boom barrier.
- Trees, transit lamps, benches, grass/landscaping, plaza and pedestrian paths.
- Custom wave canopy and access-ramp geometry.

The bus-road connection and gate approach were discussed as later layout improvements. Inspect the current roads and do not assume the bus route, lanes, gate arrangement, or barriers are still exactly as initially implemented.

## 4. Known source-file map

The Phase 1 generation summary named these files:

| File | Previously reported responsibility | What to verify |
|---|---|---|
| `BusTerminalZone.cpp` | Zone registration, `init()`, scene-level `draw()`; later expected to host Phase 2 lifecycle methods | Actual class, methods, event handling, includes and registration |
| `TerminalTypes.h` | Color palette, constants, placement data arrays (platform columns, lamps, trees, benches, buses) | Current structures, types, arrays and coordinate units |
| `CustomShapes.h/.cpp` | Handcrafted wave canopy and access ramp | Actual vertices, faces, normals, winding and transforms |
| `ReusableAssets.h/.cpp` | Multi-part columns, lamps, trees, benches and coach bus drawing helpers | Actual helper signatures, local axes, component pivots, reuse counts |
| `TerminalStructures.h/.cpp` | Ground/circulation, terminal, boarding platform, kiosk, pavilion, sign and boom barrier | Current layouts, collision/clearance and transformation chains |
| `README.md` | Phase 1 report, later Phase 2 section | Keep Phase 1 content; append Phase 2 rather than replacing it |
| `team.json` | Team metadata | Complete real team member data; never invent names, IDs or GitHub handles |

Do not create a new file just because the table lists a component. Follow the existing project organization and use the smallest sensible number of files.

## 5. Existing visual and architectural decisions

Preserve the modern terminal identity: glass/steel/concrete language, blue/orange accents, a recognizable terminal sign, a visible canopy, pedestrian access, and a usable interior. Avoid turning the plot into a collection of unrelated animated objects.

The buses are important to the theme. Keep them visually recognizable and integrated with bus bays/platforms. Do not move the bus through walls, seats, waiting areas, the kiosk, the terminal, or neighboring plots merely to reach the required Bezier length.

A fountain/particle emitter is a possible Phase 2 addition only if a suitable landscaped area exists and pedestrian/vehicle circulation remains clear. Do not assume a fountain already exists.

## 6. Phase 2 hierarchy candidates

The hierarchy must be a real parent-child transformation chain, with correct pivots and simultaneous motion of at least two joints. Prefer the most natural assembly that the actual geometry supports.

A bus wheel/steering hierarchy is a strong candidate if the bus model has separable front-wheel geometry:

```text
BusRoot (path translation + heading)
└── SteeringPivot (front steering yaw)
    └── WheelAxlePivot (wheel spin)
        └── WheelGeometry
```

A second plausible design is a bus-rooted door/boarding-ramp assembly, with separate moving branches:

```text
BusRoot
├── PassengerDoorHinge (door rotation)
│   └── DoorGeometry
└── BoardingRampSlide (ramp extension)
    └── RampGeometry
```

Choose only after inspecting the actual bus model. The selected hierarchy must contain at least three nested coordinate levels, two joints moving simultaneously, each joint must meet the assignment's 30-degree rotation or 1-metre translation threshold, and the children must inherit parent transformations. Do not pretend separate unrelated scene objects form a hierarchy.

## 7. Data and asset loading

Phase 2 permits team data files loaded through `ctx.assetPath`. If using keyframe data or other external data, store it under the Team 18 directory and use the actual SDK's asset-path API. Do not use absolute paths tied to one developer's machine.

## 8. Git and collaboration

The team has used a fork workflow with a team branch named `team18` (at times the branch was referred to informally as `branch18`). Verify the actual branch name with `git branch --show-current` and remote names with `git remote -v`; never assume them. A PR is made from the fork's team branch to the original repository's target branch. Do not merge to local `main` unless the user explicitly asks for it.
