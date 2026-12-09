# Haunted Kingdom

**Unreal Engine 5.9 · C++ · Third-person open-world horror adventure**

A cursed kingdom built around a vast haunted castle, surrounded by deep forests, abandoned hamlets, pumpkin fields, graveyards, hidden passages and trap-filled underground dungeons.

## C++ systems in this repository

- Third-person character: camera, movement, jump, sprint and sphere-sweep interaction.
- Inventory component: stackable item counts, add/consume queries and change events.
- Health component: configurable health, damage handling, healing, health-change/death events and optional owner destruction.
- Interactable interface and reusable interactable actor base.
- Door actor: smooth hinge rotation, optional key lock and inventory key consumption.
- Pickup actor: configurable item IDs and stack quantities.
- Damage trap: overlap activation, configurable damage, reset delay or one-shot mode.
- Dungeon portal: linked destination teleport with a short repeat-activation guard.
- World director: looping time-of-day, sun rotation/intensity and interpolated fog presets.
- Procedural forest: seeded placement of tree, rock and pumpkin mesh instances using HISM components.
- Atmosphere actor: configurable forest, storm and wind audio loops with fades.

## Procedural forest setup

1. Add an AHKProceduralForest actor to a level.
2. Assign tree, rock and pumpkin static meshes in Details.
3. Set the seed, radius, density probabilities and clear radius.
4. Click Generate Forest in the actor Details panel.
5. Click Clear Forest to remove generated instances.

The generator uses instanced meshes rather than spawning hundreds of individual actors. It can project candidate points onto collision geometry using downward traces and reject steep slopes. Ensure the landscape or ground meshes block the Visibility channel; disable ground projection when generating on a flat test plane. Keep the castle courtyard clear with ClearRadius.

## World and gameplay setup

- Place AHKWorldDirector in the map and assign the directional light and exponential height fog actors. The director rotates the sun and blends fog density. Configure exposure, sky atmosphere, clouds and volumetric fog in the level.
- Place AHKAtmosphereActor and assign authored looping Sound Waves or Sound Cues. The C++ class does not generate audio assets.
- Place AHKDoorActor, assign a door mesh whose pivot is at the hinge, and optionally enable bLocked with KeyItemId set to CastleKey.
- Place AHKPickupActor, assign a mesh and set its item ID and amount.
- Place AHKDamageTrap and tune its overlap box and damage.
- Place two AHKDungeonPortal actors and set each portal's destination to the opposite landing marker.

## Important limits

This repository is a C++ gameplay foundation, not a finished game build. Meshes, materials, animations, Niagara effects, audio, landscape layers, maps, UI, save-game integration and authored castle/dungeon environments still need to be created or imported in Unreal Editor. The procedural forest is a deterministic placement pass, not a complete terrain/biome generator. No UE5.9 compile or runtime test has been performed in this environment; compile and validate the project in the UE5.9 editor before treating the systems as production-ready.

## Requirements

- Unreal Engine 5.9
- A supported C++ toolchain (Visual Studio 2022 with Unreal workloads on Windows).
- Git LFS recommended for large binary assets.

## Open

1. Clone the repository.
2. Open HauntedKingdom.uproject in Unreal Engine 5.9.
3. Generate project files and compile the C++ module.
4. Create a playable level, assign the required meshes/audio/lights and configure collision.
5. Test each system in PIE before expanding the world.

## Performance principles

Use World Partition and HLODs for large maps, Nanite for suitable high-detail static meshes, HISM for repeated foliage, Lumen where target hardware allows it, and profile foliage density, shadows and audio concurrency early.
