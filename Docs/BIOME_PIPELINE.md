# Haunted Kingdom — Biome Generation Pipeline

This project uses Unreal Engine's native PCG framework as its foliage and environment placement system. The C++ layer supplies reusable biome definitions and bounded region actors; PCG Graph assets supply the visual content and procedural rules.

## What is automated

A biome region evaluates a PCG Graph over its bounds. A graph can distribute tree, rock, grass, mushroom, ruin, prop and ambient-effect meshes using Unreal PCG sampling, surface sampling, density filters, spatial queries, points processing and static-mesh spawners. The game code does not need one hand-placed actor per tree. It also does not invent tree meshes: the graph references meshes from project content or licensed asset packs.

## Create biome data assets

In the Content Browser, create a UHKBiomeDefinition data asset for each biome. Suggested initial set:

| Asset | Biome ID | Suggested content |
|---|---|---|
| DA_Biome_Darkwood | Darkwood | Tall pines, dead trees, ferns, roots, fallen trunks, stones |
| DA_Biome_Swamp | Swamp | Cypress, reeds, moss, pools, mud banks, mushrooms |
| DA_Biome_DeadOrchard | DeadOrchard | Bare twisted trees, dead grass, broken fences, fruit rot props |
| DA_Biome_PumpkinFields | PumpkinFields | Crop rows, pumpkins, weeds, scarecrows, farm debris |
| DA_Biome_Graveyard | Graveyard | Sparse dead trees, tombstones, crypt props, weeds |
| DA_Biome_Ruins | Ruins | Rubble, broken columns, wall fragments, ivy and scattered masonry |

Assign the corresponding PCG Graph, density multiplier, seed offset, ambient sound and visual metadata. DensityMultiplier is exposed as biome design data; wire it into graph parameters when the graph is authored. It is not silently applied to arbitrary graphs by C++.

## Create the PCG graphs

Create one PCG Graph per biome, or a shared parent graph with biome-specific subgraphs. A robust foliage graph usually follows this pattern:

1. Sample points on the landscape or target surface.
2. Apply slope, height, distance-to-path, exclusion-volume and density filters.
3. Use deterministic seeded sampling so editor and runtime results are reproducible.
4. Spawn static meshes through PCG Static Mesh Spawner nodes, with weighted mesh variations.
5. Add separate branches for large trees, mid-storey foliage, ground cover, rocks and debris.
6. Keep gameplay-critical props in a separate controlled branch or hand-authored placement layer.
7. Use bounded regions and partitioned generation so large worlds stream and regenerate in manageable chunks.

Use Unreal's PCG graph debugging and partitioned generation options. Do not put every biome in one enormous graph.

## Place biome regions

1. Compile the C++ project and open it in Unreal Editor.
2. Place AHKBiomeRegionActor instances in the level (or make Blueprint children for designer-friendly defaults).
3. Set RegionExtent to the desired zone size.
4. Assign the matching UHKBiomeDefinition data asset.
5. Use Generate Biome in the actor's Details panel to evaluate the graph in the editor.
6. Keep bGenerateInEditor off for normal editing unless automatic regeneration is specifically wanted.
7. Enable runtime generation only for zones that need it. Prefer partitioned PCG and World Partition-aware generation for a large open world.

## World Partition and performance

- Build the playable world as a World Partition level with a sensible streaming-cell size.
- Divide biome generation into bounded regions; avoid one world-sized PCG actor.
- Use PCG partitioning and generation triggers deliberately. Validate streaming behavior in PIE and packaged builds.
- Use HLODs for distant static environment clusters where appropriate.
- Use Nanite for suitable high-detail static meshes; use conventional LODs for foliage where the selected rendering path and platform require them.
- Profile GPU, CPU, memory, draw calls, shader compilation and PCG generation time on target hardware. Nanite and Lumen are not substitutes for profiling.
- Keep collision simple and selective. Most decorative foliage should not have expensive collision.
- Put roads, landmarks, quest spaces and combat arenas in separate controlled layers so random foliage cannot block them.

## Important asset boundary

C++ source code cannot create production-quality tree meshes, materials, PCG Graph assets, Landscape assets or a finished castle automatically. Those are Unreal Editor content assets and must be authored, generated with editor tools, or imported from properly licensed asset packs. Once assigned, the biome system can distribute and manage them procedurally.
