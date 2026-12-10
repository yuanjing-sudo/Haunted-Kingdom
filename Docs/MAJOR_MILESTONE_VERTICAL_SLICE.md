# Haunted Kingdom — Major Gameplay Milestone

## Milestone outcome
This milestone connects player movement, stealth and AI sound perception into one coherent gameplay loop. Movement style changes the player's stealth signature; that signature scales emitted footstep stimuli; enemies use visual perception and sound stimuli to investigate or pursue. The existing interaction interface remains the character's active interaction path.

## Player controls
| Input | Action |
|---|---|
| WASD | Move |
| Mouse | Look |
| Space | Jump |
| Left Shift | Sprint |
| Left Control (hold) | Crouch |
| E | Interact |

The character now owns a stealth component alongside inventory, health and its noise emitter. Sprinting and crouching are mutually exclusive while the relevant input is held.

## Stealth and sound integration
- Enemy vision reads the player's visual detectability.
- Player noise emission scales both stimulus loudness and radius by acoustic detectability.
- Crouching reduces movement speed and the stealth component's acoustic signature.
- Sprinting increases movement speed and acoustic signature.
- Cover and light exposure remain explicit level/Blueprint inputs.
- This is a gameplay abstraction, not physical acoustics or light-transport simulation.

## Existing gameplay foundations
- Enemy patrol, investigation, search, pursuit and return-to-post states.
- Squad threat sharing and navigation-projected tactical approach positions.
- World time and weather simulation with a presentation bridge.
- Existing character interaction interface, plus a newer generic interaction component/interface for future Blueprint migration.
- Objective and data-driven quest progress systems.
- Breakable props, sequence puzzles, dungeon topology, forest placement, bat colony behavior and PCG authoring scripts.

## Unreal Editor completion steps
1. Generate project files and build the HauntedKingdomEditor target with Unreal Engine 5.9.
2. Open the project and resolve all UnrealHeaderTool and compiler errors.
3. Set the GameMode's default pawn to AHKCharacter or a Blueprint child.
4. Place a NavMeshBoundsVolume over enemy patrol and investigation areas.
5. Assign AHKEnemyAIController to enemy pawns and configure patrol points.
6. Add actors implementing UHKInteractable and configure their prompts and gameplay behavior.
7. Create and assign PCG graphs, meshes, materials, Niagara systems, sounds and animation assets.
8. Test controls, perception, interactions, objectives, save/load and streaming in PIE and a packaged Development build.

## Acceptance checklist
- [ ] UE 5.9 opens without missing plugins or modules.
- [ ] UnrealHeaderTool completes without reflection errors.
- [ ] Editor C++ target compiles.
- [ ] Player can move, sprint, crouch, jump and interact.
- [ ] Crouching reduces acoustic signature; sprinting increases it.
- [ ] Enemy vision uses visual detectability; hearing uses stimulus loudness/radius.
- [ ] Enemy can patrol, investigate a noise, search and pursue a visible player.
- [ ] Squad response remains stable when actors are destroyed or encounters end.
- [ ] Breakable props, puzzles, objectives and quest triggers work in a test map.
- [ ] PCG graphs generate deterministic test regions and clear cleanly.
- [ ] No runtime errors, ensure failures or unacceptable frame-time spikes.

## Honest status
The repository contains source code and editor-side authoring scripts. This GitHub-side milestone does **not** mean the Unreal project has been compiled or run: this environment does not have Unreal Engine 5.9, its editor, or the target project assets. Source-layout validation cannot certify C++ compilation, Blueprint wiring, animation quality, visual fidelity or runtime performance. The checklist above remains the engine-side completion gate.
