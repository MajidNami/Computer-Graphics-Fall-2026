# Rendered evidence

All PNGs in this directory were regenerated on December 11, 2026 from the final Team 13
code, including Mahsa's layout, signage, fence and bonus changes. They are actual CityLab
renders, without editing pixels. They support section 7 (pages 9–10) and the bonus requirements
(page 7) of the [Phase 1 specification](../../../docs/phases/phase1-build-the-plot.pdf).

- `street.png`: automatic checker, street entrance at visitor eye height.
- `overview.png`: aerial view of all four attractions and circulation; the team README's plan labels them.
- `entrance.png`: gate view at visitor eye height (1.7 m).
- `wheel.png`: Ferris wheel, supports, spokes and upright cabins.
- `math-before.png`: M demonstration, matrix `T(p0) T(p) R T(-p) S`; scale acts first.
- `math-after.png`: T demonstration, matrix `T(p0) S T(p) R T(-p)`; pivot rotation acts first.
- `parent-before.png`, `parent-after.png`: H translates the entire wheel parent by three metres.
- `bonus.png`: shear tower, recursive tree and turned entrance column in the current layout.

The gold sphere in the math images marks the independently calculated transformed vertex.
See the team README for the calculation, controls and academic requirement mapping.

## Reproduce the captures

The table gives the `--camera X,Y,Z,YAW,PITCH` arguments in city coordinates and degrees.
SP-4 has centre `(230, 0, -220)` and zero yaw; the math proof is in plot coordinates,
so its original gold marker is at city coordinate `(206.819078, 1.826060, -180.5)`.

| Image | Camera | Diagnostic state |
|---|---|---|
| `overview.png` | `300,90,-139,-41,-40` | default |
| `entrance.png` | `230,1.7,-170,0,10` | default |
| `wheel.png` | `248,17,-228,-40,0` | default |
| `parent-before.png` | `248,17,-228,-40,0` | default |
| `parent-after.png` | `248,17,-228,-40,0` | H |
| `math-before.png` | `206,4,-173,-8,-18` | M |
| `math-after.png` | `206,4,-173,-8,-18` | M then T |
| `bonus.png` | `279,23,-163,-12,-29` | default |
| `street.png` | automatic checker street camera | default; 16:30 |

For any default view, run from the repository root:

```powershell
python tools/citylab.py run team13 -- --fly --camera 230,1.7,-170,0,10 --time 11 --time-scale 0
```

Replace the camera with the desired row, apply its diagnostic keys and press F12. Use F8
to reset the toggles before starting another comparison. Each pair must use the same camera.

The saved report PNGs used `--screenshot teams/team13/report/NAME.png --frames 4
--size 1280x720 --fixed-dt 0.0166667` in addition to the camera, fly mode, 11:00 and a frozen
clock. This calls the same `saveScreenshot` routine as F12. `street.png` comes from
`python tools/citylab.py check team13` instead. The two math captures and H-after capture
used temporary initial values of the existing M/T/H fields; all three defaults were restored
to false before the final build and validation. No geometry was changed for the images.

## Phase 2 captures

The images in `phase2/` use the revised zone at 11:00 with the city clock frozen and the
camera in fly mode. Coordinates use the CityLab world frame.

| Image | `--camera` | Animation / diagnostic |
|---|---|---|
| `wheel-start.png` | `249,14,-210,-45,3` | 4 frames at a fixed step of 0.016667 s |
| `wheel-later.png` | `249,14,-210,-45,3` | 80 frames at a fixed step of 0.1 s |
| `bezier-controls.png` | `154,23,-201,57,-29` | **B** after launch, 30 frames at a fixed step of 0.1 s |
| `bezier-detail.png` | `166,12,-217,31,-26` | Same time and diagnostic, close view of the gold proof sphere |
| `fountain.png` | `234,3.8,-194,-30,-8` | 22 frames at a fixed step of 0.016667 s |
| `entrance.png` | `230,1.7,-170,0,8` | 4 frames at a fixed step of 0.016667 s |

The command-line captures call the same screenshot routine as **F12**. To inspect the proof
interactively, start at the coaster-camera coordinates, press **B**, and look for the gold sphere
on the west slope. Its city coordinates are `(172.709375, 5.459375, −228.275)`.
