# Landscaping and placement corrections

The 26 trees use tapered trunks and irregular, upright crowns. Decorative trees measure 3.8 to 4.6 m high, and perimeter trees measure 5.4 to 6.1 m high. Three sets of dimensions per group vary the height, crown width, crown base and trunk diameter. Their bases sit at the planting-bed height. The trees near the parking drive stand inside the verge and clear of the asphalt.

The parking stalls, approach lane and turnaround behind the shop share one asphalt elevation and meet at their edges. The flared approach and chamfered turnaround have bevelled curbs, with breaks for the pedestrian crossing and the payment apron. The marked vehicle stalls, accessible space, vehicles and parking equipment retain their layout.

The angled bench near the stadium entrance now faces the promenade from a small paved bay. Its legs meet the paving and the bay joins the path outside the turnstile approach. The other benches retain their placements.

| View | Before | After |
| --- | --- | --- |
| Decorative trees from the sidewalk | [Before](before-trees.png) | [After](after-trees.png) |
| Parking, connector and turnaround from above | [Before](before-parking-aerial.png) | [After](after-parking-aerial.png) |
| Parking boundary at ground level | [Before](before-parking-ground.png) | [After](after-parking-ground.png) |
| Bench and turnstile approach | [Before](before-entrance-bench.png) | [After](after-entrance-bench.png) |

Both versions used the same camera poses in CityLab. The Release build, team lint and official CityLab check passed. The checker recorded 98,983 vertices before and 99,409 after. The separate regression sweep recorded a peak of 99,955 with the Spidercam curve and goal celebration active, below the 100,000-vertex limit. The sweep also checked both teams' goal messages, invalid shots and recovery. Pedestrian access through the gate and turnstiles passed, along with two collision sweeps from the parking aisle to the turnaround.
