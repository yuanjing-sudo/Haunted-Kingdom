# AI sound perception and stealth stimuli

The noise pipeline separates **gameplay perception** from actual sound playback.

## Components

- `UHKNoiseSubsystem`: world-scoped short-lived stimulus bus. It stores recent stimuli, broadcasts new ones, and exposes spatial queries.
- `UHKNoiseEmitterComponent`: explicit noise emission API plus movement-based footstep/sprint stimuli. It is attached to the player character in C++.
- `UHKHearingComponent`: attach to an AI actor and bind to `OnHeardNoise`. It applies distance falloff, rear-arc attenuation, and an optional visibility trace for coarse occlusion.

## AI hookup

1. Add `UHKHearingComponent` to an enemy Blueprint.
2. Bind its `OnHeardNoise` event to an AI Controller or state machine.
3. Use stimulus kind, tag, instigator and perceived strength to choose investigate/search/chase responses.
4. Use `UHKNoiseEmitterComponent::EmitNoise` for door slams, dropped objects, trap triggers, creature calls and scripted events.
5. Use actual MetaSounds/Audio Components separately for what the player hears.

## Design notes

The current occlusion implementation is a single visibility trace with a simple attenuation multiplier. It is not acoustic ray tracing and does not model room reverb, portals, material absorption, diffraction or frequency bands. Movement footsteps are generated from a speed-based cadence, not foot-bone animation notifies; replace or gate them with animation notifies once locomotion assets are assigned.

The event bus broadcasts stimuli synchronously. Keep listener callbacks lightweight and hand expensive pathfinding or tactical decisions to the AI controller/state tree. The subsystem keeps only a short recent history and bounds it to 256 entries.
