# Unreal Engine PCG production pipeline (UE 5.9)

Haunted Kingdom uses Unreal's native Procedural Content Generation Framework as the primary environment distribution system. This is a real PCG graph workflow, not a replacement custom scatter loop.

## Create the actual graph assets

1. Build/open the project in Unreal Engine 5.9 with the PCG plugin enabled.
2. Import the Kenney bundle into `/Game/ThirdParty/Kenney`. Place higher-quality licensed environment meshes in `/Game/Environment`.
3. Enable the Python Editor Script Plugin and restart the editor if prompted.
4. Run `Scripts/ue_editor/build_haunted_kingdom_pcg.py` using **Tools → Execute Python Script**.
5. The script creates six graph assets under `/Game/HauntedKingdom/PCG`: Darkwood, Swamp, DeadOrchard, PumpkinFields, Graveyard and CastleExterior.
6. It scans the two asset roots, selects relevant imported Static Meshes, and configures weighted mesh selection. If no matching mesh is found, it still builds the graph skeleton and logs that the assets need importing.
7. Assign each graph to the corresponding `HKBiomeRegionActor` definition or `AHKPCGWorldActor`, bound its generation volume, and generate.

The script uses the UE Python PCG API (graph factories, graph nodes, surface sampler, density filter, transform points and static mesh spawner). Epic documents these APIs as experimental; property exposure can differ between engine point releases. Read the Output Log after execution and resolve any API mismatch reported by the script before treating a graph as production-ready.

## Graph structure

Each biome graph follows this chain:

`Graph Input → Surface Sampler → Density Filter → Transform Points → Weighted Static Mesh Spawner → Graph Output`

- **Surface Sampler** samples the available landscape/surface inside the PCG component bounds.
- **Density Filter** removes low-density candidates.
- **Transform Points** provides the transform stage for controlled variation.
- **Weighted Static Mesh Spawner** selects from the biome-specific imported mesh collection and instances the selected meshes.
- **Graph bounds** are supplied by the PCG component/biome region; avoid unbounded sampling.

## Scale, partitioning and runtime strategy

- Keep the master biome graph deterministic with fixed seeds.
- Use bounded biome volumes and World Partition cells; do not generate the entire kingdom in one unbounded component.
- Use hierarchical generation and partitioned PCG components where supported by the level setup.
- Keep dense small foliage and distant clutter in instanced components; use actor spawning only for interactive set pieces.
- Use GPU Static Mesh Spawner only for appropriate runtime-only dressing. Epic notes that GPU procedural instances are not persisted and do not support collision, navigation, ray tracing, distance-field lighting or HLOD in the documented workflow. Keep gameplay-critical meshes and baked/HLOD content on the CPU path.
- Build HLODs and validate streaming after generation. Check PCG partition grid size, actor count, memory, collision and navigation.

## Landscape and biome authoring

PCG scatters content on surfaces; it does not automatically sculpt a finished Landscape. Create a World Partition Open World level with a real UE Landscape, landscape layers (ForestSoil, WetMud, DeadGrass, Stone, Moss, CorruptedGround), landscape splines for roads/walls/rivers and Data Layers for POIs. Then use the surface sampler and landscape layer filters to distribute the six biome graphs.

## Quality gate

Before accepting a biome:
- Verify its mesh selector contains real imported assets and no empty entries.
- Generate in a small test volume first.
- Inspect slope alignment, ground contact, density, intersections and biome transitions.
- Check Nanite/LOD, collision, shadow cost and texture memory per asset.
- Test World Partition unload/reload and regenerate after moving a volume.
- Compare GPU and CPU spawning paths against the project's persistence, navigation and HLOD requirements.

Official references:
- [PCG Node Reference](https://dev.epicgames.com/documentation/unreal-engine/procedural-content-generation-framework-node-reference-in-unreal-engine)
- [PCG Overview](https://dev.epicgames.com/documentation/unreal-engine/procedural-content-generation-overview-for-unreal-engine)
- [PCG with World Partition](https://dev.epicgames.com/documentation/unreal-engine/using-pcg-with-world-partition-in-unreal-engine)
- [PCG GPU Processing](https://dev.epicgames.com/documentation/unreal-engine/using-pcg-with-gpu-processing-in-unreal-engine)

## Limitations

This repository can provide the source script and C++ integration, but only the UE 5.9 Editor can execute the Python API and serialize native `.uasset` PCG graphs. No graph binary is claimed to exist until the script has run successfully in the editor. The landscape itself must also be authored/imported in UE; the existing procedural tile blockout is not a native Landscape actor.


## Make PCG a world-building tool, not just foliage scatter

The six biome graphs and spline graph are the first procedural layer. The intended authoring loop is:

1. **Block out with splines.** Draw the castle perimeter, roads, bridges, fences, river edges and village lanes with the PCG Editor Mode spline tools. Keep the spline as the editable source of truth.
2. **Generate modular infrastructure.** Feed spline data into `PCG_Spline_Dressing`. Use separate spline components/PCG components for different asset families so a wall path does not accidentally receive lantern-only pieces.
3. **Build ecological layers.** Place bounded `AHKBiomeRegionActor` volumes over the real Landscape and assign the matching biome definition/graph. Overlap volumes intentionally only where a transition is desired; avoid stacking dense full-strength biomes.
4. **Use paint and exclusion workflows.** Use PCG Paint to add/remove local point density, and manual selection/exclusion overrides for authored clearings, entrances, boss arenas, paths and cinematic sightlines. Preserve these edits as part of the level-authoring process.
5. **Use shape grammar for repeated architecture.** For long walls and modular structures, define a module vocabulary (straight segment, corner, gate, tower, stair, end cap) and use spline segmentation/shape-grammar workflows to select and place modules. Do not try to make a single foliage graph build the entire castle.
6. **Use recursive/subgraph patterns selectively.** Reusable subgraphs can place children such as roots, branches, rubble clusters and small prop groups around parent points. Cap recursion depth and parent point counts to avoid uncontrolled generation.
7. **Profile before scaling up.** Start with a small test region, inspect point counts and instance counts, then increase bounds. Use hierarchical generation and World Partition cells; build HLODs and test unload/reload.

UE 5.9 also supports manual PCG data editing/overrides and embedded subgraphs. These are particularly useful for preserving artist-authored corrections while keeping the procedural source editable. The optional PCG Biome Core sample plugin provides a more advanced biome-volume/cache and recursive child-asset workflow; treat it as an optional extension rather than a hard dependency for this project.


## Authored landmark construction

Use AHKLandmarkAssembly for hero structures. The authored module array defines the silhouette and precise placement of unique architectural parts; named anchors expose important locations to gameplay, quest triggers and cinematics; protected-zone markers identify areas where PCG must not clutter the design. The actor owns a separate PCG component for a surrounding-dressing graph. Its graph must explicitly implement the exclusion logic; tagged marker components alone do not automatically filter points.

Geometry Scripting is enabled in the project for editor-time custom mesh workflows. Use it to create and refine arches, stairs, trims and custom shapes, then bake final hero pieces to Static Mesh assets. Geometry Scripting is documented as Beta, and Dynamic Mesh Components lack Nanite, LOD and instanced-rendering support, so use baked Static Mesh assets for final hero architecture. See [Docs/AUTHORED_LANDMARK_PIPELINE.md](AUTHORED_LANDMARK_PIPELINE.md).
