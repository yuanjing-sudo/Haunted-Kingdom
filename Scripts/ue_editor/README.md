# PCG asset generation quick start

The six native PCG graph assets are generated inside the UE 5.9 Editor by `Scripts/ue_editor/build_haunted_kingdom_pcg.py`. See [Docs/UE_PCG_PRODUCTION_PIPELINE.md](../Docs/UE_PCG_PRODUCTION_PIPELINE.md).

Required editor plugins:
- Procedural Content Generation Framework (PCG)
- Python Editor Script Plugin
- Editor Scripting Utilities

Import environment meshes before running the script. It searches `/Game/ThirdParty/Kenney` and `/Game/Environment`.

Do not run a whole-world generation first. Test one bounded biome volume, verify mesh selection and ground projection, then scale up with partitioning and World Partition streaming.
