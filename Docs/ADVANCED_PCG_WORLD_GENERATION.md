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

## Landscape masks and protected-space subtraction

The advanced graph script now tries to obtain native Landscape data with layer-weight metadata enabled, then inserts a Landscape Layer Sampler filter when that settings class is exposed by the installed UE Python build. The expected Landscape Layer Info names are declared in `LANDSCAPE_LAYER_BY_BIOME`: `ForestSoil`, `WetMud`, `DeadGrass`, `CorruptedGround` and `Stone`. Those names must match the actual Layer Info assets and painted Landscape layers. If the sampler class is unavailable, the script logs that the metadata is collected but no layer filter node was inserted; do not treat that fallback as filtered generation.

Protected-space subtraction is now represented explicitly in the graph. Add `AHKPCGExclusionVolume` actors around roads, doors, boss arenas, puzzle spaces, secret entrances and other clear gameplay areas. They expose the actor tag `PCG_BiomeExclusion` and component tag `BiomeExclusion`. The graph's primitive-data query collects those components and a native PCG Difference node subtracts their volumes from the candidate points before spawning. The existing `AHKLandmarkAssembly` now tags its authored protected-zone boxes for the same query. Keep the PCG exclusion actor and component tags intact when making Blueprint subclasses.

`UHKBiomeDefinition::DensityMultiplier` is now applied per region by duplicating the assigned graph into a transient runtime graph and scaling its native `PointsPerSquaredMeter` sampler properties. This avoids changing a shared graph asset used by another region. The clone is refreshed only when the source graph or multiplier changes. The biome seed remains region-deterministic through the PCG component seed.

## Reusable cluster subgraphs

The authoring script also creates reusable input-driven subgraphs under `/Game/HauntedKingdom/PCG_Advanced/Clusters`: RootTangle, RubblePile, MushroomPatch and GraveScatter. Biome graphs invoke the relevant cluster as a real `PCGSubgraphSettings` node, so the cluster recipe is authored once and reused by multiple biomes. Each subgraph accepts upstream points, applies seeded transform variation and spawns a curated mesh family. Empty mesh matches remain visible in the Output Log and must be fixed by importing or renaming assets.

## Production constraints that still matter

- Surface sampling requires real input surfaces and component bounds. A graph does not generate a Landscape.
- Spline graphs require actual spline input data. A spline sampler cannot infer a road or wall path by itself.
- Mesh keyword matching is a convenience filter, not semantic understanding. Rename assets or curate mesh sets when a family is selected incorrectly.
- The sampler footprint and density are probabilistic distribution controls, not a strict collision-aware minimum-distance solver.
- This pass wires protected-zone subtraction and optional Landscape Layer Sampler branches, but the exact node class/property exposure must be checked in the UE 5.9 Output Log. It does not bake collision/navmesh, deform meshes, author animation or replace bespoke hero architecture.
- Keep gameplay-critical collision and navigation on CPU-compatible mesh/actor paths. Do not move interactive traps, doors, pickups, landmarks or navigation-critical props to GPU-only spawning.
- PCG Python API exposure varies by engine version. The script uses guarded property assignment, but only UE 5.9 Editor execution can confirm graph serialization and runtime behavior.

## Editor setup and validation order

1. Create the Landscape Layer Info assets using the exact configured names and paint the corresponding layer weights.
2. Place one or more `AHKPCGExclusionVolume` actors, resize them over the protected spaces and leave the exclusion toggle enabled.
3. Rebuild authored landmarks so their protected-zone components carry the exclusion tag.
4. Run the advanced authoring script. Inspect warnings for unavailable nodes, empty mesh families and missing Landscape layer filters.
5. Open one graph and inspect the Difference connections and Landscape layer filter settings before generating a large region.
6. Generate one small biome region, inspect the PCG debugger at the sampler, layer filter, Difference and spawner stages, then expand.
7. Confirm that two regions sharing one biome Data Asset can use different density multipliers without affecting one another.

## Acceptance checklist

- All 15 biome/infrastructure graphs plus four reusable cluster subgraphs (19 total) appear under `/Game/HauntedKingdom/PCG_Advanced`.
- Every biome graph has non-zero mesh references in the layers that should be populated.
- Small test regions show correct ground contact, density, scale and yaw variation.
- No clutter blocks authored paths, doors, dungeon entrances or boss arenas.
- Spline graphs follow the intended source splines without gaps or incorrect family assets.
- World Partition unload/reload and regeneration work without duplicate instances.
- Target hardware maintains acceptable generation time, frame time and memory.

The existing `build_haunted_kingdom_pcg.py` remains available as the original six-biome baseline.

## Per-region deterministic variation

`AHKBiomeRegionActor::ApplyBiomeConfiguration` derives a reproducible PCG component seed from the biome ID, the region's world-space origin quantised to one metre, and `UHKBiomeDefinition::SeedOffset`. Two separated regions of the same biome therefore receive different, repeatable layouts without mutating the shared Data Asset. Small floating-point transform noise below the one-metre quantisation threshold does not reshuffle the region. Designers can still use `SeedOffset` to author intentional variants. The PCG component's Seed is an engine property, not cosmetic metadata.

`DensityMultiplier` is applied to every cloned PCG node exposing the native `PointsPerSquaredMeter` float property. The actor duplicates the shared graph per region, multiplies each Surface Sampler's authored base density, and assigns the clone to that region's PCG component. It never modifies the source Data Asset graph, so two regions can safely use different density multipliers. If the engine changes the property name or a custom sampler does not expose it, that node is left unchanged; inspect the UE 5.9 Output Log and PCG debugger when validating custom graphs.

The multiplier changes point density, not mesh dimensions or collision spacing. Use each layer's authored point extents, transform ranges and exclusion volumes to control those properties.


## Read-only PCG graph audit

After authoring the graph library, run `Scripts/ue_editor/audit_pcg_graphs.py` inside the UE 5.9 Editor. It enumerates the generated `UPCGGraph` assets, checks graph input/output availability, counts sampler/spawner/difference/layer-filter/subgraph nodes where the Python API exposes them, and resolves weighted or legacy static-mesh references where possible. It writes `Saved/HauntedKingdom/PCGGraphAudit.csv` and reports missing graph families or empty spawners. The audit is read-only and never triggers generation or edits assets. Some PCG node properties are not exposed consistently to Python; those cases are warnings requiring manual inspection in the PCG debugger, not false claims of success.
