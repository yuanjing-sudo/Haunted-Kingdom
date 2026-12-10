# Bat colony simulation

This milestone adds a world-scoped colony director and authored roost volumes.

## Runtime pieces

- `AHKBatRoostActor` defines a repeatable, seeded set of hanging points.
- `UHKBatColonySubsystem` discovers roosts, reserves slots before spawning, staggers emergence, tracks the colony phase, reacts to a scare event, and attempts to return residents at dawn.
- `AHKBatCreature` remains the individual presentation/movement actor. Its mesh, skeleton, Physics Asset, and animation clips are still content assignments made in the editor.

## Setup

1. Place one or more `AHKBatRoostActor` instances in the level. Put them beneath cave ceilings, castle rafters, crypt vaults, or large tree branches.
2. Set each roost's slot count, spacing, stable seed, and environment flags.
3. Create a Blueprint subclass of `AHKBatCreature`, assign a compatible skeletal mesh and animation clips, and set that class as the colony's `BatClass` in a Blueprint-accessible setup actor or call `ConfigureColony` from game startup.
4. Connect the day/night system to `SetDayProgress` using the same normalized time convention. The colony subsystem does not silently assume that it owns the world's clock.
5. Call `ScareRoost` from a scripted disturbance, nearby player event, or sound stimulus.

## Performance intent

The colony manager uses a coarse timer rather than a full-rate subsystem tick. Individual bat actors still tick while moving; keep the active population bounded and use animation visibility-based ticking. For large distant flocks, use Niagara or instanced visual proxies rather than hundreds of full gameplay actors.

## Known integration work

- Wire `AHKWorldDirector` time updates to `UHKBatColonySubsystem::SetDayProgress`.
- Configure a real bat Blueprint and assign actual animation clips.
- Validate movement, attachment transforms, and timer behavior in UE 5.9 PIE.
- Replace the simple radial forage target selection with project-specific navigation/obstacle avoidance if bats must navigate tight cave geometry.
- Add persistence only after the game's save schema defines stable wildlife IDs.

This is gameplay source, not a prebuilt Unreal asset. No `.uasset` files or UE editor validation are claimed by this commit.
