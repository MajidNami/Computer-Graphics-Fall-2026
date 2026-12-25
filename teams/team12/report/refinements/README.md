# Targeted stadium refinements

- The directory faces visitors on the ticket-office side of the street entrance. Its arrows lead left to the stadium and right to tickets and the eastern promenade for the fan shop and parking.
- Two rotating validation pedestals stand across the approach to the stadium canopy. The centre remains open for accessible passage. The original **G** key and admission keyframes drive both arms.
- The fan shop adds a framed storefront and open glazed doors, a lit threshold, opening hours, a campaign poster, mannequins, folded and hanging kits, product tags, ball displays and a more detailed checkout.
- The parking lot keeps nine occupied stalls out of 12. Its additions include mirrors, rims, plates, grilles and trim, stall numbers, accessible paint, a crossing, wheel stops, a speed bump, a payment kiosk, bollards, lights and a raised entry barrier. The parking layout and clearance in the driving aisle stay intact.
- The scoreboard gives the team names and score separate top regions, keeps 90:00 centred below them, and shows the scoring team in a dedicated bottom strip during the celebration. The strip scales the existing procedural glyphs to fit and disappears after recovery. The score, lighting, LEDs, facade and goal timing use the existing match event.

## CityLab captures

| Feature | View |
| --- | --- |
| Directory | [Street approach](directions.png), [pedestrian close-up](directions-close.png) |
| Validation lanes | [At rest](turnstiles.png), [during admission](turnstiles-rotated.png) |
| Fan shop | [Interior](shop-interior.png), [storefront](shop-storefront.png) |
| Parking | [Layout](parking.png), [vehicle details](car-details.png) |
| Scoreboard | [Bayern goal](goal-bayern.png), [Barcelona goal](goal-barcelona.png), [after recovery](scoreboard-recovered.png) |

Screenshots use fixed camera poses and times. The Barcelona and rotated turnstile captures use a local replay that feeds the normal N and G commands into the zone at startup. The replay exists only in the build directory.

## Verification

Adjacent Windows Release runs of the CityLab checker measured the original redesign and this refinement.

| Measurement | Before | After |
| --- | ---: | ---: |
| Official vertex count | 98,493 | 98,983 |
| Mean CPU draw callback | 0.154 ms | 0.030 ms |
| Texture slots | 2 | 3 |
| Colliders | 389 | 391 |

The checker passed with zero warnings and failures. Callback timings vary across runs. The separate regression sweep sampled both scorers at night with the turnstiles moving and the Spidercam debug curve enabled. The highest sample was **99,529 vertices**, within the **100,000** limit. Collision tests reached the stadium through the central validation passage, the shop, the parking aisle, the Operations Center, the player tunnel and tickets. The scoreboard test checked disjoint timer and announcement regions for both teams. The match regression checked both scoring ends, rejected shots, consecutive goals and recovery across two timesteps.

The changes for this pass are in the team README and in [StadiumLayout](../../src/StadiumLayout.cpp), [Plaza](../../src/Plaza.cpp), [AnimatedFacilities](../../src/AnimatedFacilities.cpp), [Facilities](../../src/Facilities.cpp), [Roof](../../src/Roof.cpp), [MyZone](../../src/MyZone.cpp) and the [regression check](../../extras/redesign-check.cpp).
