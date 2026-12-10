# PCG asset generation quick start

The six native PCG graph assets are generated inside the UE 5.9 Editor by `Scripts/ue_editor/build_haunted_kingdom_pcg.py`. See [Docs/UE_PCG_PRODUCTION_PIPELINE.md](../Docs/UE_PCG_PRODUCTION_PIPELINE.md).

Required editor plugins:
- Procedural Content Generation Framework (PCG)
- Python Editor Script Plugin
- Editor Scripting Utilities

Import environment meshes before running the script. It searches `/Game/ThirdParty/Kenney` and `/Game/Environment`.

Do not run a whole-world generation first. Test one bounded biome volume, verify mesh selection and ground projection, then scale up with partitioning and World Partition streaming.


## Integrated advanced world generation

For the integrated graph pass, run `build_haunted_kingdom_pcg_advanced.py`. It creates ten biome graphs, five spline families and four reusable cluster subgraphs. It expects Landscape Layer Info names listed in the script and explicit `AHKPCGExclusionVolume` actors for clear gameplay areas. The biome graph queries those tagged volumes and subtracts them before spawning. See [Docs/ADVANCED_PCG_WORLD_GENERATION.md](../../Docs/ADVANCED_PCG_WORLD_GENERATION.md) for the exact editor validation sequence.
