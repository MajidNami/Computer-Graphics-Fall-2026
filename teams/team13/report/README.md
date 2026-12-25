# Rendered evidence

[Team report and mathematical derivations](../README.md)

Run commands from the repository root. Camera tuples are `X,Y,Z,YAW,PITCH` in CityLab world coordinates (metres and degrees). The two phases have separate `entrance.png` files. Save Phase 2 replacements in `phase2/` so they do not overwrite the Phase 1 archive.

## Phase 1 captures

The PNGs directly in this directory were regenerated on December 11, 2026 from the final Phase 1 code, including Mahsa's layout, signage, fence and bonus changes. They are unedited CityLab renders supporting section 7 (pages 9–10) and the bonuses (page 7) of the [Phase 1 specification](../../../docs/phases/phase1-build-the-plot.pdf).

SP-4 has centre `(230, 0, -220)` and zero yaw. The original gold marker in the matrix proof is at `(206.819078, 1.826060, -180.5)` in city coordinates. It marks the independently calculated roof vertex. See the [hand calculation](../README.md#hand-calculation-of-one-vertex).

| Image | `--camera` | Diagnostic state and evidence |
|---|---|---|
| `overview.png` | `300,90,-139,-41,-40` | Default; four attractions and circulation, labelled in the team plan |
| `entrance.png` | `230,1.7,-170,0,10` | Default; gate at visitor eye height (1.7 m) |
| `wheel.png` | `248,17,-228,-40,0` | Default; supports, spokes and upright cabins |
| `parent-before.png` | `248,17,-228,-40,0` | Default wheel parent |
| `parent-after.png` | `248,17,-228,-40,0` | **H**; the whole wheel shifts three metres |
| `math-before.png` | `206,4,-173,-8,-18` | **M**; `T(p0) T(p) R T(-p) S`, scale first |
| `math-after.png` | `206,4,-173,-8,-18` | **M**, then **T**; `T(p0) S T(p) R T(-p)`, pivot rotation first |
| `bonus.png` | `279,23,-163,-12,-29` | Default; shear tower, recursive tree and turned entrance column |
| `street.png` | Automatic checker street camera | Default; street entrance at eye height, 16:30 |

### Reproduce the captures

For the original appearance use the Phase 1 revision. For example:

```powershell
python tools/citylab.py run team13 -- --fly --camera 230,1.7,-170,0,10 --time 11 --time-scale 0
```

Replace the camera with the desired row, apply its diagnostic keys and press **F12**. Use **F8** to reset before another comparison. Keep the camera fixed within each pair.

The saved Phase 1 images used `--screenshot teams/team13/report/NAME.png --frames 4 --size 1280x720 --fixed-dt 0.0166667` in addition to fly mode, the camera and a frozen 11:00 clock. This uses the same `saveScreenshot` routine as **F12**. The exception, `street.png`, came from `python tools/citylab.py check team13`. For the two math captures and H-after capture, the existing M/T/H fields were temporarily initialized to the required states. All three defaults were restored to false before the final build and validation. No geometry was changed for the images.

## Phase 2 captures

The recorded settings for `phase2/` use fly mode and a frozen city clock at 11:00. Frame counts and fixed steps below describe the capture settings, not measured timestamps.

| Image | `--camera` | Frames | `--fixed-dt` (s) | Animation / diagnostic |
|---|---|---:|---:|---|
| [wheel-start.png](phase2/wheel-start.png) | `249,14,-210,-45,3` | 4 | 0.016667 | Near reset; identify a cabin and its floor |
| [wheel-later.png](phase2/wheel-later.png) | `249,14,-210,-45,3` | 80 | 0.1 | Same camera; compare cabin position and floor orientation |
| [bezier-controls.png](phase2/bezier-controls.png) | `154,23,-201,57,-29` | 30 | 0.1 | **B** after launch; closed curve and control polygon |
| [bezier-detail.png](phase2/bezier-detail.png) | `166,12,-217,31,-26` | 30 | 0.1 | **B**; gold sphere on piece 6 at local parameter 0.5 |
| [fountain.png](phase2/fountain.png) | `234,3.8,-194,-30,-8` | 22 | 0.016667 | Default; check the tiers, nozzle and spray |
| [entrance.png](phase2/entrance.png) | `230,1.7,-170,0,8` | 4 | 0.016667 | Default; landmark from visitor eye height |

### Reproduce a Phase 2 view

For the fountain, save a preview outside the report before replacing the old image:

```powershell
python tools/citylab.py run team13 -- --fly --camera 234,3.8,-194,-30,-8 --time 11 --time-scale 0 --frames 22 --fixed-dt 0.016667 --screenshot fountain-preview.png
```

For an interactive close-up, run:

```powershell
python tools/citylab.py run team13 -- --fly --camera 166,12,-217,31,-26 --time 11 --time-scale 0
```

Press **B**, look for the gold sphere on the west slope, then press **F12**. The command-line screenshot option alone does not enable **B**. The coaster origin is `(230 + 2·(-24), 0, -220 + 0.5) = (182, 0, -219.5)`. Adding the local midpoint `(-9.290625, 5.459375, -8.775)` gives the city position **`(172.709375, 5.459375, -228.275)`**.

## Motion and validation notes

For live tests, run `python tools/citylab.py run team13` with normal time. The wheel uses `frame.time`, while the train and particles advance with `frame.dt`. Check that animation advances before comparing captures. If the frozen-clock settings also stop animation in your build, repeat with normal time and record the changed settings.

- **G:** Test the entrance leaves separately from the timed station barrier.
- **V:** Time a lap between successive crossings of the same landmark (about 16.65 s at 6 m/s). Toggle back mid-lap and check for a position jump. A still frame cannot establish constant speed.
- **F8:** Check that the normal boarding cycle and initial diagnostic states return.

```powershell
python tools/citylab.py check team13
python tools/citylab.py lint team13
```

Keep `validation.txt` for Phase 1. Record the Phase 2 revision, checker status, vertex count, draw average and maximum, moving geometry result and lint output in `phase2/validation.txt`. Keep the entire team folder under 15 MB.
