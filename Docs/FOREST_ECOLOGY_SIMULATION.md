# Forest ecology and succession simulation

## Scope
A world-scoped deterministic strategic ecology simulation models site moisture, nutrients, canopy, biomass, health, age, recovery and wind stability. It drives procedural placement and environmental gameplay; it is not a scientific soil hydrology or finite-element tree solver.

## Authoring
1. Create UHKForestSpeciesProfile data assets and set climate tolerances, mature height/canopy, annual growth, lifespan, density, wind resistance and scale range.
2. Place AHKForestEcologyRegion actors around forest, marsh, ridge or courtyard zones.
3. Add species profiles to each region. Higher Priority regions override lower-priority regions in overlapping bounds. Set BiomeId to the matching world simulation biome when biome-level ecology is used.
4. Place AHKProceduralForest actors inside a region. Ecology-aware placement scores candidate locations and modifies scale.
5. Assign a foliage material that consumes HK_WindDirection, HK_WindStrength, HK_WindGust, HK_WindTurbulence and HK_WindTime in World Position Offset. The forest actor automatically points its wind response component at the HISM tree component. A material that does not consume these parameters will not visibly bend.

## Runtime model
- Cells are keyed on a deterministic world grid and seeded from grid coordinates plus WorldSeed.
- Cell creation is lazy: only queried sites consume memory.
- Fixed simulation steps cap the number of cells processed per step.
- InGameDaysPerRealSecond accelerates ecological time independently of frame rate. Default 0.08 means roughly one in-game year per 76 real minutes at TimeScale 1.
- Moisture recharge is modulated by the existing world weather state; temperature affects evaporation and cold stress.
- If a matching world biome state exists, its moisture and corruption feed site suitability.
- Biomass/canopy respond to profile growth rate and stress; lifespan influences senescence.
- ApplyDisturbance reduces biomass, canopy and health in radial falloff and schedules recovery.
- The active wind field contributes species-specific stability using both mean speed and gusts.
- Two development automation tests check climate scoring and wind stability bounds.

## Performance and limitations
The subsystem is budgeted by MaxCellsPerStep; it is not intended to update thousands of individual trees every rendered frame. Cells are created only when queried, but retained for the lifetime of the world. Large worlds need region streaming and persistence before scaling to millions of cells. Canopy is a coarse site-level proxy, not per-tree crown geometry. Rainfall and evaporation are stylised seasonal terms; there is no atmospheric solver, root-network simulation, fire propagation or full biome climate model. HISM instances share material parameters, so spatially varying bending must be implemented in the material using per-world-position phase rather than assuming per-instance MID values.

## Validation
Compile with UnrealHeaderTool and UE 5.9. Run the HauntedKingdom.Ecology automation tests. Create two profiles with different moisture tolerances; test region priority; compare seeded transforms; test disturbance recovery under accelerated simulation; verify rain/snow and biome corruption influence site scoring; profile tick cost at target cell counts. The remote source validator does not replace these engine checks.
