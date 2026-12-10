# Interaction and Objective Framework

## Interaction
Add `UHKInteractionComponent` to the player pawn. It traces from the player view, discovers actors implementing `UHKInteractableInterface`, asks whether they can currently be used, and broadcasts focus/prompt changes. Bind the input action to `TryInteract`.

Implement the interface on doors, pickups, switches, puzzle controls and NPCs. Blueprint implementations can override the prompt and interaction behaviour. The trace is intentionally simple; complex interaction targets should provide dedicated collision volumes and visibility channels.

## Objectives
`UHKObjectiveSubsystem` stores objective progress for the current world. Register objectives during level initialization, activate them when prerequisites are met, and report progress from puzzle, pickup, quest and encounter events. Bind `OnObjectiveChanged` to the HUD and save system.

This subsystem is runtime state only. It does not automatically persist objectives across level travel; connect it to the existing save system when the save schema is finalized.
