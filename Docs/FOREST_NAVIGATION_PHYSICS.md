# Forest Navigation and Physics Pipeline

This update extends the deterministic forest generator and adds a separate interactive tree actor. It is a gameplay layer for use alongside UE 5.9 PCG, World Partition, Landscape and Navigation System content.

## Procedural forest improvements

`AHKProceduralForest` now supports:
- A designer-authored `NavigationTrail` spline. Candidate trees inside the configurable clearance radius are rejected, so the authored route remains open instead of being buried by random foliage.
- Minimum tree spacing using a 2D spatial hash. Nearby candidates are rejected by checking only neighbouring cells instead of comparing every new candidate against every existing tree.
- Configurable tree collision and navigation relevance on the HISM component.
- Deterministic seeded placement, ground projection, slope rejection, ground-normal alignment, scale/yaw variation, rock and pumpkin dressing.
- A central clear radius around the generator origin.

### Editor setup
1. Place an `AHKProceduralForest` actor.
2. Assign tree, rock and pumpkin Static Mesh assets. Ensure the tree mesh has an appropriate simple collision body.
3. Select the actor's `NavigationTrail` spline component and add/edit spline points to trace the intended player route.
4. Tune `NavigationClearanceRadius`, `MinimumTreeSpacing`, `InstanceCount`, slope, radius and seed.
5. Ensure the level has a Nav Mesh Bounds Volume covering the walkable terrain.
6. Build/rebuild navigation and test the route with the Navigation visualizer.

HISM instances are best for dense, mostly static forest populations. They are not individually simulated rigid bodies. Keep large-scale trees static and use the interactive actor below only for special trees the player can knock down.

## Interactive physics trees

`AHKInteractiveTree` is a separate Blueprintable actor with:
- Editable trunk and canopy mesh slots.
- Query/physics collision on the trunk and a non-blocking canopy.
- A damage threshold and Blueprint-callable impact function.
- Chaos rigid-body simulation and an impulse applied at the impact point.
- Optional timed regrowth that restores the original transform and collision.
- Configurable navigation relevance and pawn blocking while standing.

To use it, place the actor, assign meshes with valid collision, set mass/physics material on the trunk mesh as appropriate, and call `ApplyTreeImpact` from a gameplay interaction or damage event. Alternatively, use standard Apply Damage / Point Damage. Tune the threshold and impulse in Details.

## Navigation and physics caveats

- A fallen dynamic tree can affect runtime navigation only when the project's Recast Nav Mesh is configured for **Dynamic** or **Dynamic Modifiers Only** generation as appropriate, with runtime tile rebuilding enabled and suitable nav bounds. Static navigation builds alone will not guarantee updates after physics motion.
- Navigation relevance on a component is not a substitute for a Nav Mesh Bounds Volume or a tested runtime generation configuration.
- Do not make every forest HISM instance a dynamic obstacle. That creates expensive nav updates. Keep the bulk forest static and reserve physics trees for authored interaction zones.
- A tree will only simulate correctly if its assigned Static Mesh has valid physics collision. Nanite visual geometry alone is not a replacement for a usable simple collision body.
- Canopy collision is intentionally ignored; configure trunk collision carefully to avoid oversized invisible blockers.
- Regrowth is a gameplay reset, not a biological simulation. It restores the authored starting transform after the delay.
- No UE 5.9 compile, PIE physics test or navigation bake has been run in this environment.

## Performance acceptance checks

Test a small, medium and large forest cell. Record generation time, instance count, collision query cost, navmesh rebuild time, memory and frame time. Confirm that:
- The path spline has a continuous walkable corridor.
- Trees do not overlap one another beyond the chosen spacing.
- Tree collision blocks the player only where intended.
- Dynamic tree falls do not trigger a full-world navigation rebuild.
- Regrowth restores the original tree pose and does not leave detached components.
- Identical seeds and unchanged inputs produce repeatable placements.

The correct target is a scalable ecosystem with authored routes and controlled interactive set pieces, not an arbitrary line-count quota.
