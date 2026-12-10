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

 
# Landscape layer names must match the Layer Info names authored on the target
# Landscape. Missing/unpainted layers are treated as a setup issue, not silently
# guessed from a biome name.
LANDSCAPE_LAYER_BY_BIOME = {
    "Darkwood": "ForestSoil",
    "Swamp": "WetMud",
    "DeadOrchard": "DeadGrass",
    "PumpkinFields": "DeadGrass",
    "Graveyard": "CorruptedGround",
    "CastleExterior": "Stone",
    "CastleInterior": "Stone",
    "Crypt": "Stone",
    "CaveSystem": "Stone",
    "Village": "ForestSoil",
}

CLUSTER_RECIPES = [
    ("RootTangle", ("root", "branch", "log", "stump"), (0.78, 1.28)),
    ("RubblePile", ("rubble", "debris", "stone", "brick"), (0.72, 1.36)),
    ("MushroomPatch", ("mushroom", "fungus", "fern", "moss"), (0.65, 1.45)),
    ("GraveScatter", ("grave", "tomb", "stone", "candle"), (0.82, 1.18)),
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
    """Resolve a requested pin by label; fall back to the first available pin."""
    try:
        pins = node.get_editor_property(direction)
        wanted = str(fallback).lower()
        labels = []
        for pin in pins:
            try:
                label = str(pin.get_editor_property("label"))
                labels.append(label)
                if label.lower() == wanted or wanted in label.lower():
                    return label
            except Exception:
                continue
        return labels[0] if labels else fallback
    except Exception:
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


def set_first_supported(obj, properties, value):
    for prop in properties:
        try:
            obj.set_editor_property(prop, value)
            return prop
        except Exception:
            continue
    log("None of the optional properties %s are exposed on %s" %
        (properties, type(obj).__name__))
    return None

def make_landscape_source(graph, input_node, y):
    """Prefer native Landscape data with layer-weight metadata; retain a
    bounded graph-input fallback for mesh/spline test surfaces."""
    cls = getattr(unreal, "PCGGetLandscapeSettings", None)
    if not cls:
        log("PCGGetLandscapeSettings is unavailable; using graph input surface.")
        return input_node
    try:
        node, settings = graph.add_node_of_type(cls)
        set_first_supported(settings, ("components_must_overlap_self",), True)
        props = unreal.PCGLandscapeDataProps(get_layer_weights=True)
        safe_set(settings, "sampling_properties", props)
        node.set_node_position(-1200, y)
        connect(graph, input_node, node)
        log("Landscape source enabled with layer-weight metadata.")
        return node
    except Exception as exc:
        log("Landscape source setup failed; using graph input surface: %s" % exc)
        return input_node

def make_exclusion_data(graph, y):
    """Collect tagged box/primitive components from explicit exclusion actors."""
    cls = getattr(unreal, "PCGGetPrimitiveSettings", None)
    selector_cls = getattr(unreal, "PCGActorSelectorSettings", None)
    if not cls or not selector_cls:
        log("Primitive actor-data query unavailable; exclusion subtraction is not wired.")
        return None
    try:
        node, settings = graph.add_node_of_type(cls)
        selector = selector_cls()
        safe_set(selector, "actor_selection_tag", "PCG_BiomeExclusion")
        safe_set(selector, "select_multiple", True)
        safe_set(selector, "must_overlap_self", True)
        safe_set(selector, "include_children", True)
        actor_filter = getattr(getattr(unreal, "PCGActorFilter", None), "ALL_WORLD_ACTORS", None)
        if actor_filter is not None:
            safe_set(selector, "actor_filter", actor_filter)
        by_tag = getattr(getattr(unreal, "PCGActorSelection", None), "BY_TAG", None)
        if by_tag is not None:
            safe_set(selector, "actor_selection", by_tag)
        safe_set(settings, "actor_selector", selector)
        node.set_node_position(-900, y + 150)
        log("Exclusion query configured for actors tagged PCG_BiomeExclusion.")
        return node
    except Exception as exc:
        log("Could not configure exclusion actor query: %s" % exc)
        return None

def subtract_exclusions(graph, point_source, exclusion_node, y):
    if not exclusion_node:
        return point_source
    cls = getattr(unreal, "PCGDifferenceSettings", None)
    if not cls:
        log("PCGDifferenceSettings unavailable; exclusion data collected but not subtracted.")
        return point_source
    try:
        node, settings = graph.add_node_of_type(cls)
        safe_set(settings, "keep_zero_density_points", False)
        node.set_node_position(-650, y + 150)
        inputs = []
        for pin in node.get_editor_property("input_pins"):
            try:
                inputs.append(str(pin.get_editor_property("label")))
            except Exception:
                pass
        source_pin = next((p for p in inputs if "source" in p.lower()), inputs[0] if inputs else "Source")
        diff_pin = next((p for p in inputs if "difference" in p.lower()), inputs[1] if len(inputs) > 1 else "Difference")
        connect(graph, point_source, node, target_pin=source_pin)
        connect(graph, exclusion_node, node, target_pin=diff_pin)
        log("PCG Difference node subtracts explicit exclusion volumes.")
        return node
    except Exception as exc:
        log("Exclusion Difference wiring failed; keeping un-subtracted source: %s" % exc)
        return point_source

def apply_landscape_layer_filter(graph, point_source, layer_name, y):
    """Use the native landscape-layer sampler when exposed by this engine build."""
    if not layer_name:
        return point_source
    cls = getattr(unreal, "PCGLandscapeLayerSamplerSettings", None)
    if not cls:
        log("Landscape layer sampler class not exposed in Python; layer weights are collected, but no layer filter node was inserted.")
        return point_source
    try:
        node, settings = graph.add_node_of_type(cls)
        set_first_supported(settings, ("layer_name", "landscape_layer_name", "target_layer"), unreal.Name(layer_name))
        set_first_supported(settings, ("minimum_weight", "min_weight", "minimum_layer_weight"), 0.15)
        set_first_supported(settings, ("invert_filter",), False)
        node.set_node_position(-420, y + 150)
        connect(graph, point_source, node)
        log("Landscape layer filter inserted for %s." % layer_name)
        return node
    except Exception as exc:
        log("Landscape layer filter insertion failed for %s: %s" % (layer_name, exc))
        return point_source

def build_cluster_subgraphs():
    """Create reusable, input-driven PCG subgraphs for clustered set dressing."""
    cluster_graphs = {}
    sub_root = ROOT + "/Clusters"
    ensure_directory(sub_root)
    for index, (name, tokens, scale) in enumerate(CLUSTER_RECIPES):
        asset_name = "PCG_SUB_Cluster_" + name
        asset_path = sub_root + "/" + asset_name
        if unreal.EditorAssetLibrary.does_asset_exist(asset_path) and not REBUILD_EXISTING:
            cluster_graphs[name] = unreal.load_asset(asset_path)
            continue
        if unreal.EditorAssetLibrary.does_asset_exist(asset_path):
            unreal.EditorAssetLibrary.delete_asset(asset_path)
        graph = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            asset_name, sub_root, unreal.PCGGraph, unreal.PCGGraphFactory())
        if not graph:
            log("Could not create reusable cluster subgraph " + asset_path)
            continue
        safe_set(graph, "category", "Haunted Kingdom/Reusable Clusters")
        safe_set(graph, "description", "Reusable input-driven cluster dressing: " + name)
        input_node, output_node = graph.get_input_node(), graph.get_output_node()
        transform_node, transform = graph.add_node_of_type(unreal.PCGTransformPointsSettings)
        safe_set(transform, "rotation_min", unreal.Rotator(0.0, -180.0, 0.0))
        safe_set(transform, "rotation_max", unreal.Rotator(0.0, 180.0, 0.0))
        safe_set(transform, "scale_min", unreal.Vector(scale[0], scale[0], scale[0]))
        safe_set(transform, "scale_max", unreal.Vector(scale[1], scale[1], scale[1]))
        safe_set(transform, "uniform_scale", True)
        safe_set(transform, "seed", BASE_SEED + index * 313)
        transform_node.set_node_position(-250, 0)
        connect(graph, input_node, transform_node)
        meshes, _ = find_meshes(tokens)
        spawner_node, spawner = graph.add_node_of_type(unreal.PCGStaticMeshSpawnerSettings)
        count = configure_spawner(spawner, meshes, BASE_SEED + index * 313 + 7)
        spawner_node.set_node_position(40, 0)
        connect(graph, transform_node, spawner_node)
        connect(graph, spawner_node, output_node)
        graph.force_notification_for_editor()
        unreal.EditorAssetLibrary.save_loaded_asset(graph)
        cluster_graphs[name] = graph
        log("Reusable cluster subgraph %s created with %d mesh references." % (name, count))
    return cluster_graphs

def add_cluster_subgraph_branch(graph, point_source, merge_node, cluster_graph, y, seed):
    if not cluster_graph:
        return False
    cls = getattr(unreal, "PCGSubgraphSettings", None)
    if not cls:
        log("PCGSubgraphSettings unavailable; reusable cluster asset exists but is not embedded.")
        return False
    try:
        node, settings = graph.add_node_of_type(cls)
        settings.set_subgraph(cluster_graph)
        safe_set(settings, "seed", seed)
        node.set_node_position(-100, y)
        connect(graph, point_source, node)
        connect(graph, node, merge_node)
        return True
    except Exception as exc:
        log("Could not insert cluster subgraph %s: %s" % (cluster_graph.get_name(), exc))
        return False

def add_surface_layer(graph, input_node, merge_node, biome_name, biome_tokens, layer, index, seed):
    # Layer vocabulary is intersected with biome tokens first, with safe
    # fallback in choose_meshes. The graph uses independent branches so each
    # ecological scale can be tuned without changing the others.
    meshes, scanned = choose_meshes(biome_tokens, layer["tokens"])
    y = index * 330

    landscape_source = make_landscape_source(graph, input_node, y)
    sampler_node, sampler = graph.add_node_of_type(unreal.PCGSurfaceSamplerSettings)
    safe_set(sampler, "points_per_squared_meter", layer["density"])
    safe_set(sampler, "point_extents", unreal.Vector(layer["spacing"] * 0.5,
                                                      layer["spacing"] * 0.5, 220.0))
    safe_set(sampler, "looseness", 0.85)
    safe_set(sampler, "apply_density_to_points", True)
    safe_set(sampler, "seed", seed)
    sampler_node.set_node_position(-900, y)
    connect(graph, landscape_source, sampler_node)

    layer_name = LANDSCAPE_LAYER_BY_BIOME.get(biome_name)
    layer_filtered = apply_landscape_layer_filter(graph, sampler_node, layer_name, y)
    exclusion_node = make_exclusion_data(graph, y)
    protected = subtract_exclusions(graph, layer_filtered, exclusion_node, y)

    density_node, density = graph.add_node_of_type(unreal.PCGDensityFilterSettings)
    density_node.set_node_position(-300, y)
    connect(graph, protected, density_node)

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
    safe_set(graph, "landscape_uses_metadata", True)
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
    merge_node.set_node_position(900, 520)
    connect(graph, merge_node, output_node)
    total = 0
    for layer_index, layer in enumerate(LAYERS):
        total += add_surface_layer(
            graph, input_node, merge_node, name, tokens, layer,
            layer_index, BASE_SEED + index * 7919 + layer_index * 1013)

    # Reusable cluster subgraphs are invoked from a filtered point stream,
    # preserving the main biome branches while adding clustered natural detail.
    cluster_name = {
        "Darkwood": "RootTangle", "Swamp": "RootTangle",
        "DeadOrchard": "RootTangle", "PumpkinFields": "RubblePile",
        "Graveyard": "GraveScatter", "CastleExterior": "RubblePile",
        "CastleInterior": "RubblePile", "Crypt": "GraveScatter",
        "CaveSystem": "MushroomPatch", "Village": "RubblePile"
    }.get(name, "RubblePile")
    cluster_graph = CLUSTER_GRAPHS.get(cluster_name)
    if cluster_graph:
        # Use a second, low-density point source to avoid overwhelming the
        # primary four-scale ecosystem with cluster-level dressing.
        cluster_sampler_node, cluster_sampler = graph.add_node_of_type(unreal.PCGSurfaceSamplerSettings)
        safe_set(cluster_sampler, "points_per_squared_meter", 0.0012)
        safe_set(cluster_sampler, "point_extents", unreal.Vector(420.0, 420.0, 180.0))
        safe_set(cluster_sampler, "seed", BASE_SEED + index * 1777 + 71)
        cluster_sampler_node.set_node_position(-900, 1800)
        connect(graph, make_landscape_source(graph, input_node, 1800), cluster_sampler_node)
        cluster_exclusions = make_exclusion_data(graph, 1800)
        cluster_points = subtract_exclusions(graph, cluster_sampler_node, cluster_exclusions, 1800)
        add_cluster_subgraph_branch(graph, cluster_points, merge_node, cluster_graph, 1800,
                                    BASE_SEED + index * 1777 + 91)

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

CLUSTER_GRAPHS = {}

def main():
    ensure_directory(ROOT)
    global CLUSTER_GRAPHS
    CLUSTER_GRAPHS = build_cluster_subgraphs()
    total = 0
    for index, (name, tokens) in enumerate(BIOMES):
        build_biome_graph(name, tokens, index)
        total += 1
    for index, (name, tokens) in enumerate(SPLINE_FAMILIES):
        build_spline_graph(name, tokens, index)
        total += 1
    unreal.EditorAssetLibrary.save_directory(ROOT, only_if_is_dirty=False, recursive=True)
    log("Advanced PCG authoring pass complete: %d biome/spline recipes plus %d reusable cluster subgraphs under %s." % (total, len(CLUSTER_GRAPHS), ROOT))
    log("IMPORTANT: inspect Output Log, assign graphs to bounded biome actors, and validate in a small PIE test.")
    log("PCG graphs distribute assets; they do not create finished meshes, sculpt a Landscape, or author collision/animation.")
    log("For landscape filters, create Landscape Layer Info assets with the exact names in LANDSCAPE_LAYER_BY_BIOME.")
    log("Place AHKPCGExclusionVolume actors or tagged landmark exclusion components to protect paths, POIs and gameplay spaces.")

if __name__ == "__main__":
    main()
