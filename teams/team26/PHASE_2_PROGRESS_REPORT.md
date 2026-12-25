# Phase 2 progress report — team26 Wind Farm

This note records the Phase 2 split that was written into the team README when the phase started, then compares that split with the code now in `teams/team26`.

The course Phase 2 brief is *CityLab · Animate the Plot*. The team split, as recorded in `README.md`, is:

- Hossein Goodarzi: turbine and yard motion.
- Mobin Kabiri: Bézier inspection path and the particle system, in `src/InspectionPath.h` and `src/WindParticles.h`.
- Shared: keep the Phase 1 plot, reset every motion with F8, pass `check` and `lint`, and finish the Phase 2 README.

Later scene requests (bird, interiors, booth, parking, doors) were extra work on the same plot. They are listed under newly completed work, not as original Phase 2 brief items.

## A. Phase 2 tasks assigned to Hossein Goodarzi

| Task | Status | Files | What is in the code |
|---|---|---|---|
| Hierarchical turbine: tower, yawing nacelle, spinning rotor | COMPLETED | `Turbine.h`, `TurbineMotion.h`, `MyZone.cpp` | Five turbines. Rotor turns at 36 deg/s. Nacelle sweeps from -15 to 60 degrees. The rotor is drawn inside the nacelle yaw, so both joints move together. Changing `farmRoot_` still carries the group. |
| Eased hatch on key H | COMPLETED | `SiteMotion.h`, `Turbine.h` | Smoothstep from 35 to 110 degrees about the hinge, 1.6 s. A second press starts from the current angle. |
| Eased entrance barrier | COMPLETED | `GateWorks.h`, `Motion.h` | The boom starts lowered. Near the booth, B raises it to -86 degrees about the hinge in 1.4 s, and B again lowers it. The older timed side-road barrier was replaced by this gate boom. |
| Anemometer | COMPLETED | `SiteMotion.h` | Cups turn at 140 deg/s. |
| Windsocks | COMPLETED | `SiteMotion.h` | Four poles swing 28 degrees with period 2.6 s and different phases. |
| Shared motion helpers | COMPLETED | `Motion.h` | Smoothstep `3u^2 - 2u^3` and a sweep that can restart from the current value. |

The six-motion minimum is met by the rotor, nacelle, hatch, boom, anemometer and windsocks, spread across the landmark, the yard and the gate.

## B. Phase 2 tasks assigned to Mobin Kabiri

| Task | Status | Files | What is in the code |
|---|---|---|---|
| Cubic Bézier inspection path, at least 3 segments, at least 30 m, C1 joins, object facing the tangent, P to show the curve | NOT STARTED | `InspectionPath.h` | The file only keeps the call names used by `MyZone.cpp`. `drawInspectionPath` draws nothing. P only flips a flag. |
| Wind particle system, at least 100 particles, Euler integration, gravity plus wind or drag, random emission, size or colour by age | NOT STARTED | `WindParticles.h` | Empty stub. No particles are created or drawn. |
| README text, control-point maths, de Casteljau check, particle update example, path and particle screenshots | NOT STARTED | `README.md` | The Phase 2 section still ends with the marker that Mobin should add this material. |

## C. Shared tasks

| Task | Status | Notes |
|---|---|---|
| Keep Phase 1 minima and fix Phase 1 feedback | PARTIALLY COMPLETED | The plot, buildings, turbines and bonus objects are still present. Door openings, booth walls, parking and reused assets were corrected in this pass. |
| F8 resets every motion | PARTIALLY COMPLETED | Rotor, nacelle, hatch, boom, cabinet door, building doors, anemometer, bird and office fan reset. Path and particles have nothing to reset yet. |
| `check` and `lint` | COMPLETED for the current Hossein work | Latest run: `check` PASS with 0 warnings, `draw()` 4.73 ms, `lint` clean. |
| Phase 2 README | PARTIALLY COMPLETED | Hossein's motion table and smoothstep note are written. The Bézier and particle sections are still empty. |
| Optional bonus | PARTIALLY COMPLETED | Periodic windsock swing is implemented. Constant-speed path, Catmull-Rom and keyframes from a file are not. |

## D. Incomplete or partially completed tasks

1. **Bézier inspection path (Mobin).** No curve, no moving object, no control polygon.
2. **Particle system (Mobin).** No emitter and no Euler step.
3. **Phase 2 report maths and screenshots (shared, waiting on Mobin).** Control points, C1 numbers, de Casteljau at t = 0.5, particle hand calculation, path image and particle image are missing.
4. **Door collision while the leaf is closed.** CityLab only accepts colliders in `init()`. The doorway itself is open, so a visitor can walk in. The swinging leaf cannot add or remove a collider while the program runs.
5. **Phase 2 delivery still needs Mobin's path and particles** before the brief's minima for sections 4 and 5 are met.

## E. Newly completed tasks in this iteration

| Task | Status | Files | What changed |
|---|---|---|---|
| Administration entrance | COMPLETED | `Structures.h`, `BuildingDoors.h`, `MyZone.cpp` | The front wall now has a doorway. The leaf sits in that opening, turns about its hinge, and B opens or closes the nearer door. |
| Staff-building entrance | COMPLETED | same | Same construction, with a different leaf colour. |
| Security booth | COMPLETED | `GateWorks.h` | Solid walls, a front window toward the gate, side windows, glass in the openings, and an open doorway with no door. Desk, chair, monitor and switch stay inside. The boom is unchanged. |
| Second-floor stair landing | COMPLETED | `Structures.h` | Boxes and the pad at the top of the spiral were removed. Shelves and stores sit along the walls. |
| Solar panels | COMPLETED | `En1Solar.h`, `MyZone.cpp` | Four EN-1 racks, two by two, next to the substation. Team25 files were not edited. The city build only compiles each team's own folder, so the EN-1 panel shell, cells, tilt and posts were copied into `En1Solar.h`. |
| Garage and parking vehicles | COMPLETED | `Sv5Vehicles.h`, `Structures.h`, `MyZone.cpp` | SV-5 cars stand in both garage bays and in the parking spaces. The SV-5 truck is 16.6 m long and does not fit those bays, so the cars were used. Team23 files were not edited. |
| Turbine bases and asphalt | COMPLETED | `MyZone.cpp` | T2 and T3 sit closest to the cross road at z = -24. Their 1.8 m bases stay on the grass, with a gap to the asphalt. No turbine was moved, because none of the five bases crossed a road. |
| Parking behind both front buildings | COMPLETED | `MyZone.cpp` | The asphalt strips through the grass were removed. Four marked spaces sit directly on the rear edge of the existing cross road. |

## Verification notes

- Closed and open door views were taken from outside and from inside both front buildings. With the leaf open, the opening is clear and the interior is visible.
- The booth back view shows the open doorway and the furniture. The front view shows the framed window and the solid wall around it.
- The upper-floor stair opening is clear, with storage on the back shelves.
- The solar view shows four EN-1 modules in a compact 2 x 2 group beside the transformers.
- Garage and parking views show the SV-5 car model.
- Turbine views show the bases on grass beside the roads.
- Top and parking views show the four spaces meeting the rear asphalt, with no extra driveway through the grass.
- B-key routing was checked in code: the nearest of the boom, the cabinet, the staff door and the office door receives the press. H, F8 and the existing motions were left in place.
