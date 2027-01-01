# CityLab Assignment Requirements — Team 18

Use this file as a concise checklist. For grading disputes or exact wording, consult the original Phase 1 or Phase 2 assignment PDF in the repository/course materials. This file reflects the requirements discussed and extracted for Team 18; it is not permission to invent missing rubric details.

# Phase 1 — Build the Plot

## Goal

Create a complete, static, walkable themed plot using C++17, Classic OpenGL, the CityLab SDK, and GLM. For Team 18 the theme is a modern bus terminal on plot TR-6.

## Known Phase 1 grading minimums

Verify against the Phase 1 PDF and current source before making a claim:

- A complete ground design; no large empty uniform ground patch beyond the assignment limit (known rubric wording: no uniform patch larger than 20 m × 20 m).
- Paths from the gate to the main structures.
- At least 3 main themed structures (at least 4 for a double plot); each has at least 8 geometric parts. `props::` objects do not count as those parts.
- At least one structure is at least two storeys or more than 8 m tall.
- At least one landmark/hero object is at least 4 m tall and has the required geometric parts.
- Meaningful translation, rotation, and scale; at least 3 non-uniform scales; at least one rotation around a non-Y axis.
- At least 2 parts rotated around a non-centre pivot using the correct translate/rotate/translate-back sequence, commented in code.
- At least 3 custom multi-part reusable geometry helpers, each instantiated at least 5 times with varied transforms using arrays or loops. Helpers must genuinely contain multiple components, not just wrap one primitive.
- At least 2 closed, counter-clockwise handcrafted shapes created vertex-by-vertex with immediate-mode OpenGL; at least one has at least 10 faces. Normals must be appropriate for face orientations; follow the assignment's required normal call convention.
- At least one hierarchy with 3 or more nested coordinate levels and at least 12 leaf parts; moving/rotating the root moves all descendants. Avoid putting non-uniform scaling on hierarchy roots.
- `namespace team18`, setup in `init()`, `draw()` const according to the actual SDK, balanced matrix stack, project files within `teams/team18/`.
- `py tools\citylab.py check team18` must PASS with no failed checks; lint must report no errors.
- All vertices inside the plot, gate open, and no more than 100,000 vertices per frame/draw.

## Known Phase 1 Team 18 design baseline

The reported Phase 1 design had a two-storey main terminal (reported approximately 9.2 m tall), boarding canopy/platform, two static buses, ticket/information facilities, waiting pavilion, terminal sign pylon (reported approximately 6.5 m), boom barrier, roads, walkways, landscaping, and custom canopy/ramp geometry. The actual current source is authoritative; do not assume every detail remains unchanged.

## Phase 1 report

The Phase 1 report belongs in `teams/team18/README.md` and includes the required design/map, minimums table, Math in Code matrix chain, manual transformed-vertex calculation with sphere verification, transform-order swap experiment with before/after screenshots, hierarchy tree, required F12 screenshots, member contributions, and AI-use notes. Keep this material when appending Phase 2.

---

# Phase 2 — Animate the Plot

## Overall goal

Add meaningful, continuous animation to the Phase 1 bus terminal. Phase 2 is worth 100 points plus up to 10 optional bonus points. Phase 1 geometry remains; animation is added to it.

## 1. Moving elements — 10 points

For a two-person team, provide at least 8 different moving-element types distributed across at least 3 distinct areas of the plot. At least one moving element must be visible from the entrance gate.

The assignment defines a moving element as a plot part whose position, angle, or scale changes over time. Colour-only changes do not count. `props::` objects do not count. Several instances of the same element type count as one element. Motions copied exactly from repository/sample examples do not count toward the minimum.

Quality matters: movements should be meaningful in a real bus terminal, use believable speeds/durations/angles, be smooth with no jumps, and coordinate related parts. At least two pairs of components should have dependent motion (for example, wheels and bus speed; barrier and approaching bus). At least two movements should demonstrate animation principles such as anticipation, follow-through, squash/stretch, or movement along an arc. Document the principles used.

A plausible Team 18 palette of distinct motion types (verify actual implementation):

- Bus moving along the terminal route.
- Bus steering assembly.
- Bus wheels.
- Passenger door.
- Boarding ramp or another articulated passenger-access component.
- Boom barrier.
- Terminal sliding entrance doors.
- Baggage conveyor.
- Luggage moving on conveyor.
- Fountain particles.

Do not double-count instances. Only claim eight after source and visual verification.

## 2. Moving hierarchy — 10 points

- At least one topic-appropriate structure with at least 3 nested coordinate levels.
- At least 2 joints move simultaneously.
- Each joint visibly rotates by at least 30 degrees or translates by at least 1 metre.
- Each joint rotates/translates about its correct local pivot/axis.
- Child motion must combine with all parent transforms through hierarchy; root movement must carry the complete hierarchy.
- Use custom team geometry, not `props::` objects.

A bus hierarchy can be suitable if supported by the actual model, for example bus root → steering pivot → wheel-spin pivot → wheel geometry. A separate door/ramp hierarchy may also be suitable if it is a genuine parent-child chain. Inspect the actual geometry and choose the cleanest demonstrable solution; don't claim hierarchy from unrelated objects.

## 3. Interpolation and easing — 10 points

- At least 2 eased movements.
- Each movement lasts at least 1 second.
- One is started by a key; another is triggered by time or a repeating cycle.
- The easing function slows both the start and end; linear interpolation alone is insufficient.
- At least one movement rotates by 45 degrees or more around a point other than the part's centre.
- Comment the pivot transformations.
- If a key is pressed again during motion, reverse/retarget from the current state without a jump.

A natural pair for the bus terminal is a key-triggered passenger door and an automatic or bus-triggered boom barrier. Use named constants with real units (seconds, metres, degrees, metres/second).

## 4. Cubic Bezier path — 15 points

- At least 3 cubic Bezier segments.
- Total path length at least 30 metres.
- All joins satisfy C1 continuity, including last-to-first for a closed route.
- At least one object follows the path over time and always faces its direction of travel.
- Direction comes from the Bezier derivative.
- A key toggles the curve and its control polygon.
- Compute the curve manually using Bernstein polynomials or De Casteljau; ready-made curve functions are not accepted.
- Equal steps in parameter `t` are accepted for mandatory marks. Constant physical speed is an optional +3 bonus.

For consecutive equal-duration cubic segments, check endpoint equality (`P3 = Q0`) and tangent equality (`P3 - P2 = Q1 - Q0`). If segment time durations differ, include the appropriate derivative scaling. Use a numerical tolerance and report the residual at each join. Do not rely only on a visual impression of smoothness.

For the bus, inspect its actual local forward axis and transform the derivative-derived heading accordingly. Test straight portions, curves, segment joints, and route wraparound.

## 5. Particle system — 15 points

- At least 100 particles simultaneously active.
- Total acceleration includes gravity and at least one more component: wind or drag.
- Emitter randomly chooses direction, speed, and lifetime within specified ranges.
- Particle size or colour changes with age.
- Continuous operation; total particle count must not grow indefinitely.
- Update particles using Euler integration and `frame.dt`.

A decorative fountain in an available landscaped part of the bus terminal is a suitable theme match if it does not obstruct paths or roads. Use a fixed-capacity pool, recycle expired particles, and use simple low-vertex shapes.

## 6. Phase 1 integration, code, and city compatibility — 30 points

- Preserve all Phase 1 minimums and fix Phase 1 feedback issues. Animation is added, not substituted for Phase 1 geometry.
- Change motion variables only in `update`; `draw` only reads them. Each movement should have a separate function/class and named constants.
- F8 resets all motion to its initial state.
- `check` must PASS and `lint` must report no errors.
- No moving part may ever leave the plot or block the gate.
- The `moving geometry` row in the check report must detect the animation.
- Average `draw` time must not exceed 6 ms.
- The 100,000-vertex cap remains.
- A program that does not compile or crashes receives no marks for this section.

## Phase 2 bonus — only after all mandatory requirements pass

- +2 periodic motion: at least four instances with distinct phase values, using a periodic formula such as `x(t) = c + A sin(2πt/T + φ)`.
- +3 constant-speed path motion: convert path distance to Bezier parameter (for example, with an arc-length lookup table) and document/compare the result.
- +3 Catmull–Rom path: path through at least five supplied points, convert segments to cubic Bezier, report one segment's control points and C1 verification.
- +2 keyframe animation loaded from a team text file: at least four time/value keyframes, load in `init()` using `ctx.assetPath`, interpolate with easing, and demonstrate that changing the file changes movement without recompilation.

The bonus is awarded only if every mandatory minimum is complete. Any bonus must be documented and its code location identified.

## Phase 2 report — 10 points

Append a new Phase 2 section to `teams/team18/README.md`; do not erase Phase 1. Save screenshots as PNG/JPG in `teams/team18/report/`. The entire Team 18 directory must remain at or below 15 MB.

Required report contents:

1. **Minimums table:** actual value for every Phase 2 Table 1 row, and source file/function.
2. **Moving elements table:** meaning in this terminal, movement type, parameters (speed/duration/control points), trigger (always/time/key), and animation principle.
3. **Math in Code / Bezier:** actual control points; numerical C1 check at each join; manual De Casteljau calculation of `B(0.5)` on one segment; screenshot showing a small verification sphere at that point on the curve.
4. **Easing:** actual function, derivative, values at `u=0` and `u=1`, and explanation of smooth start/end.
5. **Particle system:** exact update equations, accelerations, random ranges, lifetime, particle count/capacity, and manual position/velocity calculation after two steps with `Δt = 0.1 s`.
6. **Hierarchy:** coordinate-system tree for the Section 2 structure, transform at each level, and each joint angle as a function of time.
7. **At least five F12 screenshots:** two views of the hierarchy at different moments; Bezier route plus control points; particle system; entrance gate at visitor eye height.
8. Team member contributions, external sources, and AI tools used with the type of assistance.

Use actual code values and screenshots. Do not make up calculations or say a screenshot verifies something that is not visibly shown. Temporary verification spheres/debug overlays must be removed from the final normal scene after capture, while report images remain.

## Final Phase 2 commands

Run from the repository root:

```powershell
py tools\citylab.py run team18
py tools\citylab.py check team18
py tools\citylab.py lint team18
py tools\citylab.py pack team18 --phase 2
```

Confirm the package exists in the expected `dist/` folder. If a command is not accepted, check the current CLI help and source rather than guessing.
