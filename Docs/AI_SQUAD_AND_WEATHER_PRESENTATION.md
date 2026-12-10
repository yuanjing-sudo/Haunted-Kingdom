# Squad Coordination and Weather Presentation

## Squad threat sharing
`UHKEnemySquadSubsystem` is a world-scoped service for distributing visual threat evidence to nearby enemy characters. It records the last known position, confidence, timestamp and responder count for each suspect. It can also provide deterministic navigation-projected approach points for flanking/search staging.

Call `ShareThreat(Source, Suspect, Location, Confidence, Radius)` when an enemy confirms a threat. Call `GetTacticalPosition` when a controller needs a distinct approach point. The subsystem is an evidence-sharing layer, not a complete squad tactics planner: it does not guarantee line-of-sight, tactical cover, or collision-free formations.

## Weather presentation bridge
Attach `UHKWeatherPresentationComponent` to a level presentation actor and assign optional directional light, exponential height fog and ambient audio components. It subscribes to `UHKWorldSimulationSubsystem` and applies approximate weather/time presentation values. Implement `OnWeatherVfxRequested` in Blueprint to activate rain, snow, wind, lightning and supernatural fog Niagara systems.

This bridge deliberately uses authored component references. It does not spawn assets, alter global post-process settings, or assume that the project has specific Niagara/audio assets.

## Setup
- Ensure the world has the simulation subsystem (automatic for UWorldSubsystem).
- Place an actor with the weather presentation component in the persistent level.
- Assign the directional light and fog component. Use a dedicated audio component for weather ambience.
- Create Blueprint subclasses of enemy characters and assign the custom AI controller.
- Call squad threat sharing when an enemy transitions to Alerted. Keep encounter population limits in the encounter director.

## Performance
The squad subsystem scans enemy actors only when a threat is shared, not every frame. Weather updates are event-driven. Keep VFX/audio presentation Blueprint handlers lightweight and avoid expensive sky captures on every weather update.
