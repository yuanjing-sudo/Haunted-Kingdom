# Authored Dungeon Layout Pipeline

AHKDungeonLayoutGenerator is a data-driven topology and semantic-volume generator for castle interiors, crypts, catacombs and secret tunnels. Room placement, pacing, puzzle routes and connectivity are authored first; modular architecture and PCG dressing are layered on afterward.

## Included functionality
- Editable room nodes with stable IDs, transforms, bounds, room type, critical-path and optional-secret flags.
- Connections with corridor dimensions, lock/key metadata and secret-passage classification.
- Editor-callable generation of room bounds, corridor bounds, room-center anchors, encounter anchors and door anchors.
- Validation for duplicate/empty IDs, invalid bounds, missing endpoints, self-links, locked doors without key IDs, missing entrance/exit and unreachable rooms.
- Graph traversal confirms the exit is reachable and optionally every room belongs to the connected dungeon.

Generated box components are semantic markers only. They do not create finished walls, floors, navmesh, doors, collision gameplay, puzzle logic or meshes. Use their tags and transforms as stable inputs for level scripting, PCG exclusion, encounter placement and QA tooling.

## Suggested castle dungeon
Build a multi-route layout: Entrance, GuardGallery, Reliquary (optional key objective), MirrorJunction, FloodedArchive (optional), ChapelCrypt, SpiralDescent, BoneVault (secret), Antechamber, BossSanctum and EscapeRoute. Add loops and optional wings rather than one long corridor. Keep room IDs stable after shipping because quests and save data may reference them.

## Editor workflow
1. Compile the C++ project in Unreal Engine 5.9.
2. Place AHKDungeonLayoutGenerator in a test level.
3. Add room nodes and connections in Details; tune transforms and bounds.
4. Set EntranceRoom and ExitRoom, then run Validate Layout.
5. Fix validation errors before Generate Layout.
6. Use HK.Dungeon semantic volumes and named anchors to position authored modular architecture, doors, quest triggers, checkpoints and encounter actors.
7. Build collision and navigation separately; semantic corridor boxes are not navmesh.

## Limitations
Corridors are oriented boxes from room center to room center. For bent routes, insert intermediate waypoint rooms. Reachability treats locked connections as traversable; key dependency logic requires separate progression testing. These are semantic markers, not a finished dungeon. No UE 5.9 compile or Editor execution is claimed until tested in Unreal.
