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

