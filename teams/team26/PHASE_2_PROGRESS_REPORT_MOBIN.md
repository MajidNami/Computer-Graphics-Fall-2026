# Phase 2 progress report — team26 Wind Farm

Updated by Mobin Kabiri on `team26-phase2-mobin`, based on Hossein Goodarzi's [handoff](PHASE_2_PROGRESS_REPORT.md) at `2c0d236`. The [Phase 2 README](README.md#phase-2) contains the calculations, controls, five F12 views and two timed camera close-ups.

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

The drone and dust bring the two-person plot to eight distinct examples before counting the doors, bird or fan.

## B. Phase 2 tasks assigned to Mobin Kabiri

| Task | Status | Files | What is in the code |
|---|---|---|---|
| Inspection flight | COMPLETED | `InspectionPath.h` | Six survey stops converted to six cubic Bézier segments. The closed 91.67 m loop has six C¹ joins. The drone's nose follows the analytic tangent at approximately 5 m/s. |
| File-driven camera | COMPLETED | `MyZone.cpp`, `InspectionPath.h`, [camera_keyframes.txt](assets/camera_keyframes.txt) | One call in init loads five time/pitch pairs through ctx.assetPath. A moving lens scans the tower independently of flight direction. |
| Guides and midpoint | COMPLETED | `InspectionPath.h` | P toggles the cyan route, orange polygon, control points and a sphere at (8.4375, 11, −6.875). |
| Wind particles | COMPLETED | `WindParticles.h` | 160 reusable slots, random direction, speed and lifetime, semi-implicit Euler, effective gravity and wind aligned to the nacelle. Dust shrinks and lightens with age. |
| Report | COMPLETED | `README.md`, `report/phase2-*.png` | Minimums, motion table, transform tree, easing, controls, six derivative checks, de Casteljau, two Euler steps and five F12 views. |

## C. Shared tasks

| Task | Status | Verification |
|---|---|---|
| Phase 1 integration | COMPLETED for the feedback recorded in the handoff | Retained the layout and the corrections in section E. CityLab confirmed the bounds and open gate. |
| F8 | COMPLETED | MyZone resets the existing mechanisms and calls both new reset functions. The drone returns to A, guides disappear and the seeded dust cloud is reproducible. |
| CityLab | COMPLETED | Run, check and lint passed on Intel graphics. With the new camera, the checker reported 82,764 vertices and 2.01 ms average draw time with zero warnings. An earlier llvmpipe run before the camera addition warned at 8.37 ms. |
| Phase 2 README | COMPLETED | Section B covers the additions. The current gate uses B and a 1.4 s hinge sweep. |
| Optional periodic motion | COMPLETED | Four windsocks with distinct phases in `SiteMotion.h`. |
| Optional constant speed and Catmull–Rom | COMPLETED | `initInspectionPath` builds cubic handles and a 384-interval distance table. `updateInspectionPath` interpolates the distance lookup. |
| Optional keyframes from a file | COMPLETED | `inspectionCameraPitch` eases between keys and mirrors the scan after 5 s. F8 returns the camera to −32°. |

## D. Scope and verification

- A camera test verified the five angles, the return sweep, reset and timing at 30, 60 and 144 Hz. A second four-key file changed the pitch in the same test binary. Missing or invalid data triggered a log message and a level camera.
- The existing doorway collider is static. A closed leaf can still be walked through. The CityLab context offers no operation to remove or move that collider at runtime.
- A 120 s simulation at each of 30, 60 and 144 Hz checked all six joins including wraparound, bounds of the dust cloud and reset reproducibility. Speed stayed within 4.94–5.06 m/s.
- F12 views show the landmark twice from one camera, the inspection guides, the dust plume and the entrance at 1.7 m. The checker detects moving geometry and validates the gate, plot bounds, OpenGL state and folder size.

## E. Site corrections carried forward from Hossein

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

## Hossein’s original verification notes

- Closed and open door views were taken from outside and from inside both front buildings. With the leaf open, the opening is clear and the interior is visible.
- The booth back view shows the open doorway and the furniture. The front view shows the framed window and the solid wall around it.
- The upper-floor stair opening is clear, with storage on the back shelves.
- The solar view shows four EN-1 modules in a compact 2 x 2 group beside the transformers.
- Garage and parking views show the SV-5 car model.
- Turbine views show the bases on grass beside the roads.
- Top and parking views show the four spaces meeting the rear asphalt, with no extra driveway through the grass.
- B-key routing was checked in code: the nearest of the boom, the cabinet, the staff door and the office door receives the press. H, F8 and the existing motions were left in place.
