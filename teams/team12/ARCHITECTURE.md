# team12 stadium architecture and checklist

The updated Allianz Arena plan governs team12. The official Phase 1 PDF and original CityLab SDK take precedence. Only the team directory is editable. CMake discovers sources under `src/`. `MyZone.cpp` registers one zone. Its `init(Context&)` reads plot dimensions, builds the shared layout and precomputes meshes and placement data. The const draw callback renders grounds and auxiliary buildings in plot coordinates, then applies the stadium transform once for the bowl, roof, shell, and pitch.

## Shared geometry contract

Plot origin is at ground center. +Y is up, +Z faces the street. The SDK reports 160 × 100 m for SP-1 + SP-2, with a 10 m gate. The first 6 m inside the gate remain clear. Dimensions below describe the confirmed plot in metres.

| Element | Center or reference | Dimensions |
| --- | --- | --- |
| Stadium | Plot (-18, -5), yaw 0° | 112 × 76 outer ellipse, 96 × 60 inner ellipse. Axes along X and Z |
| Shell and roof | Stadium origin | Plinth band to y = 4.4. Shell spring y = 20. Roof ridge y = 24, with an 82 × 51 rounded-rectangle opening |
| Pitch | Stadium (0, 0), yaw 0° | 70 × 36. Goal lines at x = ±35 and sidelines at z = ±18 |
| Goal and sideline reservations | Stadium-local | 3 m behind each goal line and 10 m wide around z = 0. 2 m runoff beside both sidelines within the ends of the pitch |
| Lower deck | Inner ellipse plus 0.16–6.30 m | Seat strips rise from 0.58 to 4.52 m. Four aisle cuts and the tunnel split the visible strips. |
| Middle deck | Inner ellipse plus 1.50–6.30 m | Seat strips rise from 6.50 to 11.40 m. Blue fascia and a soffit cover the cantilever. |
| Upper deck | Inner ellipse plus 1.83–6.30 m | Seat strips rise from 12.70 to 18.05 m. Blue fascia sits below the front edge. |
| Spectator portals | Four cardinal points of the outer ellipse | 4.8 m nominal opening width. Main +Z portal 4 m high, others 3.5 m. Interior aisles 4 m wide. Paired half-width flights flank the central passage |
| Player tunnel | Stadium z = -18, plot z = -23 | 3 m wide, 3.2 m high shell opening. Reserved stadium x = 36 to about 49.32. Exterior route continues to plot x = 47 |
| Parking lot | Plot (57, -23) | 20 × 18. Two rows of six 3 × 5 m spaces with a central aisle and a west-side connection |
| Ticket office | Plot (−14, 45.5), beside the gate | 5.2 × 3.4 in local coordinates. Windows face +X after the building rotates. |
| شهر فرش billboard | Plot (−24, 46.5), beside the gate | 5.6 m wide frame. The supplied 893 × 531 artwork faces the street along +Z. Two steel posts carry the panel above eye level. |
| Fan shop | Plot (59, 28) | 16 × 10. The +Z storefront has two merchandise displays and a 2.6 m entry between them |
| Football monument | Plot (24.5, 29) | 5 × 5 reservation beside the gate approach |

The 76 × 44 m pitch proposed in the plan crosses the chosen inner ellipse at its corners. The 70 × 36 m pitch fits the goal and sideline reservations above. The route regression checks the tunnel, the four portals, and the paths around the pitch reservations. The eastern 4 m spine joins the entrance plaza and all public approaches. The shell portal and clear bowl opening are available for the player route.

## Grandstand hierarchy and walking floor

The stadium frame parents three vertically translated deck frames. Each deck parents four sector frames, giving 12 sectors with eight strips each. A flat pan and slanted backrest form each row, and the atlas stays continuous across their seam. The raised sectors also own their blue fascia, fascia lettering, and underside mesh. The 1,024 × 512 seat atlas replaces the old mask and contains three padded strips for the seats, aisle steps, vomitory doors and deck lettering. **O** switches between fine and coarse angular tessellation and selects matching crowd positions. **F8** selects fine.

The lower walking floor retains the two original tread groups and the independent stepped collision boxes. The street-facing stair reaches the 4.46 m landing. A clear center lane remains at all four portals. At the north portal, paired pitch-facing stairs and level guarded floors serve the 6.50 m middle deck and 12.70 m upper deck. Concrete walls screen the exposed seating structure at the stair opening. The lower tunnel retains its cut. The goal and runoff reservations still clip the stair and tread colliders.

Two cables suspend the curved scoreboard below the east edge of the roof opening. The screen is about 9.6 m wide and 3.1 m high, with its bottom at 19 m in stadium coordinates, above the upper deck. Its geometry and club names are static, with the match score, timer and goal text drawn per frame. The red radial ribs and inner rim replace the old roof truss set. Six hanging fixture bars share the existing floodlight placement and warm up with the night strength. The blue fascia reuses the pitch advertisement atlas. The six-sided tree crowns, parking bend receivers and triangular spray keep their existing placements and animations.

## Historical implementation checkpoints

| Owner | Module | Working cap | Stage vertices |
| --- | --- | ---: | ---: |
| Amirabbas | Shell and façade | 14,000 | 13,752 |
| Amirabbas | Roof, supports, interior banners and their lights | 7,000 | 6,690 |
| Amirabbas | Seating, stairs and railings | 50,960 | 50,374 |
| Amirabbas | Grounds and monument | 8,000 | 7,836 |
| Mahan | Pitch, goals and equipment, including scoreboard | 6,000 | 3,796 |
| Mahan | Spectators and flags | 10,000 | Pending |
| Mahan | Parking lot and tunnel | — | Parking striped, tunnel finishing pending |
| Mahan | Ticket office and fan shop | 7,000 | Both modeled |

The seating revision baseline was **89,414** checker-counted vertices and 379 of 400 colliders. The compact seat submits eight vertices per instance, which CityLab counts as 14 after triangulating the strip. The optional beveled mesh and white-band color pattern are configured in Seating.h. Detailed seats are capped by the remaining bowl budget.

The interior decor revision brings the scene to **97,676** checker-counted vertices with the compact seats. It adds 1,500 for pitchside LEDs, 1,296 for wall ribbons, 1,866 for banners, 1,020 for flags, 960 for roof-mounted lamp assemblies, and 1,728 for steel trusses and the connecting ring. The original 108-vertex visible lamp was replaced by the roof assemblies. CityLab reported the same day and night light counts. The 2,324-vertex margin is shared by future crowd and facility work.

### Phase 1 implementation checklist

- [x] Bootstrap. Official template 180 vertices, revised preview 468. SDK lifecycle, double plot, and baseline setup verified.
- [x] A1. Closed oval shell segments, 192 staggered cushions, structural portal jambs, and five ground-level openings. Shell checkpoint 13,284 vertices in the scene. Street view inspected. Final cushions use 12 noncoplanar polygon faces, represented by 16 triangles per cushion. CPU edge-pair checks passed for the cushions.
- [x] A2. Closed annular roof, columns, inclined nonuniformly scaled rafters, open pitch view, and entrance canopy hinge. Roof checkpoint 17,424 vertices. Aerial and interior views inspected. The canopy uses explicit T(p) Rₓ(12°) T(-p), with p = (0, 4.8, 37.6) in stadium coordinates.
- [x] A3. Two distinct tiers using closed handmade tread wedges, 520 composite seats, aisles with stairs and handrails, and section/row/seat transforms. Seating checkpoint 36,516 vertices. Interior capture inspected. CPU checks verified matched directed edges on the tread wedges and reconstructed all seat positions.
- [x] A4 stage. Full plot ground, plaza and path reservations, planting beds, trees, lamps, benches, bollards, and the street-visible football monument. Landscaping checkpoint 44,460 vertices. Aerial, street and monument views inspected. The monument has five separately drawn pedestal/trim pieces plus a black-pentagon and white-hexagon ball, and exceeds 4 m. Lamps, benches, trees, and bollards each have at least five placed instances.
- [x] Integrated Amirabbas stage. CityLab build, lint, and check passed in the isolated build directory. Final check 44,652 scene vertices, zero checker failures or warnings. The CPU walk used CityLab collision against the current zone and reached the stadium interior, player tunnel, and all three auxiliary sites. It also traversed both reserved sideline and goal boundaries and reached the upper stair landing at y = 4.50 m. The facilities are currently pads.
- [x] Interior revision. Red molded seats with grouped white accents, increased roof coverage, and curved FC BAYERN and MIA SAN MIA wall banners. The 64-segment opening leaves about 2.31 m at the pitch corner and 0.77 m at the sideline runoff corner in plan view. CityLab check and lint passed at 46,734 scene vertices. Visual reference is the [official Allianz Arena interior gallery](https://allianz-arena.com/de/galleries/2018/bauarbeiten-sommer-2018_3).
- [x] M1 pitch. Striped grass, touchlines and goal lines, center line/circle/spot, penalty and goal areas, penalty spots and arcs, corner arcs, and two mirrored goals with fixed grid nets. The goal post center spacing is 5.8 m and rear depth is 2.4 m. Check and lint passed at 48,850 scene vertices. Inspected the close-up goal and overview.
- [x] Night lighting. Red and white facade cushions gain emission as CityLab daylight fades. One roof-mounted spotlight (GL_LIGHT1) illuminates the pitch and goals only. Day and night captures inspected. Official check and lint passed at 48,958 vertices, with zero extra lights by day and one at night.
- [x] Scoreboard and banner lighting. The static display reads BAYERN 8-2 BARCELONA with a full-time match clock at 90:00. Each banner has three wall-mounted fixtures. GL_LIGHT2 and GL_LIGHT3 are scoped to the banner draw, and GL_LIGHT1 still illuminates the pitch. Night captures inspected. Check and lint passed at 51,100 vertices.
- [x] Gate frontage. The ticket booth and street-facing شهر فرش billboard frame the 10 m entrance. The final frontage check passed at 88,742 vertices with 334 colliders, two textures, and zero warnings. The [street view](report/gate.jpg) and [billboard close-up](report/billboard.jpg) show the placement.
- [x] Fan shop and parking. The shop adds three jersey displays, a scarf, caps, a ball and a sales counter. The parking lot uses the former player facilities footprint. The updated check passed at 90,545 vertices with 340 colliders, three textures, and zero warnings. [Fan shop](report/fan-shop.jpg) · [Parking lot](report/parking.jpg)
- [ ] M1 equipment. Dugouts and flags.
- [x] M2. Static spectators on both tiers and stadium banners. The crowd is sampled within the same aisle and tunnel cuts as the seat strips.
- [x] M3 parking. Two rows of six marked stalls replace the player facilities site.
- [ ] M3 tunnel. Finish the stadium tunnel.
- [x] M4. Ticket office and fan shop with accessible frontages and eight or more components each.
- [ ] Verify complete plot coverage, all four structures, goal and tunnel geometry, final access and collider count, root-transform demonstration, and final visual/rubric evidence after integration.
- [ ] Complete the README report and images, including student IDs, matrix and vertex experiments, contributions and AI use. Pack and submit after final verification.

## Phase 2 architecture

The Phase 1 checklist above records the earlier implementation. Phase 2 added an Operations Center, a paved public route from the plaza spine and a cart lane behind the parking stalls. The current hatchback runs on the marked parking road, and the former cart lane is a concrete apron. The two fixed off-center pivots are the entrance canopy and Operations Center service door. The pitch's negative-X goal retains its static net, while the positive-X rear panel is drawn after the cached pitch so it can react to an impact.

| Frame | Phase 2 reservation on SP-1 + SP-2 | Source |
| --- | --- | --- |
| Plot | Operations Center centered at (59, −41.7), 12 × 8 m. Service apron at (59, −34), 19 × 3.2 m. | [Layout](src/StadiumLayout.cpp), [Facilities](src/Facilities.cpp) |
| Plot | Turnstile at (−7.7, 40.5), outside the main gate. Fountain at (27, 44), radius 2.45 m. | [Animated facilities](src/AnimatedFacilities.cpp), [Particles](src/Particles.cpp) |
| Plot | Four flag poles stand at x = −28, −21, 14 and 22 m and z = 48 m on the assigned plot. They alternate between Germany and Bayern and fly away from the gate. | [Animated flags](src/AnimatedFlags.cpp) |
| Stadium | Crane base at (10, 0.012, 24.75) inside the south pitch apron. Spidercam travels at y = 12. | [Crane](src/BroadcastCamera.cpp), [Spidercam](src/Spidercam.cpp) |
| Pitch | Ball moves along the center of the positive-X goal and excites its rear net. | [Match](src/MatchAnimation.cpp), [Pitch](src/Pitch.cpp) |

[`StadiumZone`](src/MyZone.cpp) owns all animation modules. The key handler queues requests and `update` consumes those requests along with `Frame::dt` and `Frame::time`. The match module emits an impact event for the fountain. `draw` reads the resulting poses in plot, stadium and pitch frames. `reset` clears the queue and restores every module's starting state, including the fountain's seed and staggered particle ages.

The scene retains its static lists. The crane, Spidercam, cart, fountain basin and match ball also compile geometry in their local frames. In Phase 2 the seating renderer batched the original compact meshes by row. Each seat's rigid transform is applied to its local vertices before submission while the section and row transforms stay on the matrix stack. This keeps all seat placements and checker-counted vertices. Flags, particles, live cables and the rear net submit small dynamic batches.

## Broadcast & VAR integration

The Operations Center reservation is now the Arena Broadcast & VAR Control Center. Its shell, desk, rack, van, and apron are compiled with the existing facilities and ground lists. The translucent van and room panes draw after opaque geometry. The parking row has six static cars plus the animated hatchback. The redesigned facility keeps the original office door hinge and service lane.

The dish hierarchy is `plot → building → mast → azimuth → local-X tilt → reflector/feed`. `BroadcastDish::init` builds and compiles the local reflector. `broadcastDishFrame` supplies the current pose to both the draw call and the projected rim in `drawStadiumShadows`. `StadiumZone::update` stores elapsed seconds, and reset returns that value to zero. The room screens read the same match, scoreboard and camera state as the stadium, with no new textures or light slots.

See the [current report](README.md#arena-broadcast--var-control-center) for the geometry math, screenshots, and validation metrics. The earlier checkpoints above describe their respective builds.
