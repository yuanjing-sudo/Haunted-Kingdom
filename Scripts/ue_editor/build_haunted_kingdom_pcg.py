"""Build layered, seeded Unreal PCG biome graphs for Haunted Kingdom.

Run in UE 5.9 Editor: Tools > Execute Python Script.
Creates six native PCG graph assets. Each graph has three independent
ecological/prop-density layers which are merged before graph output:
  1) canopy / large landmarks
  2) mid-story / structural dressing
  3) ground cover / small clutter

The graph assets are created by the UE Editor Python API; this script must be
run inside the target UE project. It never downloads or embeds third-party art.
"""
import unreal

ROOT = "/Game/HauntedKingdom/PCG"
ASSET_ROOTS = ["/Game/ThirdParty/Kenney", "/Game/Environment"]
MAX_MESHES_PER_BRANCH = 32

# Biome-specific keyword filters keep the visual language coherent.
BIOMES = [
    ("Darkwood", ("tree", "pine", "fir", "forest", "log", "stump", "mushroom", "rock", "stone", "fern", "bush")),
    ("Swamp", ("tree", "dead", "root", "rock", "stone", "mushroom", "reed", "stump", "log", "bush")),
    ("DeadOrchard", ("tree", "dead", "branch", "root", "rock", "stone", "pumpkin", "log")),
    ("PumpkinFields", ("pumpkin", "hay", "fence", "crate", "barrel", "tree", "rock", "straw")),
    ("Graveyard", ("grave", "tomb", "stone", "statue", "dead", "tree", "fence", "crypt")),
    ("CastleExterior", ("castle", "wall", "stone", "pillar", "arch", "ruin", "rock", "debris", "torch", "lantern")),
]

# Density is deliberately layered rather than scattering every mesh at one rate.
LAYERS = [
    {"name": "Canopy", "tokens": ("tree", "pine", "fir", "tower", "statue", "pillar", "large", "crypt", "castle", "wall"),
     "density": 0.0045, "spacing": 1150.0, "ratio": 0.92, "scale": (0.82, 1.28), "yaw": 180.0},
    {"name": "Midstory", "tokens": ("bush", "fern", "root", "reed", "pumpkin", "grave", "fence", "barrel", "crate", "mushroom", "rock", "stump"),
     "density": 0.018, "spacing": 560.0, "ratio": 0.78, "scale": (0.72, 1.42), "yaw": 180.0},
    {"name": "GroundCover", "tokens": ("stone", "rock", "log", "debris", "grass", "flower", "mushroom", "straw", "branch", "small"),
     "density": 0.032, "spacing": 300.0, "ratio": 0.62, "scale": (0.55, 1.65), "yaw": 180.0},
]

def log(message):
    unreal.log("[HauntedKingdom PCG] " + str(message))

def safe_set(obj, prop, value):
    try:
        obj.set_editor_property(prop, value)
        return True
    except Exception as exc:
        log("Optional property %s unavailable: %s" % (prop, exc))
        return False

def get_pin_name(pin, fallback):
    try:
        label = pin.get_editor_property("label")
        if label:
            return str(label)
    except Exception:
        pass
    return fallback

def first_pin(node, direction, fallback):
    try:
        pins = node.get_editor_property(direction)
        if pins:
            return get_pin_name(pins[0], fallback)
    except Exception:
        pass
    return fallback

def connect(graph, source, target, source_pin="Out", target_pin="In"):
    graph.add_edge(
        source, first_pin(source, "output_pins", source_pin),
        target, first_pin(target, "input_pins", target_pin)
    )

def discover_meshes(biome_tokens, layer_tokens):
    tokens = tuple(set(biome_tokens).intersection(set(layer_tokens)))
    # If a biome has no exact overlap, allow layer tokens; still never select
    # every asset indiscriminately.
    if not tokens:
        tokens = layer_tokens
    found = {}
    for root in ASSET_ROOTS:
        try:
            paths = unreal.EditorAssetLibrary.list_assets(root, recursive=True, include_folder=False)
        except Exception:
            paths = []
        for path in paths:
            if "." not in path.rsplit("/", 1)[-1]:
                continue
            name = path.rsplit("/", 1)[-1].split(".")[0].lower()
            if not any(token in name for token in tokens):
                continue
            try:
                asset = unreal.load_asset(path)
                if isinstance(asset, unreal.StaticMesh):
                    found[asset.get_path_name()] = asset
            except Exception:
                pass
    return [found[key] for key in sorted(found)][:MAX_MESHES_PER_BRANCH]

def configure_weighted_spawner(settings, meshes, seed):
    if not meshes:
        log("This layer has no matching imported meshes; its spawner remains empty until assets are imported.")
        return 0
    safe_set(settings, "seed", seed)
    safe_set(settings, "allow_merge_different_data_in_same_instanced_components", True)
    try:
        settings.set_mesh_selector_type(unreal.PCGMeshSelectorWeighted)
        selector = settings.get_editor_property("mesh_selector_parameters")
        entries = []
        for mesh in meshes:
            entry = unreal.PCGMeshSelectorWeightedEntry(weight=1.0)
            descriptor = entry.get_editor_property("descriptor")
            if not safe_set(descriptor, "static_mesh", mesh):
                continue
            safe_set(entry, "descriptor", descriptor)
            entries.append(entry)
        selector.set_editor_property("mesh_entries", entries)
        safe_set(settings, "mesh_selector_parameters", selector)
        return len(entries)
    except Exception as exc:
        log("Weighted selector API unavailable (%s); trying legacy mesh entries." % exc)
    try:
        entries = [unreal.PCGStaticMeshSpawnerEntry(weight=1.0, mesh=mesh) for mesh in meshes]
        settings.set_editor_property("meshes", entries)
        return len(entries)
    except Exception as exc:
        log("Legacy mesh selector unavailable: %s" % exc)
        return 0

def add_layer_branch(graph, input_node, output_merge, biome_name, biome_tokens, layer, layer_index, seed):
    layer_tokens = tuple(set(biome_tokens).union(set(layer["tokens"])))
    meshes = discover_meshes(biome_tokens, layer["tokens"])
    sampler_node, sampler = graph.add_node_of_type(unreal.PCGSurfaceSamplerSettings)
    safe_set(sampler, "points_per_squared_meter", layer["density"])
    safe_set(sampler, "point_extents", unreal.Vector(layer["spacing"] * 0.5, layer["spacing"] * 0.5, 180.0))
    safe_set(sampler, "looseness", 0.9)
    safe_set(sampler, "apply_density_to_points", True)
    sampler_node.set_node_position(-760, layer_index * 300)
    connect(graph, input_node, sampler_node)

    density_node, density_settings = graph.add_node_of_type(unreal.PCGDensityFilterSettings)
    density_node.set_node_position(-500, layer_index * 300)
    connect(graph, sampler_node, density_node)

    select_cls = getattr(unreal, "PCGSelectPointsSettings", None)
    previous = density_node
    if select_cls:
        select_node, select_settings = graph.add_node_of_type(select_cls)
        safe_set(select_settings, "ratio", layer["ratio"])
        safe_set(select_settings, "seed", seed + 17)
        select_node.set_node_position(-250, layer_index * 300)
        connect(graph, density_node, select_node)
        previous = select_node

    transform_node, transform = graph.add_node_of_type(unreal.PCGTransformPointsSettings)
    safe_set(transform, "rotation_min", unreal.Rotator(0.0, -layer["yaw"], 0.0))
    safe_set(transform, "rotation_max", unreal.Rotator(0.0, layer["yaw"], 0.0))
    safe_set(transform, "scale_min", unreal.Vector(layer["scale"][0], layer["scale"][0], layer["scale"][0]))
    safe_set(transform, "scale_max", unreal.Vector(layer["scale"][1], layer["scale"][1], layer["scale"][1]))
    safe_set(transform, "uniform_scale", True)
    safe_set(transform, "seed", seed + 31)
    transform_node.set_node_position(20, layer_index * 300)
    connect(graph, previous, transform_node)

    spawner_node, spawner = graph.add_node_of_type(unreal.PCGStaticMeshSpawnerSettings)
    mesh_count = configure_weighted_spawner(spawner, meshes, seed + 101)
    spawner_node.set_node_position(300, layer_index * 300)
    connect(graph, transform_node, spawner_node)
    connect(graph, spawner_node, output_merge)
    log("%s / %s: %d selected meshes" % (biome_name, layer["name"], mesh_count))
    return mesh_count

def make_graph(asset_name, biome_name, biome_tokens, seed):
    asset_path = ROOT + "/" + asset_name
    if unreal.EditorAssetLibrary.does_asset_exist(asset_path):
        unreal.EditorAssetLibrary.delete_asset(asset_path)

    graph = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        asset_name, ROOT, unreal.PCGGraph, unreal.PCGGraphFactory()
    )
    if not graph:
        raise RuntimeError("Could not create PCG graph " + asset_path)
    safe_set(graph, "category", "Haunted Kingdom/Biomes/" + biome_name)
    safe_set(graph, "description",
             "Three-layer procedural biome: canopy, midstory and ground cover. "
             "Seeded selection, transform variation and weighted mesh spawning.")
    safe_set(graph, "use_hierarchical_generation", True)

    input_node = graph.get_input_node()
    output_node = graph.get_output_node()
    if not input_node or not output_node:
        raise RuntimeError("PCG graph input/output nodes are unavailable.")

    merge_cls = getattr(unreal, "PCGMergeSettings", None)
    if not merge_cls:
        log("PCGMergeSettings is not exposed by this editor build; using one compatible legacy branch.")
        layer = LAYERS[1]
        sampler_node, sampler = graph.add_node_of_type(unreal.PCGSurfaceSamplerSettings)
        safe_set(sampler, "points_per_squared_meter", layer["density"])
        safe_set(sampler, "point_extents", unreal.Vector(layer["spacing"] * 0.5, layer["spacing"] * 0.5, 180.0))
        sampler_node.set_node_position(-500, 0)
        connect(graph, input_node, sampler_node)
        density_node, _ = graph.add_node_of_type(unreal.PCGDensityFilterSettings)
        density_node.set_node_position(-200, 0)
        connect(graph, sampler_node, density_node)
        transform_node, transform = graph.add_node_of_type(unreal.PCGTransformPointsSettings)
        safe_set(transform, "rotation_min", unreal.Rotator(0.0, -180.0, 0.0))
        safe_set(transform, "rotation_max", unreal.Rotator(0.0, 180.0, 0.0))
        safe_set(transform, "scale_min", unreal.Vector(0.7, 0.7, 0.7))
        safe_set(transform, "scale_max", unreal.Vector(1.4, 1.4, 1.4))
        safe_set(transform, "uniform_scale", True)
        transform_node.set_node_position(80, 0)
        connect(graph, density_node, transform_node)
        spawner_node, spawner = graph.add_node_of_type(unreal.PCGStaticMeshSpawnerSettings)
        configure_weighted_spawner(spawner, discover_meshes(biome_tokens, LAYERS[1]["tokens"]), seed)
        spawner_node.set_node_position(360, 0)
        connect(graph, transform_node, spawner_node)
        connect(graph, spawner_node, output_node)
    else:
        merge_node, _ = graph.add_node_of_type(merge_cls)
        merge_node.set_node_position(650, 0)
        connect(graph, merge_node, output_node)
        total = 0
        for index, layer in enumerate(LAYERS):
            total += add_layer_branch(
                graph, input_node, merge_node, biome_name, biome_tokens,
                layer, index, seed + index * 7919
            )
        log("%s total weighted mesh references: %d" % (biome_name, total))

    graph.force_notification_for_editor()
    unreal.EditorAssetLibrary.save_loaded_asset(graph)
    log("Saved " + asset_path)
    return graph


def make_spline_dressing_graph():
    """Create a reusable spline-driven graph for walls, fences and path dressing.

    Feed spline data to this graph through a PCG component/input. The spline
    sampler turns the path into points; transform variation prevents perfectly
    mechanical repetition; weighted spawning chooses imported modular pieces.
    """
    asset_name = "PCG_Spline_Dressing"
    asset_path = ROOT + "/" + asset_name
    if unreal.EditorAssetLibrary.does_asset_exist(asset_path):
        unreal.EditorAssetLibrary.delete_asset(asset_path)
    graph = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        asset_name, ROOT, unreal.PCGGraph, unreal.PCGGraphFactory()
    )
    if not graph:
        raise RuntimeError("Could not create " + asset_path)
    safe_set(graph, "category", "Haunted Kingdom/Infrastructure")
    safe_set(graph, "description",
             "Spline-driven modular dressing for castle walls, fences, paths and bridges.")
    safe_set(graph, "use_hierarchical_generation", True)
    input_node = graph.get_input_node()
    output_node = graph.get_output_node()

    spline_cls = getattr(unreal, "PCGSplineSamplerSettings", None)
    if not spline_cls:
        log("PCGSplineSamplerSettings is unavailable; skipping spline graph.")
        unreal.EditorAssetLibrary.delete_asset(asset_path)
        return None

    sampler_node, sampler = graph.add_node_of_type(spline_cls)
    sampler_node.set_node_position(-420, 0)
    connect(graph, input_node, sampler_node)

    transform_node, transform = graph.add_node_of_type(unreal.PCGTransformPointsSettings)
    safe_set(transform, "rotation_min", unreal.Rotator(0.0, -4.0, 0.0))
    safe_set(transform, "rotation_max", unreal.Rotator(0.0, 4.0, 0.0))
    safe_set(transform, "scale_min", unreal.Vector(0.94, 0.94, 0.94))
    safe_set(transform, "scale_max", unreal.Vector(1.06, 1.06, 1.06))
    safe_set(transform, "uniform_scale", True)
    safe_set(transform, "seed", 92831)
    transform_node.set_node_position(-100, 0)
    connect(graph, sampler_node, transform_node)

    spawner_node, spawner = graph.add_node_of_type(unreal.PCGStaticMeshSpawnerSettings)
    infrastructure_tokens = ("fence", "wall", "pillar", "arch", "stone", "torch", "lantern", "bridge", "rail")
    meshes = discover_meshes(infrastructure_tokens, infrastructure_tokens)
    count = configure_weighted_spawner(spawner, meshes, 92831)
    spawner_node.set_node_position(220, 0)
    connect(graph, transform_node, spawner_node)
    connect(graph, spawner_node, output_node)
    graph.force_notification_for_editor()
    unreal.EditorAssetLibrary.save_loaded_asset(graph)
    log("Spline dressing graph saved with %d mesh choices: %s" % (count, asset_path))
    return graph

def main():
    if not unreal.EditorAssetLibrary.does_directory_exist(ROOT):
        unreal.EditorAssetLibrary.make_directory(ROOT)
    for index, (name, tokens) in enumerate(BIOMES):
        make_graph("PCG_" + name, name, tokens, 73129 + index * 7919)
    make_spline_dressing_graph()
    unreal.EditorAssetLibrary.save_directory(ROOT, only_if_is_dirty=False, recursive=True)
    log("Six layered biome graphs created. Assign them to bounded HKBiomeRegionActor instances and generate.")

if __name__ == "__main__":
    main()
