"""Author advanced, native UE 5.9 PCG graphs for Haunted Kingdom.

Run from Unreal Editor: Tools > Execute Python Script.
Creates a separate advanced graph library under /Game/HauntedKingdom/PCG_Advanced.
It deliberately does not overwrite the original PCG library.

This is real PCG graph authoring: surface sampling, density filtering,
seeded selection, point transforms, weighted mesh spawning and spline sampling.
It does not fabricate production meshes, Landscape assets or .uasset files
outside the Unreal Editor.
"""
import unreal

ROOT = "/Game/HauntedKingdom/PCG_Advanced"
ASSET_ROOTS = [
    "/Game/ThirdParty/Kenney",
    "/Game/ThirdParty/Bats/Imported",
    "/Game/Environment",
    "/Game/HauntedKingdom/Environment",
]
MAX_MESHES_PER_LAYER = 64
REBUILD_EXISTING = False
BASE_SEED = 73129

BIOMES = [
    ("Darkwood", ("pine", "fir", "spruce", "tree", "forest", "log", "stump", "mushroom", "rock", "stone", "fern", "bush", "root")),
    ("Swamp", ("swamp", "willow", "dead", "root", "reed", "mud", "rock", "stone", "mushroom", "stump", "log", "bush")),
    ("DeadOrchard", ("orchard", "dead", "tree", "branch", "root", "rock", "stone", "pumpkin", "log", "fence")),
    ("PumpkinFields", ("pumpkin", "hay", "fence", "crate", "barrel", "tree", "rock", "straw", "scarecrow", "cart")),
    ("Graveyard", ("grave", "tomb", "coffin", "stone", "statue", "dead", "tree", "fence", "crypt", "candle")),
    ("CastleExterior", ("castle", "wall", "stone", "pillar", "arch", "ruin", "rock", "debris", "torch", "lantern", "banner")),
    ("CastleInterior", ("interior", "throne", "chair", "table", "candle", "chandelier", "banner", "armor", "book", "shelf", "rubble")),
    ("Crypt", ("crypt", "tomb", "coffin", "bone", "skull", "candle", "stone", "pillar", "urn", "rubble")),
    ("CaveSystem", ("cave", "stalagmite", "stalactite", "rock", "crystal", "mushroom", "root", "debris")),
    ("Village", ("house", "village", "well", "cart", "fence", "barrel", "crate", "hay", "wood", "lantern", "market")),
]

# Each layer is a separate PCG branch. Density is points/m^2; spacing is the
# approximate point footprint, not a hard minimum-distance guarantee.
LAYERS = [
    {"name": "HeroMass", "tokens": ("tower", "large", "castle", "wall", "crypt", "house", "tree", "pillar"),
     "density": 0.0018, "spacing": 1700.0, "ratio": 0.90, "scale": (0.88, 1.18), "yaw": 180.0},
    {"name": "CanopyStructure", "tokens": ("tree", "pine", "fir", "willow", "dead", "arch", "statue", "grave"),
     "density": 0.0042, "spacing": 1050.0, "ratio": 0.86, "scale": (0.78, 1.32), "yaw": 180.0},
    {"name": "Midstory", "tokens": ("bush", "fern", "root", "reed", "pumpkin", "grave", "fence", "barrel", "crate", "mushroom", "rock", "stump", "candle"),
     "density": 0.018, "spacing": 520.0, "ratio": 0.76, "scale": (0.68, 1.42), "yaw": 180.0},
    {"name": "GroundMicrodetail", "tokens": ("stone", "rock", "log", "debris", "grass", "flower", "mushroom", "straw", "branch", "bone", "rubble"),
     "density": 0.038, "spacing": 260.0, "ratio": 0.60, "scale": (0.48, 1.55), "yaw": 180.0},
]

SPLINE_FAMILIES = [
    ("Road", ("road", "path", "cobble", "stone", "dirt", "debris", "lantern")),
    ("CastleWall", ("wall", "pillar", "arch", "battlement", "stone", "torch", "banner")),
    ("Fence", ("fence", "rail", "post", "gate", "wood")),
    ("Bridge", ("bridge", "plank", "wood", "stone", "rail", "rope")),
    ("Riverbank", ("reed", "rock", "stone", "root", "mushroom", "log")),
]

def log(message):
    unreal.log("[HK Advanced PCG] " + str(message))

def safe_set(obj, prop, value):
    try:
        obj.set_editor_property(prop, value)
        return True
    except Exception as exc:
        log("Property '%s' unavailable on %s: %s" % (prop, type(obj).__name__, exc))
        return False

def pin_name(node, direction, fallback):
    try:
        pins = node.get_editor_property(direction)
        if pins:
            label = pins[0].get_editor_property("label")
            return str(label) if label else fallback
    except Exception:
        pass
    return fallback

def connect(graph, source, target, source_pin="Out", target_pin="In"):
    graph.add_edge(source, pin_name(source, "output_pins", source_pin),
                   target, pin_name(target, "input_pins", target_pin))

def ensure_directory(path):
    if not unreal.EditorAssetLibrary.does_directory_exist(path):
        unreal.EditorAssetLibrary.make_directory(path)

def find_meshes(tokens):
    wanted = tuple(t.lower() for t in tokens)
    found = {}
    scanned = 0
    for root in ASSET_ROOTS:
        try:
            paths = unreal.EditorAssetLibrary.list_assets(root, recursive=True, include_folder=False)
        except Exception:
            paths = []
        for path in paths:
            scanned += 1
            leaf = path.rsplit("/", 1)[-1]
            if "." not in leaf:
                continue
            name = leaf.split(".")[0].lower()
            if not any(token in name for token in wanted):
                continue
            try:
                asset = unreal.load_asset(path)
                if isinstance(asset, unreal.StaticMesh):
                    found[asset.get_path_name()] = asset
            except Exception as exc:
                log("Could not load candidate %s: %s" % (path, exc))
    meshes = [found[key] for key in sorted(found)]
    return meshes[:MAX_MESHES_PER_LAYER], scanned

def choose_meshes(biome_tokens, layer_tokens):
    # Prefer the intersection (e.g. swamp + tree); fall back to the biome
    # vocabulary, then to the layer vocabulary. This avoids empty graphs while
    # still making biome-specific assets win when present.
    candidates, scanned = find_meshes(tuple(set(biome_tokens).intersection(layer_tokens)))
    if not candidates:
        candidates, _ = find_meshes(biome_tokens)
    if not candidates:
        candidates, _ = find_meshes(layer_tokens)
    return candidates, scanned

def configure_spawner(settings, meshes, seed):
    if not meshes:
        log("WARNING: no matching Static Mesh assets; branch will be structurally present but visually empty.")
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
            if safe_set(descriptor, "static_mesh", mesh):
                safe_set(entry, "descriptor", descriptor)
                entries.append(entry)
        selector.set_editor_property("mesh_entries", entries)
        safe_set(settings, "mesh_selector_parameters", selector)
        return len(entries)
    except Exception as exc:
        log("Weighted selector API unavailable (%s); trying legacy selector." % exc)
    try:
        settings.set_editor_property(
            "meshes",
            [unreal.PCGStaticMeshSpawnerEntry(weight=1.0, mesh=mesh) for mesh in meshes]
        )
        return len(meshes)
    except Exception as exc:
        log("Legacy mesh selector also unavailable: %s" % exc)
        return 0

def add_surface_layer(graph, input_node, merge_node, biome_name, biome_tokens, layer, index, seed):
    # Layer vocabulary is intersected with biome tokens first, with safe
    # fallback in choose_meshes. The graph uses independent branches so each
    # ecological scale can be tuned without changing the others.
    meshes, scanned = choose_meshes(biome_tokens, layer["tokens"])
    y = index * 330

    sampler_node, sampler = graph.add_node_of_type(unreal.PCGSurfaceSamplerSettings)
    safe_set(sampler, "points_per_squared_meter", layer["density"])
    safe_set(sampler, "point_extents", unreal.Vector(layer["spacing"] * 0.5,
                                                      layer["spacing"] * 0.5, 220.0))
    safe_set(sampler, "looseness", 0.85)
    safe_set(sampler, "apply_density_to_points", True)
    safe_set(sampler, "seed", seed)
    sampler_node.set_node_position(-900, y)
    connect(graph, input_node, sampler_node)

    density_node, density = graph.add_node_of_type(unreal.PCGDensityFilterSettings)
    density_node.set_node_position(-620, y)
    connect(graph, sampler_node, density_node)

    previous = density_node
    select_cls = getattr(unreal, "PCGSelectPointsSettings", None)
    if select_cls:
        select_node, selector = graph.add_node_of_type(select_cls)
        safe_set(selector, "ratio", layer["ratio"])
        safe_set(selector, "seed", seed + 17)
        select_node.set_node_position(-350, y)
        connect(graph, previous, select_node)
        previous = select_node

    transform_node, transform = graph.add_node_of_type(unreal.PCGTransformPointsSettings)
    safe_set(transform, "rotation_min", unreal.Rotator(0.0, -layer["yaw"], 0.0))
    safe_set(transform, "rotation_max", unreal.Rotator(0.0, layer["yaw"], 0.0))
    safe_set(transform, "scale_min", unreal.Vector(layer["scale"][0], layer["scale"][0], layer["scale"][0]))
    safe_set(transform, "scale_max", unreal.Vector(layer["scale"][1], layer["scale"][1], layer["scale"][1]))
    safe_set(transform, "uniform_scale", True)
    safe_set(transform, "seed", seed + 31)
    transform_node.set_node_position(-80, y)
    connect(graph, previous, transform_node)

    spawner_node, spawner = graph.add_node_of_type(unreal.PCGStaticMeshSpawnerSettings)
    count = configure_spawner(spawner, meshes, seed + 101)
    spawner_node.set_node_position(220, y)
    connect(graph, transform_node, spawner_node)
    connect(graph, spawner_node, merge_node)
    log("%s / %s: %d meshes; scanned %d asset paths" %
        (biome_name, layer["name"], count, scanned))
    return count

def create_graph(name, category, description):
    path = ROOT + "/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        if not REBUILD_EXISTING:
            log("Keeping existing graph (non-destructive mode): " + path)
            return unreal.load_asset(path), False
        unreal.EditorAssetLibrary.delete_asset(path)
    graph = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        name, ROOT, unreal.PCGGraph, unreal.PCGGraphFactory())
    if not graph:
        raise RuntimeError("PCGGraphFactory failed for " + path)
    safe_set(graph, "category", category)
    safe_set(graph, "description", description)
    safe_set(graph, "use_hierarchical_generation", True)
    return graph, True

def build_biome_graph(name, tokens, index):
    graph_name = "PCG_ADV_" + name
    graph, created = create_graph(
        graph_name, "Haunted Kingdom/Advanced Biomes/" + name,
        "Four-scale seeded PCG biome: hero mass, canopy/structure, midstory and ground microdetail.")
    if not created:
        return
    input_node, output_node = graph.get_input_node(), graph.get_output_node()
    merge_cls = getattr(unreal, "PCGMergeSettings", None)
    if not input_node or not output_node or not merge_cls:
        raise RuntimeError("Required PCG graph input/output/merge API missing for " + name)
    merge_node, _ = graph.add_node_of_type(merge_cls)
    merge_node.set_node_position(570, 480)
    connect(graph, merge_node, output_node)
    total = 0
    for layer_index, layer in enumerate(LAYERS):
        total += add_surface_layer(
            graph, input_node, merge_node, name, tokens, layer,
            layer_index, BASE_SEED + index * 7919 + layer_index * 1013)
    graph.force_notification_for_editor()
    unreal.EditorAssetLibrary.save_loaded_asset(graph)
    log("Saved %s with %d configured mesh references." % (ROOT + "/" + graph_name, total))

def build_spline_graph(name, tokens, index):
    graph_name = "PCG_ADV_Spline_" + name
    graph, created = create_graph(
        graph_name, "Haunted Kingdom/Advanced Infrastructure/" + name,
        "Spline-driven PCG distribution for modular " + name.lower() +
        " dressing. Use a dedicated spline/component per asset family.")
    if not created:
        return
    input_node, output_node = graph.get_input_node(), graph.get_output_node()
    spline_cls = getattr(unreal, "PCGSplineSamplerSettings", None)
    if not input_node or not output_node or not spline_cls:
        log("Spline sampler API unavailable; skipping " + graph_name)
        unreal.EditorAssetLibrary.delete_asset(ROOT + "/" + graph_name)
        return
    sampler_node, sampler = graph.add_node_of_type(spline_cls)
    sampler_node.set_node_position(-500, 0)
    connect(graph, input_node, sampler_node)
    transform_node, transform = graph.add_node_of_type(unreal.PCGTransformPointsSettings)
    safe_set(transform, "rotation_min", unreal.Rotator(0.0, -3.0, 0.0))
    safe_set(transform, "rotation_max", unreal.Rotator(0.0, 3.0, 0.0))
    safe_set(transform, "scale_min", unreal.Vector(0.94, 0.94, 0.94))
    safe_set(transform, "scale_max", unreal.Vector(1.06, 1.06, 1.06))
    safe_set(transform, "uniform_scale", True)
    safe_set(transform, "seed", BASE_SEED + index * 97)
    transform_node.set_node_position(-180, 0)
    connect(graph, sampler_node, transform_node)
    meshes, _ = find_meshes(tokens)
    spawner_node, spawner = graph.add_node_of_type(unreal.PCGStaticMeshSpawnerSettings)
    count = configure_spawner(spawner, meshes, BASE_SEED + index * 97 + 1)
    spawner_node.set_node_position(160, 0)
    connect(graph, transform_node, spawner_node)
    connect(graph, spawner_node, output_node)
    graph.force_notification_for_editor()
    unreal.EditorAssetLibrary.save_loaded_asset(graph)
    log("Saved spline graph %s with %d mesh references." % (graph_name, count))

def main():
    ensure_directory(ROOT)
    total = 0
    for index, (name, tokens) in enumerate(BIOMES):
        build_biome_graph(name, tokens, index)
        total += 1
    for index, (name, tokens) in enumerate(SPLINE_FAMILIES):
        build_spline_graph(name, tokens, index)
        total += 1
    unreal.EditorAssetLibrary.save_directory(ROOT, only_if_is_dirty=False, recursive=True)
    log("Advanced PCG authoring pass complete: %d graph recipes processed under %s." % (total, ROOT))
    log("IMPORTANT: inspect Output Log, assign graphs to bounded biome actors, and validate in a small PIE test.")
    log("PCG graphs distribute assets; they do not create finished meshes, sculpt a Landscape, or author collision/animation.")

if __name__ == "__main__":
    main()
