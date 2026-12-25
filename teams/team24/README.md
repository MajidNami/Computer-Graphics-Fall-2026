# team24 · Central Prison (زندان مرکزی) — Phase 1: Build the Plot

> All code, assets, and documentation for **team24** reside strictly inside `teams/team24/`. No file outside this folder was modified.

## 1. Team Members & Plot Identity

| Name | Student ID | GitHub |
|---|---|---|
| Ali Mohammadi (علی محمدی) | `40331044` | `AliMhM20` |
| Mehrad Mahdavi (مهراد مهدوی) | `40224056` | `mehrabear` |

- **Plot ID**: `SV-6` (`80 × 100 m`, height limit `40 m`, underground limit `-5 m`; **100% plot-adaptive** via `ctx.plot()` `width` / `depth` so moving to larger plots such as `80 × 200 m` scales automatically without overlapping geometry)
- **Assigned Place (`city/places.json`)**: Originally *Weather Station* — updated to **Central Prison (`زندان مرکزی` / `Central Prison`)** with Teaching Assistant approval (`team.json` updated accordingly).
- **The Concept in One Paragraph**:
  Plot `SV-6` models a multi-level, fully enterable maximum-security **Central Prison** spanning underground solitary confinement (`-3.60 m`), ground courtyard facilities, a 5-story housing tower, and a functional rooftop aviation/communications deck (`~31.8 m` apex, inside the `40 m` envelope). Visitors enter through the `+z` street gate (`10.8 m` clear opening) between mirrored **Security Gatehouses** (`SECURITY GATE`) with pivoted boom barriers and past a **Front-East Armored Prison Transport Van Bay**, advancing through a **Central Plaza Inspection Checkpoint Arch** toward the 2-story **Administration & Visitation Building** (west wing with reception, walkable 13-step stairs, upper offices, and 6-intercom sealed **Visitation Hall**) and the centerpiece **5-Story Cellblock** (`CELLBLOCK`). The Cellblock rises across 5 above-ground levels (`y = 0.50 m` to `18.00 m`) holding `30` furnished cells (`6` per floor) with hinged open barred doors, walkable scissor switchback staircases climbing cleanly floor-by-floor all the way to the **Accessible Rooftop Helipad (`H`) & Stair Penthouse**, and a `13.8 m` tall **Communications & Radar Lattice Spire** (`31.8 m` total elevation). Beneath the Cellblock (`y = -3.60 m` to `0.00 m`) sits an **Underground Solitary Confinement Basement** (`4` steel-doored solitary cells + basement control desk + 12-step concrete descent stairwell cleanly cut through the plaza slab, inspectable in Fly mode `Tab` or visible from above behind Ground-Floor guardrails). Two top-caged prisoner corridors branch off the Cellblock to the East **Exercise Yard** (basketball court, bleachers, calisthenics/weight gym, and 4 payphone stalls) and West **Visitation Hall**, framed by precast concrete **Perimeter Security Walls** topped with razor wire, four **truss Watchtowers** (`14.4 m`), **recursive L-system trees**, a **`glMultMatrixf` sheared waiting shelter**, and twin symmetrical **checkered Water Towers** (`Ry` surfaces of revolution) in fenced rear compounds.

---

## 2. Top-Down Annotated Site Plan

![Annotated Top-Down Site Plan](report/aerial_map.jpg)

Every region of the `80 × 100 m` plot is paved, curbed, or grassed using textured procedural mowing stripes (`createGrassTexture`), leaving **zero empty patches** larger than `20 × 20 m`, and linking the open `+z` street gate to all structures and interiors.

---

## 3. Minimum Requirements Checklist (جدول حداقل‌ها)

| Section & Requirement | Value in `team24` Plot | Source File(s) & Function(s) |
|---|---|---|
| **1 · Ground & Paths** (No empty patch `> 20×20 m`; plot-adaptive) | Plot-adaptive `ctx.plot()` asphalt base with basement stairwell cutout + `256×256` striped lawn beds, `10.8 m` driveway, central checkpoint plaza, Armored Van bay, patrol roads & 2 prisoner corridors | [`Perimeter.cpp`](src/Perimeter.cpp) (`createGrassTexture`, `drawGround`), [`MyZone.cpp`](src/MyZone.cpp) (`init`, `buildLawnLayout`) |
| **1 · Main Structures** (`>= 3` themed buildings, `>= 2` floors or `> 8 m`, full vertical envelope) | **7 major assemblies**: ① **5-Story `Cellblock`** (`18 m` building + **`-3.6 m` Underground Solitary Basement** + **Rooftop Helipad & `31.8 m` Radar Spire**, `> 140` parts), ② 2-Story `Admin & Visitation Building` (`8.2 m`), ③ 4× `Watchtowers` (`14.4 m` each), ④ 2× `Security Gatehouses`, ⑤ Central Plaza `Checkpoint Arch` & `Armored Transport Van Bay`, ⑥ Fenced `Exercise Yard`, ⑦ 2× Checkered `Water Tower Compounds` (`13.7 m`) | [`Cellblock.cpp`](src/Cellblock.cpp), [`AdminBuilding.cpp`](src/AdminBuilding.cpp), [`Watchtower.cpp`](src/Watchtower.cpp), [`Gatehouse.cpp`](src/Gatehouse.cpp), [`Courtyard.cpp`](src/Courtyard.cpp) |
| **1 · Landmark Feature** (`>= 5` parts, `>= 4 m` tall, visible from street) | Twin `Security Gatehouses` + `14.4 m` corner `Watchtowers` + centerpiece **5-Story `Cellblock` crowned with Rooftop Helipad & `31.8 m` Radar/Comms Spire** + twin checkered `Water Towers` | [`Cellblock.cpp`](src/Cellblock.cpp) (`drawCellblock`, `drawRooftopCommsRadarTower`), [`Watchtower.cpp`](src/Watchtower.cpp) (`drawWatchtower`), [`Gatehouse.cpp`](src/Gatehouse.cpp) |
| **2 · Base Transforms** (`T`, `R`, `S`, non-uniform `S >= 3`, non-Y `R >= 1`) | Applied throughout all modules; non-uniform `glScalef` on walls, girders, slabs, van, signs, curbs; non-Y rotations on `drawBoomBarrier` (`Z`), `drawSearchlight` (`X`), `drawBasketballHoop` (`X`), perimeter Y-arms (`X`), `drawRadarLatticeBeam` (`X`), and `drawRecursiveBranch` (`Z`) | [`Gatehouse.cpp`](src/Gatehouse.cpp#L254), [`Watchtower.cpp`](src/Watchtower.cpp#L319), [`Perimeter.cpp`](src/Perimeter.cpp#L341), [`Courtyard.cpp`](src/Courtyard.cpp#L625), [`Cellblock.cpp`](src/Cellblock.cpp#L141) |
| **3 · Pivot Rotation `T(p)·R·T(-p)`** (`>= 2` parts with inline comments) | **4 distinct parts**: ① East & West Boom Barriers (`drawBoomBarrier`), ② Gatehouse Booth Entry Doors (`drawOpenBoothDoor`), ③ Admin Entry Door (`drawPivotedEntryDoor`), ④ Cellblock Hinged Iron Cell Doors (`drawOpenCellDoor`) | [`Gatehouse.cpp`](src/Gatehouse.cpp#L68-L70), [`Gatehouse.cpp`](src/Gatehouse.cpp#L253-L255), [`AdminBuilding.cpp`](src/AdminBuilding.cpp#L483-L485), [`Cellblock.cpp`](src/Cellblock.cpp#L46-L48) |
| **4 · Geometry Reuse** (`>= 3` multi-part functions, `>= 5` varied instances) | **5 reused multi-part models**: ① `drawPrisonTree` (`6` instances, varied yaw & scale), ② `drawSecurityLampPost` (`12` instances, varied yaw & height), ③ `drawBarredWindowFrame` (`~110` instances across 3 buildings), ④ `drawOpenCellDoor` & `drawPrisonCellFurniture` (`30+` cells), ⑤ `drawOfficeDeskSet` / `drawFencePostAssembly` | [`Courtyard.cpp`](src/Courtyard.cpp), [`BuildingShared.cpp`](src/BuildingShared.cpp), [`Cellblock.cpp`](src/Cellblock.cpp), [`MyZone.cpp`](src/MyZone.cpp) |
| **5 · Hand-Built Closed Shapes** (`>= 2` custom vertex shapes in use, `>= 1` with `>= 10` faces) | **5 closed CCW shapes**: ① `drawOctagonalTowerRoof` (`48` faces = `32` quads + `16` tris), ② `drawSteppedPorch` (`18` faces), ③ `drawWaterTower` Revolved Tank (`90` quads + `10` apex tris, `kSlices = 10`), ④ `drawConcertinaCoil` 3D helical wire, ⑤ `drawRecursiveBranch` + `drawLeafOctahedron` prisms (`glNormal3f(0,1,0)` set) | [`Watchtower.cpp`](src/Watchtower.cpp#L230), [`AdminBuilding.cpp`](src/AdminBuilding.cpp#L423), [`Courtyard.cpp`](src/Courtyard.cpp#L602) |
| **6 · 3-Level Hierarchy** (`>= 1` structure, `>= 3` levels, `>= 12` leaf parts) | `Cellblock`: Plot (`Render`) → Level 1 (`drawCellblock`) → Level 2 (`drawCellblockFloor`, **5 above-ground stories** + **Basement** + **Rooftop**) → Level 3 (`16–17` window frames + `6` cells/doors/furniture + scissor stairs & catwalks = `28+` leaves/floor, `> 140` leaves total) | [`Cellblock.cpp`](src/Cellblock.cpp#L411-L809), [`MyZone.cpp`](src/MyZone.cpp#L82) |
| **7 · Code Architecture & Check** | State separated from geometry in `PrisonTypes.h`; all layout coordinates derived from `ctx.plot()`; `draw()` uses compiled display list and is strictly `const`; **PASS (0 failed, 0 warnings)** & **`lint ok`** | [`PrisonTypes.h`](src/PrisonTypes.h), [`MyZone.cpp`](src/MyZone.cpp) |

---

## 4. Math in Code (ریاضی در کد)

### A. Hierarchical Hand-Built Watchtower Roof Transform (`Watchtower.cpp` + `MyZone.cpp`)

To position the **South-West Watchtower** (`watchtowers[2] = {-35.70, +45.70, 135°}` in [`MyZone.cpp`](src/MyZone.cpp)) and elevate its hand-built 48-face roof ([`drawWatchtower`](src/Watchtower.cpp#L342-L355)), the active OpenGL ModelView stack evaluates:

$$M_{\text{roof}} = T(-35.70,\; 0,\; 45.70) \cdot R_y(135^\circ) \cdot T(0,\; 11.20,\; 0)$$

where:
- $T(0, 11.20, 0)$ places the octagonal eave origin cleanly on top of the cabin roof header (`kFloorTop + kLowerH + kWinH + kHeaderH = 8.55 + 1.05 + 1.28 + 0.32 = 11.20\text{ m}`),
- $R_y(135^\circ)$ rotates the entire tower in the horizontal XZ plane so its doorway and searchlights aim inward toward the center of the prison courtyard,
- $T(-35.70, 0, +45.70)$ moves the rotated tower to the SW perimeter corner inside plot `SV-6` (`halfW - 4.30 = 35.70`, `halfD - 4.30 = 45.70`).

Expanded explicitly:

$$M_{\text{roof}} = \begin{bmatrix} 1 & 0 & 0 & -35.70 \\ 0 & 1 & 0 & 0 \\ 0 & 0 & 1 & 45.70 \\ 0 & 0 & 0 & 1 \end{bmatrix} \begin{bmatrix} \cos 135^\circ & 0 & \sin 135^\circ & 0 \\ 0 & 1 & 0 & 0 \\ -\sin 135^\circ & 0 & \cos 135^\circ & 0 \\ 0 & 0 & 0 & 1 \end{bmatrix} \begin{bmatrix} 1 & 0 & 0 & 0 \\ 0 & 1 & 0 & 11.20 \\ 0 & 0 & 1 & 0 \\ 0 & 0 & 0 & 1 \end{bmatrix}$$

### B. Pivot Rotation Matrix $T(p)\cdot R_z(\theta)\cdot T(-p)$ (`Gatehouse.cpp`)

For the East Security Gatehouse boom barrier ([`drawBoomBarrier`](src/Gatehouse.cpp#L238-L256)), the arm must stay anchored at mechanical hinge $p = (-0.18,\; 0.94,\; 0.25)$ above the yellow housing pedestal while rotating upward by $\theta = -42^\circ$:

$$M_{\text{barrier}} = T(5.30,\; 0,\; 35.50) \cdot R_y(0^\circ) \cdot \underbrace{T(-0.18,\; 0.94,\; 0.25) \cdot R_z(-42^\circ) \cdot T(0.18,\; -0.94,\; -0.25)}_{\text{pivot rotation around hinge } p}$$

Here $T(-p)$ brings hinge $p$ to the origin, $R_z(-42^\circ)$ tilts the barrier bar upward along the $-x$ street opening, and $T(p)$ restores the hinge back onto the pedestal bolt without drifting vertically or horizontally.

---

## 5. Manual Vertex Calculation & Visual Verification (محاسبه‌ی دستی یک رأس)

We trace vertex `i = 3` on the top edge of the hand-built octagonal roof fascia (`eaveRadius = 2.60 m`, `yFasciaTop = 0.20 m`) in [`drawOctagonalTowerRoof`](src/Watchtower.cpp#L233-L283) on **SW Watchtower (`yawDeg = 135°`)**.

1. **Vertex in roof-local coordinates** ($\alpha = \frac{\pi}{8} + 3 \cdot \frac{2\pi}{8} = 157.5^\circ$):
   - $x_{\text{local}} = 2.60 \cos(157.5^\circ) = 2.60 \times (-0.923880) = -2.402087\text{ m}$
   - $y_{\text{local}} = 0.200000\text{ m}$
   - $z_{\text{local}} = -2.60 \sin(157.5^\circ) = -2.60 \times 0.382683 = -0.994977\text{ m}$

   $$v_{\text{local}} = (-2.4021,\; 0.2000,\; -0.9950,\; 1)^T$$

2. **Step 1 — Vertical offset $v_1 = T(0,\; 11.20,\; 0)\,v_{\text{local}}$**:

   $$v_1 = (-2.4021,\; 11.4000,\; -0.9950,\; 1)^T$$

3. **Step 2 — Tower yaw rotation $v_2 = R_y(135^\circ)\,v_1$** ($\cos 135^\circ = -0.707107,\; \sin 135^\circ = +0.707107$):
   - $x_2 = (-2.402087)(-0.707107) + (-0.994977)(+0.707107) = 1.698532 - 0.703555 = +0.994977\text{ m}$
   - $y_2 = 11.400000\text{ m}$
   - $z_2 = -(-2.402087)(+0.707107) + (-0.994977)(-0.707107) = 1.698532 + 0.703555 = +2.402087\text{ m}$

4. **Step 3 — Plot placement $v_{\text{plot}} = T(-35.70,\; 0,\; 45.70)\,v_2$**:

   $$v_{\text{plot}} = \begin{bmatrix} -35.70 + 0.994977 \\ 11.400000 \\ 45.70 + 2.402087 \\ 1 \end{bmatrix} = \begin{bmatrix} \mathbf{-34.7050} \\ \mathbf{11.4000} \\ \mathbf{+48.1021} \\ 1 \end{bmatrix}$$

When a bright red marker sphere was rendered directly at `(-34.7050f, 11.4000f, 48.1021f)` in plot coordinates, it landed dead-center on that exact octagonal fascia corner:

![Manual Vertex Calculation Check](report/vertex_verification.jpg)

---

## 6. Order-of-Transforms Experiment (آزمایش ترتیب تبدیل‌ها)

To verify non-commutativity of matrix multiplication, we swapped `T(p)` and `R_z(-42°)` inside [`Gatehouse.cpp`](src/Gatehouse.cpp#L253-L255):

| Case | Code Call Order | Resulting Product | Visual Outcome |
|---|---|---|---|
| **Correct Order** | `glTranslatef(p); glRotatef(-42); glTranslatef(-p);` | $T(p)\cdot R_z(-42^\circ)\cdot T(-p)$ | Pivots cleanly around bolt `p = (-0.18, 0.94, 0.25)` at pedestal top |
| **Swapped Order** | `glRotatef(-42); glTranslatef(p); glTranslatef(-p);` | $R_z(-42^\circ)\cdot T(p)\cdot T(-p) = R_z(-42^\circ)$ | Adjacent translations cancel to $I$, rotating around pedestal ground origin `(0,0,0)` so the hinge bolt and boom arm drop off the yellow pedestal housing |

![Order of Transforms Experiment](report/order_experiment.jpg)

---

## 7. Hierarchy Tree (درخت سلسله‌مراتب ۳ سطحی — بخش ۶)

The **5-Story Cellblock + Underground Solitary Basement + Rooftop Helipad & Radar Spire** ([`Cellblock.cpp`](src/Cellblock.cpp)) implements strict parent-to-child relative transformations across 3 nested levels, with `28+` leaf components per floor (`> 140` leaf components across 5 stories):

![Cellblock 5-Story Hierarchy Tree](report/hierarchy_diagram.png)

- **Parent Displacement Verification**: Modifying only `layout_.cellblock.x`, `z`, or `yawDeg` in `buildCellblockLayout()` moves all 5 above-ground stories (`30` furnished cells + open doors), the Underground Solitary Confinement Basement (`4` solitary cells + stairwell), `84` barred windows/glass panes, interior catwalks, 5 switchback scissor stair flights, Rooftop Helipad (`y = 18.0 m`), Stair Penthouse, and `31.8 m` Lattice Radar Spire together as a single rigid structure without touching any child coordinate.

---

## 8. Showcase Views (تصاویر نمای صحنه)

| View | Screenshot |
|---|---|
| **Visitor Eye-Level Street Gate View (`street_gate.jpg`)** | ![Street Gate View](report/street_gate.jpg) |
| **Front Compound Overview (`front_overview.jpg`)** | ![Front Overview](report/front_overview.jpg) |
| **Night Illumination Overview (`night_view.jpg`)** | ![Night View](report/night_view.jpg) |

---

## 9. Optional Bonus Implementations (بخش امتیازی — تکمیل هر ۴ مورد)

All 4 optional extensions from Page 7 of the specification were implemented, verified cleanly with `~9,076` vertices of safety headroom inside the `100,000`-vertex budget (`90,924` vertices — safe even if scaled to an `80 × 200 m` plot), and benchmarked:

### ① Display List for All Static Geometry (+3 pts)
- **Location**: [`MyZone.cpp`](src/MyZone.cpp#L58-L76) — `PrisonZone::init()` (`glGenLists(1)`, `glNewList(staticDisplayList_, GL_COMPILE)` wrapping `renderStaticScene()`, `glEndList()`) and `PrisonZone::draw()` (`glCallList(staticDisplayList_)`).
- **Performance Metric (`py tools\citylab.py check team24` on the final 90,924-vertex build)**:
  - Compiling all static 5-story, basement, rooftop, courtyard, and perimeter draw calls once into a GPU display list delivers **`draw() 0.00 ms on average, 0.00 ms at most`** during the 90-frame runtime check while preserving identical feedback vertex count (`90,924`), procedural textures, and transparent window/fence glass pass.

### ② Arbitrary 4×4 Matrix via `glMultMatrixf` (+2 pts)
- **Location**: [`Courtyard.cpp`](src/Courtyard.cpp#L635) — `drawShearedSecurityShelter()` (placed beside the plaza/Admin walkway at `layout.shelterX, layout.shelterZ`, yaw `90°`).
- **Shear Matrix Math**: Applies a 4×4 Column-Major Shear transformation $Sh_{zy}(k)$ ($z' = z + k\cdot y$ with $k = 0.38$) so the vertical support stanchions slant forward by $\approx 20.8^\circ$ while keeping base footings and the cantilevered overhead canopy strictly horizontal:

$$M = \begin{bmatrix} 1 & 0 & 0 & 0 \\ 0 & 1 & 0 & 0 \\ 0 & 0.38 & 1 & 0 \\ 0 & 0 & 0 & 1 \end{bmatrix} \quad\Longrightarrow\quad \texttt{shearMatrix[16]} = \{ \underbrace{1,0,0,0}_{\text{col }0},\; \underbrace{0,1,\mathbf{0.38},0}_{\text{col }1},\; \underbrace{0,0,1,0}_{\text{col }2},\; \underbrace{0,0,0,1}_{\text{col }3} \}$$

- Every entry in `shearMatrix[16]`: indices `0, 5, 10, 15` = `1.0f` (diagonal), index **`6` (row 2, col 1)** = `0.38f` (YZ shear term), all remaining indices = `0.0f`.

### ③ Recursive L-System Fractal Trees (+3 pts)
- **Location**: [`Courtyard.cpp`](src/Courtyard.cpp#L602-L632) — `drawRecursiveBranch(int depth, float len, float radius, int branchIndex)` and `drawPrisonTree(float scale)` invoked on all **6 compound trees** (`layout_.trees` in [`MyZone.cpp`](src/MyZone.cpp)).
- **Recursion Depth & Exact Vertex Count**:
  - `depth` starts at `3` and recurses down `3 → 2 → 1 → 0` (**4 recursion levels**: branching factor `3` at `depth = 3, 2`, branching factor `2` at terminal `depth = 1` with `120°`/`180°` azimuthal separation + `29°` twist and `28°/36°` outward tilt).
  - Total branches per tree: $1 + 3 + 9 + 18 = \mathbf{31}$ closed 3-sided tapered prism branches (`18` feedback vertices each = `558` verts).
  - Leaf clusters at `depth == 0`: $\mathbf{18}$ closed 4-triangle leaf tetrahedra (`12` feedback vertices each = `216` verts).
  - **Total per tree**: $558 + 216 = \mathbf{774}$ vertices × `6` trees = **4,644 vertices total** (zero simple placeholder trees remain).

### ④ Surface of Revolution via Manual $R_y(\theta)$ Matrix (+2 pts)
- **Location**: [`Courtyard.cpp`](src/Courtyard.cpp#L702-L885) — `drawWaterTower()`, mounted on the **Cellblock West Roof Wing** (`y = 18.28 m`, `scale = 0.85`) beside the `31.8 m` Radar Spire and on the **Admin Building Roof** (`y = 8.18 m`, `scale = 0.72`).
- **Rotation Computation**: Evaluates an 11-ring curved reservoir profile $(r_i, y_i)$ across `kSlices = 10` angular steps ($\theta_j = \frac{2\pi j}{10}$) explicitly via:

$$\begin{bmatrix} x_{i,j} \\ y_{i,j} \\ z_{i,j} \end{bmatrix} = R_y(\theta_j)\begin{bmatrix} r_i \\ y_i \\ 0 \end{bmatrix} = \begin{bmatrix} r_i \cos\theta_j \\ y_i \\ -r_i \sin\theta_j \end{bmatrix}$$

  with strict outward CCW quad winding and alternating sky-blue (`kTankBlue`) / crisp-white (`kBarrierWhite`) checkered tank segments above a 4-leg truss support frame, ladder, riser pipe, and ringed maintenance catwalk.

---

## 10. Controls, Check Metrics, Attribution & AI Disclosure

### Keyboard Controls (`Keys`)

| Key | Function |
|---|---|
| City defaults (`W A S D Q E`, `Tab` Fly mode, `F1` help, `F3` perf stats, `F8` reset, `F12` screenshot) | Walk through all above-ground floors, stairs (`0→1→2→3→4→Rooftop`), Exercise Yard & Admin; press **`Tab`** (Fly mode) to descend cleanly into the `-3.60 m` **Underground Solitary Basement** (since `walk` mode clamps terrain elevation to `y >= 0`) |

### Automated Check & Lint Verification Summary
- **`py tools\citylab.py check team24`**: **`result: PASS (0 failed, 0 warnings)`**
  - `folder size`: `1.1 MB in 28 files (limit 15 MB)`
  - `fast enough`: `draw() 0.00 ms on average, 0.00 ms at most`
  - `vertex budget`: `90 924 of 100 000 vertices per frame`
  - `stays inside the plot`: `every vertex is inside 80 x 100 m, up to 40 m` (with basement `-3.6 m` and radar spire apex `~31.8 m`)
  - `textures / colliders`: `4 of 16 textures, 336 colliders`
  - `the gate is open`: `a visitor can walk in through the 10 m gate`
  - `OpenGL usage`: `balanced glBegin/glEnd, push/pop and display lists`
- **`py tools\citylab.py lint team24`**: **`ok    18 source files, 1.1 MB, no rule broken`**

### Team Contribution, External Sources & AI Disclosure
- **Team Members**:
  - **Ali Mohammadi (`AliMhM20`, `40331044`)** & **Mehrad Mahdavi (`mehrabear`, `40224056`)**: Collaborated jointly on architectural layout planning, plot-adaptive coordinate architecture (`ctx.plot()`), and implementation across Perimeter, Watchtowers, Gatehouses, Administration/Visitation Building, 5-Story Cellblock + Underground Solitary Basement + Rooftop Helipad & Radar Spire, Exercise Yard, Prisoner Corridors, Armored Van Bay, Plaza Checkpoint, and Phase 1 mathematical verification & documentation.
- **External Assets / Licences (`Sources and licences`)**: None — zero external images, 3D models (`OBJ`/`FBX`), or third-party assets were imported. All geometry and `RGBA` textures (mowed grass texture and 3 dynamic block-font signage textures) are generated procedurally in C++ inside `teams/team24/src/`.
- **AI Tool Usage Disclosure**: An AI coding assistant (Antigravity / Gemini) was used to help draft, refactor, verify matrix calculations, and optimize C++/OpenGL fixed-function code and `Pillow` annotation scripts for the diagrams under our review and testing.


---
---

# Phase 2 — Animate the Plot (انیمیشن پلات)

> Everything for phase 2 is inside `teams/team24/`. Phase 1 geometry is unchanged except that the animated parts
> were **moved out of the static display list** and are now drawn every frame (see §P2-1).
> `python3 tools/citylab.py check team24` → **PASS (0 failed)**, `lint` → **no rule broken**.

## P2-0. What moves, and how to see it

| Key | Effect |
|---|---|
| `1` | Administration door swings closed / open (eased, 1.6 s; press again mid-swing and it reverses from where it is) |
| `2` | Show / hide the patrol-drone Bézier path: curve (yellow), control polygon (cyan), joints (orange), handles (white), de Casteljau point `B(0.5)` of segment 0 (magenta sphere) |
| `3` | Sprinkler on / off |
| `4` | Drone: constant speed (default) ↔ equal steps in `t` (to compare, bonus 2) |
| `F8` | Everything goes back to its start (`reset()`) |

Everything else runs by itself: radar, searchlights (they follow the drone; beams show at night), gate barriers (timer), CCTV cameras, drone, sprinkler.

**Code map (new files):** `MotionMath.h` (easing, `EasedValue`), `BezierPath.{h,cpp}`, `PatrolDrone.{h,cpp}`, `ParticleSystem.{h,cpp}` (particles + sprinkler), `PlotMotions.{h,cpp}` (radar, searchlights, barriers, door, CCTV), `MyZone.cpp` (`update` / `draw` / `reset` / `onKey` glue), `assets/radar_nod.txt` (keyframes).

## P2-1. Minimums table (جدول حداقل‌ها — Table 1)

| Row | Required | Value in `team24` | File · function |
|---|---|---|---|
| Moving elements | ≥ 6 in ≥ 3 areas, ≥ 1 seen from the gate | **7 elements** in 6 areas (see P2-2); barriers, searchlights, drone and sprinkler are visible from the gate | `PlotMotions.cpp`, `PatrolDrone.cpp`, `ParticleSystem.cpp` |
| Moving hierarchy | ≥ 3 levels, 2 simultaneous joints, each ≥ 30° or 1 m | **Radar**: Cellblock root → radar deck → turntable (yaw, 60°/s) → dish (pitch, 6°…48° = 42°) → feed horn = **5 levels, 2 joints**, both always moving | `RadarMotion::update/draw` |
| Interpolation + easing | ≥ 2 eased moves ≥ 1 s; one by key, one by time; one rotation ≥ 45° about a point that is not the centre | **Door** (key `1`, 82° about its hinge, 1.6 s, smoothstep). **Boom barriers** (timer cycle, 48° about the hinge, 1.8 s, smoothstep + anticipation). Re-pressing mid-move re-targets from the current value | `EasedValue` in `MotionMath.h`, `EntryDoorMotion`, `BoomBarrierMotion` |
| Bézier path | ≥ 3 cubic segments, ≥ 30 m, C¹ joints (also last→first), object faces the motion, path shown with a key | **8 cubic segments, 246.1 m, closed**, all joints C¹ (numbers in P2-3); the drone's yaw is `atan2(B'x, B'z)`; key `2` shows path | `BezierPath::evaluate/derivative/closedCatmullRom`, `PatrolDrone` |
| Particle system | ≥ 100 simultaneous, gravity + another acceleration, random direction/speed/life, size or colour by age | Sprinkler: **~250 live droplets** (pool cap 360), gravity + drag towards a wind velocity, random azimuth/elevation/speed/life, size 0.14→0.05 m, alpha and colour change with age | `Sprinkler::spawn/update/drawParticles` |
| Phase 1 plot | Phase 1 minimums still hold; F8 resets all | All phase 1 geometry remains; `PrisonZone::reset()` resets every motion | `MyZone.cpp` |

All speeds, durations and angles are named constants with their unit in the name (`kTurnRate_degPerS`, `kMoveDuration_s`, `kCruiseSpeed_mPerS`, …) in the headers listed above.
Motion is advanced only with `frame.dt` / `frame.time` (never with a frame counter); state changes only in `update()`/`onKey()`/`reset()`, `draw()` is `const`.
The vertex count stays inside the budget: `check` reports **95,106 of 100,000**; the worst case (all droplets alive, path overlay on, night beams) adds about 2,300.

## P2-2. Moving elements table (جدول عنصرهای متحرک)

| # | Element (area) | Meaning in a prison | Motion and parameters | Starts | Animation principle |
|---|---|---|---|---|---|
| 1 | **Radar spire** (Cellblock roof) | A surveillance radar that sweeps the airspace and tilts to scan | Turntable `60°/s` (10 rpm); dish nod from keyframes `6° → 42° → 26° → 48° → 6°` over 8 s, eased between keys | always | slow-in/slow-out between keyframes |
| 2 | **Searchlights ×8** (4 watchtowers) | Guards track the patrol drone / anything in the yard | Each lamp's yaw and pitch chase the direction to the drone with lag `τ = 0.40 s`; additive beam only at night | always | **follow-through** (lag), arcs |
| 3 | **Boom barriers ×2** (gatehouses) | Barrier lifts for authorised vehicles | `−42° ↔ −90°` about the hinge `p`, 1.8 s; raised from 10 s to 17 s of every 30 s cycle; never lower than the phase 1 pose, so it never blocks the gate | timer | **anticipation** (dips 6.7° first), slow-in/out |
| 4 | **Administration door** (Admin building) | Visitors' entrance | `82° ↔ 0°` about the vertical hinge, 1.6 s smoothstep | key `1` | slow-in/out |
| 5 | **Patrol drone** (airspace over the compound) | Inspection UAV that patrols the perimeter | Closed Bézier loop, 246 m at 7 m/s (≈ 35 s a lap), height 22–26 m; rotors spin `1500 + 90·v` deg/s; banks into turns (lag 0.35 s, max 18°) | always | **arcs**, **follow-through** (bank) |
| 6 | **Sprinkler** (front-west lawn) | Irrigation of the grounds | Head turns `36°/s`; ~240 droplets/s | always (key `3` toggles) | — |
| 7 | **CCTV cameras ×4** (central plaza) | Cameras sweep the plaza | Pan `x(t) = 0 + 55° · sin(2πt/12 s + φ)`, `φ = 0, 90, 180, 270°` | always | — |

Coordination pairs (هماهنگی): ① searchlights aim at the drone; ② the drone's rotor speed grows with its ground speed.

## P2-3. Math in code (ریاضی در کد)

### Bézier path

The loop is a closed Catmull-Rom spline through 8 waypoints, converted to cubic Bézier segments
(`BezierPath::closedCatmullRom`):

`P0 = Pi,  P1 = Pi + (Pi+1 − Pi−1)/6,  P2 = Pi+1 − (Pi+2 − Pi)/6,  P3 = Pi+1` (indices wrap round).

Control points (plot-local metres), printed by a self-test of the real code:

| Seg | P0 | P1 | P2 | P3 |
|---|---|---|---|---|
| 0 | (−28, 22, 26) | (−22.667, 22, 31.333) | (−9.333, 26, 34) | (0, 26, 34) |
| 1 | (0, 26, 34) | (9.333, 26, 34) | (22.833, 22, 33) | (28, 22, 26) |
| 2 | (28, 22, 26) | (33.167, 22, 19) | (31.667, 26, 2.667) | (31, 26, −8) |
| 3 | (31, 26, −8) | (30.333, 26, −18.667) | (29.833, 22, −32.667) | (24, 22, −38) |
| 4 | (24, 22, −38) | (18.167, 22, −43.333) | (5, 26, −40.667) | (−4, 26, −40) |
| 5 | (−4, 26, −40) | (−13, 26, −39.333) | (−25.333, 22, −41) | (−30, 22, −34) |
| 6 | (−30, 22, −34) | (−34.667, 22, −27) | (−32.333, 26, −8) | (−32, 26, 2) |
| 7 | (−32, 26, 2) | (−31.667, 26, 12) | (−33.333, 22, 20.667) | (−28, 22, 26) |

**C¹ at every joint** (`P3(i) = P0(i+1)` and `P3(i) − P2(i) = P1(i+1) − P0(i+1)`):

| Joint | `P3 − P2` (segment i) | `Q1 − Q0` (segment i+1) |
|---|---|---|
| 0→1 | (9.3333, 0, 0) | (9.3333, 0, 0) |
| 1→2 | (5.1667, 0, −7.0000) | (5.1667, 0, −7.0000) |
| 2→3 | (−0.6667, 0, −10.6667) | (−0.6667, 0, −10.6667) |
| 3→4 | (−5.8333, 0, −5.3333) | (−5.8333, 0, −5.3333) |
| 4→5 | (−9.0000, 0, 0.6667) | (−9.0000, 0, 0.6667) |
| 5→6 | (−4.6667, 0, 7.0000) | (−4.6667, 0, 7.0000) |
| 6→7 | (0.3333, 0, 10.0000) | (0.3333, 0, 10.0000) |
| 7→0 (closing) | (5.3333, 0, 5.3333) | (5.3333, 0, 5.3333) |

`init()` also logs the largest joint gap (position 0 m, tangent < 3·10⁻⁶ m).

**De Casteljau by hand — segment 0 at t = 0.5** (each lerp is the midpoint):

- three lerps: `a0 = (P0+P1)/2 = (−25.333, 22, 28.667)`, `a1 = (P1+P2)/2 = (−16, 24, 32.667)`, `a2 = (P2+P3)/2 = (−4.667, 26, 34)`
- two lerps: `b0 = (a0+a1)/2 = (−20.667, 23, 30.667)`, `b1 = (a1+a2)/2 = (−10.333, 25, 33.333)`
- one lerp: `B(0.5) = (b0+b1)/2 = (−15.5, 24, 32)`

The Bernstein form `(1−t)³P0 + 3(1−t)²t P1 + 3(1−t)t² P2 + t³P3` gives the same point (−15.5, 24, 32). Key `2` draws a magenta sphere exactly there:

![Bézier path with control points and B(0.5)](report/phase2_bezier_path.png)

**Heading** is the derivative `B'(t) = 3[(1−t)²(P1−P0) + 2(1−t)t(P2−P1) + t²(P3−P2)]`; the drone's yaw is `atan2(B'x, B'z)` (its nose is local +z, shown by the red gimbal).

### Easing function

`s(u) = u²(3 − 2u)` (smoothstep), `u = clamp((t − t0)/D, 0, 1)`; `s'(u) = 6u(1 − u)`, so **`s'(0) = 0` and `s'(1) = 0`**: the part starts with zero speed, ends with zero speed, and the speed is largest (`1.5·ΔA/D`) in the middle. The value is `A + (B − A)·s(u)`. Pressing the key again in mid-move starts the new move from the *current* value (`EasedValue::moveTo`), so nothing jumps (tested: 1.24° max change per frame at 60 fps).

The barrier uses smoothstep with **anticipation**: `s(u) = smoothstep(u) − 0.2·sin²(πu/0.3)` for `u < 0.3`; the extra term and its slope are 0 at `u = 0` and `u = 0.3`, so `s'(0) = 0`, `s(1) = 1`, and the arm first dips about 6.7° the wrong way before it rises.

### Particle system

Per particle and frame (explicit Euler, `dt = frame.dt`, clamped to 0.1 s):

```
x ← x + v·dt
a = g − kDrag·(v − wind)          g = (0, −9.81, 0) m/s²,  kDrag = 0.5 1/s,  wind = (1.8, 0, 0.6) m/s
v ← v + a·dt
```

Emitter (`Sprinkler::spawn`): azimuth = head angle ± 6°, elevation `U[38°, 52°]`, speed `U[5.5, 7.5]` m/s, life `U[0.9, 1.4]` s, start at the nozzle `(−23, 0.55, 35)`. Rate 240/s, pool 360 (dead droplets are re-used; none are created beyond the pool, so the count cannot grow). A droplet also dies when it lands (`y ≤ 0.03`). Size `0.14 → 0.05 m`, alpha `0.85 → 0.15`, colour blue → white with age.

Hand calculation, one droplet with azimuth 0°, elevation 45°, speed 6.5 m/s, `Δt = 0.1 s`: start `x0 = (−23, 0.55, 35)`, `v0 = (0, 4.596, 4.596)`.

- step 1: `x1 = x0 + v0Δt = (−23, 1.010, 35.460)`; `a = (0, −9.81, 0) − 0.5·((0, 4.596, 4.596) − (1.8, 0, 0.6)) = (0.900, −12.108, −1.998)`; `v1 = (0.090, 3.385, 4.396)`
- step 2: `x2 = x1 + v1Δt = (−22.991, 1.348, 35.899)`; `a = (0.855, −11.503, −1.898)`; `v2 = (0.176, 2.235, 4.207)`

(The numbers come from the same formulas run in a standalone test.)

![Particles](report/phase2_particles.png)

### Searchlight aiming

For lamp `k` on a tower at `T`, yaw `ψ`, mount `m = (±2.02, 9.65, 2.02)`: `local = R_y(−ψ)(target − T) − m`, `yaw = atan2(local.x, local.z)`, `pitch = atan2(−local.y, √(local.x² + local.z²))` (positive pitch tilts the lamp down); both angles approach the target with `a ← a + (target − a)(1 − e^(−dt/0.4))`.

## P2-4. Coordinate-system tree (درخت دستگاه‌های مختصات) of the radar (section 2)

```
plot
└─ Cellblock root            T(0, 0, −29)                      R_y(0°)
   └─ radar deck             T(−10.5, 28.88, −0.8)             (lattice tower is static, phase 1)
      └─ turntable           R_y(θ1(t)),   θ1 = 60°/s · t      joint 1: ≥ 30° ✔ (full turn every 6 s)
         ├─ yoke posts + axle (fixed to the turntable)
         └─ dish             T(0, 1.55, 0) · R_x(θ2(t))        joint 2: θ2 from assets/radar_nod.txt, 6°…48° = 42° ✔
            └─ feed horn     T(0, 0, 0.42)                     moves with the dish
```

`M_horn(t) = T(root)·T(deck)·R_y(θ1)·T(pivot)·R_x(θ2)·T(0,0,0.42)`. Changing the root transform (`cellblock.x/z/yaw`) moves the whole radar with both joints. At the two report screenshots: `t = 3 s`: `θ1 = 180°`, `θ2 = 34°`; `t = 7 s`: `θ1 = 60°` (420° mod 360°), `θ2 = 27°`.

| t = 3 s | t = 7 s |
|---|---|
| ![radar t=3 s](report/phase2_radar_t3s.png) | ![radar t=7 s](report/phase2_radar_t7s.png) |

Visitor-height view of the gate (barriers raised at t ≈ 11 s, drone in the sky):

![gate](report/phase2_gate_visitor.png)

## P2-5. Bonus (امتیازی) — where each is in the code

1. **Periodic motion (2)** — `CctvMotion::update`: `x(t) = c + A sin(2πt/T + φ)` with `c = 0°`, `A = 55°`, `T = 12 s`, `φ = 0, π/2, π, 3π/2` for 4 cameras (constants in `namespace cctv`).
2. **Constant speed on the path (3)** — `BezierPath::buildArcLengthTable` samples each segment at 48 points and stores the cumulative length; `tAtDistance(s)` binary-searches the table and interpolates linearly, and `PatrolDrone::update` advances the distance by `7 m/s · dt`. Measured over 40 s at 60 fps (real code): constant-speed mode **6.9–7.1 m/s**, equal-`t` mode **4.2–7.6 m/s** (key `4` switches live, the drone visibly speeds up in the long straights and slows in the tight turns).
3. **Catmull-Rom path (3)** — `BezierPath::closedCatmullRom` (formula in P2-3) turns the 8 data points into 8 Bézier segments; the control-point table and the C¹ table above show the continuity with numbers.
4. **Keyframes from a file (2)** — `RadarMotion::init` reads `assets/radar_nod.txt` through `ctx.assetPath` (5 keyframes: time, pitch), `update` eases between them with smoothstep; editing the file and restarting the city changes the nod without recompiling (a missing file falls back to built-in keys and logs a warning).

## P2-6. Notes and honest limits

- **Phase 1 feedback:** no phase 1 feedback file was available while writing phase 2; Phase 1 geometry and colliders were preserved unchanged except for extracting the animated props out of the static display list.
- The Administration door is not a collider, and the old collider beside its hinge stays where it was, so a visitor can walk through the door while it is closing.
- The barrier arm never goes lower than the phase 1 pose (−42°) so nothing moving ever blocks the 10 m gate; the drone flies ≥ 16 m from the gate centre and 22–26 m high.
- Draw time: the static plot is still one display list; the animated parts add about 4,000 immediate vertices per frame. `check` in the development sandbox used a *software* OpenGL renderer (≈ 9.5 ms/frame there, phase 1 alone was ≈ 12 ms there); please read the `draw()` average on your own machine and city (`F3`) before submission. The 6 ms limit is the grader's.
- Everything was built and run with the real `citylab` program under a virtual display (screenshots above are from it); interactive keys and `F8` were verified by reading the code and by unit-testing `EasedValue`/`BezierPath`, not by pressing them in a window, so **press `1`, `2`, `3`, `4`, `F8` once on your machine** before submitting.

## P2-7. Contributions, sources and AI tools (سهم اعضا، منابع و هوش مصنوعی)

- **Member contributions:** **Ali Mohammadi (`AliMhM20`, `40331044`)** & **Mehrad Mahdavi (`mehrabear`, `40224056`)** — collaborated jointly on Phase 2 animation architecture, integrating and reviewing `MotionMath.h`, `BezierPath.{h,cpp}`, `PatrolDrone.{h,cpp}`, `PlotMotions.{h,cpp}`, `ParticleSystem.{h,cpp}`, `MyZone.cpp`, static-builder extractions (`AdminBuilding`, `Gatehouse`, `Cellblock`, `Watchtower`), keyframe data (`assets/radar_nod.txt`), and mathematical/visual verification in `README.md`.
- **External sources:** course slides 14–17 (hierarchy, Bézier/de Casteljau, Catmull-Rom, easing, particle system); no external code.
- **AI tools used:** Claude (Anthropic) and Antigravity / Gemini were used to help draft and refine the Phase 2 code (`MotionMath.h`, `BezierPath`, `PatrolDrone`, `ParticleSystem`, `PlotMotions`, the changes in `MyZone.cpp`, and the Phase 1 file extractions listed in P2-1) and this documentation, under the team's review, verification, and testing.
