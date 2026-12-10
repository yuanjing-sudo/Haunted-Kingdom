"""Run inside Unreal Editor 5.9 with Python Editor Script and a glTF/Interchange importer enabled.

Imports all staged GLB/GLTF/FBX files into /Game/ThirdParty/Bats/Imported.
Publisher ZIPs are safely extracted into Source/Extracted first.
"""
import os
import zipfile
import unreal

PROJECT_DIR = unreal.Paths.project_dir()
SOURCE_DIR = os.path.join(PROJECT_DIR, "Content", "ThirdParty", "Bats", "Source")
EXTRACTED_DIR = os.path.join(SOURCE_DIR, "Extracted")
DESTINATION = "/Game/ThirdParty/Bats/Imported"
MODEL_EXTENSIONS = (".glb", ".gltf", ".fbx")

def extract_publisher_archives():
    os.makedirs(EXTRACTED_DIR, exist_ok=True)
    for root, _, names in os.walk(SOURCE_DIR):
        if os.path.abspath(root).startswith(os.path.abspath(EXTRACTED_DIR)):
            continue
        for name in names:
            if not name.lower().endswith(".zip"):
                continue
            archive_path = os.path.join(root, name)
            with zipfile.ZipFile(archive_path, "r") as archive:
                base = os.path.realpath(EXTRACTED_DIR)
                for member in archive.infolist():
                    target = os.path.realpath(os.path.join(EXTRACTED_DIR, member.filename))
                    if not target.startswith(base + os.sep) and target != base:
                        raise RuntimeError("Unsafe path in bat asset archive: " + member.filename)
                archive.extractall(EXTRACTED_DIR)
            unreal.log("Extracted bat asset archive: " + archive_path)

def main():
    if not os.path.isdir(SOURCE_DIR):
        raise RuntimeError("Bat source directory not found: " + SOURCE_DIR)
    extract_publisher_archives()

    files = []
    for root, _, names in os.walk(SOURCE_DIR):
        for name in names:
            if name.lower().endswith(MODEL_EXTENSIONS):
                files.append(os.path.join(root, name))
    files = sorted(set(files))
    if not files:
        raise RuntimeError("No GLB/GLTF/FBX files found. Run asset acquisition and add any publisher-gated ZIP first.")

    tools = unreal.AssetToolsHelpers.get_asset_tools()
    tasks = []
    for filename in files:
        task = unreal.AssetImportTask()
        task.filename = filename
        task.destination_path = DESTINATION
        task.automated = True
        task.replace_existing = True
        task.save = True
        tasks.append(task)

    tools.import_asset_tasks(tasks)
    imported, failures = [], []
    for task in tasks:
        paths = list(task.imported_object_paths or [])
        if paths:
            imported.extend(paths)
            unreal.log("BAT IMPORT OK: {} -> {}".format(os.path.basename(task.filename), ", ".join(paths)))
        else:
            failures.append(task.filename)
            unreal.log_warning("BAT IMPORT PRODUCED NO ASSETS: " + task.filename)

    unreal.EditorAssetLibrary.save_directory(DESTINATION, only_if_is_dirty=False, recursive=True)
    unreal.log("Bat import complete: {} assets from {} source models.".format(len(imported), len(files)))
    if failures:
        unreal.log_warning("Check importer support or manually convert: " + "; ".join(failures))
    if not imported:
        raise RuntimeError("Unreal imported no bat assets. Enable the glTF/Interchange importer and rerun.")

main()
