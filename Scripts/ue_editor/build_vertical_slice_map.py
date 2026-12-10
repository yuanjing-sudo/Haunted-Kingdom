"""Build a playable Haunted Kingdom gameplay test map in Unreal Editor 5.9.

Run from the UE Editor Python console or Tools > Execute Python Script.
Creates /Game/Maps/L_HauntedKingdom_VerticalSlice. This authors a greybox
play space and places the C++ gameplay actors; it does not create final art,
materials, animation clips, audio assets, or certify a packaged build.
"""
import unreal

MAP_PATH = "/Game/Maps/L_HauntedKingdom_VerticalSlice"
BASIC_CUBE = "/Engine/BasicShapes/Cube.Cube"
BASIC_SPHERE = "/Engine/BasicShapes/Sphere.Sphere"
BASIC_CYLINDER = "/Engine/BasicShapes/Cylinder.Cylinder"


def log(message):
    unreal.log("[HauntedKingdom Slice] " + str(message))


def spawn(cls, name, location, rotation=None):
    actor = unreal.EditorLevelLibrary.spawn_actor_from_class(
        cls, unreal.Vector(*location), rotation or unreal.Rotator(0, 0, 0))
    if actor:
        actor.set_actor_label(name)
    else:
        log("FAILED to spawn " + name + " (" + str(cls) + ")")
    return actor


def set_if(actor, property_name, value):
    if actor and actor.has_editor_property(property_name):
        actor.set_editor_property(property_name, value)
        return True
    log("Property not exposed: " + property_name + " on " + str(actor))
    return False


def blockout(name, location, scale, mesh_path=BASIC_CUBE, collision=True):
    actor = spawn(unreal.StaticMeshActor, name, location)
    if not actor:
        return None
    mesh_component = actor.static_mesh_component
    mesh = unreal.EditorAssetLibrary.load_asset(mesh_path)
    if mesh:
        mesh_component.set_static_mesh(mesh)
    mesh_component.set_world_scale3d(unreal.Vector(*scale))
    if collision:
        mesh_component.set_collision_profile_name("BlockAll")
    return actor


def tag_actor(actor, tag):
    if actor:
        tags = list(actor.tags)
        tags.append(unreal.Name(tag))
        actor.tags = tags


def main():
    unreal.EditorAssetLibrary.make_directory("/Game/Maps")
    if unreal.EditorAssetLibrary.does_asset_exist(MAP_PATH):
        log("Map already exists; opening it so existing hand edits are preserved.")
        unreal.EditorLevelLibrary.load_level(MAP_PATH)
    else:
        unreal.EditorLevelLibrary.new_level(MAP_PATH)

    # Courtyard, castle hall and crypt wing.
    blockout("Courtyard_Floor", (0, 0, -70), (42, 42, 1.2))
    blockout("North_Wall", (0, 2050, 300), (42, 1, 7))
    blockout("South_Wall", (0, -2050, 300), (42, 1, 7))
    blockout("East_Wall", (2050, 0, 300), (1, 42, 7))
    blockout("West_Wall", (-2050, 0, 300), (1, 42, 7))
    blockout("Castle_Hall_Floor", (0, 900, -30), (18, 12, 0.6))
    blockout("Castle_Hall_BackWall", (0, 1500, 380), (18, 1, 8))
    blockout("Castle_Hall_LeftWall", (-850, 900, 380), (1, 12, 8))
    blockout("Castle_Hall_RightWall", (850, 900, 380), (1, 12, 8))
    blockout("Crypt_Floor", (0, -1150, -30), (15, 9, 0.6))
    blockout("Crypt_BackWall", (0, -1600, 260), (15, 1, 6))
    blockout("Crypt_LeftWall", (-700, -1150, 260), (1, 9, 6))
    blockout("Crypt_RightWall", (700, -1150, 260), (1, 9, 6))

    # Cover breaks sightlines and offers a stealth route.
    for i, (x, y, height) in enumerate([
        (-1250, -400, 170), (-900, 250, 220), (-350, -350, 150),
        (400, -500, 190), (1050, -250, 240), (1350, 600, 180),
        (-1350, 1050, 260), (650, 1150, 190), (0, 300, 120)
    ]):
        blockout("Cover_Ruin_%02d" % i, (x, y, height / 2), (2.2, 1.8, height / 100))

    start = spawn(unreal.PlayerStart, "PlayerStart_Main", (-1500, -1450, 150))
    if start:
        start.set_actor_rotation(unreal.Rotator(0, 35, 0), False)

    spawn(unreal.DirectionalLight, "Slice_Sun", (0, 0, 1600), unreal.Rotator(-35, -30, 0))
    spawn(unreal.SkyLight, "Slice_Sky", (0, 0, 1200))
    spawn(unreal.ExponentialHeightFog, "Slice_Fog", (0, 0, 0))

    checkpoint = spawn(unreal.HKCheckpointActor, "Castle_Checkpoint", (-1250, -1300, 20))
    if checkpoint:
        set_if(checkpoint, "save_slot", "HauntedKingdom_Auto")
        checkpoint_mesh = checkpoint.get_component_by_class(unreal.StaticMeshComponent)
        if checkpoint_mesh:
            checkpoint_mesh.set_static_mesh(unreal.EditorAssetLibrary.load_asset(BASIC_CYLINDER))
            checkpoint_mesh.set_world_scale3d(unreal.Vector(1.2, 1.2, 1.1))
        blockout("Checkpoint_Pedestal", (-1250, -1300, 55), (1.2, 1.2, 1.1), BASIC_CYLINDER, False)

    key = spawn(unreal.HKPickupActor, "Castle_Key_Pickup", (-650, -250, 65))
    if key:
        set_if(key, "item_id", unreal.Name("CastleKey"))
        set_if(key, "amount", 1)
        key_mesh = key.get_component_by_class(unreal.StaticMeshComponent)
        if key_mesh:
            key_mesh.set_static_mesh(unreal.EditorAssetLibrary.load_asset(BASIC_SPHERE))
            key_mesh.set_world_scale3d(unreal.Vector(0.35, 0.35, 0.35))

    gate = spawn(unreal.HKDoorActor, "Locked_Crypt_Gate", (0, -700, 100))
    if gate:
        set_if(gate, "b_locked", True)
        set_if(gate, "key_item_id", unreal.Name("CastleKey"))
        mesh = gate.get_component_by_class(unreal.StaticMeshComponent)
        if mesh:
            mesh.set_static_mesh(unreal.EditorAssetLibrary.load_asset(BASIC_CUBE))
            mesh.set_world_scale3d(unreal.Vector(0.9, 0.15, 2.0))

    puzzle = spawn(unreal.HKSequencePuzzleActor, "Crypt_Rune_Sequence", (0, -1350, 0))
    if puzzle:
        set_if(puzzle, "required_sequence", [
            unreal.Name("Moon"), unreal.Name("Thorn"), unreal.Name("Crown")])
    for label, pos, symbol in [
        ("Rune_Moon", (-450, -1150, 45), "Moon"),
        ("Rune_Thorn", (0, -1150, 45), "Thorn"),
        ("Rune_Crown", (450, -1150, 45), "Crown")
    ]:
        switch = spawn(unreal.HKSequencePuzzleSwitch, label, pos)
        if switch:
            set_if(switch, "puzzle", puzzle)
            set_if(switch, "symbol", unreal.Name(symbol))
            set_if(switch, "prompt", unreal.Text("Activate " + symbol))
            mesh = switch.get_component_by_class(unreal.StaticMeshComponent)
            if mesh:
                mesh.set_static_mesh(unreal.EditorAssetLibrary.load_asset(BASIC_CYLINDER))
                mesh.set_world_scale3d(unreal.Vector(0.55, 0.55, 1.0))

    # Enemy AI discovers these tagged points and follows a closed patrol loop.
    for index, (x, y) in enumerate([(-1100, 700), (1100, 700), (1100, -100), (-1100, -100)]):
        point = spawn(unreal.TargetPoint, "Patrol_Point_%02d" % index, (x, y, 100))
        tag_actor(point, "HKPatrolPoint")

    enemy = spawn(unreal.HKEnemyCharacter, "Courtyard_Stalker", (0, 500, 120))
    if enemy:
        set_if(enemy, "ai_controller_class", unreal.HKEnemyAIController)
        set_if(enemy, "auto_possess_ai", unreal.AutoPossessAI.PLACED_IN_WORLD_OR_SPAWNED)

    trap = spawn(unreal.HKDamageTrap, "Crypt_Floor_Trap", (0, -950, 15))
    if trap:
        set_if(trap, "damage", 15.0)
        set_if(trap, "reset_seconds", 3.0)

    nav = spawn(unreal.NavMeshBoundsVolume, "Slice_NavMeshBounds", (0, 0, 200))
    if nav:
        nav.set_actor_scale3d(unreal.Vector(45, 45, 8))

    unreal.EditorLevelLibrary.save_current_level()
    log("Vertical-slice map authored and saved at " + MAP_PATH)
    log("Next: build UE 5.9 C++; rebuild navigation; press Play; test E interactions and AI patrol.")
    return True


if __name__ == "__main__":
    main()
