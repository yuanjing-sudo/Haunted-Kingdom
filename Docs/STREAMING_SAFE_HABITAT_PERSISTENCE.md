# Streaming-safe habitat persistence (UE 5.9)

Habitat disturbance is world state, not merely an actor property. A region can be unloaded by World Partition or level streaming while its disturbance value must survive. The world simulation subsystem therefore owns a bounded cache keyed by an authored persistent region GUID.

## Runtime lifecycle

- Editor-placed habitat regions receive a GUID in construction and retain it in the level asset.
- At BeginPlay, the region registers with UHKWorldSimulationSubsystem. If a saved value exists, it is applied to the actor before wildlife habitat registration.
- Disturbance changes and periodic recovery update the subsystem cache.
- EndPlay copies the final value into the cache before the actor is removed, so streaming unload does not erase it.
- Checkpoints serialize the deterministic GUID/value set (up to 4,096 entries), including regions that are not currently loaded.
- When a streamed region returns, its GUID reconnects it to the pending value.

## Compatibility and authoring notes

Checkpoint format 4 adds the stable-ID snapshot. Versions 1–3 remain loadable; version 3's actor-name values are applied as a migration fallback for currently loaded actors. Runtime-spawned regions without an authored GUID receive a session GUID; projects that need those actors to survive a full restart should assign a deterministic project-owned GUID before saving. Duplicating a placed region in the editor should be followed by regenerating its Persistent Region Id so two regions do not share identity.

This system preserves habitat disturbance only. It does not claim to persist unloaded actor transforms, procedural PCG output, bat animation time, or every runtime foliage instance.
