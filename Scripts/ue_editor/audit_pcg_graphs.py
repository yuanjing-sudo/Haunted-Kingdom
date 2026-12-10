"""Audit native PCG graph assets created by the UE 5.9 authoring pass.

Run in Unreal Editor with Tools > Execute Python Script after running
build_haunted_kingdom_pcg_advanced.py. The audit is deliberately read-only:
it does not regenerate graphs, alter assets, or trigger PCG generation.
"""
from __future__ import annotations
import csv
import os
import unreal

ROOT = "/Game/HauntedKingdom/PCG_Advanced"
EXPECTED_GRAPH_COUNT = 15
EXPECTED_CLUSTER_COUNT = 4
OUTPUT_DIR = os.path.join(unreal.Paths.project_saved_dir(), "HauntedKingdom")
OUTPUT_CSV = os.path.join(OUTPUT_DIR, "PCGGraphAudit.csv")


def log(message):
    unreal.log("[HK PCG Audit] " + str(message))


def read_property(obj, name, default=None):
    try:
        return obj.get_editor_property(name)
    except Exception:
        return default


def object_name(value):
    try:
        return value.get_name() if value else ""
    except Exception:
        return str(value) if value else ""


def inspect_mesh_references(settings):
    """Best-effort support for UE 5.9 weighted and legacy mesh selectors."""
    references = []
    selector = read_property(settings, "mesh_selector_parameters")
    entries = read_property(selector, "mesh_entries", []) if selector else []
    for entry in entries or []:
        descriptor = read_property(entry, "descriptor")
        mesh = read_property(descriptor, "static_mesh") if descriptor else None
        if mesh:
            references.append(object_name(mesh))
    if not references:
        legacy = read_property(settings, "meshes", [])
        for entry in legacy or []:
            mesh = read_property(entry, "mesh")
            if mesh:
                references.append(object_name(mesh))
    return sorted(set(references))


def inspect_graph(asset_path):
    row = {
        "asset_path": asset_path,
        "graph_name": asset_path.rsplit("/", 1)[-1],
        "node_count": 0,
        "surface_samplers": 0,
        "spline_samplers": 0,
        "mesh_spawners": 0,
        "mesh_references": 0,
        "difference_nodes": 0,
        "landscape_filters": 0,
        "cluster_subgraphs": 0,
        "has_input": False,
        "has_output": False,
        "status": "PASS",
        "notes": "",
    }
    notes = []
    try:
        graph = unreal.load_asset(asset_path)
        if not graph or not isinstance(graph, unreal.PCGGraph):
            row["status"] = "FAIL"
            row["notes"] = "Asset is not a loadable PCGGraph."
            return row
        row["has_input"] = graph.get_input_node() is not None
        row["has_output"] = graph.get_output_node() is not None
        nodes = read_property(graph, "nodes")
        if nodes is None:
            notes.append("UE Python did not expose the graph Nodes array; node-level audit is partial.")
            nodes = []
        row["node_count"] = len(nodes)
        for node in nodes:
            settings = read_property(node, "settings")
            class_name = object_name(settings.get_class()) if settings else ""
            if "SurfaceSampler" in class_name:
                row["surface_samplers"] += 1
            if "SplineSampler" in class_name:
                row["spline_samplers"] += 1
            if "StaticMeshSpawner" in class_name:
                row["mesh_spawners"] += 1
                refs = inspect_mesh_references(settings)
                row["mesh_references"] += len(refs)
                if not refs:
                    notes.append("A mesh spawner has no discoverable mesh references.")
            if "Difference" in class_name:
                row["difference_nodes"] += 1
            if "LandscapeLayerSampler" in class_name:
                row["landscape_filters"] += 1
            if "Subgraph" in class_name:
                row["cluster_subgraphs"] += 1
        if not row["has_input"] or not row["has_output"]:
            notes.append("Graph input/output node is missing.")
        if row["mesh_spawners"] == 0:
            notes.append("No static-mesh spawner was found.")
        if row["mesh_spawners"] and row["mesh_references"] == 0:
            notes.append("No mesh references could be resolved from any spawner.")
        if row["node_count"] == 0:
            notes.append("Node array is unavailable or empty; inspect graph manually.")
        if notes:
            row["status"] = "WARN"
    except Exception as exc:
        row["status"] = "FAIL"
        notes.append("Inspection error: " + str(exc))
    row["notes"] = " | ".join(notes)
    return row


def main():
    if not unreal.EditorAssetLibrary.does_directory_exist(ROOT):
        log("PCG directory is missing. Run the advanced graph authoring script first.")
        return False
    paths = unreal.EditorAssetLibrary.list_assets(ROOT, recursive=True, include_folder=False)
    graph_paths = []
    for path in paths:
        try:
            asset = unreal.load_asset(path)
            if asset and isinstance(asset, unreal.PCGGraph):
                graph_paths.append(path)
        except Exception as exc:
            log("Could not inspect asset %s: %s" % (path, exc))
    rows = [inspect_graph(path) for path in sorted(set(graph_paths))]
    biome_and_spline = [r for r in rows if "/Clusters/" not in r["asset_path"]]
    clusters = [r for r in rows if "/Clusters/" in r["asset_path"]]
    os.makedirs(OUTPUT_DIR, exist_ok=True)
    columns = list(rows[0].keys()) if rows else [
        "asset_path", "graph_name", "node_count", "surface_samplers",
        "spline_samplers", "mesh_spawners", "mesh_references",
        "difference_nodes", "landscape_filters", "cluster_subgraphs",
        "has_input", "has_output", "status", "notes"]
    with open(OUTPUT_CSV, "w", newline="", encoding="utf-8") as stream:
        writer = csv.DictWriter(stream, fieldnames=columns)
        writer.writeheader()
        writer.writerows(rows)
    failures = sum(1 for row in rows if row["status"] == "FAIL")
    warnings = sum(1 for row in rows if row["status"] == "WARN")
    log("Audited %d PCG graphs: %d biome/infrastructure, %d reusable clusters." %
        (len(rows), len(biome_and_spline), len(clusters)))
    log("Results: %d failures, %d warnings. CSV: %s" % (failures, warnings, OUTPUT_CSV))
    if len(biome_and_spline) != EXPECTED_GRAPH_COUNT:
        log("WARNING: expected %d biome/infrastructure graphs, found %d." %
            (EXPECTED_GRAPH_COUNT, len(biome_and_spline)))
    if len(clusters) != EXPECTED_CLUSTER_COUNT:
        log("WARNING: expected %d reusable cluster graphs, found %d." %
            (EXPECTED_CLUSTER_COUNT, len(clusters)))
    for row in rows:
        if row["status"] != "PASS":
            log("%s: %s - %s" % (row["status"], row["graph_name"], row["notes"]))
    log("This audit checks graph structure and discoverable mesh references only; it does not prove visual quality, collision, navigation, or runtime performance.")
    return failures == 0


if __name__ == "__main__":
    main()
