# Advanced native PCG world generation (UE 5.9)

This is the next PCG tier for Haunted Kingdom. It uses Unreal's **Procedural Content Generation Framework** as the actual graph execution system rather than a custom runtime scatter loop.

## What the advanced authoring script creates

Run `Scripts/ue_editor/build_haunted_kingdom_pcg_advanced.py` inside the UE 5.9 Editor with the PCG and Python Editor Script plugins enabled. It creates a separate, non-destructive graph library at `/Game/HauntedKingdom/PCG_Advanced`; it does not overwrite the original graph library.

- **10 biome graphs:** Darkwood, Swamp, DeadOrchard, PumpkinFields, Graveyard, CastleExterior, CastleInterior, Crypt, CaveSystem and Village.
- **4 independently tunable ecological/architectural scales per biome:** HeroMass, CanopyStructure, Midstory and GroundMicrodetail.
- **5 spline families:** Road, CastleWall, Fence, Bridge and Riverbank.
- **Native PCG graph nodes:** Surface Sampler, Density Filter, optional seeded Select Points, Transform Points, Weighted Static Mesh Spawner, Merge and Spline Sampler.
- **Deterministic seeds:** biome and layer offsets keep results reproducible while giving each region and scale a distinct distribution.
- **Asset discovery:** scans imported project mesh roots and prefers biome/layer keyword intersections before falling back to broader vocabularies.

The script is intentionally non-destructive: existing advanced graphs are kept. To rebuild them after reviewing the source, change `REBUILD_EXISTING` to `True` in the script. The original `PCG_*` graphs remain untouched.

## How to wire it into the actual level

1. Import the environment mesh packs into `/Game/ThirdParty/Kenney` or `/Game/Environment`. The script selects Static Mesh assets; it does not import third-party files automatically.
2. Run the script from the Unreal Editor Python console/script menu. Review every `[HK Advanced PCG]` Output Log line. A graph with zero mesh references is only a graph skeleton, not a finished biome.
3. Create one `UHKBiomeDefinition` Data Asset for each biome and assign the corresponding `PCG_ADV_*` graph.
4. Place bounded `AHKBiomeRegionActor` instances over the Landscape, assign definitions, and generate a small test region first.
5. Draw separate splines for roads, walls, fences, bridges and riverbanks. Give each spline family its matching `PCG_ADV_Spline_*` graph using a dedicated PCG component/actor.
6. Keep castle silhouettes, boss arenas, entrances, secret doors and cinematic compositions authored. Use PCG for controlled modular construction and dressing around these hero layouts, not unconstrained random replacement.
7. Use World Partition, PCG partitioning, HLODs and Data Layers to stream the world. Profile point counts, instance counts, memory, generation time and cell transitions before expanding region bounds.

## Production constraints that still matter

- Surface sampling requires real input surfaces and component bounds. A graph does not generate a Landscape.
- Spline graphs require actual spline input data. A spline sampler cannot infer a road or wall path by itself.
- Mesh keyword matching is a convenience filter, not semantic understanding. Rename assets or curate mesh sets when a family is selected incorrectly.
- The sampler footprint and density are probabilistic distribution controls, not a strict collision-aware minimum-distance solver.
- This pass does not automatically implement protected-zone subtraction, landscape-layer masks, collision baking, navmesh baking, geometry deformation, animation, or bespoke hero architecture. Those need explicit graph branches and editor-authored data.
- Keep gameplay-critical collision and navigation on CPU-compatible mesh/actor paths. Do not move interactive traps, doors, pickups, landmarks or navigation-critical props to GPU-only spawning.
- PCG Python API exposure varies by engine version. The script uses guarded property assignment, but only UE 5.9 Editor execution can confirm graph serialization and runtime behavior.

## Acceptance checklist

- All 15 graphs appear under `/Game/HauntedKingdom/PCG_Advanced`.
- Every biome graph has non-zero mesh references in the layers that should be populated.
- Small test regions show correct ground contact, density, scale and yaw variation.
- No clutter blocks authored paths, doors, dungeon entrances or boss arenas.
- Spline graphs follow the intended source splines without gaps or incorrect family assets.
- World Partition unload/reload and regeneration work without duplicate instances.
- Target hardware maintains acceptable generation time, frame time and memory.

The existing `build_haunted_kingdom_pcg.py` remains available as the original six-biome baseline.

## Per-region deterministic variation

`AHKBiomeRegionActor::ApplyBiomeConfiguration` now applies a reproducible component seed derived from the biome ID plus `UHKBiomeDefinition::SeedOffset`. That means seeded PCG nodes in the graph can produce stable biome-specific results, and designers can vary two regions of the same biome by assigning different offsets. The PCG component's Seed is a real engine property; it is not a cosmetic metadata field.

`DensityMultiplier` remains a design-data field and is **not yet wired into these graph branches**. Do not assume changing it scales output density until a matching exposed graph parameter and per-instance override are added to the graph assets. The current graph recipe controls density through each layer's Surface Sampler settings.
