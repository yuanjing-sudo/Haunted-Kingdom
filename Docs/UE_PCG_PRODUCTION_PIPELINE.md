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
