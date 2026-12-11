# team12 · Football Stadium

Amirabbas Entezari and Mahan Zavari are building an Allianz Arena-inspired stadium on CityLab's double plot SP-1 + SP-2 (160 × 100 m). Member GitHub logins and student IDs are recorded in [team.json](team.json).

## Setup

Install Visual Studio Community with Desktop development with C++, the Windows SDK and CMake tools, and Python 3.8 or newer. From the repository root, run:

```powershell
python tools/citylab.py doctor
python tools/citylab.py run team12
python tools/citylab.py lint team12
python tools/citylab.py check team12
```

If PowerShell cannot resolve `python`, use `py`, `python3`, or the full path to your installed Python. With uv, use `uv python list --only-installed` to locate the executable. The [root setup guide](../../README.md#setup-method-1-visual-studio-windows-recommended) covers fresh installations.

The checker writes a JSON report and four screenshots under `build/check/`.

## Phase 1

The stadium shell, roof, seating and grounds are implemented. The final design still needs the player facilities and dressing rooms, ticket office and fan shop. Each of the four main structures requires at least eight separately drawn components. The [architecture note](ARCHITECTURE.md) records the shared dimensions, ownership and measured checkpoints.

## Review benchmarks

The roof uses 48 angular slices in its closed profile. The bowl uses fewer tread slices while retaining all 3,116 seat placements, aisle and tunnel cuts, and the original stair meshes. The façade cushions retain their original front facets and use a flat rear cap. The backing is one closed ring. Tree crowns use six slices, and the roof lettering combines adjacent painted cells.

| Release build | Checker vertices | Headroom | Mean draw time | Range of run averages |
|---|---:|---:|---:|---:|
| Before review fixes | 97,676 | 2,324 | 0.643 ms | 0.624–0.657 ms |
| Geometry changes with immediate rendering | 87,644 | 12,356 | 0.576 ms | 0.570–0.588 ms |
| Geometry changes with display lists | 87,644 | 12,356 | 0.320 ms | 0.002–0.559 ms |

Each row uses three CityLab checker runs on the same Windows MSVC/Ninja Release build configuration and RTX 3060 Laptop GPU. CityLab measures CPU time in `draw()`. Mean CPU draw time fell by about 50% from the local baseline, with substantial run-to-run variation after caching. All nine runs passed the 6 ms performance threshold. The course review measured 16.63 ms on its own setup. Geometry changes saved 10,032 vertices (10.3%). The review's proposed 85,000-vertex target remains 2,644 vertices away.

[`StadiumZone::init`](src/MyZone.cpp) compiles the static grounds, façade, roof, signs, bowl, interior decorations and pitch. [`DisplayList`](src/Geometry.h) calls each list under the same modelview transforms as immediate rendering and falls back to direct drawing if allocation fails. The dynamic materials and lights are applied at draw time in [`Architecture.cpp`](src/Architecture.cpp), [`Roof.cpp`](src/Roof.cpp) and [`MyZone.cpp`](src/MyZone.cpp). CityLab's feedback checker counts 87,644 vertices with either rendering path.

For future work, use a `team12` branch on the fork following the [course workflow](../../docs/workflow.md#once-per-team).

## Sources and licences

The project uses CityLab's generated template and SDK. Allianz Arena, Munich is the architectural reference. No external art assets are used. Codex assisted with the bootstrap, Amirabbas-stage geometry, and validation.
