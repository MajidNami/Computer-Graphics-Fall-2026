# CityLab and OpenGL Restrictions — Team 18

This reference consolidates the known Phase 1 and Phase 2 restrictions. The current assignment PDF, CityLab SDK headers, generated team template, and CLI are authoritative if they differ from this summary.

## 1. Language and graphics stack

Use:

- C++17.
- Classic OpenGL immediate mode, consistent with the course template.
- The existing CityLab SDK (`citylab/CityLab.h` and its actual declarations).
- GLM for permitted matrix/vector operations.
- The C++ standard library, including `<cmath>` and `<random>` where appropriate.

Do not introduce external 3D models or unrelated rendering frameworks.

## 2. Prohibited APIs and techniques

The Phase 1 restrictions continue into Phase 2. Do not use:

- Shaders or shader programs.
- VBOs or VAOs.
- Framebuffer objects.
- `glLoadIdentity`, `glClear`, or other prohibited global rendering-state changes.
- Camera, projection, viewport, or fog modifications.
- External OBJ/FBX models.
- Thread creation, external timers, `sleep`, or pausing the program to drive animation.
- Frame counters to advance animation.
- Ready-made animation or physics libraries.
- Ready-made Bezier, spline, or curve functions from GLM or another library.

Use the exact prohibited-API list in the current Phase 1 PDF if making a compliance decision. Never infer that an API is allowed merely because it compiles.

## 3. Geometry, plot bounds, and gate

- Every generated vertex must remain inside the assigned plot's legal spatial bounds.
- Read actual dimensions from the plot context (do not hardcode the TR-6 half-width/half-depth for general layout code).
- The front gate opening is 10 m wide and must remain open and unobstructed. Preserve the gate even when adding road markings, moving vehicles, or animated barriers.
- No animated component may leave the plot at any time, including intermediate states, curve transitions, or particle motion.
- Do not let moving objects collide with or pass through stationary geometry.
- Avoid z-fighting by using small deliberate vertical offsets for stacked surfaces.
- Keep face winding and normals correct for custom geometry.
- Respect the current checker’s collider constraints and gate rules; inspect its output rather than guessing a collider maximum.

## 4. Vertex and performance budgets

- Maximum: 100,000 vertices per frame/draw, as defined by the assignment/checker.
- Phase 2 average `draw` time target: no more than 6 ms.
- Keep particle count fixed and bounded; do not continually grow containers.
- Prefer simple low-vertex particle geometry and reuse existing geometry helpers.
- Avoid unnecessarily dense meshes, repeated expensive calculations in `draw`, or per-particle high-resolution geometry.
- Use the checker and F3/performance display where available to verify actual performance.

## 5. Matrix and hierarchy rules

- Use matched `glPushMatrix()` / `glPopMatrix()` pairs.
- Keep every object in a documented local coordinate frame.
- Perform pivot rotation as translate-to-pivot, rotate, translate-back (equivalent to `T(p) * R * T(-p)` under the documented matrix convention).
- Verify actual OpenGL postmultiplication/call order; do not casually reverse the written matrix product.
- Parent transforms must affect all descendants in a genuine hierarchy.
- Do not calculate and assign each child’s final world position independently to fake a hierarchy.
- Use non-uniform scaling where required by Phase 1, preferably on leaf geometry nodes rather than hierarchy roots.
- For a path-following object, derive heading from the path derivative and map it to the model’s actual local forward axis.
- Determine wheel axle and steering axes from actual geometry, not assumptions.

## 6. Phase 2 lifecycle and timing

The CityLab calls `update(frame)` and then `draw(ctx)` for each frame.

- `update(frame)` changes time-varying state.
- `draw(ctx)` is `const` and reads state only. It must not increment time, spawn particles, change angles, or move objects.
- Use `frame.dt` for time-step integration and `frame.time` for elapsed-time or periodic motion.
- Do not use frame count as a time source.
- `reset()` is called by F8 and must restore every animation state, timer, route parameter, particle state, and key-triggered target to its initial value.
- `onKey` receives input. Avoid the reserved camera keys `w`, `a`, `s`, `d`, `q`, `e`; use another key and check the user is in the plot as required by the framework.
- Read exact callback signatures from the current generated template and SDK.

## 7. Bezier implementation rules

- Implement cubic Bezier evaluation manually using Bernstein polynomials or De Casteljau's algorithm.
- Implement the derivative manually.
- Minimum 3 cubic segments and a total route length of at least 30 m.
- Verify C1 numerically at every join. For equal parameter durations, the common sufficient tangent condition is `P3 - P2 = Q1 - Q0` along with endpoint equality `P3 = Q0`. If segment durations differ, account for the parameter-time scaling in the time derivatives.
- For a closed route, verify the last-to-first join as well.
- The moving object must face the direction of travel using the derivative.
- The route and its control polygon must be toggled by a key.
- Equal steps in the Bezier parameter are acceptable for mandatory marks; constant physical speed is an optional bonus.

## 8. Particle-system implementation rules

- At least 100 particles active simultaneously.
- Total acceleration includes gravity plus at least one of wind or drag.
- The emitter assigns random initial direction, speed, and lifetime within documented ranges.
- Particle size or colour changes with age.
- The system runs continuously without increasing the total particle count over time.
- Update particles in `update(frame)` with Euler integration and `frame.dt`.
- Reuse expired particle slots rather than continually appending particles.
- Document the exact integration variant used; match the manual report calculation to the code.

## 9. CLI commands

Run from the repository root. On Windows:

```powershell
py tools\citylab.py run team18
py tools\citylab.py check team18
py tools\citylab.py lint team18
py tools\citylab.py pack team18 --phase 2
```

Phase 1 packaging uses `--phase 1`. If a command is not accepted, inspect `py tools\citylab.py --help` and the checked-out CLI rather than inventing a substitute. The bundled script runs check and lint only; it does not launch the interactive GUI.
