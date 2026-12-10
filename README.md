# Haunted Kingdom

**Unreal Engine 5.9 · C++ · Open-world horror adventure**

A cursed kingdom built around a vast haunted castle, surrounded by deep forests, abandoned hamlets, pumpkin fields, graveyards, hidden passages and trap-filled underground dungeons.

This project is designed around Unreal Engine's own world-building and rendering systems rather than attempting to replace them with a custom renderer.


## Major gameplay milestone

The latest vertical-slice milestone connects player movement, crouch/sprint stealth, sound-stimulus emission and enemy perception. See [the milestone report](Docs/MAJOR_MILESTONE_VERTICAL_SLICE.md) for the controls, integration notes and Unreal Editor acceptance checklist.

## Native Unreal systems enabled

The project enables these engine plugins in `HauntedKingdom.uproject`:

- **PCG** — native Procedural Content Generation graphs for biomes, foliage, rocks, paths, ruins, props and modular building placement.
- **Niagara** — GPU/CPU particle effects for rain, drifting leaves, fireflies, embers, magic, dust, smoke and storm effects.
- **Geometry Collection / Chaos** — fracture-enabled castle props, walls, debris and destructible set pieces.
- **Water** — native water bodies and water rendering for rivers, lakes, swamps and flooded ruins.
- **Landmass** — landscape brushes and procedural landscape shaping workflows.

The renderer defaults enable **Lumen GI/reflections, Nanite, Virtual Shadow Maps, virtual texturing and mesh distance fields**. These features still need suitable project settings, hardware and assets; not every mesh should be Nanite and not every platform can run every feature at maximum quality.

## Large-world architecture

Use a **World Partition** map for the main kingdom. World Partition is a map-level Unreal feature, so the actual map must be created or converted in Unreal Editor; a C++ class or INI setting cannot turn a normal map asset into a World Partition map.

Recommended editor setup:

1. Create a new Open World level (or convert the main level to World Partition).
2. Use a Landscape with several material layers: dark forest soil, wet mud, dead grass, stone, moss and corrupted ground.
3. Enable World Partition streaming and build HLOD layers for distant castle silhouettes, villages, forest masses and mountain ranges.
4. Add Data Layers for the castle grounds, villages, graveyards, forest regions, underground entrances and seasonal/event states.
5. Use Landscape Splines for roads, paths, walls, rivers and bridges.
6. Use PCG graphs with spatial bounds and partitioned generation so distant content can stream rather than loading every prop at once.
7. Profile grid size, actor count, HLOD transitions, foliage density and memory while travelling across the map.

## Native PCG integration

`AHKPCGWorldActor` is a C++ bridge to Unreal's PCG framework.

1. Build the project in UE 5.9.
2. Create a PCG Graph asset in the Content Browser.
3. In the graph, use native PCG Surface Sampler / Sampler / Density / Transform / Static Mesh Spawner / World Ray Hit Query nodes as appropriate.
4. Create separate graph branches for trees, undergrowth, rocks, mushrooms, pumpkins, gravestones, ruins, fences and debris.
5. Use biome tags, landscape layers, slope, height, distance-to-road and distance-to-castle masks to control placement.
6. Assign the graph to an `AHKPCGWorldActor` in the level. Use **Generate World** in Details, or enable **Generate At Begin Play** for runtime generation.
7. Call **Cleanup Generated World** before regenerating when iterating on graph rules.

Create several graphs rather than one giant graph: `PCG_Forest_DarkPine`, `PCG_Swamp`, `PCG_DeadOrchard`, `PCG_PumpkinFields`, `PCG_Graveyard`, `PCG_Ruins` and `PCG_CastleExterior`. Use graph parameters and deterministic seeds to get variation without random-looking clutter. PCG graph assets are authored in Unreal Editor; they are binary/content assets and are not fabricated by this source-code repository.

The included `AHKProceduralForest` is a small deterministic HISM placement utility for quick test areas. It supports terrain projection and slope rejection. It is not intended to replace PCG for the entire kingdom.


## Data-driven biome regions

The biome pipeline now includes `UHKBiomeDefinition` and `AHKBiomeRegionActor`. Create a data asset for each biome, assign its native PCG Graph, then place bounded biome-region actors and assign the matching definition. Each region can generate or clear its own PCG output, making large forests and biome transitions manageable without manually placing individual trees. See [Docs/BIOME_PIPELINE.md](Docs/BIOME_PIPELINE.md) for the editor workflow, suggested biome set, graph design and World Partition/performance guidance. The broader [World Production Pipeline](Docs/WORLD_PRODUCTION_PIPELINE.md) defines the biome asset matrix, graph conventions, art-quality bar and performance acceptance gates.

The C++ layer deliberately does not pretend to manufacture production tree meshes or binary PCG graph assets. Those are supplied by authored project content or licensed asset packs and then distributed by PCG.

## Dynamic world and weather

`AHKWorldDirector` provides a looping time-of-day cycle, sun rotation/intensity and interpolated fog presets. Assign the level's Directional Light, Sky Light and Exponential Height Fog. Assign a Niagara rain system to `Storm Rain System` to activate rain during Storm weather.

Use native Sky Atmosphere, Volumetric Clouds, Exponential Height Fog, Niagara and Audio to complete the weather stack. Build distinct Niagara systems for rain, wind-blown leaves, ground mist, lightning flashes, fireflies and castle particles. Use audio modulation, attenuation, concurrency and MetaSounds/Sound Cues for layered, location-aware ambience.

## Chaos destruction

`AHKChaosBreakableActor` is a trigger/impulse controller for a **Chaos Geometry Collection**. Create a Geometry Collection asset in the editor from a suitable static mesh, fracture it, tune its damage thresholds and collision, then assign its GeometryCollectionComponent to `Fracture Component`. Configure the actor's trigger and call `Break Apart` from gameplay or Blueprint.

A radial impulse alone does not magically fracture an ordinary static mesh: the target must be a correctly authored and configured Geometry Collection. Use Chaos Cache for authored destruction sequences where deterministic playback is needed. Do not make every environmental object destructible; reserve Chaos simulation for important, readable set pieces.

## Quest and checkpoint persistence

`UHKQuestDefinition` and `UHKQuestSubsystem` add data-driven quest objectives, progress tracking, completion state and update events. Checkpoint version 2 stores quest progress alongside player and world state; version 1 saves remain loadable with an empty quest-progress map. See [Docs/QUEST_PIPELINE.md](Docs/QUEST_PIPELINE.md) for authoring and wiring guidance.


## Bulk environment asset library

The repository now contains a pinned manifest for **1,500 individual CC0 static meshes plus 22 shared textures** from Kenney's nature, forest, graveyard, castle, fantasy-town, cave/dungeon, modular-building and interior kits. To obtain the actual binary files, run the **Build Kenney CC0 asset bundle** workflow in GitHub Actions or use [the local downloader](Scripts/download_kenney_cc0_bundle.py). The bundle is approximately 36 MiB before archive overhead. See [Docs/BULK_ASSET_IMPORT.md](Docs/BULK_ASSET_IMPORT.md) for download and UE 5.9 import steps. These are stylized low-poly assets, intended as secondary dressing and modular kitbash content rather than photoreal hero assets.

## Asset acquisition

A curated, licence-aware asset shortlist is maintained in [Docs/ASSET_CATALOG.md](Docs/ASSET_CATALOG.md), with an import destination convention in [Content/ThirdParty/README.md](Content/ThirdParty/README.md) and a tracking sheet template at [Scripts/asset_register_template.csv](Scripts/asset_register_template.csv). The catalog includes CC0 environment assets from Poly Haven and ambientCG plus free Fab/Megascans sources. Binary assets are not stored in Git; import them through Unreal/Fab or the publisher download, then record the source and licence.

## Checkpoint persistence

`UHKSaveSubsystem` provides Blueprint-callable save/load/existence functions through the Game Instance. The current version stores the player transform, health, inventory, quest progress, and the first placed `AHKWorldDirector` time/weather state. It uses a versioned `UHKWorldSaveGame` payload and a configurable slot name. Quest flags, container state, NPC state, destroyed set pieces and stable per-region persistence are not yet included.

## Existing C++ gameplay systems

- Quest system: Data Asset quest definitions, validated objective progress, completion state, update events and overlap-trigger actors.

- Third-person character: camera, movement, jump, sprint and sphere-sweep interaction.
- Inventory: stackable item counts, add/consume queries and change events.
- Health: configurable health, damage handling, healing, health-change/death events and optional owner destruction.
- Interactable interface and reusable interactable actor base.
- Doors: smooth hinge movement, optional key lock and inventory key consumption.
- Pickups: configurable item IDs and stack quantities.
- Damage traps: overlap activation, configurable damage, reset delay or one-shot mode.
- Dungeon portals: linked teleport destinations and repeat-activation protection.
- World director: time-of-day, sun lighting, fog presets and Niagara storm rain.
- Procedural forest: deterministic HISM placement of trees, rocks and pumpkins with ground projection.
- Atmosphere actor: configurable forest, storm and wind audio loops with fades.
- PCG world actor: assign and generate native Unreal PCG Graph assets.
- Checkpoint persistence: player transform, health, inventory, world time and weather.
- Chaos breakable actor: radial impulse controller for configured Geometry Collections.

## Visual quality and performance strategy

- **Nanite:** use for suitable high-poly static environment meshes, castle stonework, cliffs, rocks and sculpted props. Validate foliage and masked materials separately.
- **Lumen:** use for dynamic indirect lighting and reflections where target hardware supports it.
- **Virtual Shadow Maps:** use for detailed dynamic shadows; profile cost from dense foliage and many overlapping lights.
- **HISM / PCG:** instance repeated vegetation and props; avoid one Actor per blade of grass or pebble.
- **World Partition + HLOD:** stream the large world and represent distant content efficiently.
- **Landscape:** use layered materials, sculpted macro terrain and splines for roads/rivers.
- **Niagara:** use GPU particles for large ambient effects and CPU particles for effects needing gameplay collision/events.
- **Chaos:** use sparingly for authored breakable objects and high-impact moments.
- **Audio:** use spatialized loops, MetaSounds, attenuation and concurrency to make each biome sound different.

Cinematic quality comes from high-quality authored assets, strong composition, lighting, materials, animation and sound as well as code. Enabling a rendering feature does not automatically create those assets.

## Build and validation status

This repository contains source code and project configuration, not a packaged game. It still needs to be opened, compiled and tested in **Unreal Engine 5.9** with the required C++ toolchain. This environment cannot run the Unreal Editor or compiler, so no successful UE5.9 build is claimed.

Required editor-authored content still includes the World Partition map, Landscape, PCG graphs, landscape materials, castle and dungeon meshes, Geometry Collections, Niagara systems, sound assets, character animation, UI, quest/world-state persistence extensions and level dressing.

## Open the project

1. Clone this repository.
2. Open `HauntedKingdom.uproject` in Unreal Engine 5.9.
3. Allow Unreal to enable the listed plugins and regenerate project files if prompted.
4. Compile the C++ module.
5. Create the World Partition map and author the required content assets.
6. Assign the PCG graph, lights, fog, Niagara systems, meshes and Geometry Collection components in the editor.
7. Test in PIE, then package and profile on the intended target hardware.


## Procedural castle compound and landscape blockout

`AHKCastleWorldGenerator` is an editor-callable C++ generator that assembles a complete first-pass castle compound (curtain walls, crenellations, four corner towers, keep, gatehouse, roofs, slit windows, cloisters, drawbridge and paved courtyard) and a deterministic surrounding terrain/dressing pass. The default 48 × 48 grid creates 2,304 terrain tile instances, with up to 2,400 landscape dressing candidates plus the castle and paving. See [Docs/PROCEDURAL_CASTLE_AND_LANDSCAPE.md](Docs/PROCEDURAL_CASTLE_AND_LANDSCAPE.md) for setup and the important distinction between a blockout and a production UE Landscape.


## Native Unreal PCG biome generation

The repository includes an Unreal Editor Python authoring script at [Scripts/ue_editor/build_haunted_kingdom_pcg.py](Scripts/ue_editor/build_haunted_kingdom_pcg.py). Run it inside UE 5.9 (with the PCG and Python Editor Script plugins enabled) after importing meshes. It creates six native biome graph assets for Darkwood, Swamp, DeadOrchard, PumpkinFields, Graveyard and CastleExterior. Each graph has parallel Canopy, Midstory and GroundCover branches with separate sampling density, seeded point selection, random yaw/scale transforms and weighted Static Mesh spawning, merged into one output. It also creates a spline-driven infrastructure graph for walls, fences, pillars, arches, bridge rails and path dressing. The script scans /Game/ThirdParty/Kenney and /Game/Environment for matching imported meshes. See [Docs/UE_PCG_PRODUCTION_PIPELINE.md](Docs/UE_PCG_PRODUCTION_PIPELINE.md) for the complete authoring workflow.

The graph assets are serialized by the Unreal Editor when the script is run; they are not fabricated as binary .uasset files in GitHub. PCG distributes content over a real Landscape/surface; it does not itself sculpt the final landscape. World Partition, bounded generation volumes, HLODs, landscape layers and runtime validation remain required for a large-world production setup.


## Authored hero landmarks with procedural construction

Hero landmarks are not delegated to random PCG scatter. The new C++ actor, AHKLandmarkAssembly, stores an authored modular layout, required hero-piece checks, named gameplay/cinematic anchors and protected-zone markers. It also owns a separate UPCGComponent for a deliberately bounded surrounding-dressing pass. Assign the landmark's authored Static Mesh modules and anchors in the Details panel, press Rebuild Landmark, then assign a suitable PCG graph for approved surroundings. See [Docs/AUTHORED_LANDMARK_PIPELINE.md](Docs/AUTHORED_LANDMARK_PIPELINE.md).

The Geometry Scripting plugin is enabled for editor-time mesh authoring workflows. Use it to construct custom arches, stairs, trims and bespoke forms, then bake hero pieces to Static Mesh assets for the final Nanite/LOD/HLOD pipeline. Geometry Scripting is a Beta workflow; Dynamic Mesh Components have feature limitations, so they are not the default final rendering path.


## Authored dungeon topology and validation

The new AHKDungeonLayoutGenerator lets level designers author multi-route castle interiors, crypts and secret passages as stable room IDs and connection data. It validates room IDs and bounds, connection endpoints, locked-door key IDs, entrance/exit existence and graph reachability, then generates semantic room/corridor volumes plus room, encounter and door anchors for downstream level scripting and PCG. It deliberately does not pretend these markers are finished architecture or navmesh. See [Docs/DUNGEON_LAYOUT_PIPELINE.md](Docs/DUNGEON_LAYOUT_PIPELINE.md).


## Forest navigation and interactive tree physics

The forest generator now supports authored navigation-trail splines with configurable foliage clearance, spatial-hash tree spacing, collision and navigation relevance settings, deterministic ground projection and slope filtering. A separate `AHKInteractiveTree` actor supports damage/impact-driven Chaos falling and optional regrowth. Keep dense HISM forests static and reserve dynamic physics trees for deliberate interaction points. Runtime navigation updates require a correctly configured dynamic Recast Nav Mesh. See [Docs/FOREST_NAVIGATION_PHYSICS.md](Docs/FOREST_NAVIGATION_PHYSICS.md).


## High-fidelity tree physics

Interactive hero trees now support a skeletal-mesh/Physics-Asset path with an anchored, breakable root constraint, distributed aerodynamic wind loads, impulse-driven felling and optional reset/regrowth. The static-mesh fallback remains a single rigid trunk and is not branch-deformable. Use static HISM/PCG foliage for distant forests and reserve articulated Chaos trees for a small number of close-up set pieces. See [Docs/HIGH_FIDELITY_TREE_PHYSICS.md](Docs/HIGH_FIDELITY_TREE_PHYSICS.md).


## Bat creatures and animated roosting wildlife

`AHKBatCreature` provides hanging, perched, takeoff, flight and landing states with configurable skeletal animation clips and basic flight steering. A pinned CC0 animated bat GLB can be acquired using the **Acquire bat creature assets** GitHub Actions workflow; the binary is staged under `Content/ThirdParty/Bats/Source` after the workflow succeeds. The actor needs an imported skeletal mesh and assigned animation assets to display wing flapping, upside-down hanging, grooming and landing. See [Docs/BAT_CREATURE_PIPELINE.md](Docs/BAT_CREATURE_PIPELINE.md).


## Bat model source assets

The bat asset acquisition workflow has successfully downloaded and committed four GLB source files: Tevy Bat LOD0/LOD1/LOD2 (CC0) and Polyfork Pale-Eyed Crypt Bat (publisher's stated commercial-use terms; CC BY 4.0 applies when redistributing the mesh). See `Content/ThirdParty/Bats/Source/asset_manifest.json` for hashes and provenance. Run `Scripts/ue_editor/import_bat_assets.py` inside Unreal Editor 5.9 with a compatible glTF/Interchange importer enabled to create editor assets under `/Game/ThirdParty/Bats/Imported`. This editor import has not been run or verified in this environment. The GreyFrogGames Flying Bat Character pack is listed in the documentation but is not included; it must be obtained through its publisher's itch.io download flow.


## Advanced native PCG graph library

For a substantially deeper native PCG pass, run [the advanced UE 5.9 PCG authoring script](Scripts/ue_editor/build_haunted_kingdom_pcg_advanced.py) inside the Unreal Editor. It authors 10 biome graph recipes at four independent world-detail scales plus five spline-driven infrastructure families (roads, castle walls, fences, bridges and riverbanks). It lives in a separate `/Game/HauntedKingdom/PCG_Advanced` folder and does not overwrite the original graph library. See [the advanced PCG production guide](Docs/ADVANCED_PCG_WORLD_GENERATION.md) for wiring, profiling and quality gates. These are graph recipes authored by the editor script; they become actual .uasset files only after the script is run successfully in UE 5.9.


## Integrated PCG protection, Landscape masks and reusable clusters

The advanced PCG library now includes native Landscape data acquisition with layer-weight metadata, optional Landscape Layer Sampler filtering, explicit protected-space subtraction through tagged `AHKPCGExclusionVolume` primitives and PCG Difference nodes, and reusable input-driven PCG subgraphs for roots, rubble, mushrooms and grave clusters. `AHKBiomeRegionActor` applies each biome's density multiplier to a per-region transient graph clone, so regions can share one graph asset without sharing density settings. See [the integrated advanced PCG guide](Docs/ADVANCED_PCG_WORLD_GENERATION.md). The script must still be run and inspected inside UE 5.9; editor graph serialization and in-world results have not been verified from GitHub.
