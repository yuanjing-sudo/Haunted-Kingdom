# Quest authoring and runtime pipeline

The quest layer is intentionally data-driven. C++ owns progress validation and state; designers author the quest content in Unreal Editor.

## 1. Create a quest definition

1. In the Content Browser, choose **Miscellaneous → Data Asset**.
2. Select `HKQuestDefinition`.
3. Set a stable, unique `QuestId` (for example `QST_FIND_THE_BELL`).
4. Add objective entries. Every objective needs a unique `ObjectiveId`, description and positive `RequiredCount`.
5. Keep IDs stable after release. Save files use IDs, not display text.

Example first quest:
- Quest ID: `QST_THE_SILENT_BELL`
- Objective `FIND_CHAPEL`: Reach the ruined chapel (1)
- Objective `COLLECT_BELL_CLAPPER`: Find the missing clapper (1)
- Objective `RING_BELL`: Activate the chapel bell (1)

## 2. Start a quest

From a Blueprint, obtain the Game Instance Subsystem `HKQuestSubsystem` and call `StartQuest` with the quest Data Asset. Place `AHKQuestTriggerActor` at a discovery point, set its Quest ID and Objective ID, and size its box volume to the playable trigger area. It reports progress when the player enters; one-shot and destroy-after-trigger options are available. The subsystem validates duplicate/empty objective IDs and required counts. Starting a previously saved quest preserves its progress and normalizes counts against the current definition.

## 3. Report objective progress

When a gameplay event occurs (interacting with a tagged object, entering a region, collecting a required item), call `AddObjectiveProgress(QuestId, ObjectiveId, Amount)`. It rejects unknown objectives, invalid amounts and updates to completed quests. Progress is clamped to the objective's required count.

Bind UI or audio feedback to `OnQuestChanged`. Query `IsQuestActive`, `IsQuestComplete` and `GetObjectiveProgress` to build the quest journal and HUD.

## 4. Checkpoints

Checkpoint save version 2 stores the quest progress map. Version 1 saves remain loadable and start with no quest progress. The subsystem can restore progress before definitions are loaded; when each definition is subsequently passed to `StartQuest`, saved objective counts are normalized and completion is recalculated.

## 5. Production requirements still outstanding

The C++ subsystem is a progress backend, not a complete quest game. Still author:
- Quest definitions and narrative text.
- Blueprint trigger volumes or interactables that report progress.
- Quest journal, objective tracker and notification UI.
- Dialogue, NPC schedules and world-state changes.
- Stable IDs for quest-relevant actors and persistent containers.
- Save migration tests whenever the serialized save schema changes.

Avoid placing quest progress updates in Tick. Report them from discrete gameplay events to prevent repeated increments.
