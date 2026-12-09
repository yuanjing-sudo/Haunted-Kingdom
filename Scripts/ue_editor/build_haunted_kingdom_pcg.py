"""Create production-oriented Unreal PCG graph assets for Haunted Kingdom.

Run inside UE 5.9 Editor:
  Tools > Execute Python Script
  select this file: Scripts/ue_editor/build_haunted_kingdom_pcg.py

The script creates six biome graphs. Each graph samples the landscape surface,
applies density/transform processing, and uses weighted mesh spawning. Imported
meshes are discovered from Content/ThirdParty/Kenney and Content/Environment.
The graph is intentionally safe to rerun: existing generated assets are rebuilt.
"""
import unreal

ROOT = "/Game/HauntedKingdom/PCG"
ASSET_ROOTS = ["/Game/ThirdParty/Kenney", "/Game/Environment"]
BIOMES = [
    ("Darkwood", ("tree", "pine", "fir", "forest", "log", "stump", "mushroom", "rock", "stone", "fern", "bush")),
    ("Swamp", ("tree", "dead", "root", "rock", "stone", "mushroom", "reed", "stump")),
    ("DeadOrchard", ("tree", "dead", "branch", "root", "rock", "stone", "pumpkin")),
    ("PumpkinFields", ("pumpkin", "hay", "fence", "crate", "barrel", "tree", "rock")),
    ("Graveyard", ("grave", "tomb", "stone", "statue", "dead", "tree", "fence")),
    ("CastleExterior", ("castle", "wall", "stone", "pillar", "arch", "ruin", "rock", "debris", "torch", "lantern")),
]
MAX_MESHES_PER_GRAPH = 32

def log(message):
    unreal.log("[HauntedKingdom PCG] " + str(message))

def safe_set(obj, prop, value):
    try:
        obj.set_editor_property(prop, value)
        return True
    except Exception as exc:
        log("Could not set %s: %s" % (prop, exc))
        return False

def pin_name(pin, fallback):
    for key in ("label", "properties"):
        try:
            value = pin.get_editor_property(key)
            if key == "label" and value:
                return str(value)
        except Exception:
            pass
    return fallback

def choose_pin(pins, fallback):
    if not pins:
        return fallback
    return pin_name(pins[0], fallback)

def discover_meshes(keywords):
    found = []
    for root in ASSET_ROOTS:
        try:
            paths = unreal.EditorAssetLibrary.list_assets(root, recursive=True, include_folder=False)
        except Exception:
            paths = []
        for path in paths:
            if not path.lower().endswith("." + path.split(".")[-1].lower()):
                continue
            if not path.lower().endswith("_c") and "." not in path.rsplit("/", 1)[-1]:
                continue
            name = path.rsplit("/", 1)[-1].split(".")[0].lower()
            if not any(word in name for word in keywords):
                continue
            try:
                asset = unreal.load_asset(path)
                if isinstance(asset, unreal.StaticMesh):
                    found.append(asset)
            except Exception:
                pass
    # Stable order and unique object paths make runs deterministic.
    unique = {mesh.get_path_name(): mesh for mesh in found}
    return [unique[key] for key in sorted(unique)][:MAX_MESHES_PER_GRAPH]

def configure_spawner(settings, meshes):
    if not meshes:
        log("No matching imported meshes found. Graph will be generated with an empty weighted selector; import assets and rerun.")
        return 0

    # UE 5.9 uses the weighted selector. Keep a deprecated-property fallback
    # for installations where the Python wrapper exposes the legacy array.
    try:
        settings.set_mesh_selector_type(unreal.PCGMeshSelectorWeighted)
        selector = settings.get_editor_property("mesh_selector_parameters")
        entries = []
        for mesh in meshes:
            entry = unreal.PCGMeshSelectorWeightedEntry(weight=1)
            descriptor = entry.get_editor_property("descriptor")
            safe_set(descriptor, "static_mesh", mesh)
            safe_set(entry, "descriptor", descriptor)
            entries.append(entry)
        selector.set_editor_property("mesh_entries", entries)
        safe_set(settings, "mesh_selector_parameters", selector)
        return len(entries)
    except Exception as weighted_error:
        log("Weighted selector setup unavailable: %s" % weighted_error)

    try:
        entries = [unreal.PCGStaticMeshSpawnerEntry(weight=1, mesh=mesh) for mesh in meshes]
        settings.set_editor_property("meshes", entries)
        return len(entries)
    except Exception as legacy_error:
        log("Legacy mesh list setup unavailable: %s" % legacy_error)
        return 0

def make_graph(asset_name, title, keywords, density, spacing, seed):
    asset_path = ROOT + "/" + asset_name
    existing = unreal.load_asset(asset_path)
    if existing:
        unreal.EditorAssetLibrary.delete_asset(asset_path)

    tools = unreal.AssetToolsHelpers.get_asset_tools()
    graph = tools.create_asset(asset_name, ROOT, unreal.PCGGraph, unreal.PCGGraphFactory())
    if not graph:
        raise RuntimeError("Failed to create PCG graph asset " + asset_path)

    safe_set(graph, "category", "Haunted Kingdom/" + title)
    safe_set(graph, "description", "Landscape surface scatter for " + title + ". Seeded, weighted, instanced and partition-ready.")
    safe_set(graph, "use_hierarchical_generation", True)

    input_node = graph.get_input_node()
    output_node = graph.get_output_node()
    if not input_node or not output_node:
        raise RuntimeError("PCG graph input/output nodes unavailable in this UE build")

    sampler_node, sampler = graph.add_node_of_type(unreal.PCGSurfaceSamplerSettings)
    safe_set(sampler, "points_per_squared_meter", density)
    safe_set(sampler, "point_extents", unreal.Vector(spacing * 0.5, spacing * 0.5, 150.0))
    safe_set(sampler, "looseness", 0.75)
    safe_set(sampler, "apply_density_to_points", True)
    sampler_node.set_node_position(-500, 0)

    density_node, density_settings = graph.add_node_of_type(unreal.PCGDensityFilterSettings)
    density_node.set_node_position(-180, 0)

    transform_node, transform = graph.add_node_of_type(unreal.PCGTransformPointsSettings)
    transform_node.set_node_position(120, 0)

    spawner_node, spawner = graph.add_node_of_type(unreal.PCGStaticMeshSpawnerSettings)
    safe_set(spawner, "seed", seed)
    safe_set(spawner, "allow_merge_different_data_in_same_instanced_components", True)
    mesh_count = configure_spawner(spawner, discover_meshes(keywords))
    spawner_node.set_node_position(450, 0)

    # Use actual pin labels exposed by the graph nodes rather than assuming
    # localized display names. The common PCG pins are In/Out.
    graph.add_edge(input_node, choose_pin(input_node.get_editor_property("output_pins"), "Out"),
                   sampler_node, choose_pin(sampler_node.get_editor_property("input_pins"), "In"))
    graph.add_edge(sampler_node, choose_pin(sampler_node.get_editor_property("output_pins"), "Out"),
                   density_node, choose_pin(density_node.get_editor_property("input_pins"), "In"))
    graph.add_edge(density_node, choose_pin(density_node.get_editor_property("output_pins"), "Out"),
                   transform_node, choose_pin(transform_node.get_editor_property("input_pins"), "In"))
    graph.add_edge(transform_node, choose_pin(transform_node.get_editor_property("output_pins"), "Out"),
                   spawner_node, choose_pin(spawner_node.get_editor_property("input_pins"), "In"))
    graph.add_edge(spawner_node, choose_pin(spawner_node.get_editor_property("output_pins"), "Out"),
                   output_node, choose_pin(output_node.get_editor_property("input_pins"), "In"))

    graph.force_notification_for_editor()
    unreal.EditorAssetLibrary.save_loaded_asset(graph)
    log("%s: %d mesh entries; saved %s" % (title, mesh_count, asset_path))
    return graph, mesh_count

def main():
    if not unreal.EditorAssetLibrary.does_directory_exist(ROOT):
        unreal.EditorAssetLibrary.make_directory(ROOT)
    total_mesh_refs = 0
    for index, (name, keywords) in enumerate(BIOMES):
        # Sparse, varied spacing avoids turning every biome into uniform clutter.
        density = [0.018, 0.024, 0.012, 0.009, 0.014, 0.020][index]
        spacing = [650.0, 520.0, 850.0, 950.0, 720.0, 600.0][index]
        graph, count = make_graph(
            "PCG_" + name, name, keywords, density, spacing, 73129 + index * 7919
        )
        total_mesh_refs += count

    unreal.EditorAssetLibrary.save_directory(ROOT, only_if_is_dirty=False, recursive=True)
    log("Completed six biome graphs. Total weighted mesh references: %d" % total_mesh_refs)
    log("Assign the matching PCG graph to each HKBiomeRegionActor or PCG component and generate within bounded volumes.")

if __name__ == "__main__":
    main()
