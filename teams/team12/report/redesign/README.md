# Allianz Arena redesign

## Entrance and facilities

- The metallic, red and white portal is centred on the SDK gate. Its feet stand behind the checked six-metre clearance and outside the opening width. The paved entrance follows the westward offset of the stadium's spectator portal. An animated turnstile serves the side lane. A directory, pavement borders and the eastern pedestrian spine link the stadium, tickets, shop, parking, tunnel, Operations Center and monument.
- The two-window ticket office has service counters, price displays, a metal canopy, a working shutter and queue rails. The paved waiting area has benches, planters and a bin.
- The glazed fan shop has a central aisle, a jersey wall and rack, scarf displays, home and away kits, caps, footballs, flags, merchandise boxes and a miniature stadium. The cabinet, tables, checkout counter, register and bags give each side of the shop a separate use.
- Nine vehicles fill 12 marked stalls (75%). The sedan, hatchback, SUV and sports car reuse one procedural model with different proportions. The accessible stall stays free. Marked aisles, a crossing, eastern turnaround and entry/exit signage organise circulation within the plot.
- The promenade, stone-edged gardens, lighting, bicycle hoops and outdoor furniture share the same palette. All 3,116 spectator seats retain their surfaces and positions. The small per-seat mounting lines were removed, and trees and small merchandise use fewer faces to keep the busiest sampled frame within budget.

## Match event

The existing scripted shot emits one event at the instant the complete ball clears the painted line. The crossing test checks the trajectory through the post slab, including the sphere radius, inner post edges and crossbar underside. The scoring end drives the increment and the message. The rear net reacts at either end. The fountain listens to the same event.

The scoreboard updates immediately. Red and white facade, floodlight and interior accents rise over 0.45 seconds and pulse with the pitch and ribbon boards. TOR! and GOAL! take the place of ads for five seconds. During the next two seconds the ads return and the light response fades out. The updated score and 90:00 clock remain on screen. Facade panels, display chassis and exterior geometry use cached display lists. Normal LED content also has a cached list. Goal lettering is prepared up front, and the score mesh changes only on a score or reset.

The repository publishes the Phase 1 handout. This upgrade follows its modelling rules, the shared CityLab rules and the team's existing Phase 2 use of the SDK update callback. The celebration uses fixed-function material emission and scoped pitch illumination. The parking road is internal to the plot and ends in a turnaround behind the shop. The scripted shot variants use a prescribed arc and rebound.

## Before and after

Each pair uses the same fixed camera and time in CityLab. Match views were captured at night with approximately 0.90, 5.80 and 11.25 seconds of simulation elapsed from reset.

| View | Before | After |
| --- | --- | --- |
| Street-level gate | [Before](before-street.png) | [After](after-street.png) |
| Entrance plaza | [Before](before-plaza.png) | [After](after-plaza.png) |
| Ticket office and queues | [Before](before-tickets.png) | [After](after-tickets.png) |
| Ticket waiting court | [Before](before-waiting.png) | [After](after-waiting.png) |
| Fan shop interior | [Before](before-shop-interior.png) | [After](after-shop-interior.png) |
| Fan shop storefront | [Before](before-storefront.png) | [After](after-storefront.png) |
| Parking | [Before](before-parking.png) | [After](after-parking.png) |
| Exterior aerial | [Before](before-aerial.png) | [After](after-aerial.png) |
| Exterior during a goal | [Before](before-aerial-goal.png) | [After](after-aerial-goal.png) |
| Stadium before the goal | [Before](before-match-before.png) | [After](after-match-before.png) |
| Stadium during the goal | [Before](before-match-goal.png) | [After](after-match-goal.png) |
| Stadium after recovery | [Before](before-match-recovered.png) | [After](after-match-recovered.png) |

## Verification

Adjacent CityLab checker runs used Windows Release builds and the NVIDIA GeForce RTX 3060 Laptop GPU on the same machine. Times are the CPU draw callback measured by the checker.

| Measurement | Before | After |
| --- | ---: | ---: |
| Checker-counted vertices | 98,617 | 98,493 |
| Mean draw time | 0.085 ms | 0.210 ms |
| Maximum draw time in the official run | 0.128 ms | 0.818 ms |
| Colliders | 368 | 389 |
| Texture slots | 3 | 2 |

The separate draw sweep sampled 90 night frames over 18 seconds with the Spidercam curve overlay on, including an active celebration. Its maximum was **99,039 vertices**, below the **100,000** limit. The current build is below the **6 ms** draw-time warning threshold. The official check passed with zero warnings and failures.

The [regression check](../../extras/redesign-check.cpp) exercised Bayern, Barcelona and another Bayern goal in a single match, then a post hit, crossbar hit and wide shot. It asserted one event per valid attempt, zero for all invalid attempts, a final score of 10-3, recovery after every valid goal and consistent scoring time at 0.100 s and 0.008 s timesteps. The same test sent a walker through the registered SDK colliders on routes to the stadium, shop, parking, operations entrance, tunnel and ticket window.

- [x] Build the Release C++17 zone with MSVC and Ninja.
- [x] Pass the team lint and official CityLab check.
- [x] Check the working changes against the team-folder boundary. Hosted PR CI is pending a PR run.
- [x] Check CityLab gate clearance, representative continuous walking routes, render bounds and balanced OpenGL state.
- [x] Capture and inspect the paired entrance, facilities, aerial and match views.
- [x] Verify both scoring ends, rejected shots, consecutive scores, recovery and peak sampled geometry.

## Changed files

| Area | Files |
| --- | --- |
| Gate and grounds | [Plaza.cpp](../../src/Plaza.cpp), [Plaza.h](../../src/Plaza.h), [StadiumLayout.cpp](../../src/StadiumLayout.cpp), [StadiumLayout.h](../../src/StadiumLayout.h), [Landscape.cpp](../../src/Landscape.cpp), [Facilities.cpp](../../src/Facilities.cpp), [Facilities.h](../../src/Facilities.h) |
| Match and state | [MatchAnimation.cpp](../../src/MatchAnimation.cpp), [MatchAnimation.h](../../src/MatchAnimation.h), [Celebration.h](../../src/Celebration.h), [Pitch.cpp](../../src/Pitch.cpp), [Pitch.h](../../src/Pitch.h), [MyZone.cpp](../../src/MyZone.cpp) |
| Lighting, displays and vertex budget | [Architecture.cpp](../../src/Architecture.cpp), [Architecture.h](../../src/Architecture.h), [Interior.cpp](../../src/Interior.cpp), [Interior.h](../../src/Interior.h), [Roof.cpp](../../src/Roof.cpp), [Roof.h](../../src/Roof.h), [SeatingBowl.cpp](../../src/SeatingBowl.cpp) |
| Verification | [Team README](../../README.md), [regression check](../../extras/redesign-check.cpp), this report and its paired PNGs |
