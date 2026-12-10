# High-Fidelity Interactive Tree Physics

`AHKInteractiveTree` has two simulation paths. The static-mesh fallback is intentionally limited to a single rigid trunk. For a hero tree that bends, flexes, collides branch-by-branch and breaks at the root, assign a skeletal tree and build a dedicated Physics Asset.

## Articulated hero-tree asset requirements

Create/import a tree skeletal mesh with a meaningful hierarchy, for example:
- `root_stump`: root body located at the trunk base.
- `trunk_lower`, `trunk_mid`, `trunk_upper`: trunk sections.
- `branch_primary_L/R`: major structural limbs.
- `branch_secondary_*`: secondary limbs.
- Optional `branch_tip_*`: light tips, only if the extra simulation cost is justified.

Create a Physics Asset for that skeletal mesh. Add appropriately sized primitive/convex bodies to trunk and branch bones, then connect them with constraints. Do not use render triangles as the collision solution. Use a small number of stable, tapered capsules/convex bodies and avoid overlapping body pairs that self-collide. Give the trunk substantially more mass than the branches; reduce mass toward the tips. Tune angular limits, stiffness/damping, friction, restitution and solver stability in the Physics Asset. Test at the intended world scale.

The root body is constrained to the world by `RootBreakawayJoint`. It has locked translation, limited lean, and configurable linear/angular break thresholds. A sufficiently strong impact breaks that root joint and applies an impulse at the hit location. The Physics Asset's internal joints then determine how the crown and limbs react during the fall.

## Physical wind model

The actor estimates aerodynamic drag using:
`F = 0.5 * airDensity * dragCoefficient * projectedArea * windSpeed^2`
with air density in kg/m³, area in m² and wind speed in m/s. The result is converted to Unreal's centimetre-based force units before application. Slow gust and turbulence terms vary the wind over time. For skeletal trees, the main load and smaller distributed loads are applied to selected bone bodies in `WindAffectedBones`; their joint limits and mass distribution produce the actual branch motion.

This is a practical real-time approximation, not a full computational fluid-dynamics solver. Wind response depends heavily on the skeletal rig, Physics Asset, mass distribution and collision setup. For distant forest trees, use GPU/vertex wind animation rather than ticking thousands of rigid-body actors.

## Collision and felling

- Rigid-body hit notifications can trigger felling when the measured collision impulse exceeds `CollisionImpulseThresholdNs`.
- Gameplay impacts use N·s as the exposed input unit and convert to Unreal's cm-based impulse scale.
- Point-damage events use the impact point and shot direction; generic damage is mapped through `DamageToImpulseScale`.
- The root constraint breaks before the impulse is applied, allowing the tree to rotate around its base naturally during the fall.
- Configure bark Physical Material friction/restitution and per-body collision responses to suit the project.

## Runtime and performance tiers

1. **Distant forest:** static HISM/PCG trees with material wind; no per-tree rigid-body simulation.
2. **Near forest:** collision-enabled static trees with limited interaction; no articulated branch physics.
3. **Interactive set pieces:** a small number of `AHKInteractiveTree` actors using the static trunk fallback.
4. **Hero trees:** skeletal mesh + multi-body Physics Asset, root breakaway constraint, selected wind bones and carefully tuned collision.

Do not spawn articulated physics trees across the entire forest. Profile Chaos solver cost, body count, collision pairs, navmesh updates and frame time at the intended density.

## Required Unreal Editor validation

1. Compile with Unreal Engine 5.9 and fix any engine-version API differences.
2. Assign the skeletal mesh and confirm it has a Physics Asset with a root body and connected branch bodies.
3. Tune the Physics Asset in PhAT: body geometry, masses, inertia, constraint angular limits, damping and collision filtering.
4. Set `WindAffectedBones` to actual bone names that have physics bodies.
5. Test wind at calm, steady and gust conditions; inspect root constraint force and branch motion.
6. Test impact at several trunk heights and directions, including oblique impacts and collisions with terrain/nearby objects.
7. Verify that the tree settles without jitter, tunnelling, explosive constraint behavior or excessive bounce.
8. Test regrowth only if desired. Regrowth is a reset to the authored pose, not a physically simulated regrowth process.
9. Test dynamic navigation separately. A fallen tree does not automatically update Recast navigation unless runtime nav generation and obstacle handling are configured.

## Honest scope

This code provides an articulated Chaos integration path and a configurable root breakaway joint. It cannot make a static tree mesh deform realistically by itself. Realistic branch flex requires a properly rigged skeletal tree and a tuned Physics Asset; no code can infer accurate wood structure, mass distribution or fracture behavior from an arbitrary static mesh. No UE 5.9 build, Physics Asset authoring, Chaos runtime test or frame-time benchmark has been performed here.
