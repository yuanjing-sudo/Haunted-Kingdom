# Living-world interaction systems

This milestone connects several previously separate environment systems. These are stylised game simulations intended for gameplay consistency and performance, not scientific hydrology or full ecosystem prediction.

## Hydrology and terrain response

UHKHydrologySubsystem stores lazily-created world grid cells containing soil moisture, surface water, terrain elevation, compaction, sediment and a dominant flow direction.

- Terrain height is sampled by a configurable visibility trace when a cell is first created.
- Weather state and intensity from UHKWorldSimulationSubsystem drive rainfall input.
- Surface water infiltrates according to soil moisture and compaction.
- Evaporation removes a small amount of surface and soil water.
- Existing neighbouring cells are checked for lower hydraulic head; runoff transfers toward the lowest available neighbour.
- ApplyCompaction lets fallen trees and heavy interactions affect infiltration.
- The simulation uses a fixed step and a per-step cell budget. It does not create an infinite grid of neighbours automatically.

FHKHydrologySample exposes moisture, surface water, compaction, elevation, flow direction and a coarse flood-risk score. UHKForestEcologySubsystem now blends hydrology moisture into species suitability and applies a flood penalty.

## Castle and dungeon drainage

Place AHKCastleDrainageOutlet in a crypt sump, courtyard drain, retaining-wall outlet or lower dungeon chamber. Configure its capture radius, pump amount, interval, outlet offset and direction. Each pump step removes a bounded amount of surface water from the capture area and redirects it to a downstream hydrology cell.

For a convincing castle layout, position the destination lower than the capture area and ensure the destination falls within a region sampled by the hydrology subsystem. The actor is a gameplay plumbing endpoint; it does not generate masonry channels, water meshes, Niagara splashes or audio by itself.

## Wildlife habitat scoring

Create UHKWildlifeHabitatProfile data assets for each wildlife species. Configure preferred moisture, canopy, temperature, corruption tolerance, danger tolerance, human disturbance and activity preferences.

Place AHKWildlifeHabitatRegion volumes over forest clearings, marsh edges, castle roofs, crypts and sheltered roost spaces. Add the appropriate species profiles and set the biome ID to match the world simulation biome. Overlapping regions use the highest priority. The vertical-slice map builder now creates an editable default Bat habitat Data Asset when absent, places a CastleForest habitat volume, and adds a sheltered crypt roost. Existing profile assets are deliberately not overwritten on subsequent map-generation runs.

UHKWildlifeHabitatSubsystem::EvaluateHabitat combines hydrology moisture, forest canopy and health, biome corruption, predator pressure, ambient danger, world temperature, time phase, weather, region quality, shelter and human disturbance.

The bat colony now samples multiple candidate forage destinations and selects the highest-scoring location when matching habitat data exists. If no habitat profile or region is available, the existing random forage fallback remains active.

## Bat colony resilience

The colony reads the world simulation clock rather than relying only on an independently configured day fraction. Population estimates are reported to the configured biome. Scared bats release their old roost reservations; at return time they search for a new available roost slot. The creature flight controller can now retarget a bat already taking off, flying or landing, avoiding the previous ignored-target issue.

Author at least one habitat region with a Bat profile near the castle forest and place roosts inside sheltered volumes. The supplied vertical-slice profile and habitat region use TemperateForest to match the default forest ecology region. The map builder places an AHKBatColonyDirector configuration actor; assign its CreatureClass to a Blueprint subclass with the imported skeletal mesh and animation assets. Set HabitatBiomeId on the colony to the same biome ID as the habitat and forest regions.

## Tree physics and ecology

Hero AHKInteractiveTree actors now sample the world wind field at crown height. Their drag force uses the local wind direction, speed and gust envelope; the old local gust oscillator remains a fallback if no wind subsystem is available.

When a tree falls, its impact disturbs local forest health, biomass and canopy and compacts local hydrology cells, reducing infiltration. This can alter future vegetation suitability and local surface-water response.

A skeletal tree still needs a properly authored Physics Asset with articulated branch bodies and constraints. The static-mesh fallback remains a single rigid trunk and cannot bend branches independently.

## Biome connection

AHKBiomeRegionActor registers its UHKBiomeDefinition::BiomeId with UHKWorldSimulationSubsystem when play begins. Ecology and wildlife regions should reuse the same biome ID so moisture, corruption, predator pressure and wildlife population are shared rather than silently split across unrelated biome records.

## Validation checklist

1. Compile with UnrealHeaderTool and the UE 5.9 editor target.
2. Create a rainy test area with several sampled hydrology cells; verify surface water increases and infiltrates over time.
3. Place a lower neighbouring sampled cell and verify runoff moves toward lower hydraulic head.
4. Place a castle drainage outlet over wet cells and verify water decreases at capture and increases at the destination.
5. Create two wildlife regions with different priorities and overlapping bounds; verify the higher-priority region wins.
6. Create a Bat habitat profile; compare safe, sheltered forest locations with high-disturbance and high-corruption locations.
7. Scare a bat roost, then advance the world clock to dawn; verify residents reserve another available roost and return.
8. Apply an impact to an interactive tree; verify ecology disturbance and hydrology compaction.
9. Profile tick cost with the configured maximum active-cell counts and test large worlds before increasing budgets.

Remote repository validation checks source layout and integration tokens only. It does not replace UnrealHeaderTool, C++ compilation, automation execution, PIE, collision testing or packaging.


## Recent simulation refinements

Hydrology exposes both `SampleAt` and `SampleExistingAt`. Use the former only when an interaction intentionally materializes a new cell; passive wildlife and forest evaluation must use the latter so a habitat query cannot create terrain-trace work or grow the hydrology grid as a side effect. Surface-water transfers are accumulated per batch and applied after the batch, avoiding same-step order bias. Rainfall, drainage and compaction sample actual grid-cell centres rather than offsetting from an arbitrary query point.

Bat flight uses per-creature deterministic variation, a subtle vertical flight bob and turn banking. Actor ticking is disabled while hanging or perched and enabled only for active flight states. Authored skeletal clips remain the source of wing, landing, grooming and hanging animation; assign those clips on the bat Blueprint. The procedural motion is a secondary layer, not a replacement for a correctly rigged animated skeletal mesh.


## Persistent living-world state

Checkpoint format version 3 stores the world-simulation clock and weather, biome ecology values, bounded hydrology cells and bounded forest succession cells alongside the existing player, inventory and quest data. Hydrology and forest cells are exported in deterministic grid order and capped at 8,192 cells each per save; biome snapshots are capped at 256 regions. Restore sanitizes numeric values, drops duplicates and resets transient runoff/step accumulators. Forest simulation years are restored so seasonal growth and senescence continue from the saved point. Biome snapshots are restored with normalized values and a fresh local simulation timestamp. Habitat-region human-disturbance values are matched back to placed regions by actor name, with a deterministic 256-region cap. Versions 1 and 2 remain loadable and simply start the newer living-world systems from their defaults. This persists the environmental state represented by these systems; it does not yet serialize individual forest tree actors, bat animation playback time, or every procedural foliage instance.
