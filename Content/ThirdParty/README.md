# Third-party Unreal assets

Import external content under `Content/ThirdParty/<Publisher>/<AssetName>/`. Keep source-pack structure intact, preserve licence notices and record provenance in `Docs/ASSET_CATALOG.md`.

## Kenney CC0 3D library

The pinned manifest now enumerates **4,812 GLB static meshes and 89 PNG textures** from the complete Kenney 3D source library. Download the bundle using the **Build Kenney CC0 asset bundle** GitHub Actions workflow or `Scripts/download_kenney_cc0_bundle.py`.

Extract the archive at the project root, then run `Scripts/ue_editor/import_kenney_asset_library.py` inside UE 5.9 to batch-import into `/Game/ThirdParty/Kenney/<pack>/`. Enable the glTF importer first. Start with a small smoke test and inspect representative imports before importing the entire collection.

This is a broad source pool: some kits are stylized or unrelated to a gothic-horror setting. Keep original pack folders separate and curate what enters each biome's PCG selector. Do not commit the ZIP or duplicate binary archive to Git.
