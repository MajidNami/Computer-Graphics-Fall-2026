# team03 - Public Library

## Members

| Name | Student ID | GitHub login |
|---|---|---|
| Amirhasan Rezaei | 40131016 | amirhasanrezaei |
| Mohammadhosein Hasanpour | 40131009 | mmdhosi |

## Place

- Plot: CU-3
- Place: Public Library
- Category: Culture & Education
- Plot dimensions: 80 x 100 meters
- Language: C++17
- Graphics API: Classic OpenGL

Our project is a modern public library complex consisting of a two-story
main library, a children's library, and a semi-open reading pavilion.
The buildings are connected through pedestrian paths and landscaped
green spaces. An open-book sculpture near the entrance acts as the
main landmark of the complex. Each building has a different architectural
identity based on its purpose. The project focuses on geometric
transformations, reusable geometry, hierarchical modeling, and custom
geometry while maintaining a functional and visually consistent environment.

## Phases

| Phase | What we built | Status |
|---|---|---|
| 1 | Static geometry, buildings, interiors, landscaping, transformations and bonus features | Completed |
| 2 | Animated library mechanisms, exhibits, delivery and landscape | Implemented |
| 3 | - | Not started |

## 1. Master Plan

The plot is divided into three main functional areas:

- Main Library: a two-story building at the rear of the plot.
- Children's Library: a colorful building on the right side.
- Reading Pavilion: a semi-open wooden structure on the left side.

A central pedestrian path connects the entrance to the main library.
The landmark plaza connects the paths leading to the three buildings.

The remaining areas contain gardens, trees, benches, decorative objects,
and information stands.

![Master Plan](report/master-plan.png)

The plot dimensions are obtained from the CityLab context rather than
assuming a fixed plot size.

All scene positions are defined in the local coordinate system of
the plot, with the entrance located toward the positive Z direction.

## 2. Main Structures

### 2.1 Main Library

The main library is the largest building in the complex.

It has two floors, each with a floor height of 4.5 meters.
The total building height is approximately 10 meters.

The ground floor contains:

- Reception desk and computer equipment.
- Six study tables.
- Twenty-four chairs.
- Eleven tall bookshelves.
- A staircase leading to the upper floor.

The upper floor contains:

- Four study tables.
- Sixteen chairs.
- Nine tall bookshelves.
- A quiet study area.
- Railings around the staircase opening.

The building also features a sawtooth-style roof constructed using
five custom triangular prisms.

The exterior uses large window sections, wooden accents, horizontal
facade bands, entrance columns, and a geometric PUBLIC LIBRARY sign.

The interior includes wooden flooring, carpets, decorative wall panels,
ceiling fixtures, and information signs.

![Main Library Exterior](report/main-exterior.png)

![Main Library Ground Floor](report/main-ground-floor.png)

![Main Library Upper Floor](report/main-upper-floor.png)

### 2.2 Children's Library

The children's library has a different visual identity from the main
library. Its design uses warmer colors, smaller furniture, colorful
bookshelves, and child-friendly decorations.

The interior includes:

- Eight low bookshelves.
- Two activity tables.
- Eight stools.
- Reading cushions.
- Colorful rugs.
- A reception desk.
- Toy storage boxes.
- Reading benches.

The exterior includes a KIDS LIBRARY sign, open-book symbols, colorful
roof panels, pencil-shaped entrance columns, and decorative book murals.

The scale of the furniture and books was refined during development
to make the interior more realistic.

![Children's Library Exterior](report/children-exterior.png)

![Children's Library Interior](report/children-interior.png)

### 2.3 Reading Pavilion

The reading pavilion provides a semi-open environment for studying.

Its architecture uses timber columns, a pergola-style roof, wooden
flooring, shade panels, and decorative timber screens.

The pavilion contains:

- Four circular study tables.
- Sixteen chairs.
- Four benches.
- Four decorative planters.
- Eight small books placed on the tables.

The circular tables are generated using cylindrical geometry with
16 angular segments.

The furniture is arranged on both sides of the pavilion, leaving
the central passage open for visitors.

![Reading Pavilion](report/reading-pavilion.png)

### 2.4 Open-Book Landmark

The main landmark is an open-book sculpture located in the central plaza.

Its main components are:

1. Lower circular platform.
2. Upper circular platform.
3. Main pedestal.
4. Book support.
5. Left book cover.
6. Right book cover.
7. Left curved page.
8. Right curved page.
9. Central book spine.

Decorative lines are drawn on the curved pages to represent writing.

The sculpture reaches a height of more than 4 meters and is visible
from the entrance of the plot.

![Open Book Landmark](report/landmark.png)

## 3. Minimum Requirements

| Requirement | Implementation | Source file and function |
|---|---|---|
| Complete ground design | Entire 80 x 100 m plot covered by grass, pedestrian paths, paving and gardens | `scene/Ground.cpp`: `createGroundPlan()`, `drawGround()` |
| Connected pedestrian paths | Entrance, central plaza and three main buildings connected through paths | `scene/Ground.cpp`: `createGroundPlan()` |
| At least three main structures | Main Library, Children's Library and Reading Pavilion | `buildings/MainLibrary.cpp`, `buildings/ChildrenLibrary.cpp`, `buildings/ReadingPavilion.cpp` |
| At least eight components per structure | 137 basic architectural parts in the main library, 111 modeled parts in the pavilion, and more than eight architectural components in the children's library | `createMainLibrary()`, `createReadingPavilion()`, `createChildrenLibrary()` |
| Multi-story or tall structure | Main library with two floors and approximately 10 m height | `buildings/MainLibrary.cpp`: `createMainLibrary()` |
| Landmark | Open-book sculpture with nine main components and height above 4 m | `objects/Landmark.cpp`: `drawLandmark()`, `drawOpenBook()` |
| Translation | Used for buildings, furniture, landscape objects and individual parts | `common/Drawing.cpp`: `applyTransform()` |
| Rotation | Used for furniture, book sculpture, hinged parts and recursive trees | `applyTransform()`, `drawOpenBook()`, `drawHingedPart()` |
| Non-uniform scaling | Used for book pages, book covers, roof prisms and architectural components | `drawBookHalf()`, `drawLibraryRoof()`, `drawBox()` |
| Rotation around an axis other than Y | Book sculpture rotated 55 degrees around X | `objects/Landmark.cpp`: `drawOpenBook()` |
| Rotation around a non-central pivot | Main entrance door and children's library window | `objects/HingedParts.cpp`: `drawHingedPart()` |
| Three reusable geometries with at least five instances each | 10 main-library study tables, 56 chairs across the main library and pavilion, and 20 tall bookshelves | `objects/Furniture.cpp`, `objects/Bookshelf.cpp`, `scene/Interior.cpp` |
| Two custom shapes | Curved book page and triangular roof prism | `objects/CustomShapes.cpp`: `drawCurvedPage()`, `drawRoofPrism()` |
| Custom shape with at least ten faces | Curved book page with 18 quadrilateral faces | `objects/CustomShapes.cpp`: `drawCurvedPage()` |
| Hierarchical modeling | Building, floor, furniture and bookshelf rows, with 80 rows in the main library | `drawMainLibrary()`, `drawFurniture()`, `drawBookRow()` |
| Vertex budget | 99,441 out of 100,000 vertices | CityLab check |
| OpenGL compatibility | Balanced matrix stack, primitive boundaries and display lists | CityLab check and lint |

### Main Library Architectural Component Count

| Component | Ground floor | Upper floor |
|---|---:|---:|
| Floor slabs | 1 | 4 |
| Side and rear walls | 3 | 3 |
| Front facade components | 44 | 49 |
| Stair steps | 25 | 0 |
| Railings | 0 | 3 |
| Total | 73 | 59 |

The roof contains five additional components:

- One main roof slab.
- Four parapets.

Therefore, the main library contains 137 basic architectural parts,
excluding furniture, facade decorations, interior details and
the five custom roof prisms.

## 4. Basic Transformations

The project uses translation, rotation and scaling throughout the scene.

The common transformation logic is implemented in
`src/common/Drawing.cpp`.

```cpp
glTranslatef(position.x, position.y, position.z);

glRotatef(rotationAngle,
          rotationAxis.x,
          rotationAxis.y,
          rotationAxis.z);

glScalef(scale.x, scale.y, scale.z);
```

The corresponding composite matrix is:

$$
M = T \cdot R \cdot S
$$

Since OpenGL uses column vectors, the transformations affect
the vertex from right to left.

A local vertex is first scaled, then rotated, and finally translated.

Each individual object is drawn between `glPushMatrix()` and
`glPopMatrix()` calls so that its transformations do not affect
other objects.

Non-uniform scaling is mainly applied to individual geometric
components instead of their parent coordinate systems.

## 5. Rotation Around a Pivot

Two components demonstrate rotation around a point other than
their geometric center:

- The main library entrance door.
- The children's library hinged window.

The door rotates around its side hinge, while the window rotates
around its upper hinge.

The general transformation is:

$$
M = T_b \cdot T_o \cdot T(p) \cdot R(\theta) \cdot T(-p)
$$

Where:

- \(T_b\) places the parent building.
- \(T_o\) places the object inside the building.
- \(p\) represents the local hinge position.
- \(R(\theta)\) rotates the object around the selected axis.

The pivot transformation is implemented in
`src/objects/HingedParts.cpp`:

```cpp
// Move the pivot into position.
glTranslatef(pivot.x, pivot.y, pivot.z);

// Rotate around the hinge.
glRotatef(angle, axisX, axisY, axisZ);

// Move the local geometry back.
glTranslatef(-pivot.x, -pivot.y, -pivot.z);
```

The main entrance door uses an 80-degree rotation around Y.
The children's window uses a -30-degree rotation around X.

Both are static geometric transformations in Phase 1.

## 6. Reusable Geometry

Reusable geometry functions reduce code duplication and provide
consistent object proportions.

Object positions, dimensions, rotations and colors are stored
separately from their drawing functions.

| Geometry | Number of instances |
|---|---:|
| Main library study tables | 10 |
| Main library chairs | 40 |
| Main library tall bookshelves | 20 |
| Children's low bookshelves | 8 |
| Children's activity tables | 2 |
| Children's stools | 8 |
| Pavilion circular tables | 4 |
| Pavilion chairs | 16 |
| Custom roof prisms | 5 |
| Recursive trees | 4 |
| Decorative vases | 2 |
| Sheared information stands | 2 |

Study tables, chairs and bookshelves are examples of composite
reusable geometry.

Each object consists of multiple smaller geometric components.

Instances are created using different positions, dimensions,
rotations and colors without duplicating their geometry code.

## 7. Custom Geometry

### 7.1 Curved Book Page

The curved book page is implemented in:

`src/objects/CustomShapes.cpp`

Function:

`drawCurvedPage()`

The page is generated from five sample points along the X axis.

```cpp
PageXs = {
    0.0, 0.25, 0.50, 0.75, 1.0
};

PageHeights = {
    0.12, 0.16, 0.28, 0.46, 0.66
};
```

The depth and thickness of the page are used to construct
a closed three-dimensional shape.

The page consists of four segments.

Each segment contains four quadrilateral faces, and two additional
faces close the ends.

Therefore:

$$
N_{\mathrm{faces}} = 4 \times 4 + 2 = 18
$$

The same geometry is reused for both pages and both book covers
using different transformations and colors.

### 7.2 Triangular Roof Prism

The second custom geometry is a triangular prism used to construct
the sawtooth-style roof of the main library.

Function:

`drawRoofPrism()`

The prism contains six distinct geometric vertices and five faces:

- Two triangular end faces.
- Three quadrilateral faces.

Five instances of this geometry are placed on the roof.

Different colors are used for the sloped, vertical and end faces.

Both custom geometries are closed and constructed directly from
vertices rather than imported 3D models.

## 8. Math in Code

For this section, we selected the right page of the open-book
sculpture.

The transformation sequence is implemented across three functions
in `src/objects/Landmark.cpp`:

- `drawLandmark()`
- `drawOpenBook()`
- `drawBookHalf()`

The curved page geometry itself is defined in
`src/objects/CustomShapes.cpp`.

### 8.1 Composite Transformation

The complete transformation matrix for the right page is:

$$
M =
T(0,0,31)
\cdot T(0,3.48,0)
\cdot R_x(55^\circ)
\cdot T(0,-0.03,0)
\cdot S(2.65,1,2.65)
$$

Each transformation has a specific purpose.

| Transformation | Purpose |
|---|---|
| \(S(2.65,1,2.65)\) | Set the dimensions of the page |
| \(T(0,-0.03,0)\) | Apply the local page offset |
| \(R_x(55^\circ)\) | Tilt the book toward the street |
| \(T(0,3.48,0)\) | Place the book above its pedestal |
| \(T(0,0,31)\) | Place the landmark inside the plot |

### 8.2 Manual Vertex Calculation

The selected vertex is an actual vertex of the custom curved page.

$$
v =
\begin{bmatrix}
1\\
0.66\\
-0.5\\
1
\end{bmatrix}
$$

The coordinates are calculated using homogeneous coordinates.

#### Step 1: Scaling

$$
S =
\begin{bmatrix}
2.65&0&0&0\\
0&1&0&0\\
0&0&2.65&0\\
0&0&0&1
\end{bmatrix}
$$

$$
v_1 = Sv =
\begin{bmatrix}
2.65\\
0.66\\
-1.325\\
1
\end{bmatrix}
$$

#### Step 2: Local Page Translation

$$
T_p =
\begin{bmatrix}
1&0&0&0\\
0&1&0&-0.03\\
0&0&1&0\\
0&0&0&1
\end{bmatrix}
$$

$$
v_2 =
\begin{bmatrix}
2.65\\
0.63\\
-1.325\\
1
\end{bmatrix}
$$

#### Step 3: Rotation Around X

$$
R_x(\theta)=
\begin{bmatrix}
1&0&0&0\\
0&\cos\theta&-\sin\theta&0\\
0&\sin\theta&\cos\theta&0\\
0&0&0&1
\end{bmatrix}
$$

For a rotation of 55 degrees:

$$
\cos(55^\circ)\approx0.573576
$$

$$
\sin(55^\circ)\approx0.819152
$$

Therefore:

$$
x_3=2.65
$$

$$
y_3=0.63(0.573576)+1.325(0.819152)
$$

$$
z_3=0.63(0.819152)-1.325(0.573576)
$$

The resulting vertex is:

$$
v_3\approx
\begin{bmatrix}
2.65\\
1.446730\\
-0.243923\\
1
\end{bmatrix}
$$

#### Step 4: Book Translation

$$
T_b =
\begin{bmatrix}
1&0&0&0\\
0&1&0&3.48\\
0&0&1&0\\
0&0&0&1
\end{bmatrix}
$$

$$
v_4\approx
\begin{bmatrix}
2.65\\
4.926730\\
-0.243923\\
1
\end{bmatrix}
$$

#### Step 5: Landmark Translation

$$
T_l =
\begin{bmatrix}
1&0&0&0\\
0&1&0&0\\
0&0&1&31\\
0&0&0&1
\end{bmatrix}
$$

The final vertex in the plot coordinate system is:

$$
v_{\mathrm{plot}}\approx
\begin{bmatrix}
2.65\\
4.926730\\
30.756077\\
1
\end{bmatrix}
$$

The final position is approximately:

**(2.6500, 4.9267, 30.7561) meters.**

### 8.3 Experimental Verification

To verify the manual calculation, we temporarily placed a small
magenta sphere directly at the calculated position in the plot
coordinate system.

```cpp
glPushMatrix();

glTranslatef(2.65f, 4.926730f, 30.756077f);

glColor3f(1.0f, 0.0f, 0.65f);

citylab::shapes::sphere(0.13f, 8, 4);

glPopMatrix();
```

The sphere was positioned independently from the transformation
chain of the book.

As shown in the following screenshot, the sphere aligns visually
with the selected upper corner of the right page.

![Manual Vertex Verification](report/vertex-verification.png)

The temporary verification sphere was removed after the experiment.

## 9. Transformation Order Experiment

To demonstrate the importance of transformation order, we exchanged
the translation and rotation calls inside `drawOpenBook()`.

### Original Transformation

```cpp
glTranslatef(BookPosition.x,
             BookPosition.y,
             BookPosition.z);

glRotatef(BookTilt, 1.0f, 0.0f, 0.0f);
```

The corresponding matrix is:

$$
M_1=T(0,3.48,0)\cdot R_x(55^\circ)
$$

The book is first rotated around its local origin and then
translated above the pedestal.

![Original Transformation Order](report/transform-before.png)

### Modified Transformation

```cpp
glRotatef(BookTilt, 1.0f, 0.0f, 0.0f);

glTranslatef(BookPosition.x,
             BookPosition.y,
             BookPosition.z);
```

The corresponding matrix is:

$$
M_2=R_x(55^\circ)\cdot T(0,3.48,0)
$$

In this case, the translation is applied first.
The translation vector is then affected by the rotation.

The original position of the local book origin is:

$$
p_1=(0,3.48,0)
$$

After reversing the transformation order:

$$
p_2=
(0,3.48\cos55^\circ,3.48\sin55^\circ)
$$

$$
p_2\approx(0,1.996,2.851)
$$

These positions are relative to the landmark origin.

The book moves downward and toward the positive Z direction,
causing it to become disconnected from its supporting pedestal.

![Modified Transformation Order](report/transform-after.png)

Although the screenshots were captured from different camera
angles, the displacement of the book relative to its pedestal
is clearly visible.

This experiment demonstrates that matrix multiplication is
not commutative:

$$
T\cdot R\neq R\cdot T
$$

The original transformation order was restored after the experiment.

## 10. Hierarchical Modeling

The main library uses nested coordinate systems.

The building has its own coordinate system, and each floor
is defined relative to that building.

Furniture and architectural parts are then positioned relative
to the corresponding floor.

Bookshelf rows introduce additional local coordinate systems.

### Coordinate System Tree

```text
Plot coordinate system
|
+-- Main Library
    |   T(buildingPosition)
    |
    +-- Ground Floor
    |   |   T(0, 0, 0)
    |   |
    |   +-- Architectural Parts (73)
    |   |       T(partPosition) * S(partDimensions)
    |   |
    |   +-- Study Tables (6)
    |   |       T(tablePosition) * Ry(angle)
    |   |
    |   +-- Chairs (24)
    |   |       T(chairPosition) * Ry(angle)
    |   |
    |   +-- Tall Bookshelves (11)
    |           T(shelfPosition) * Ry(angle)
    |           |
    |           +-- Shelf Panels
    |           |       T(panelPosition) * S(panelDimensions)
    |           |
    |           +-- Book Rows (4 per shelf)
    |                   T(0, rowHeight, 0)
    |                   |
    |                   +-- Book Groups
    |                           Local vertices
    |
    +-- Upper Floor
    |   |   T(0, floorHeight, 0)
    |   |
    |   +-- Architectural Parts (59)
    |   +-- Study Tables (4)
    |   +-- Chairs (16)
    |   +-- Tall Bookshelves (9)
    |           |
    |           +-- Shelf Panels
    |           +-- Book Rows (4 per shelf)
    |                   |
    |                   +-- Book Groups
    |
    +-- Roof
            T(0, 2 * floorHeight, 0)
            |
            +-- Roof Parts (5)
                    T(partPosition) * S(partDimensions)
```

The main library contains 20 tall bookshelves, each with four
book rows, resulting in 80 book rows.

For a book row on the upper floor, the composite transformation
is:

$$
M =
T_{\mathrm{building}}
\cdot T_{\mathrm{floor}}
\cdot T_{\mathrm{shelf}}
\cdot R_y(\theta)
\cdot T_{\mathrm{row}}
$$

Changing the building translation moves its floors, furniture
and architectural components together.

The matrix stack is used to isolate the transformations
of different branches of the hierarchy.

The main functions involved are:

| Function | Responsibility |
|---|---|
| `drawMainLibrary()` | Building, floor and roof coordinate systems |
| `drawParts()` | Architectural components |
| `drawFurniture()` | Furniture instances |
| `drawTallBookshelf()` | Bookshelf geometry |
| `drawBookRow()` | Local book row coordinate system |
| `drawBookGroup()` | Local book geometry |

The main library and furniture colliders also use the building
and floor positions when calculating their plot-space bounds.

## 11. Bonus Features

### 11.1 Display List

All static scene geometry is compiled into a display list once
during initialization.

The implementation is located in `src/MyZone.cpp`.

```cpp
void compileDisplayList() {
    displayList_ = glGenLists(1);

    if (displayList_ == 0) {
        throw std::runtime_error(
            "Failed to create scene display list"
        );
    }

    glNewList(displayList_, GL_COMPILE);

    drawScene();

    glEndList();
}
```

The draw function only executes the compiled display list.

```cpp
void draw(const Context&) const override {
    glCallList(displayList_);
}
```

This avoids rebuilding and submitting the static scene through
individual application-side drawing calls every frame.

The following results were recorded when the display list
was initially implemented.

| Metric | Before | After |
|---|---:|---:|
| Average draw time | 1.18 ms | 0.00 ms |
| Maximum draw time | 2.76 ms | 0.06 ms |
| Vertex count | 68,682 | 68,682 |
| Colliders | 300 | 300 |

Both measurements used the same geometry.

The maximum reported draw time decreased by approximately 97.83%.

The reported value of 0.00 ms is rounded and does not mean
that rendering takes exactly zero time.

Display lists improve the submission of static geometry,
but they do not reduce the number of vertices in the scene.

### 11.2 Custom Shear Matrix

Two information stands near the central plaza use a custom
shear transformation.

The implementation is located in
`src/objects/BonusGeometry.cpp`.

Function:

`applyShear()`

The transformation is:

$$
x'=x+ky
$$

$$
y'=y,\qquad z'=z
$$

The corresponding matrix is:

$$
H(k)=
\begin{bmatrix}
1&k&0&0\\
0&1&0&0\\
0&0&1&0\\
0&0&0&1
\end{bmatrix}
$$

OpenGL stores the matrix in column-major order.

```cpp
const float shearMatrix[16] = {
    1,      0, 0, 0,
    factor, 1, 0, 0,
    0,      0, 1, 0,
    0,      0, 0, 1
};

glMultMatrixf(shearMatrix);
```

The following table shows the corresponding array index
of every matrix entry.

| Row / Column | 0 | 1 | 2 | 3 |
|---|---:|---:|---:|---:|
| 0 | 0 | 4 | 8 | 12 |
| 1 | 1 | 5 | 9 | 13 |
| 2 | 2 | 6 | 10 | 14 |
| 3 | 3 | 7 | 11 | 15 |

The general index calculation is:

$$
index=4 \times column+row
$$

The shear factor is stored at index 4.

The left stand uses a factor of +0.45, while the right stand
uses -0.45. This makes both stands lean toward the center
of the plaza.

The foundation is drawn before applying the shear, so it
remains unchanged.

### 11.3 Recursive Trees

Four recursive trees are placed around the plaza.

The implementation is located in
`src/objects/BonusGeometry.cpp`.

Function:

`drawRecursiveBranch()`

Each recursive call draws a branch, moves to its endpoint,
and creates two smaller child branches.

| Parameter | Value |
|---|---:|
| Recursion depth | 3 |
| Initial trunk length | 1.45 m |
| Initial trunk width | 0.24 m |
| Child length ratio | 0.68 |
| Child width ratio | 0.65 |
| Branch rotation | +/-32 degrees |
| Branching plane rotation | 55 degrees |
| Number of trees | 4 |

The recursive structure contains four branch levels.

```text
Level 0: 1 branch
Level 1: 2 branches
Level 2: 4 branches
Level 3: 8 branches
         8 leaf clusters
```

The total number of branches per tree is:

$$
B=1+2+4+8=15
$$

Each branch contains six quadrilateral faces, requiring
24 submitted vertices.

Each leaf cluster contains eight triangles, also requiring
24 submitted vertices.

The number of directly submitted vertices per tree is:

$$
V=15(24)+8(24)=552
$$

For all four trees:

$$
V_{\mathrm{total}}=4(552)=2208
$$

When represented as triangles, the equivalent vertex count is:

$$
V_{\mathrm{triangles}}=
4(15(36)+8(24))=2928
$$

The recursive calls use separate matrix stack levels to keep
child transformations independent.

### 11.4 Surface of Revolution

Two decorative vases are generated by rotating a two-dimensional
profile around the Y axis.

The implementation is located in
`src/objects/BonusGeometry.cpp`.

Functions:

- `revolvePoint()`
- `drawVaseSurface()`

The profile contains eight points.

| Radius | Height |
|---:|---:|
| 0.42 | 0.00 |
| 0.48 | 0.12 |
| 0.65 | 0.42 |
| 0.60 | 0.72 |
| 0.40 | 1.05 |
| 0.44 | 1.20 |
| 0.54 | 1.35 |
| 0.52 | 1.45 |

The Y-axis rotation matrix is:

$$
R_y(\theta)=
\begin{bmatrix}
\cos\theta&0&\sin\theta\\
0&1&0\\
-\sin\theta&0&\cos\theta
\end{bmatrix}
$$

Applying the matrix to a profile point gives:

$$
R_y(\theta)
\begin{bmatrix}
r\\h\\0
\end{bmatrix}
=
\begin{bmatrix}
r\cos\theta\\
h\\
-r\sin\theta
\end{bmatrix}
$$

The implementation calculates these coordinates directly.

```cpp
return {
    point.radius * std::cos(angle),
    point.height,
    -point.radius * std::sin(angle)
};
```

The surface is divided into 16 angular segments.

The angular step is:

$$
\Delta\theta=\frac{360^\circ}{16}=22.5^\circ
$$

The number of lateral quadrilateral faces is:

$$
F=(8-1)\times16=112
$$

The top and bottom are closed using triangle fans.

The number of directly submitted vertices per vase is:

$$
V=112(4)+2(18)=484
$$

The two vases require a total of 968 directly submitted vertices.

The result is a closed decorative solid rather than a hollow
container.

## 12. Code Architecture

The project is divided into several modules.

```text
src/
|
+-- common/
|   +-- Types.h
|   +-- Colors.h
|   +-- Drawing.h
|   +-- Drawing.cpp
|
+-- scene/
|   +-- Layout
|   +-- Ground
|   +-- Landscaping
|   +-- LandscapeDetails
|   +-- Interior
|
+-- buildings/
|   +-- MainLibrary
|   +-- MainExterior
|   +-- MainInterior
|   +-- ChildrenLibrary
|   +-- ChildrenExterior
|   +-- ReadingPavilion
|   +-- LibraryRoof
|   +-- BuildingParts
|
+-- objects/
|   +-- Furniture
|   +-- Bookshelf
|   +-- CustomShapes
|   +-- Landmark
|   +-- HingedParts
|   +-- BonusGeometry
|
+-- MyZone.cpp
```

The main responsibilities are separated as follows:

- Common types and drawing utilities.
- Plot layout and placement.
- Building geometry.
- Interior furniture and decorations.
- Custom geometric shapes.
- Collider registration.
- Static scene rendering.

Object dimensions, positions, rotations and colors are stored
using structures and named constants.

Scene data is initialized in `init()`.

The draw function is const and only renders the existing
static scene.

## 13. Refinement and Optimization

During development, the initial buildings were refined to create
a more complete and realistic environment.

The main improvements included:

- More realistic furniture and book dimensions.
- Improved children's library interior and exterior.
- Redesigned reading pavilion.
- Improved main library facade and interior.
- Wooden flooring and decorative wall elements.
- Additional signage and reception equipment.
- Improved pedestrian paths and landscaping.
- Corrected furniture colliders.
- Clear staircase access.

The additional details initially caused the scene to exceed
the vertex budget.

To solve this problem, adjacent books were grouped together
while retaining their individual colored spines.

Instead of drawing every book as a complete independent box,
the optimized geometry shares several surfaces between books.

The bottom and rear faces of decorative book groups were also
omitted because they are normally hidden by the shelves.

This optimization does not affect the closed custom shapes
used for the book sculpture or roof.

The following vertex counts were recorded during development.

| Development stage | Vertex count |
|---|---:|
| Before visual refinement | 68,682 |
| After reading pavilion refinement | 119,436 |
| First bookshelf optimization and main facade refinement | 96,642 |
| Main library interior refinement | 101,082 |
| Second bookshelf optimization | 96,762 |
| Final landscaping refinement | 99,441 |

The second bookshelf optimization alone removed 4,320 vertices.

The final scene remains within the required limit of 100,000
vertices without removing the main buildings or their interiors.

## 14. Final Validation

The project was tested using the official CityLab tools.

```powershell
py tools\citylab.py lint team03

py tools\citylab.py check team03
```

### Final Check Results

| Test | Result |
|---|---|
| Folder size | PASS |
| Starts and runs | PASS |
| Rendering performance | PASS |
| Vertex budget | PASS |
| Plot boundaries | PASS |
| Lights | PASS |
| Textures | PASS |
| Gate accessibility | PASS |
| OpenGL usage | PASS |

### Recorded Metrics

| Metric | Value |
|---|---:|
| Vertex count | 99,441 |
| Vertex limit | 100,000 |
| Remaining vertex capacity | 559 |
| Colliders | 376 |
| Source files | 42 |
| Tested frames | 90 |
| Average draw time (reported) | 0.00 ms |
| Maximum draw time (reported) | 0.00 ms |
| Custom lights | 0 |
| Custom textures | 0 |
| Failed checks | 0 |
| Warnings | 0 |
| Lint violations | 0 |

The final numerical measurements above were recorded after
the landscaping refinement and before adding the report images.

The original scene was restored after the report experiments,
and the check was successfully repeated.

**Overall result: PASS**

The scene is static as required by Phase 1.

## 15. Screenshots

### Entrance View

![Entrance](report/entrance.png)

### Aerial View

![Aerial View](report/aerial.png)

### Landmark View

![Landmark](report/landmark.png)

### Landscaping

![Landscaping](report/landscaping.png)

## 16. Keys

Phase 1 does not introduce custom keyboard controls.

The project uses the standard CityLab navigation and
inspection controls.

| Key | Action |
|---|---|
| F1 | Display help |
| F3 | Display performance information |
| F9 | Switch between walk, fly and orbit modes |
| F12 | Capture a screenshot |
| Shift | Run in walk mode |
| Esc | Release the mouse |
| Tab | Navigate to the next place |

## 17. Sources and Licences

- CityLab course repository:
  https://github.com/MajidNami/Computer-Graphics-Fall-2026

- Computer Graphics course materials, Amirkabir University
  of Technology.

- CityLab SDK and its provided geometric primitives.

No external 3D models, textures or font assets were imported
into the project.

The signs were created using geometric character patterns
drawn directly with OpenGL.

The screenshots were captured from the running CityLab
application.

The CityLab framework remains subject to its own licensing
and course distribution terms.

## 18. AI Tools

ChatGPT was used as an AI-assisted development tool during
the project.

Its use included:

- Planning the scene architecture.
- Suggesting geometry implementations.
- Generating and refining code.
- Explaining geometric transformations.
- Assisting with debugging and optimization.
- Reviewing project requirements.
- Preparing mathematical calculations and documentation.

The project was built and tested locally using the CityLab
tools. Visual issues were identified during manual inspection
and addressed through further refinement.

## 19. Conclusion

In this phase, a complete public library complex was developed
using classic OpenGL and geometric transformations.

The project demonstrates reusable geometry, custom shapes,
pivot-based rotations, hierarchical coordinate systems,
recursive geometry and matrix-based transformations.

The final scene combines three functional buildings,
a central landmark and landscaped pedestrian areas.

Special attention was given to visual consistency, realistic
object proportions, collision handling and performance.

The static scene satisfies the official CityLab check
and remains within the specified vertex budget.

## Phase 2 — Animate the Plot

The Public Library adds book returns, a delivery route, and exhibits to the existing `CU-3` plot. The main library, children's library, reading pavilion, open-book landmark, paths, and Phase 1 interiors remain in service. Five of the 26 planted beds were repositioned to make room for the west delivery court and east fountain. The existing information stands, recursive trees, and vases retain their original placements.

### Requirements and evidence

| Phase 2 requirement | Implementation and evidence | Source files and functions |
|---|---|---|
| Six distinct moving elements in at least three areas, one visible from the gate | Seven types across the plaza, children's library and garden, west service court, reading pavilion, main foyer, and east garden. The eye-level entrance view shows the kiosk and pavilion shades. | [MyZone.cpp](src/MyZone.cpp) `MyZone::update()`, `MyZone::drawDynamicScene()`. The moving-elements table identifies each animation's functions. |
| At least three nested frames and two simultaneous joints | The Sun axle carries the Earth frame, whose axle carries the Moon frame. Both joints rotate through 360°. | [Orrery.cpp](src/animation/Orrery.cpp) `Orrery::update()`, `Orrery::drawDynamic()` |
| Key-triggered and time-triggered easing, at least one second each, with an offset rotation of at least 45° | The `h` hatch swings 65° in 1.4 seconds after any braking. The vent eases between 8° and 38° in 2.2-second legs. Both use upper-edge pivots. | [MyZone.cpp](src/MyZone.cpp) `MyZone::onKey()`. [LibraryMechanisms.cpp](src/animation/LibraryMechanisms.cpp) `ReturnHatchMotion::toggle()`, `ReturnHatchMotion::advance()`, `LibraryMechanisms::update()`, `smoothstep()`, `rotatePullUpPanel()` |
| At least three cubic Bézier pieces, 30 m of path, C1 joins, derivative heading, and key-controlled display | Six pieces over 38.149 m. The cart points along the derivative and `b` shows the curve, control polygons, control points, and midpoint marker. | [BookRoute.cpp](src/animation/BookRoute.cpp) `BookRoute::init()`, `BookRouteSegment::point()`, `BookRouteSegment::derivative()`, `BookRoute::sampleAtDistance()`. [BookDelivery.cpp](src/animation/BookDelivery.cpp) `BookDelivery::update()`, `BookDelivery::drawOverlay()`. [MyZone.cpp](src/MyZone.cpp) `MyZone::onKey()` |
| At least 100 simultaneous particles with Euler integration, gravity, a second acceleration, randomized emission, and aging | The fountain renders 128 continuously recycled droplets. Gravity and horizontal wind affect velocity. Direction, speed, lifetime, and radius vary by particle. Size and color change with age. | [Fountain.cpp](src/animation/Fountain.cpp) `FountainParticles::emit()`, `FountainParticles::update()`, `advanceDropletEuler()`, `Fountain::drawDynamic()` |
| Phase 1 integration, reset, and performance | Initialization registers static colliders and compiles the scene once. Updates advance state and consume queued controls. Const drawing replays the static list and submits live geometry. F8 resets all motion and hides the overlay. See the validation results below. | [MyZone.cpp](src/MyZone.cpp) `MyZone::init()`, `MyZone::compileStaticScene()`, `MyZone::drawStaticScene()`, `MyZone::update()`, `MyZone::draw()`, `MyZone::reset()` |

| Phase 1 feature | Regression evidence |
|---|---|
| Buildings, major paths, gate, and stairs | A manual walkthrough of the optimized static scene verified all three entrances and both directions on the stairs. The integrated scene's collision test reached all three buildings from the gate, climbed to the 4.70 m landing, and descended to the 0.20 m floor. [Layout](src/scene/Layout.cpp) · [Main library](src/buildings/MainLibrary.cpp) |
| Landmark, custom shapes, and both Phase 1 pivots | The open book, curved page, roof prism, entrance door, and children's window still render at their accepted placements. [Landmark](src/objects/Landmark.cpp) · [Custom shapes](src/objects/CustomShapes.cpp) · [Hinges](src/objects/HingedParts.cpp) |
| Reuse and hierarchy | The 10 study tables, 56 chairs, and 20 tall bookshelves keep their instances. The building → floor → shelf → book row chain stays in place. [Furniture](src/objects/Furniture.cpp) · [Bookshelves](src/objects/Bookshelf.cpp) |
| Phase 1 bonuses and report | Static display list, sheared stands, recursive trees, and revolved vases all remain. The original 14 report PNGs and their links are preserved. [Bonus geometry](src/objects/BonusGeometry.cpp) |

### Moving elements

| Element and region | Parameters and behavior | Animation principle or dependency | Source files and functions |
|---|---|---|---|
| Book-return hatch and tray, entrance plaza | `h` toggles a 0°–65° swing around the upper hinge. The tray extends 0.43 m once the flap clears 42°. | Slow-in and slow-out at the endpoints. The tray follows the flap and retracts as it approaches the slot. | [LibraryMechanisms.cpp](src/animation/LibraryMechanisms.cpp) `ReturnHatchMotion::advance()`, `LibraryMechanisms::update()`, `LibraryMechanisms::drawDynamic()` |
| Vent, children's library | Five timed keyframes over a 6.10 s cycle. Opens and closes over 2.20 s per leg with 0.85 s dwells. | Easing and an arc about the upper edge. | [LibraryMechanisms.cpp](src/animation/LibraryMechanisms.cpp) `LibraryMechanisms::loadVentKeyframes()`, `LibraryMechanisms::update()`, `LibraryMechanisms::drawDynamic()` |
| Orrery, children's garden | Runs continuously with Earth and Moon joint periods of 16 s and 5 s. | Orbital arcs and parent-child motion. | [Orrery.cpp](src/animation/Orrery.cpp) `Orrery::update()`, `Orrery::drawDynamic()` |
| Book-delivery cart, west service court | Travels continuously at 1.4 m/s along the closed route. The wheels roll with distance and the front tracks the tangent. | The wheels follow the cart's travel and the path determines its orientation. | [BookDelivery.cpp](src/animation/BookDelivery.cpp) `BookDelivery::update()`, `BookDelivery::drawDynamic()` |
| Four shade panels, reading pavilion | One continuously running motion type with a 9 s period, 12° center, 12° amplitude, and four quarter-cycle offsets. | Staggered pendular arcs above the pedestrian approach. | [LibraryDisplays.cpp](src/animation/LibraryDisplays.cpp) `LibraryDisplays::update()`, `LibraryDisplays::drawDynamic()` |
| Book carousel, main-library foyer | The display rotates around its post once every 30 s. | Continuous 12°/s rotation for browsing covers from the aisle. | [LibraryDisplays.cpp](src/animation/LibraryDisplays.cpp) `LibraryDisplays::update()`, `LibraryDisplays::drawDynamic()` |
| Fountain, east garden | The nozzle continuously emits new droplets as the 128 live droplets rise and descend into the basin. | Ballistic arcs and tapering droplet size and color as the spray disperses. | [Fountain.cpp](src/animation/Fountain.cpp) `FountainParticles::emit()`, `FountainParticles::update()`, `Fountain::drawDynamic()` |

### Bézier path and constant travel speed

The stops in court-local XZ metres are `(-6,0)`, `(-3,-5)`, `(4,-5)`, `(7,0)`, `(3,5)`, and `(-3,5)`. The cart uses the uniform Catmull–Rom curve through those stops. With wraparound indices, the derivative at stop `Sᵢ` is `(Sᵢ₊₁ − Sᵢ₋₁)/2`. Converting each Hermite interval to Bézier divides the derivative by three to obtain the displacement from an endpoint to its adjacent control point.

| Segment | P₀ | P₁ | P₂ | P₃ |
|---|---|---|---|---|
| 0 | `(-6,0)` | `(-6,-5/3)` | `(-14/3,-25/6)` | `(-3,-5)` |
| 1 | `(-3,-5)` | `(-4/3,-35/6)` | `(7/3,-35/6)` | `(4,-5)` |
| 2 | `(4,-5)` | `(17/3,-25/6)` | `(43/6,-5/3)` | `(7,0)` |
| 3 | `(7,0)` | `(41/6,5/3)` | `(14/3,25/6)` | `(3,5)` |
| 4 | `(3,5)` | `(4/3,35/6)` | `(-3/2,35/6)` | `(-3,5)` |
| 5 | `(-3,5)` | `(-9/2,25/6)` | `(-6,5/3)` | `(-6,0)` |

`B(u) = (1−u)³P₀ + 3(1−u)²uP₁ + 3(1−u)u²P₂ + u³P₃`. Adjacent endpoint positions agree in both components, including the final join. The derivative endpoints `3(P₃−P₂)` and `3(Q₁−Q₀)` also agree in both components.

| Join | Shared position (m) | Incoming derivative | Outgoing derivative |
|---|---|---|---|
| 0 → 1 | `(-3,-5)` | `(5,-2.5)` | `(5,-2.5)` |
| 1 → 2 | `(4,-5)` | `(5,2.5)` | `(5,2.5)` |
| 2 → 3 | `(7,0)` | `(-0.5,5)` | `(-0.5,5)` |
| 3 → 4 | `(3,5)` | `(-5,2.5)` | `(-5,2.5)` |
| 4 → 5 | `(-3,5)` | `(-4.5,-2.5)` | `(-4.5,-2.5)` |
| 5 → 0 | `(-6,0)` | `(0,-5)` | `(0,-5)` |

For segment 0 at `u = 1/2`, de Casteljau interpolation gives the following successive midpoint levels.

```text
First    (-6,-5/6), (-16/3,-35/12), (-23/6,-55/12)
Second   (-17/3,-15/8), (-55/12,-15/4)
Final    (-41/8,-45/16) = (-5.125,-2.8125)
```

The marker is drawn at `(-35.125, 0.19, -25.8125)` in plot coordinates, in the raised debug plane. The route table sums 96 chord intervals per piece for a length of **38.14888 m**. The denser cross-check measured **38.14931 m**, with a largest measured join discrepancy below `5 × 10⁻⁷` in the float implementation. The cart samples the table by binary search at `s = (1.4 t) mod L`. Equal parameter travel has a speed range of **1.1009–1.7615 m/s** for the same lap duration. At 0.1-second intervals, the arc-length implementation measured **1.3986–1.4006 m/s**. Tangent heading is `atan2(B′ₓ, B′𝓏)` because the model faces +Z. The wheels have a radius of 0.19 m and roll through `1.4t / 0.19` radians before angle wrapping.

The control hull, expanded by 0.84 m for the cart, clears the inside faces of the fence colliders by at least 0.122 m. Four visually marked fence sides define the service court. The fence sits west of the main library and away from the visitor approaches.

### Easing, pivots, and keyframes

The ease function is `E(u) = 3u² − 2u³` for `u` clamped to `[0,1]`. The derivative is `E′(u) = 6u − 6u²`, so `E′(0) = E′(1) = 0`. A complete hatch leg is 1.4 s. A mid-motion retrigger keeps the current angle and velocity, then decelerates for up to 0.18 s before starting the return ease. The deceleration travel is limited to 90% of the remaining angular distance to the old stop. An implementation test measured 32.5° at 0.7 s, 37.2009° after an additional 0.09 s in the braking phase, and 0° once the reversal finished. At 1.2 s, updates of 0.1 s and 0.008 s differed by 0.000027°.

The panel chain is `T(kiosk) · T(p) · Rₓ(−θ) · T(−p)`. For the kiosk's upper edge, `p = (0, 1.16, 0.50)` m. Applying the chain to `p` gives the same plot-local hinge at every angle because `T(−p)` first sends it to the origin. The tray's conservative clearance when it starts moving is 0.0296 m. The separate vent uses the same hinge operation above the children's library mural.

The vent reads [five seconds/degrees pairs](assets/vent-cycle.txt) during `init` using `Context::assetPath`. Times are `0, 2.20, 3.05, 5.25, 6.10` with angles `8, 38, 38, 8, 8`. At the loop boundary the angle and slope match. Using the same executable and camera, an external copy of the data file with a 22° open stop changed the vent's silhouette. An 89° value triggered fallback to the default cycle and reproduced the original image exactly.

### Orrery hierarchy

```text
Plot
└─ Orrery root at (7, 0.01, 12) m
   ├─ Static plinth and Sun
   └─ Sun axle at root + (0, 1.56, 0)
      └─ Earth carrier, Rᵧ(360°t / 16 s)
         └─ Earth axle translated 0.88 m along local +X
            ├─ Earth sphere centered 0.26 m above the carrier
            └─ Moon carrier, Rᵧ(360°t / 5 s)
               └─ Moon sphere at local (0.41, 0.16, 0) m
```

At two seconds the relative joint angles are 45° and 144°. The Moon’s outward direction therefore uses 189° in the plot frame. Each sphere is scaled in its own leaf draw. An OpenGL feedback probe matched all 192 vertices on each animated sphere to the predicted location, shifted every animated vertex by 2 m when the root moved by 2 m, and restored the starting geometry at time zero. Maximum root-translation measurement error was 0.000004 m.

### Fountain integration

The reusable pool contains 128 droplets. New particles start at local `(0,0.86,0)` and use speed 3.5–4.5 m/s, azimuth 0–2π, cone tilt 0–14°, lifetime 0.85–1.14 s, and radius 0.028–0.052 m. Wind acceleration is `(0.38,0,0.10) m/s²` and gravity contributes `(0,−9.81,0) m/s²`. The CPU applies explicit Euler in this order.

```text
pₙ₊₁ = pₙ + vₙ h
vₙ₊₁ = vₙ + a h
ageₙ₊₁ = ageₙ + h
```

The following checks use the same Euler function with `h = 0.1 s` and start at `p₀ = (0,0.86,0) m`, `v₀ = (0.5,4,0.2) m/s`.

| Step | Position (m) | Velocity (m/s) |
|---|---|---|
| 1 | `(0.0500,1.2600,0.0200)` | `(0.5380,3.0190,0.2100)` |
| 2 | `(0.1038,1.5619,0.0410)` | `(0.5760,2.0380,0.2200)` |

The runtime accumulates `frame.dt` and integrates at 120 Hz. A particle that reaches its lifetime or the water plane recycles immediately. Radius is multiplied by `1 − 0.55(age/lifetime)` and the color fades toward pale blue. A 300-s simulation measured a maximum radial extent of 1.2052 m including particle radius, inside the 1.63 m basin. It kept the count at 128 and produced zero position difference after equal elapsed time at frame steps of 0.1 s and 0.008 s. F8 resets the fixed generator seed and staggered starting ages.

### Optional extensions implemented

| Extension | Implementation and verification |
|---|---|
| Four periodic phases | `θᵢ(t) = 12° + 12° sin(2πt/9 + iπ/2)`. The four panels use distinct phases in `LibraryDisplays::update()`. [LibraryDisplays.cpp](src/animation/LibraryDisplays.cpp) |
| Constant world speed | The arc-length lookup table in `BookRoute::sampleAtDistance()` produces the measured 1.3986–1.4006 m/s travel documented above. [BookRoute.cpp](src/animation/BookRoute.cpp) |
| Catmull–Rom conversion | `BookRoute::init()` converts the six specified stops to the cubic Bézier control polygons listed above. [BookRoute.cpp](src/animation/BookRoute.cpp) |
| File-driven keyframes | `LibraryMechanisms::loadVentKeyframes()` reads the supplied asset at startup. The runtime override and fallback results are documented above. [LibraryMechanisms.cpp](src/animation/LibraryMechanisms.cpp) · [vent-cycle.txt](assets/vent-cycle.txt) |

### F12 evidence

| View | Capture |
|---|---|
| Visitor approach at 1.70 m with the kiosk at the left of the landmark | [Entrance](report/phase2-entrance.jpg) |
| Orrery at two times from the same view at the children's garden | [First pose](report/phase2-orrery-t1.jpg) · [Second pose](report/phase2-orrery-t2.jpg) |
| Delivery court with the curve, control polygons, and amber control points | [Route overview](report/phase2-bezier-controls.jpg) |
| Segment 0's red midpoint marker | [Midpoint close-up](report/phase2-bezier-midpoint.jpg) |
| Particles and the east basin | [Fountain](report/phase2-fountain.jpg) |
| Hatch and tray, timed shades, and carousel | [Book return](report/phase2-book-return.jpg) · [Pavilion shades](report/phase2-shades.jpg) · [Book carousel](report/phase2-carousel.jpg) |

All views use the noon city lighting. Camera positions use city-world metres, with angles given as yaw and pitch in degrees. The entrance camera is at `(-190,1.70,-372)` looking at `180°,−2°`. The orrery pair uses `(-194.2,3.55,-335)` at `223°,−24°`, sampled at two distinct positions in the orbit. The route overview uses `(-160,16.5,-310)` at `180°,−52°`, and the midpoint detail uses `(-156,5,-298.5)` at `165°,−48°`. The fountain uses `(-211.8,2.1,-360)` at `216°,−9°`. The book-return view uses `(-176.5,1.63,-358)` at `202°,−8°` with the hatch open and tray extended.

### Validation and budget

| Measurement | Accepted Phase 1 | Optimized static scene | Phase 2 with overlay off | Phase 2 with overlay on |
|---|---:|---:|---:|---:|
| Expanded vertices | 99,441 | 87,465 | 94,227 | 94,623 |
| Static colliders | 376 | 376 | 385 | 385 |
| Remaining vertices under the hard limit | 559 | 12,535 | 5,773 | 5,377 |

The [Phase 1 review](https://github.com/MajidNami/Computer-Graphics-Fall-2026/pull/11#issuecomment-7440167997) identified the 559-vertex margin and the space used by PNG screenshots. Removing degenerate polar quads and covered interior faces saved 11,976 vertices from the static scene. Batching book faces saved draw calls while keeping their vertex count. All nine new report views use JPG encoding. The 94,623-vertex maximum includes the 396-vertex debug overlay and is 377 vertices below the 95,000 project target.

Using the same city data and alternating the two builds, the official checker averaged 5.80 ms for the accepted Phase 1 scene and 5.53 ms for the optimized static scene. The 120-frame fixed-camera benchmark measured 5.74 ms and 5.42 ms, respectively. A separately timed Phase 1 run measured 3.15 ms under different conditions. At the delivery-court camera, the Phase 2 scene averaged 3.09 ms with the overlay hidden and 3.16 ms with it enabled across two 120-frame runs per setting. These are zone draw times. The F3 entrance capture showed 2.86 ms.

The Release build, official lint, and checker passed. Two isolated Phase 2 checker runs on AC power each averaged 3.19 ms, with maxima of 4.64 ms and 5.47 ms. A subsequent run averaged 3.41 ms with a 5.66 ms maximum. These runs reported motion, an open gate, balanced OpenGL state, zero failures, and zero warnings. The checker measured 94,227 vertices, 385 colliders, and 9.8 MiB in 81 team files.

A separate integration test measured 94,623 vertices with the overlay, found zero out-of-bounds vertices across poses sampled over 300 simulated seconds, and verified the walking routes and stairs through the CityLab collision solver. After eight resets, the collider count remained at 385 and the overlay was hidden. A CityLab soak test rendered 3,000 frames at a fixed 0.1 s step, completing 300 simulated seconds in 66.2 wall seconds. The rendered fountain view at 2.0 simulated seconds was pixel-identical at frame steps of 0.1 s and 0.008 s.

A team member completed and approved the final hands-on Phase 2 walkthrough. They confirmed all seven animation types, `h` and `b`, the F8 reset, preservation of the accepted Phase 1 appearance, building entrances, stairs, pedestrian access, and collision behavior.

### Controls and reproduction

| Control | Action |
|---|---|
| `h` | Toggle the book-return hatch while the library plot is focused. |
| `b` | Toggle the Bézier curve, control polygons and points, and midpoint marker. |
| F8 | Restore the starting poses, close the hatch, reset the fountain, and hide the debug overlay. |
| F3 | Show timing and other statistics. |
| F9 | Cycle through walk, fly, and orbit cameras. |
| F12 | Save a screenshot. |

Run the following commands at the repository root in PowerShell. Use `--fixed-dt 0.1` and `--fixed-dt 0.008` on separate run commands to compare motion at equal elapsed time.

```powershell
py tools/citylab.py lint team03
py tools/citylab.py check team03
py tools/citylab.py run team03
```

### Team Contributions

The team agreed on the following Phase 2 responsibilities.

**Mohammadhosein Hasanpour — 50%**

- Book-return and ventilation mechanisms.
- Bézier path and book-delivery cart.
- Animated pavilion shades.
- Rendering architecture and geometry optimization review.
- Animation mathematics and technical documentation review.

**Amirhasan Rezaei — 50%**

- Hierarchical solar system model.
- Fountain and particle system.
- Rotating book display.
- Phase 1 preservation and collision validation.
- Performance testing and technical documentation review.

Both members share responsibility for reviewing the implementation, meeting the project requirements, understanding the technical details, and preparing the final submission.

### AI use and assets

OpenAI Codex assisted with Phase 2 implementation, mathematical derivations, rendering and collision tests, benchmarking, and report preparation. Both team members share responsibility for reviewing the AI-assisted work. The project follows the [CityLab rules](../../docs/rules.md) and uses the course-provided C++ SDK alongside the original team03 model.

The Phase 2 JPEGs are F12 captures from the running CityLab application. The ventilation keyframe file was authored for this project. The Phase 1 sources and licences remain documented above.
