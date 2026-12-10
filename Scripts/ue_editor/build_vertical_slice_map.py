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
        tags = list(actor.tags)
        tags.append(unreal.Name("HKVerticalSliceGenerated"))
        actor.tags = tags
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



def ensure_bat_habitat_profile():
    """Create an editable default Bat habitat Data Asset when it does not exist."""
    asset_path = "/Game/HauntedKingdom/Data/Wildlife/DA_Habitat_Bat"
    unreal.EditorAssetLibrary.make_directory("/Game/HauntedKingdom/Data/Wildlife")
    profile = unreal.EditorAssetLibrary.load_asset(asset_path)
    created = False
    if not profile:
        try:
            factory = unreal.DataAssetFactory()
            tools = unreal.AssetToolsHelpers.get_asset_tools()
            profile = tools.create_asset(
                "DA_Habitat_Bat", "/Game/HauntedKingdom/Data/Wildlife",
                unreal.HKWildlifeHabitatProfile, factory)
            created = bool(profile)
        except Exception as exc:
            log("Could not create Bat habitat Data Asset: " + str(exc))
            return None
    if profile and created:
        for key, value in [
            ("species_id", unreal.Name("Bat")),
            ("preferred_moisture", 0.62),
            ("moisture_tolerance", 0.38),
            ("preferred_canopy", 0.68),
            ("canopy_tolerance", 0.4),
            ("preferred_temperature_c", 12.0),
            ("temperature_tolerance_c", 17.0),
            ("maximum_corruption", 0.58),
            ("maximum_danger", 0.42),
            ("maximum_human_disturbance", 0.38),
            ("minimum_vegetation_health", 0.25),
            ("nocturnal_preference", 0.96),
            ("rain_tolerance", 0.72)
        ]:
            set_if(profile, key, value)
        unreal.EditorAssetLibrary.save_asset(asset_path)
    elif profile:
        log("Using existing Bat habitat profile without overwriting designer tuning.")
    return profile


def bind_imported_bat_appearance(director):
    """Bind the first imported skeletal mesh and best-effort named animation clips."""
    imported_root = "/Game/ThirdParty/Bats/Imported"
    if not unreal.EditorAssetLibrary.does_directory_exist(imported_root):
        log("Bat assets are not imported yet; assign appearance assets after running import_bat_assets.py.")
        return
    mesh = None
    clips = {}
    for object_path in unreal.EditorAssetLibrary.list_assets(imported_root, recursive=True, include_folder=False):
        asset = unreal.EditorAssetLibrary.load_asset(object_path)
        if not asset:
            continue
        class_name = asset.get_class().get_name()
        asset_name = asset.get_name().lower()
        if class_name == "SkeletalMesh" and mesh is None:
            mesh = asset
        elif class_name == "AnimSequence":
            for key, terms in {
                "hanging_animation": ("hang", "hanging"),
                "perched_animation": ("perch", "idle"),
                "takeoff_animation": ("takeoff", "take_off"),
                "flight_animation": ("fly", "flight"),
                "landing_animation": ("land", "landing"),
                "grooming_animation": ("groom",)
            }.items():
                if key not in clips and any(term in asset_name for term in terms):
                    clips[key] = asset
    if mesh:
        set_if(director, "bat_skeletal_mesh", mesh)
        log("Bound imported bat skeletal mesh: " + mesh.get_name())
    else:
        log("No imported bat SkeletalMesh found; colony actors will need a mesh assigned.")
    for key, asset in clips.items():
        set_if(director, key, asset)
        log("Bound bat animation {}: {}".format(key, asset.get_name()))
    if not clips:
        log("No named bat animation sequences found; assign clips manually if the importer produced them.")


def main():
    unreal.EditorAssetLibrary.make_directory("/Game/Maps")
    if unreal.EditorAssetLibrary.does_asset_exist(MAP_PATH):
        log("Map already exists; opening it so existing hand edits are preserved.")
        unreal.EditorLevelLibrary.load_level(MAP_PATH)
    else:
        unreal.EditorLevelLibrary.new_level(MAP_PATH)

    # Make reruns safe: remove only actors generated by this script, preserving
    # any hand-authored actors the level designer has added to the map.
    for existing in list(unreal.EditorLevelLibrary.get_all_level_actors()):
        if existing and existing.actor_has_tag(unreal.Name("HKVerticalSliceGenerated")):
            unreal.EditorLevelLibrary.destroy_actor(existing)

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

    drainage = spawn(unreal.HKCastleDrainageOutlet, "Crypt_Sump_Drainage", (0, -1510, 20))
    if drainage:
        set_if(drainage, "capture_radius_cm", 720.0)
        set_if(drainage, "pump_rate_per_step", 0.04)
        set_if(drainage, "redirect_fraction", 0.95)
        set_if(drainage, "outlet_offset", unreal.Vector(1450, 0, -180))
        set_if(drainage, "outlet_direction", unreal.Vector(1, 0, 0))

    # Habitat and roost authoring connects the crypt/castle to the living-world
    # systems. The Data Asset is editable and can be tuned after generation.
    bat_profile = ensure_bat_habitat_profile()
    habitat = spawn(unreal.HKWildlifeHabitatRegion, "CastleForest_Bat_Habitat", (0, 2250, 0))
    if habitat:
        set_if(habitat, "biome_id", unreal.Name("TemperateForest"))
        set_if(habitat, "bounds_extent", unreal.Vector(5000, 3200, 1400))
        if bat_profile:
            set_if(habitat, "profiles", [bat_profile])

    roost = spawn(unreal.HKBatRoostActor, "Crypt_Ceiling_Bat_Roost", (0, -1350, 650))
    if roost:
        set_if(roost, "slot_count", 24)
        set_if(roost, "stable_seed", 1709)
        set_if(roost, "b_sheltered_from_rain", True)
        set_if(roost, "b_inside_castle", True)

    colony_director = spawn(unreal.HKBatColonyDirector, "Castle_Bat_Colony_Director", (0, 0, 0))
    if colony_director:
        set_if(colony_director, "desired_population", 24)
        set_if(colony_director, "random_seed", 1709)
        set_if(colony_director, "habitat_species_id", unreal.Name("Bat"))
        set_if(colony_director, "habitat_biome_id", unreal.Name("TemperateForest"))
        bind_imported_bat_appearance(colony_director)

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
