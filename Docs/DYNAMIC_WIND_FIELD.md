# Dynamic Wind Field and Foliage Response

## Components
- UHKWindFieldSubsystem is a world-scoped, tickable simulation clock and spatial wind query service.
- AHKWindZoneActor provides bounded local wind overrides with priority, directional orientation, gust envelope and blend distance.
- UHKWindResponseComponent samples wind at a mesh's bounds origin and writes a small parameter set to dynamic material instances.

## Material contract
Create foliage/cloth/flag material instances that use these scalar/vector parameters:
- HK_WindDirection (vector): normalized world-space direction.
- HK_WindStrength (scalar): centimetres per second multiplied by response scale.
- HK_WindGust (scalar): normalized gust envelope.
- HK_WindTurbulence (scalar): normalized turbulence amount.
- HK_WindTime (scalar): world simulation time.

Use these in a bounded World Position Offset calculation. Keep trunk/root motion near zero and increase displacement toward leaf tips. Do not feed raw centimetre-per-second values directly into a large WPO offset; remap and clamp in the material. Add per-instance phase variation using PerInstanceRandom to avoid synchronized motion.

## Authoring workflow
1. Compile the C++ module in Unreal Editor 5.9.
2. Place wind zones over exposed ridges, forest corridors, castle courtyards and tunnel mouths.
3. Assign local direction in the zone's local coordinates; actor rotation transforms it into world direction.
4. Add UHKWindResponseComponent to foliage meshes whose materials implement the parameter contract.
5. Tune ResponseScale and UpdateInterval by asset class. Avoid adding this component to every static mesh; use PCG/HISM material parameter paths for large instanced populations.
6. Verify bounds, overlaps, direction and transitions in PIE. Profile component tick cost in a dense scene.

## Behaviour and limits
The field uses deterministic, smoothly varying gust envelopes and highest-priority zone selection. Equal-priority candidates blend by their distance-to-bounds weights. This is a game wind field, not a computational fluid dynamics solver: it does not model pressure, vortices around buildings or physically simulated tree biomechanics. High fidelity comes from tuned material deformation, authored skeletal branch motion and selective Chaos simulation for hero trees.
