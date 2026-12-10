# Haunted Kingdom — Major Gameplay Vertical Slice

## Included in the repository

This milestone connects the C++ gameplay systems and provides an Unreal Editor authoring script for a concrete test level.

### Player loop
- AHKGameMode selects AHKCharacter as the default pawn.
- WASD movement, mouse look, jump, sprint, crouch and E interaction are mapped in Config/DefaultInput.ini.
- Character owns inventory, health, stealth and movement-noise components.
- Acoustic detectability scales emitted footstep loudness and radius; visual detectability is consumed by enemy sight checks.

### Enemy loop
- Enemy hearing feeds UHKThreatMemoryComponent.
- Visual evidence increases suspicion and updates last-known target position.
- AI controller supports patrol, investigation, search, pursuit and return-to-post.
- Enemies auto-discover actors tagged HKPatrolPoint when no explicit patrol route is assigned.
- Squad subsystem shares threat locations and provides navigation-projected tactical positions.

### Interaction and progression loop
- Doors and pickups implement the existing interaction interface.
- AHKSequencePuzzleSwitch submits symbols to a shared ordered puzzle when the player presses E.
- AHKCheckpointActor invokes the save subsystem to persist player transform, health, inventory, quest progress, time and weather.
- Quest trigger volumes report objective progress when a registered quest is active.
- Damage traps and breakable environment actors provide environmental hazards and destructible props.

### World authoring
- Scripts/ue_editor/build_vertical_slice_map.py creates /Game/Maps/L_HauntedKingdom_VerticalSlice with a courtyard, castle hall, crypt wing, cover, player start, checkpoint, key-locked gate, three rune switches, enemy patrol markers, trap and NavMesh bounds.
- The map uses engine basic meshes as greybox placeholders. Replace them with licensed production assets and authored materials before presenting it as final art.
- Existing PCG scripts author the larger biome and infrastructure graph library separately.

## How to create the test map
1. Open the project in Unreal Engine 5.9 with the project plugins and Python Editor Script Plugin enabled.
2. Build the HauntedKingdomEditor target and resolve any UnrealHeaderTool/compiler errors.
3. In the Editor, run Scripts/ue_editor/build_vertical_slice_map.py using Tools > Execute Python Script.
4. Open /Game/Maps/L_HauntedKingdom_VerticalSlice if it is not already open.
5. Build/rebuild navigation for Slice_NavMeshBounds.
6. Confirm the project's GameMode is AHKGameMode; the default pawn is AHKCharacter.
7. Press Play. Test movement, stealth, enemy hearing/sight, key pickup, locked gate, rune order, trap and checkpoint save.

## Acceptance gates
- [x] Source classes exist for player, stealth, noise, hearing, threat memory, enemy AI, squad coordination, doors, pickups, puzzles, checkpoint saving, quest triggers, traps and breakables.
- [x] Character input mappings are included in project config.
- [x] Enemy patrol can be configured explicitly or discovered through HKPatrolPoint actor tags.
- [x] Puzzle switches are connected to the shared sequence puzzle through the E interaction interface.
- [x] Checkpoint interaction calls the persistent save subsystem.
- [x] Editor script authors a repeatable greybox gameplay map.
- [ ] UnrealHeaderTool completes in UE 5.9.
- [ ] Editor C++ target compiles.
- [ ] Editor script executes successfully and saves the map.
- [ ] NavMesh builds and the enemy patrols in PIE.
- [ ] Player interactions, puzzle, door, trap and checkpoint pass runtime tests.
- [ ] Packaged Development build launches and passes a smoke test.

## Verification boundary
The GitHub-side work completes the source and authoring portion of the milestone. This environment does not have Unreal Engine 5.9, so it cannot run UnrealHeaderTool, compile the module, execute the Editor Python script, build navigation, or launch PIE/packaged builds. The generated map is a functional greybox target, not finished AAA art or production animation.
