# Haunted Kingdom — Gameplay Systems Pass 2

This pass adds reusable player stealth, destructible environment props and sequence puzzles, complementing the enemy AI, world simulation, encounter director, forest physics, dungeon layout and bat colony systems already in the repository.

## Player stealth signature
Attach `UHKPlayerStealthComponent` to the player character. It computes a visual and acoustic detectability signature from movement, crouching, externally supplied cover, light exposure and disguise modifiers. Call `SetCoverFactor` from foliage/cover overlap logic and `SetLightExposure` from the lighting or gameplay visibility system. Enemy AI can read `GetVisualDetectability` and scale visual evidence. The component intentionally does not guess scene luminance from renderer internals.

## Destructible environment
Subclass `AHKBreakableEnvironmentActor` in Blueprint, assign the primary mesh, optional debris meshes, break sound and particle effect, then tune integrity and impact thresholds. Damage can arrive through `TakeDamage`; physics/gameplay impacts can call `ApplyImpact`. Debris is spawned as independent simulated mesh actors and expires after the configured lifetime. Keep debris counts low in dense scenes; for large structural destruction use Chaos Geometry Collections instead.

## Sequence puzzles
Subclass `AHKSequencePuzzleActor` and set `RequiredSequence` to rune/lever identifiers. Blueprint interaction actors call `SubmitInput(Symbol, Instigator)`. Optional actor tag gating supports key/permission checks. Bind progress, failure and solved delegates to door mechanisms, lights, audio and quest progression. The actor handles sequence validation and reset timing; presentation remains Blueprint/content driven.

## Integration notes
- Add `UHKPlayerStealthComponent` to the player character Blueprint.
- Add stealth cover volumes or foliage overlap logic that updates cover factor (0 = exposed, 1 = deeply concealed).
- Drive light exposure from authored gameplay lighting zones, not arbitrary post-process values.
- Modify enemy visual-evidence calculation to multiply confidence by the target's stealth visual signature.
- Use breakable actors for small props; use Chaos for large walls, pillars and major architecture.
- Use puzzle completion events to unlock dungeon routes, secret doors and quest flags.

## Honest validation status
These are source files committed to GitHub, not imported Unreal assets. UE 5.9 compilation, UnrealHeaderTool, Blueprint wiring, collision profiles, damage routing, Niagara/audio assets, and PIE tests have not been run in this environment. The project validation workflow checks source structure and script syntax only.
