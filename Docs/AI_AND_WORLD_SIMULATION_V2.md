# AI and World Simulation — Production Pass 1

This pass introduces three runtime layers.

## Enemy character and controller
- Patrol routes with configurable waiting and looping.
- Periodic visual acquisition using field-of-view and line-of-sight checks.
- Confidence-weighted evidence passed into the existing threat-memory component.
- Pursuit with a short loss-of-sight grace period.
- Deterministic golden-angle search points projected onto navigation.
- Investigation, search, return-to-post, and patrol state transitions.
- Nearby enemy alert propagation through the existing threat-memory API.
- Blueprint extension events for animation and attack presentation.

## World simulation
- Accelerated in-game clock and day number.
- Dawn/day/dusk/night/deep-night phases.
- Weather states, intensity, wind and approximate temperature.
- Per-biome moisture, wildlife activity, vegetation health, corruption, predator pressure and ambient danger.
- Blueprint delegates for phase, weather, snapshot and biome-state changes.

The subsystem exposes simulation data; it does not automatically create rain particles, fog volumes, lighting changes, audio, or PCG updates. Bind those presentation systems to the delegates.

## Encounter director
- Runtime-registered encounter profiles with enemy class pools.
- Group size limits, cooldowns and maximum active population.
- Optional night-only encounters.
- Navigation projection, spawn spacing, and player-view avoidance.
- Encounter intensity broadcasts.

Profiles must be registered by a level/bootstrap Blueprint because the repository does not yet contain authored enemy Blueprint classes. The subsystem will not spawn anything until profiles are registered.

## Editor wiring
1. Create a Blueprint subclass of AHKEnemyCharacter and assign AHKEnemyAIController as its AI Controller Class.
2. Add patrol point actors to the controller's PatrolRoute array.
3. Implement OnEnemyAlertChanged and OnEnemyAttackRequested in the Blueprint.
4. Call NotifyAttackStarted from the attack event and let the cooldown or animation notify call NotifyAttackFinished.
5. Register biome IDs and bind the world simulation delegates to lighting, Niagara, audio, foliage and PCG presentation.
6. Register encounter profiles with valid enemy Blueprint classes.

## Validation status and limitations
- These files are source additions only. UnrealHeaderTool and the UE 5.9 compiler have not been run here.
- The controller uses a lightweight custom vision loop; it is an integration layer, not a replacement for AI Perception, StateTree, EQS or Behaviour Trees.
- Search points are a radial sample, not a guarantee of complete room coverage.
- Weather/ecology values are simulation signals, not finished visual/audio effects.
- Combat damage, hit reactions, animation assets and enemy-specific tactics still require authored Blueprint/content work.
- Encounter spawning requires a player pawn, valid class profiles and a built navigation mesh when navigation is required.
