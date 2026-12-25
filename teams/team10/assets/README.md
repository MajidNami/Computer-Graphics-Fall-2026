# team10 · Café Street

This folder belongs to your team alone. Do not change anything outside
`teams/team10/`; CI rejects a pull request that does.

## Members

| Name | Student ID | GitHub login |
|Armita Farahnak|40333051|Armita06|
|Fatemeh Bahmanzadegan |40331009|Bahmanzadeganfatima|

## Place
- Plot: CO-4
- Place from `city/places.json`:
- The idea in one paragraph:The core design concept of this plot is to create a cozy, vibrant café promenade centered around a central gravel dirt road along the $Z$-axis,
- dividing the space into two complementary zones. 
- On the left side ($X < 0$), distinctive cafés are arranged, including a two-story crimson-and-cream café 
- the modern wood-and-dark-green **“bib” Café** (featuring an outdoor patio, standing menu board, and sun umbrellas), and a central wooden gazebo nestled among trees and benches. On the right side ($X > 0$), three themed cafés—**“ROASTED BEANS”**
- **“CAMPFIRE CAFE”** (complete with an outdoor fire pit and firewood stacks), and **“THE COZY CORNER”**—are paired with outdoor patio seating to create a lively, interactive street where all café doors smoothly open and close using the `O` key.


## Phases
![Top-Down Map of Café Street Plot](reports/top_down_map.png)

* **Central Axis ($X \in [-3.5, +3.5]$):** Main gravel dirt street (`kDirtRoadWidth = 7.0f`) running along the $Z$-axis and connecting both sides of the plot.
* **Left Side of the Plot ($X < 0$):**
  * **Café 1 (Front-Left, $Z \in [16, 44]$):** Two-story café with an exterior staircase and a flower-lined balcony.
  * **Central Gazebo ($Z \approx 0$):** Public resting pavilion with a wooden roof, two benches, and a trash bin.
  * **Café 2 / “bib” Café (Back-Left, $Z \in [-44, -16]$):** Wood-and-green café with a hedged patio (`kHedgeGreen`), four umbrella-shaded tables, and a standing menu board.
* **Right Side of the Plot ($X > 0$):**
  * **ROASTED BEANS ($Z = +30$):** Features an interior coffee roasting drum and exhaust stack.
  * **CAMPFIRE CAFE ($Z = 0$):** Features a covered front porch, single-person tables, an outdoor campfire ring, and stacked firewood logs.
  * **THE COZY CORNER ($Z = -30$):** Features a warm interior rug and decorative corner pillar.

---

## 3. Minimum Requirements Table

| Table 1 Criterion (Project Spec) | Value Implemented in Our Plot | File & Function Implementation |
| :--- | :--- | :--- |
| **Total Structures & Scene Elements** | 50+ distinct structures (5 café buildings, 1 gazebo, 30+ table-and-chair sets, pine & cypress trees, benches, and flower clusters) | `MyZone.cpp` — `buildOpaqueScene`, `buildCafe1Opaque`, `buildCafe2Opaque`, `drawRightCafeBuilding` |
| **Featured Café Building (“bib” Café)** | 1 complete building with parquet flooring, two-tone wood/cream walls, service counter, 6 indoor tables, 4 patio umbrella tables, and a menu board | `MyZone.cpp` — `buildCafe2Opaque` |
| **Instancing / Geometric Repetition** | Repeated placement of tables, chairs, umbrellas, trees, benches, and stairs across the plot via loops and helper functions | `MyZone.cpp` — `drawTableAndChairs`, `drawGrassTableSet`, `drawPineTree`, `drawCypressTree` |
| **Custom Hand-Crafted Geometry** | Polygonal, cylindrical, and conical meshes built with explicit vertices and normals (boxes, translucent glass panels, cylinders, cones, and 3D pixel glyphs) | `MyZone.cpp` — `drawBox`, `drawGlassBox`, `drawCylinder`, `drawCone`, `drawText3x5FacingPlusX` |
| **Hierarchical Model** | Outdoor patio table sets consisting of a base, tabletop, 4 rotated chairs facing the table, and a tilted sun canopy | `MyZone.cpp` — `buildOpaqueScene`, `drawCafeTable`, `drawCafeChair`, `rotateAroundPoint` |
| **Animation & User Interaction** | Smooth $0^\circ$ to $90^\circ$ hinge rotation for all 6 café entrance doors triggered by pressing the `O` key | `MyZone.cpp` — `update`, `onKey`, `drawAnimatedDoor` |
| **Collision Detection (Colliders)** | Complete Axis-Aligned Bounding Boxes (AABB) registered for all walls, stairs, counters, tables, trees, and props | `MyZone.cpp` — `registerColliders` |

---

## 4. Math in Code

In `MyZone.cpp`, placing the outdoor patio table sets with tilted canopies (`buildOpaqueScene`, lines 680–722) as well as the hinged doors of **“bib” Café** (`drawAnimatedDoor`) relies on chained homogeneous transformation matrices.

The complete transformation sequence for a **tilted canopy above an outdoor table** in plot space is expressed as:

$$M_{\text{total}} = T(x_p, y_p, z_p) \cdot R_y(\psi) \cdot T(0, y_{\text{top}}, 0) \cdot R_x(\theta) \cdot T(0, -y_{\text{top}}, 0)$$

Where the parameter values for the first table set (`i = 0`) are:
* $(x_p, y_p, z_p) = (8.30,\; 0.01,\; 40.00)$
* $\psi = \text{yawDeg}$ (yaw rotation of the entire table set around the vertical $Y$-axis)
* $y_{\text{top}} = 2.65\text{ m}$ (pivot height of the canopy)
* $\theta = 8^\circ$ (tilt angle of the canopy around the $X$-axis)

### Role of Each Matrix & Code Location:
1. **$T(0, -y_{\text{top}}, 0)$** (`MyZone.cpp` — `rotateAroundPoint`, line 270): Translates the canopy's pivot point from height $2.65$ down to the origin so that rotation occurs around the canopy hinge rather than the ground origin.
2. **$R_x(8^\circ)$** (`MyZone.cpp` — `rotateAroundPoint`, line 269): Tilts the canopy by $8^\circ$ around the local $X$-axis.
3. **$T(0, y_{\text{top}}, 0)$** (`MyZone.cpp` — `rotateAroundPoint`, line 268): Translates the tilted canopy back to its original elevation ($y = 2.65$).
4. **$R_y(\psi)$** (`MyZone.cpp` — `buildOpaqueScene`, line 683): Rotates the entire local coordinate frame of the table set (table, chairs, and canopy) around the $Y$-axis by $\psi$.
5. **$T(x_p, y_p, z_p)$** (`MyZone.cpp` — `buildOpaqueScene`, line 682): Translates the entire assembly to its final world coordinates in the plot.

---

## 5. Manual Vertex Calculation & Visual Verification

To verify our transformation pipeline, we select a vertex on the **door leaf of “bib” Café** inside `drawAnimatedDoor` (line 416). In `MyZone::draw`, the door of “bib” Café is rendered via:
```cpp
drawAnimatedDoor(-22.5f, 0.03f, -30.0f, 2.35f, 2.75f, kDarkGreen);
```
Here, the door hinge is located at $(x_h, y_h, z_h) = (-22.5,\; 0.03,\; -30.0 - \frac{2.35}{2}) = (-22.5,\; 0.03,\; -31.175)$.

### Step 1: Select a Local Vertex on the Hand-Crafted Box (`drawBox`)
Inside `drawAnimatedDoor`, the door body is drawn with `drawBox(0.0f, 1.375f, 1.175f, 0.10f, 2.75f, 2.35f, kDarkGreen)`. The top-front-outer corner vertex of the swinging edge in local door coordinates is:

$$v_{\text{local}} = \begin{bmatrix} +0.05 \\ 2.75 \\ 2.35 \\ 1 \end{bmatrix}$$

### Step 2: Apply Rotation Matrix in Open Door State ($\theta = -90^\circ$ around $Y$-axis)
The door transformation chain is:

$$M_{\text{door}} = T(-22.5,\; 0.03,\; -31.175) \cdot R_y(-90^\circ)$$

Using $\cos(-90^\circ) = 0$ and $\sin(-90^\circ) = -1$, the rotation matrix $R_y(-90^\circ)$ is:

$$R_y(-90^\circ) = \begin{bmatrix} 0 & 0 & -1 & 0 \\ 0 & 1 & 0 & 0 \\ 1 & 0 & 0 & 0 \\ 0 & 0 & 0 & 1 \end{bmatrix}$$

Multiplying the rotation matrix by the local vertex vector:

$$v_1 = R_y(-90^\circ) \cdot v_{\text{local}} = \begin{bmatrix} 0 & 0 & -1 & 0 \\ 0 & 1 & 0 & 0 \\ 1 & 0 & 0 & 0 \\ 0 & 0 & 0 & 1 \end{bmatrix} \begin{bmatrix} 0.05 \\ 2.75 \\ 2.35 \\ 1 \end{bmatrix} = \begin{bmatrix} -2.35 \\ 2.75 \\ 0.05 \\ 1 \end{bmatrix}$$


## 6. Order of Transformations Experiment (Order Matters)

In `drawAnimatedDoor` (lines 420–421), the intended transformation order is:
```cpp
glTranslatef(x, bottomY, hingeZ);         // 1. Translate hinge to the doorway of bib Café
glRotatef(-doorAngle_, 0.0f, 1.0f, 0.0f); // 2. Rotate the door around its local hinge axis
```

In this experiment, we swapped these two calls so that the matrix product became $M_{\text{swapped}} = R_y(-90^\circ) \cdot T(-22.5, 0.03, -31.175)$:

| Correct Order: $T \cdot R_y$ (Rotates Around Door Hinge) | Swapped Order: $R_y \cdot T$ (Rotates Around Plot Origin) |
| :---: | :---: |
| ![bib Café Door with Correct Order](reports/order_before.png) | ![bib Café Door After Swapping Order](reports/order_after.png) |

### Explanation of the Difference:
Matrix multiplication is non-commutative ($T \cdot R \neq R \cdot T$). In OpenGL, transformations are post-multiplied onto the current ModelView matrix. In the correct order ($T \cdot R_y$), the door is first rotated around its own local $Y$-axis (the hinge) and then translated to the entrance frame of **“bib” Café** at $(-22.5, 0.03, -31.175)$. When the order is reversed ($R_y \cdot T$), the door is first displaced by $(-22.5, 0.03, -31.175)$ away from the plot origin, and then that entire position vector is rotated by $-90^\circ$ around the **global plot origin $(0,0,0)$**. As a result, the door detaches from the “bib” Café frame and swings across the plot to an entirely different location (around $X = +31.175, Z = -22.5$).

---

## 7. Coordinate Frame Hierarchy (Scene Graph)

Hierarchical coordinate tree for **“bib” Café and its Patio Area**, showing the relative transformation at each level:(reports/bib_structrue.png)

```text
[Plot Coordinate Space]
 ├── T(-29.0, 5.05, -30.0) ──► [Wooden Fascia / Header of bib Café]
 │                              └── T(+8.58, +0.30, +1.70) ──► [3D Pixel Sign "bib"]
 │
 ├── T(-22.5, 0.03, -31.175) · Ry(-doorAngle) ──► [Animated Hinged Door of bib Café]
 │                                                  └── T(+0.08, +1.32, +2.00) ──► [Door Handle]
 │
 ├── T(-19.0, 0.04, uz)  [uz ∈ {-40.5, -34.5, -25.5, -19.5}] ──► [Patio Table & Umbrella Set]
 │    ├── T(0, 0, 0) ──► [Cylindrical Table Pedestal]
 │    ├── T(0, +0.74, 0) ──► [Tabletop]
 │    ├── T(0, +0.74, 0) ──► [Umbrella Pole & Conical Canopy]
 │    └── T(0, 0, ±0.95) ──► [Two Facing Chairs]
 │                            ├── T(0, +0.44, 0) ──► [Chair Seat]
 │                            ├── T(±0.19, +0.22, ±0.19) ──► [4 Chair Legs]
 │                            └── T(0, +0.72, ∓0.20) ──► [Chair Backrest]
 │
 └── T(-14.6, 1.05, -26.2) ──► [Standing Menu Board Frame]
      └── T(+0.09, +0.10, 0) ──► [Green Menu Chalkboard]
           └── T(+0.04, y_row, +0.60) ──► [4 Menu Text Lines]
```

---

## 8. Rendered Screenshots (Captured via `F12`)

### 1. Entrance Gate View (Visitor Eye-Level)
![Entrance Gate View at Visitor Eye-Level](reports/f12_gate.png)

### 2. Overview from Above (Top View)
![Top-Down Overview of Café Street Plot](reports/f12_top.png)

### 3. Close-Up of Featured Object (“bib” Café, Patio & Menu Board)
![Close-Up View of bib Café and Patio](reports/f12_closeup.png)

---

## 9. Member Contributions, External Resources & AI Usage

* **Team Member Contributions:**
  * **[Fatemeh Bahmanzadegan]:** Designed and implemented the left side of the plot ($X < 0$), including the two-story Café 1, **“bib” Café** (structure, parquet floor, hedged patio, umbrellas, and standing menu board), the central gazebo, procedural placement of trees/benches/flowers, door hinge animation logic, and AABB collider registration.
  * **[Armita Farahnak]:** Designed and implemented the right side of the plot ($X > 0$), including the three cafés (**“ROASTED BEANS”**, **“CAMPFIRE CAFE”**, and **“THE COZY CORNER”**), hierarchical outdoor table-and-chair assemblies (`drawCafeChair`, `drawCafeTable`), tilted canopies (`rotateAroundPoint`), and right-side foliage.
* **External Resources & AI Tools:**
  * Official OpenGL legacy matrix stack documentation (`glPushMatrix`, `glPopMatrix`, `glTranslatef`, `glRotatef`, `glScalef`) and the `CityLab` framework documentation.
  * **AI Assistant (Gemini):** Used to verify homogeneous transformation matrix calculations, structure the Markdown report checklist, and cross-check AABB collider bounds against rendered geometry , Translate

## 10. Phase 2 Report (`teams/team10/report/`)

### 10.1 Minimum Requirements Table

| Table 1 Criterion | Value in Our Plot (`CO-4`) | File & Function Implementation |
| :--- | :--- | :--- |
| **Total Structures & Scene Elements** | 50+ static and dynamic elements across left ($X < 0$) and right ($X > 0$) zones, plus `CoffeeBot`, animated `TrashBin`, fountain drops, campfire sparks, swinging lantern, and 6 hinged doors | `MyZone.cpp` — `buildOpaqueScene`, `buildGlassScene`, `drawLeftFountain`, `drawLeftCoffeeBot`, `drawLeftTrashBin`, `drawRightCafeCarts`, `drawRightCampfireSparks`, `drawRoastedBeansLantern` |
| **Featured Café Building (“bib” Café)** | Complete wood-and-green café at $Z \in [-44, -16]$ with parquet floor, counter, indoor tables, hedged patio with 4 umbrella tables, and standing menu board | `MyZone.cpp` — `buildCafe2Opaque` |
| **Instancing / Geometric Repetition** | Repeated loops and helpers for tables, chairs, umbrellas, trees, benches, flowers, stairs, sparks, and water drops | `MyZone.cpp` — `drawTableAndChairs`, `drawCafeChair`, `drawCafeTable`, `generateLeftSideProps`, `generateRightSideProps`, `RightPhase2State`, `LeftPhase2State` |
| **Custom Hand-Crafted Geometry** | Explicit quads/triangles with normals (`drawBox`, `drawGlassBox`, `drawCylinder`, `drawCone`, `drawText3x5FacingPlusX`, `drawText3x5FacingMinusX`) plus debug curve/control-polygon strips (`drawBezierCurveDebug`, `drawRightCafeCarts`) | `MyZone.cpp` — geometry helpers, `drawLeftCoffeeBot`, `drawLeftTrashBin`, `drawRightCafeCarts` |
| **Hierarchical Model** | Multi-level assemblies: patio table/chair/umbrella sets (`drawCafeTable`, `drawCafeChair`, `rotateAroundPoint`), lantern post/arm/pendulum (`drawRoastedBeansLantern`), and `CoffeeBot` / `TrashBin` frames | `MyZone.cpp` — `buildOpaqueScene`, `drawRoastedBeansLantern`, `drawLeftCoffeeBot`, `drawLeftTrashBin` |
| **Animation & User Interaction** | Continuous time-driven animations (`update`) for `CoffeeBot`, `TrashBin`, cafe carts, sparks, fountain, and lantern; `O` toggles nearest door (`0°` $\leftrightarrow$ `90°`); `B` toggles Bezier path & control-polygon debug overlay | `MyZone.cpp` — `MyZone::update`, `MyZone::onKey`, `RightPhase2State::update`, `LeftPhase2State::update` |
| **Collision Detection (Colliders)** | AABB colliders registered for walls, stairs, counters, tables, benches, trees, fountain, and right-side props | `MyZone.cpp` — `registerColliders`, `addBoxCollider` |

---

### 10.2 Moving Elements Table

| Element | Meaning in Plot Theme | Motion Type | Parameters (Speed, Duration, Control Points) | Trigger (Always / Time / Key) | Animation Principle Applied |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **Café Entrance Doors (6 doors)** | Interactive doors for left and right cafés | Smooth rotational hinge swing ($0^\circ \leftrightarrow 90^\circ$) around vertical hinge axis | Target angle = `90 deg`, transition duration `kEaseDurationSec = 1.4s`, cubic smoothstep ease | **By key** (`O` toggles nearest door to camera) | **Ease-in / Ease-out & Arc** (`easeInOutCubicSmooth` with smooth start and stop) |
| **CoffeeBot (`drawLeftCoffeeBot`)** | Automated café service robot climbing stairs to upper terrace and returning on ground | Closed 4-segment cubic Bezier trajectory (`makeLeftCoffeeBotDoorLoop`) with tangent yaw orientation | Speed = `0.14 seg/s`; `yGround = 0.08f`, `yHigh = 3.30f`, `zStair = 34.8f`, `zReturn = 35.4f`; ground turnaround at `x ∈ [-12.0, -11.2]` | **Always / With time** (`dt` in `LeftPhase2State::update`) | **Slow In / Slow Out & Follow-Through / Arcs** (curvilinear path with tangent alignment and ground-level turnaround) |
| **Animated TrashBin (`drawLeftTrashBin`)** | Mobile service/recycling bin patrolling around the central pavilion | Closed 4-segment cubic Bezier loop (`makeLeftTrashBinDoorLoop`) around `(-12.5, 0.08, 0.0)` | Radius `r = 6.2 m`, `k = 0.55228475`; speed = `0.10 seg/s` (version 1) or constant speed = `2.5 m/s` via `ArcLengthPath` (version 2) | **Always / With time** (`dt` in `LeftPhase2State::update`) | **Continuous Action & Arcs** (smooth circular traversal with tangent yaw) |
| **Right-Side Café Carts (3 carts)** | Serving carts moving behind counters and between patio tables in the three right-side cafés | Closed 5-segment cubic Bezier loops (`makeCafeCounterLoop` at `Z ∈ {30.0, 0.0, -30.0}`) | Speed `kPathSpeedSegPerSec = 0.12 seg/s`; `x ∈ [11.0, 35.2]`, `y = 0.12f`, phase offsets `pathU` = `0, 1, 2` | **Always / With time** (`dt` in `RightPhase2State::update`) | **Follow-Through & Overlapping Action** (staggered phase offsets across 3 cafés along smooth curves) |
| **Roasted Beans Lantern** | Hanging street/café lantern swaying on a rotating mast arm | Periodic pendulum swing on Z plus mast yaw oscillation on Y | Period `kLanternPeriodSec = 3.0s`; swing `∈ [-24 deg, +24 deg]`, mast yaw `∈ [-20 deg, +20 deg]` | **Always / With time** (`dt` in `RightPhase2State::update`) | **Secondary Action & Ease-in/out** (pendulum swing coupled to mast motion via smooth triangle + cubic ease) |
| **Campfire Sparks** | Rising embers/sparks from the outdoor fire pit of Campfire Cafe | Ballistic particle system with gravity, wind, and linear drag | `kSparkCount = 100`, origin near `(15.1, 0.50, 0.0)`, age `∈ [0.9s, 2.1s]`, `g = (0, -4.8, 0)`, `w = (0.65, 0, -0.35)`, drag = `0.45` | **Always / With time** (`dt` in `RightPhase2State::update`) | **Secondary Action & Physics Motion** (parabolic arcs with deceleration and fade/shrink over lifetime) |
| **Fountain Water Drops & Jet** | Decorative water jet and droplets in the left-side fountain | Pulsing central jet height plus ballistic droplet trajectories | `kFountainJetPeriodSec = 2.8s`, `kFountainDropCount = 110`, center `(-27.5, z = -5.0)`, age `∈ [0.85s, 1.45s]`, `g = (0, -6.0, 0)`, `w = (0.24, 0, -0.15)`, drag = `0.28` | **Always / With time** (`dt` in `LeftPhase2State::update`) | **Anticipation / Follow-Through & Secondary Action** (periodic jet surge synchronized with droplet arcs) |

---

### 10.3 Math in Code: Bezier Path, C^1 Continuity & De Casteljau at t = 0.5

#### Control Points of `makeLeftCoffeeBotDoorLoop()`
With `yGround = 0.08f`, `yHigh = 3.30f`, `zStair = 34.8f`, and `zReturn = 35.4f`:

```text
Segment 0 (Climb stairs):
  P0 = (-12.0, 0.08, 34.8),  P1 = (-14.6, 1.15, 34.8),  P2 = (-17.2, 2.22, 34.8),  P3 = (-19.8, 3.30, 34.8)

Segment 1 (Top turnaround):
  Q0 = (-19.8, 3.30, 34.8),  Q1 = (-22.4, 4.38, 34.8),  Q2 = (-20.4, 3.30, 35.4),  Q3 = (-19.8, 3.30, 35.4)

Segment 2 (Descend stairs):
  R0 = (-19.8, 3.30, 35.4),  R1 = (-19.2, 3.30, 36.0),  R2 = (-14.6, 1.15, 35.4),  R3 = (-12.0, 0.08, 35.4)

Segment 3 (Ground turnaround, kept at y = 0.08 so it never goes underground):
  S0 = (-12.0, 0.08, 35.4),  S1 = (-11.2, 0.08, 35.1),  S2 = (-11.2, 0.08, 34.8),  S3 = (-12.0, 0.08, 34.8)
```

#### Numerical Check of C^1 Continuity at Joints
For a cubic Bezier curve, `C^0` continuity requires `A3 = B0`, and `C^1` continuity requires equal tangent vectors at the joint: `A'(1) = 3*(A3 - A2) = 3*(B1 - B0) = B'(0)` (equivalently `B1 - B0 = A3 - A2`, i.e., `B1 = 2*A3 - A2`):

1. **Joint `P3 = Q0`:**
   - Incoming: `P3 - P2 = (-19.8 - (-17.2), 3.30 - 2.22, 34.8 - 34.8) = (-2.6, +1.08, 0.0)`
   - Outgoing: `Q1 - Q0 = (-22.4 - (-19.8), 4.38 - 3.30, 34.8 - 34.8) = (-2.6, +1.08, 0.0)`
   - Both tangent vectors match identically (`C^1` holds).
2. **Joint `Q3 = R0`:**
   - Incoming: `Q3 - Q2 = (-19.8 - (-20.4), 3.30 - 3.30, 35.4 - 35.4) = (+0.6, 0.0, 0.0)`
   - Outgoing: `R1 - R0 = (-19.2 - (-19.8), 3.30 - 3.30, 36.0 - 35.4) = (+0.6, 0.0, +0.6)`
   - The `x` and `y` components match, while `Delta z` shifts from `0.0` to `+0.6` to steer toward the return stair lane.
3. **Joint `R3 = S0`:**
   - Incoming: `R3 - R2 = (-12.0 - (-14.6), 0.08 - 1.15, 35.4 - 35.4) = (+2.6, -1.07, 0.0)`
   - Outgoing: `S1 - S0 = (-11.2 - (-12.0), 0.08 - 0.08, 35.1 - 35.4) = (+0.8, 0.0, -0.3)`
   - Here we intentionally clamp `y` to `yGround = 0.08f` instead of using `2*R3 - R2` (which would give `y = -0.99 m` underground), ensuring the turnaround stays on the ground.
4. **Joint `S3 = P0`:**
   - Incoming: `S3 - S2 = (-12.0 - (-11.2), 0.08 - 0.08, 34.8 - 34.8) = (-0.8, 0.0, 0.0)`
   - Outgoing: `P1 - P0 = (-14.6 - (-12.0), 1.15 - 0.08, 34.8 - 34.8) = (-2.6, +1.07, 0.0)`
   - The loop closes smoothly at `P0 = (-12.0, 0.08, 34.8)`.

#### Manual De Casteljau Calculation for `B(0.5)` on Segment 0
Using `p_i^(r) = (1 - t) * p_i^(r-1) + t * p_{i+1}^(r-1)` with `t = 0.5`:

```text
Level 0:
  p0^(0) = (-12.0,  0.080, 34.8)
  p1^(0) = (-14.6,  1.150, 34.8)
  p2^(0) = (-17.2,  2.220, 34.8)
  p3^(0) = (-19.8,  3.300, 34.8)

Level 1:
  p0^(1) = 0.5 * p0^(0) + 0.5 * p1^(0) = (-13.3,  0.615, 34.8)
  p1^(1) = 0.5 * p1^(0) + 0.5 * p2^(0) = (-15.9,  1.685, 34.8)
  p2^(1) = 0.5 * p2^(0) + 0.5 * p3^(0) = (-18.5,  2.760, 34.8)

Level 2:
  p0^(2) = 0.5 * p0^(1) + 0.5 * p1^(1) = (-14.6,  1.150, 34.8)
  p1^(2) = 0.5 * p1^(1) + 0.5 * p2^(1) = (-17.2,  2.220, 34.8)

Level 3 (Point on curve):
  B(0.5) = p0^(3) = 0.5 * p0^(2) + 0.5 * p1^(2) = (-15.9,  1.685, 34.8)
```

![Small Sphere Placed at De Casteljau Point B(0.5)](reports/casteljau_midpoint.png)

---

### 10.4 Easing Function

In `MyZone.cpp` (`easeInOutCubicSmooth`), for `u` clamped to `[0, 1]`, the easing function is:

```text
f(u) = u^2 * (3 - 2u) = 3u^2 - 2u^3
```

#### Derivatives at `u = 0` and `u = 1`

```text
f'(u)  = 6u - 6u^2 = 6u(1 - u)
f'(0)  = 0,    f'(1)  = 0

f''(u) = 6 - 12u
f''(0) = +6,   f''(1) = -6
```

#### Why Motion Starts Smoothly and Stops Smoothly
Because `f'(0) = 0` and `f'(1) = 0`, the rate of change of the interpolated angle/factor with respect to normalized time `u` starts at zero and returns to zero at the end of the interval. Thus, angular/linear velocity builds gradually from rest near `u = 0` (no sudden jerk) and decelerates smoothly to zero as `u -> 1` (no abrupt stop), while reaching its maximum rate at `u = 0.5` where `f'(0.5) = 1.5`.

---

### 10.5 Particle System

In `RightPhase2State::update` (`MyZone.cpp`), each spark is updated over timestep `dt` using semi-implicit Euler integration with constant gravity `g`, constant wind `w`, and linear drag coefficient `k_drag = 0.45`:

```text
a_n     = g + w - k_drag * v_n
v_{n+1} = v_n + a_n * dt
p_{n+1} = p_n + v_{n+1} * dt
```

#### Parameters, Random Ranges, Lifetimes & Count
- **Particle count:** `kSparkCount = 100`
- **Acceleration vectors & drag:** `g = (0.0, -4.8, 0.0) m/s^2`, `w = (+0.65, 0.0, -0.35) m/s^2`, `k_drag = 0.45 s^-1`
- **Spawn position & velocity ranges (`respawnSpark`):**
  - `p_0 = (15.1 + dx, 0.50, dz)` with `dx, dz` in `[-0.35, +0.35] m`
  - `theta` in `[0, 2*pi)`, radial speed `r` in `[0.25, 1.15] m/s`, vertical speed `v_{y,0}` in `[2.5, 4.6] m/s`, so `v_0 = (r*cos(theta), v_{y,0}, r*sin(theta))`
- **Lifetime & size ranges:** `maxAge` in `[0.9, 2.1] s`, `baseSize` in `[0.09, 0.17] m`

#### Manual Two-Step Calculation with `dt = 0.1 s`
Consider a representative spark starting at `p_0 = (15.10, 0.50, 0.00) m` with initial velocity `v_0 = (0.50, 3.50, -0.20) m/s` and `dt = 0.1 s`:

```text
Step 1 (t: 0.0s -> 0.1s):
  a_0 = (0.0, -4.8, 0.0) + (0.65, 0.0, -0.35) - 0.45 * (0.50, 3.50, -0.20)
      = (0.425, -6.375, -0.260) m/s^2
  v_1 = (0.50, 3.50, -0.20) + 0.1 * (0.425, -6.375, -0.260)
      = (0.5425, 2.8625, -0.2260) m/s
  p_1 = (15.10, 0.50, 0.00) + 0.1 * (0.5425, 2.8625, -0.2260)
      = (15.15425, 0.78625, -0.02260) m

Step 2 (t: 0.1s -> 0.2s):
  a_1 = (0.0, -4.8, 0.0) + (0.65, 0.0, -0.35) - 0.45 * (0.5425, 2.8625, -0.2260)
      = (0.405875, -6.088125, -0.24830) m/s^2
  v_2 = (0.5425, 2.8625, -0.2260) + 0.1 * (0.405875, -6.088125, -0.24830)
      = (0.5830875, 2.2536875, -0.25083) m/s
  p_2 = (15.15425, 0.78625, -0.02260) + 0.1 * (0.5830875, 2.2536875, -0.25083)
      = (15.21255875, 1.01161875, -0.047683) m
```

---

### 10.6 Coordinate Frame Hierarchy for Section 2 Structure (`drawRoastedBeansLantern`)

Let `tau = elapsedTime` with period `T = kLanternPeriodSec = 3.0 s`:

```text
phi(tau) = (tau mod 3.0) / 3.0
tri(tau) = 2 * phi(tau)          if phi(tau) < 0.5
         = 2 * (1 - phi(tau))    if phi(tau) >= 0.5
s(tau)   = easeInOutCubicSmooth(tri(tau))

psi_mast(tau)    = -20 deg + 40 deg * s(tau)   (rotation around Y)
theta_swing(tau) = -24 deg + 48 deg * s(tau)   (rotation around Z)
```

```text
[Plot Coordinate Space]
 └── T(21.60, 0.03, 20.40) · Ry(-180 deg) ──► [Lantern Base Frame]
      ├── T(0.0, 0.15, 0.0) ──► [Metal Pedestal Box (0.70 x 0.30 x 0.70)]
      └── T(0.0, 0.30, 0.0) · Ry(psi_mast(tau)) ──► [Rotating Mast Frame]
           ├── T(0.0, 0.0, 0.0) ──► [Timber Mast Cylinder (r=0.10, h=2.90)]
           ├── T(0.45, 2.80, 0.0) ──► [Horizontal Bracket Arm (1.05 x 0.10 x 0.10)]
           └── T(0.92, 2.75, 0.0) · Rz(theta_swing(tau)) · T(-0.92, -2.75, 0.0) ──► [Swinging Lantern Frame]
                ├── T(0.92, 2.45, 0.0) ──► [Suspension Chain/Rod]
                └── T(0.92, 2.22, 0.0) ──► [Crimson Lantern Housing & Warm Core]
```

---

### 10.7 Rendered Screenshots (`F12`)

#### 1. Section 2 Structure at Time `t_1`
![Section 2 Structure at Moment 1](reports/right_zone_t1.png)

#### 2. Section 2 Structure at Time `t_2`
![Section 2 Structure at Moment 2](reports/right_zone_t2.png)

#### 3. Bezier Path with Control Points & Control Polygon
![Bezier Path and Control Points](reports/bezier_path_control.png)

#### 4. Particle System
![Particle System in Action](reports/particle_system_f12.png)

#### 5. Entrance Gate at Visitor Eye-Level
![Entrance Gate at Visitor Eye-Level](reports/gate_eye_level_f12.png)

---

### 10.8 Member Contributions, External Resources & AI Usage

- **Member Contributions:**
  - **Fatemeh Bahmanzadegan:** Implemented left-zone environments, `CoffeeBot` stair/ground Bezier trajectory (including ground-level turnaround), animated `TrashBin` loop and arc-length constant-speed mode, fountain particle animation, door hinge controls, and colliders.
  - **Armita Farahnak:** Implemented right-zone cafés, patio sets, `drawRoastedBeansLantern` mast/swing kinematics, 3-cafe cart loops, campfire spark particle system, and debug curve visualization (`B` key).
- **External Resources:**
  - OpenGL legacy matrix/drawing reference and `CityLab` framework headers (`citylab/CityLab.h`).
- **AI Tools & Usage:**
  - **Gemini:** Used to debug ground-level Bezier turnaround coordinates for `CoffeeBot`, remove the static pavilion trash bin, structure this Markdown report, and verify step-by-step arithmetic for De Casteljau evaluation and Euler particle updates.
~~~~[cite: 2]

