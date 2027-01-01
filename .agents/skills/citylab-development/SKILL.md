---
name: citylab-development
description: Develop, debug, review, animate, verify, document, or package the CityLab Computer Graphics project for Team 18 on plot TR-6 (modern bus terminal). Use for C++17, Classic OpenGL, CityLab SDK, Phase 1/2 requirements, geometry, transforms, animation, Bezier paths, particle systems, README reports, check/lint, and submission tasks.
---

# CityLab Development — Team 18 / TR-6

Use this skill whenever working in the Computer Graphics CityLab repository, especially `teams/team18/`. It captures the known project context and assignment constraints. The checked-out source and SDK are always authoritative: the agent MUST inspect them before editing and must not assume that historical summaries still match the current branch.

## Non-negotiable workflow

1. **Find the repository root.** Confirm that `tools/citylab.py`, `teams/`, and the relevant CityLab SDK are present.
2. **Inspect before acting.** Read the current team files, the generated zone template, the SDK declarations, and the relevant phase assignment. Search for current function signatures and examples; do not invent APIs.
3. **Load only the relevant references.**
   - Read `references/project-architecture.md` for Team 18 files, plot layout, existing structures, and coordinate conventions.
   - Read `references/citylab-restrictions.md` before using OpenGL, CityLab SDK, transforms, colliders, timing, or commands.
   - Read `references/phase-requirements.md` before implementing or verifying a Phase 1 or Phase 2 feature, or editing the report.
4. **Preserve the existing plot.** Phase 2 adds motion to the Phase 1 bus terminal; it does not replace the terminal. Do not remove the interior, roads, platforms, buses, landmark, landscaping, or Phase 1 custom geometry to make room for a new feature. Make the smallest layout adjustment necessary and explain it.
5. **Make a small, testable change.** Implement related work in increments. Build/run/check after a meaningful milestone rather than changing the whole project at once.
6. **Keep state and rendering separate.** In Phase 2, all time-varying state changes belong in `update(frame)`. `draw(ctx)` is `const`, reads state, and renders only. Key handlers request state transitions; they should not advance animation directly.
7. **Verify facts, not intentions.** Inspect source code and run the relevant CityLab commands. Do not report a requirement as passing because a design or function name suggests that it should pass.
8. **Stay within team scope.** Unless the user explicitly authorizes otherwise, edit only `teams/team18/` and this skill directory. Do not modify shared SDK/tools, other teams, global CMake files, or camera/city settings.
9. **Report uncertainty honestly.** Separate verified facts, inferred design choices, and items still needing a visual or manual check.

## Team 18 project baseline

The project is Team 18, plot TR-6, themed as a modern bus terminal. The known Phase 1 implementation includes a two-storey main terminal, accessible ground-floor interior, ticket/information facilities, bus platforms, static buses, road circulation, a boom barrier, a terminal sign/landmark, canopy, benches, trees, and lighting. The historical implementation summary names these source files:

- `BusTerminalZone.cpp`
- `TerminalTypes.h`
- `CustomShapes.h/.cpp`
- `ReusableAssets.h/.cpp`
- `TerminalStructures.h/.cpp`

These names are a starting map, not a guarantee. Inspect the current branch because the team may have added interior, road, animation, or report files since Phase 1.

The previously reported TR-6 dimensions are 80 m × 100 m. Treat that as a planning reference only: read the actual dimensions from `ctx.plot` and respect the current SDK's `Context` definition. Never hardcode the plot dimensions for geometry bounds or layout calculations.

## Phase selection

- **Phase 1 task:** Read `references/phase-requirements.md` → Phase 1. Preserve and verify the static geometry, transformations, geometry reuse, hierarchy, custom shapes, and report requirements.
- **Phase 2 task:** Read `references/phase-requirements.md` → Phase 2. Add meaningful animation to the existing terminal, preserve Phase 1, and complete animation/report verification.
- **Mixed or review task:** Read both phase sections and check which phase is being evaluated. Do not assume a Phase 2 change invalidates or replaces Phase 1 requirements; re-run the relevant checks.

## Phase 2 implementation order

For larger animation tasks, use this order unless the user requests something different:

1. Inspect the current zone interface and establish `update`, `draw`, `reset`, and `onKey` behavior.
2. Implement independent, visibly meaningful terminal mechanisms (doors, barrier, conveyor and luggage) with named parameters and easing where required.
3. Implement a genuine hierarchical moving assembly with correct pivots and at least two simultaneous joints. Prefer a bus-related assembly that naturally fits the existing geometry; inspect before choosing.
4. Implement the cubic Bezier route manually, verify C1 joins numerically, and move an existing bus along it using the curve derivative for facing direction.
5. Synchronize bus wheels, steering, and barrier behavior with the bus's actual movement.
6. Implement a bounded particle pool (for example, a fountain in a suitable landscaped area) with Euler updates and the required forces/age variation.
7. Integrate and test all motion together; implement complete F8 reset.
8. Append Phase 2 material to the existing README and capture genuine F12 screenshots.
9. Run final `check`, `lint`, and `pack --phase 2`.

Do not treat this sequence as permission to invent object positions. Every route, pivot, emitter, and animation target must be based on the real current geometry and the actual plot.

## Commands

Run commands from the repository root. On Windows PowerShell, use:

```powershell
py tools\citylab.py run team18
py tools\citylab.py check team18
py tools\citylab.py lint team18
py tools\citylab.py pack team18 --phase 2
```

For Phase 1 packaging use `--phase 1`. On environments without the Windows `py` launcher, use the project's available Python interpreter (`python3` or `python`) with the same script and arguments. Confirm the CLI's actual subcommands with `py tools\citylab.py --help` if any command differs in the checked-out version.

The bundled `scripts/check-team18.ps1` runs `check` and `lint` and prints a compact summary. It does not launch the interactive GUI. Run `citylab.py run team18` separately when visual inspection is needed.

## Definition of done

A task is done only when:

- The requested source change is implemented in the existing project architecture.
- The project builds and the relevant `check` command reports PASS with no failed checks.
- `lint` reports no errors (review and address warnings where practical).
- Phase 2 moving geometry is actually detected by `check` when Phase 2 is being evaluated.
- No moving geometry leaves the plot or blocks the gate at any point in its animation.
- The vertex budget (100,000) and average draw-time target (6 ms) are respected for Phase 2.
- F8 restores every animated state when Phase 2 is in scope.
- Visual inspection confirms the feature works; source-level checks alone are not enough for spatial or motion quality.
- Reports and screenshots describe the actual implementation, not a planned or hypothetical one.

If a check cannot be run, say so and provide the exact command and reason. Never fabricate PASS, lint, screenshot, performance, vertex, or packaging results.
