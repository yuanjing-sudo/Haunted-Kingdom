# Haunted Kingdom — World Production Pipeline

This document is the production checklist for turning the C++ foundation into a large, coherent UE 5.9 world. The repository cannot generate proprietary-quality meshes, animations, audio recordings or binary Unreal assets from C++ alone. It provides the runtime systems and repeatable asset pipeline that make those authored assets usable at world scale.

## 1. World layout and streaming

Create the main map with **File → New Level → Open World** in Unreal Editor. Save it as `Content/Maps/L_HauntedKingdom`. Keep World Partition enabled.

Suggested world scale (starting point, not a hard constraint):

- Kingdom play space: approximately 8 km × 8 km.
- Central castle and immediate grounds: 1 km × 1 km.
- Major biome regions: 500–1,500 m across, split into smaller streaming cells where density is high.
- Main roads: connect castle, villages, graveyards, forest gates and swamp crossings.
- Use Data Layers for quest states and major world variants, not as a substitute for spatial streaming.

Create HLOD layers for distant architecture, tree masses and terrain silhouettes. Test streaming from a packaged Development build; editor viewport performance is not a reliable proxy.

## 2. Biome asset matrix

Create one `UHKBiomeDefinition` Data Asset per biome and assign a bounded `AHKBiomeRegionActor` to each region. The PCG Graph is the placement recipe; the definition is its data-driven identity.

| Biome | Macro forms | Ground palette | PCG populations | Signature landmark |
|---|---|---|---|---|
| Darkwood | dense conifer stands, fallen trunks, ravines | wet earth, needles, moss | tall pines, saplings, ferns, roots, rocks | ruined watchtower |
| Dead Orchard | irregular rows, broken fences | dead grass, dark soil | twisted fruit trees, branches, weeds | abandoned farmhouse |
| Swamp | pools, hummocks, channels | mud, peat, shallow water | cypress, reeds, roots, fungi, stones | drowned chapel |
| Pumpkin Fields | rolling farmland, hedgerows | soil, stubble, paths | pumpkins, dead crops, scarecrows, fences | derelict mill |
| Graveyard | terraced slopes, paths, retaining walls | grass, gravel, stone | gravestones, dead trees, weeds, candles | mausoleum |
| Castle Grounds | walls, courtyards, cliffs | cobble, worn grass, rubble | statues, banners, debris, planters | gothic castle |
| Ruins | broken foundations, collapsed roofs | rubble, dust, moss | wall fragments, pillars, rubble clusters | ruined abbey |

For every biome, author a ground material, a macro terrain silhouette, at least three vegetation/prop size classes, a landmark kit, ambient audio, and a transition mask. Avoid changing only tint between biomes: each needs distinct geometry, material response, density and sound.

## 3. PCG graph conventions

Use small, testable graphs with clear names. Recommended graph family:

- `PCG_Biome_Darkwood`
- `PCG_Biome_DeadOrchard`
- `PCG_Biome_Swamp`
- `PCG_Biome_PumpkinFields`
- `PCG_Biome_Graveyard`
- `PCG_Biome_CastleGrounds`
- `PCG_Biome_Ruins`
- `PCG_Detail_ForestFloor`
- `PCG_Detail_RockClusters`
- `PCG_Detail_Roadside`

A typical graph is: input surface → bounds/mask filtering → surface sampling → density shaping → transform randomization → static mesh spawner → output. Split species into branches so slope, altitude, moisture, distance-to-road and biome tags can affect each population independently.

Recommended rules:
1. Use deterministic seeds per region so a re-generation does not reshuffle the entire world.
2. Use exclusion masks around roads, doors, quest interactions and player spawn points.
3. Keep large trees and landmarks in separate branches from ground clutter.
4. Use collision only where gameplay requires it; decorative ground cover should not create thousands of blocking bodies.
5. Use PCG partitioning and component bounds; never generate the entire kingdom as one unbounded runtime task.
6. Test density at walking speed and from aerial views. Natural forests need readable clearings, sightlines and silhouettes—not uniform random noise.

The biome data asset currently stores density, seed offset, tint, material and ambience metadata. These values are not automatically injected into arbitrary graph parameters. Wire them explicitly in the graph/Blueprint or extend the C++ integration against the exact UE 5.9 PCG parameter API used by the project.

## 4. Asset quality bar

Do not build the final world from primitive cubes or thousands of identical trees. For each repeated asset family, obtain or author:
- Multiple silhouettes and age/damage variants.
- Correct scale and pivot conventions.
- LODs or Nanite suitability validated in the target renderer.
- Material instances with controlled variation (hue, roughness, wetness, moss, damage).
- Collision simplified for gameplay.
- Consistent texel density and physically plausible roughness/normal response.

Use Nanite selectively. Masked foliage, translucent materials and thin leaves need explicit testing. Use HISM/PCG instancing for repeated objects. Reserve unique actors for interactables and landmarks.

## 5. Lighting, weather and audio

Use one calibrated lighting rig: Directional Light, Sky Atmosphere, Sky Light, Volumetric Clouds (where appropriate), Exponential Height Fog and Post Process Volume. Avoid stacking many unprofiled local lights in foliage.

Author separate Niagara systems for rain, drifting leaves, low ground mist, fireflies, embers and distant storm flashes. The C++ world director currently drives the time cycle, fog density and an assigned storm-rain system; it does not synthesize missing Niagara assets.

Each biome should have layered ambience: distant bed, local wildlife/foley, wind through the specific vegetation, occasional landmark audio and weather layers. Use attenuation and concurrency so audio remains spatial and controlled.

## 6. Gameplay and persistence

The C++ foundation includes movement, interaction, inventory, health, doors, pickups, traps, portals and a checkpoint save subsystem. Save data currently covers player transform, health and inventory. Quest flags, opened containers, destroyed set pieces, NPC state, world time/weather and streaming-safe persistence still need to be designed and added before calling the world persistent.

Do not save transient foliage instances or every physics fragment. Persist meaningful state changes by stable world identifiers and restore them when the relevant region streams in.

## 7. Performance acceptance gates

Profile on the minimum target hardware. Record:
- Frame time (game, render and GPU), not just average FPS.
- Memory and streaming pool pressure during traversal.
- PCG generation time per region and hitch duration.
- Visible actor/component counts and shadow-casting foliage.
- Niagara GPU cost and overdraw.
- HLOD transition quality and pop-in.
- Collision/query cost in dense forest areas.

Use Unreal Insights, stat unit, stat gpu, stat streaming, PCG debug visualization and the built-in GPU profiler. Establish budgets before multiplying content density.

## 8. Current boundary

The repository stores C++ source, configuration, documentation and validation automation. It does not yet contain a finished World Partition map, Landscape, authored PCG graphs, final meshes/materials, Niagara systems, MetaSounds, animation blueprints, UI or a packaged build. Those assets must be created in Unreal Editor or imported from properly licensed sources. The editor workflow above is designed so PCG can distribute a curated library automatically rather than requiring manual placement of every tree and stone.
