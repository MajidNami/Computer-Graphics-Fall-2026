# Rendered evidence

Images in this directory are produced by the actual CityLab executable, without editing pixels.

- `street.png`: automatic checker, street entrance at visitor eye height.
- `overview.png`: closer aerial view of all four attractions and circulation.
- `entrance.png`: visitor view immediately inside the main gate.
- `wheel.png`: Ferris wheel, supports, spokes and upright cabins.
- `math-before.png`: optional M demonstration, pivot before nonuniform scale.
- `math-after.png`: optional T demonstration, scale before pivot.
- `parent-before.png`, `parent-after.png`: H translates the entire wheel parent by three metres.

The gold sphere in the math images marks the independently calculated transformed vertex.
See the team README for the calculation, controls and academic requirement mapping.

The three demonstration captures used temporary initial values for the same
M/T/H state fields because Windows did not allow reliable key injection into
hidden capture windows. All three defaults were restored to false before
the final build and validation. These are real renders of the corresponding
states, without image compositing.
