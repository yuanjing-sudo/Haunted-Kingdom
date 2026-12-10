"""Run inside Unreal Editor 5.9 using the Python Editor Script plugin.

Imports every GLB and ZIP found in Content/ThirdParty/Bats/Source into
/Game/ThirdParty/Bats/Imported. GLB import support must be enabled in the editor.
The script intentionally preserves each source file and logs what Unreal creates.
"""
import os
import unreal

PROJECT_DIR = unreal.Paths.project_dir()
SOURCE_DIR = os.path.join(PROJECT_DIR, "Content", "ThirdParty", "Bats", "Source")
DESTINATION = "/Game/ThirdParty/Bats/Imported"

def main():
    if not os.path.isdir(SOURCE_DIR):
        raise RuntimeError("Bat source directory not found: " + SOURCE_DIR)

    files = []
    for root, _, names in os.walk(SOURCE_DIR):
        for name in names:
            lower = name.lower()
            if lower.endswith((".glb", ".gltf", ".fbx", ".zip")):
                files.append(os.path.join(root, name))
    files = sorted(files)
    if not files:
        raise RuntimeError("No bat source models found. Run the asset acquisition workflow first.")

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
    imported = []
    failures = []
    for task in tasks:
        paths = list(task.imported_object_paths or [])
        if paths:
            imported.extend(paths)
            unreal.log("BAT IMPORT OK: {} -> {}".format(os.path.basename(task.filename), ", ".join(paths)))
        else:
            failures.append(task.filename)
            unreal.log_warning("BAT IMPORT PRODUCED NO ASSETS: " + task.filename)

    unreal.EditorAssetLibrary.save_directory(DESTINATION, only_if_is_dirty=False, recursive=True)
    unreal.log("Bat import finished: {} imported objects from {} source files.".format(len(imported), len(files)))
    if failures:
        unreal.log_warning("Some sources need a compatible importer or manual extraction: " + "; ".join(failures))
    if not imported:
        raise RuntimeError("Unreal imported no bat assets. Enable the glTF/Interchange importer and rerun.")

main()
