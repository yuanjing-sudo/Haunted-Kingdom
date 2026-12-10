"""Resumable batch importer for the complete pinned Kenney CC0 3D library.

Run inside Unreal Editor 5.9: Tools > Execute Python Script.
Extract the downloaded bundle at the project root first. Enable a glTF importer.
"""
import csv
import os
import unreal

PROJECT_DIR = unreal.Paths.project_dir()
SOURCE_ROOT = os.path.join(PROJECT_DIR, "Content", "ThirdParty", "Kenney")
MANIFEST = os.path.join(PROJECT_DIR, "Scripts", "kenney_cc0_asset_manifest.csv")
REPORT_DIR = os.path.join(unreal.Paths.project_saved_dir(), "HauntedKingdom", "Reports")
REPORT = os.path.join(REPORT_DIR, "kenney_import_report.csv")
BATCH_SIZE = 40
MAX_FILES = 0  # Set to 25 for a smoke test; 0 imports all manifest entries.

def log(message):
    unreal.log("[HK Kenney Import] " + str(message))

def expected_object_path(relative_path):
    normalized = relative_path.replace("\\", "/")
    stem = os.path.splitext(os.path.basename(normalized))[0]
    folder = os.path.dirname(normalized)
    package = "/Game/ThirdParty/Kenney"
    if folder:
        package += "/" + folder
    return package + "/" + stem + "." + stem

def main():
    if not os.path.isfile(MANIFEST):
        raise RuntimeError("Missing asset manifest: " + MANIFEST)
    if not os.path.isdir(SOURCE_ROOT):
        raise RuntimeError("Extract the asset bundle at the project root: " + SOURCE_ROOT)

    with open(MANIFEST, "r", encoding="utf-8", newline="") as handle:
        rows = list(csv.DictReader(handle))
    rows = [row for row in rows if row.get("source_path", "").lower().endswith((".glb", ".png"))]
    if MAX_FILES > 0:
        rows = rows[:MAX_FILES]

    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    outcomes = []
    pending = []
    skipped = 0
    missing = 0

    def flush():
        nonlocal pending
        if not pending:
            return
        try:
            asset_tools.import_asset_tasks(pending)
            for task in pending:
                imported = list(task.get_editor_property("imported_object_paths") or [])
                status = "IMPORTED" if imported else "NO_OBJECTS_REPORTED"
                outcomes.append((task.get_editor_property("filename"), status, ";".join(imported)))
        except Exception as exc:
            message = str(exc).replace("\n", " ")
            for task in pending:
                outcomes.append((task.get_editor_property("filename"), "BATCH_ERROR: " + message, ""))
        log("Accounted for %d of %d source files." % (len(outcomes), len(rows)))
        pending = []

    for index, row in enumerate(rows, 1):
        relative = row["source_path"].split("/", 1)[1]
        source_file = os.path.join(SOURCE_ROOT, *relative.split("/"))
        if not os.path.isfile(source_file):
            missing += 1
            outcomes.append((source_file, "MISSING_SOURCE", ""))
            continue

        folder = os.path.dirname(relative).replace("\\", "/")
        destination = "/Game/ThirdParty/Kenney"
        if folder:
            destination += "/" + folder
        expected = expected_object_path(relative)
        if unreal.EditorAssetLibrary.does_asset_exist(expected):
            skipped += 1
            outcomes.append((source_file, "SKIPPED_EXISTS", expected))
            continue

        task = unreal.AssetImportTask()
        task.set_editor_property("filename", source_file)
        task.set_editor_property("destination_path", destination)
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", False)
        task.set_editor_property("save", True)
        pending.append(task)

        if len(pending) >= BATCH_SIZE:
            flush()
        if index % 250 == 0:
            log("Queued %d/%d manifest entries." % (index, len(rows)))

    flush()
    os.makedirs(REPORT_DIR, exist_ok=True)
    with open(REPORT, "w", encoding="utf-8", newline="") as output:
        writer = csv.writer(output)
        writer.writerow(["source_file", "status", "imported_object_paths"])
        writer.writerows(outcomes)

    imported = sum(1 for row in outcomes if row[1] == "IMPORTED")
    failed = sum(1 for row in outcomes if row[1].startswith("BATCH_ERROR") or row[1] == "MISSING_SOURCE")
    log("Finished: %d imported, %d already present, %d missing, %d failed. Report: %s" %
        (imported, skipped, missing, failed, REPORT))
    log("Inspect NO_OBJECTS_REPORTED rows and validate scale, pivots, materials, collisions and LODs.")

if __name__ == "__main__":
    main()
