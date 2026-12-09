# Procedural castle and landscape blockout

`AHKCastleWorldGenerator` creates an editor-callable, reproducible first-pass castle compound and surrounding terrain using Unreal Engine built-in basic meshes. It is intentionally self-contained: no third-party assets or material packs are required to test the layout.

## Generate it

1. Build the C++ project in Unreal Engine 5.9.
2. Open a level and place an **HK Castle World Generator** actor.
3. Select it and run **Generate Castle And Landscape** from its Details panel.
4. Adjust Landscape Resolution, Tile Size, Castle Half Extent, Wall Segments, Detail Candidates and Seed, then regenerate.
5. Save the level once the blockout is in place.

The default terrain grid is 48 × 48 (2,304 tile instances). The surrounding dressing pass adds up to 2,400 deterministic instances, and the castle adds repeated wall courses, merlons, towers, roofs, gatehouse, keep, windows, cloisters and courtyard paving. HISM components batch repeated meshes.

## What this is — and is not

This creates a complete **playable-scale architectural blockout**, not a finished sculpted landscape or final art castle. Terrain is a grid of built-in cube tiles displaced with layered Perlin noise; it is not a UE Landscape actor and does not yet have erosion, landscape layers, splines, foliage painting, navmesh baking, collision tuning or World Partition streaming. The castle uses primitive meshes and therefore needs replacement with modular stone meshes, trims, arches, stairs, doors, window frames, roof shingles, material instances and bespoke hero pieces to reach the intended visual bar.

The generator uses one HISM per material/shape category to keep instance overhead lower than spawning thousands of individual actors. Replace its built-in mesh slots in a Blueprint child or extend the class with imported modular mesh collections. Avoid treating primitive count as asset quality.

## Suggested next art pass

- Castle: modular wall straight/corner/end pieces, gatehouse, portcullis, towers, battlements, arches, staircases, corridors, great hall, throne room, chapel, crypt, kitchens, library, observatory and roof kit.
- Grounds: retaining walls, switchback road, bridge, moat, river, terraces, cliffs, rock formations, forest edge, paths, graveyard and village perimeter.
- Dressing: ivy, moss, broken masonry, banners, lanterns, benches, crates, barrels, carts, pumpkins, dead trees, roots, mushrooms, gravestones, statues and debris.
- Landscape: replace the tile prototype with a real UE Landscape using World Partition, layered landscape materials, splines, PCG, Runtime Virtual Textures and HLOD.

Keep the generator seed fixed for reproducible iteration. It does not claim to create or import third-party binary assets.
