# Bulk Kenney environment asset import

## What this adds

The checked-in manifest contains 1,500 individual GLB static meshes and 22 shared PNG texture files from 15 Kenney environment kits. The selection is pinned to source commit `3694c6879e487c108f55677be7dd2ca75b07cc3b` so the file list is reproducible. The source mirror documents the art as Kenney CC0 1.0; retain the licence note in the bundle.

The collection includes nature, forest, graveyard, castle, fantasy-town, modular cave/dungeon, modular buildings, furniture, factory and related environment kits. It is a stylized low-poly collection. It is useful for secondary dressing, modular blockouts, distant silhouettes and gameplay props; it does not replace photoreal hero assets or a bespoke castle.

## Get the actual binary assets

### Option A — GitHub Actions (recommended)

1. Open the repository's **Actions** tab.
2. Select **Build Kenney CC0 asset bundle**.
3. Select **Run workflow** on the `main` branch.
4. Wait for the job to finish.
5. Open the completed run and download the `HauntedKingdom-Kenney-CC0-Assets` artifact.
6. Extract it. The GLB and texture files are under `Content/ThirdParty/Kenney/`.

The workflow deliberately does not use checkout; it downloads the pinned manifest and bundler directly, avoiding checkout assumptions about this repository's Git object format.

### Option B — run locally

From the repository root, with Python 3 installed:

```bash
python3 Scripts/download_kenney_cc0_bundle.py --output dist --workers 12
```

This creates `dist/HauntedKingdom-Kenney-CC0-Assets.zip`. The script verifies every downloaded file against the expected byte size and writes a SHA-256 report.

## Import into Unreal Engine 5.9

1. Extract the bundle and copy `Content/ThirdParty/Kenney/` into the project's `Content/ThirdParty/Kenney/`.
2. Enable the glTF Interchange importer available in your UE 5.9 installation, or open the GLB files in Blender and export FBX if your importer setup requires it.
3. Import a small test batch first. Confirm scale, pivot, material paths, collision and texture references.
4. Create master material instances for the shared texture atlases where appropriate.
5. Create Nanite/LOD decisions per asset; do not enable Nanite blindly for every small prop.
6. Build PCG Static Mesh Spawner lists by biome. Use nature assets in forest regions, graveyard pieces in graveyards, and modular pieces only in authored clearings/structures.
7. Keep high-poly scanned Poly Haven/Fab hero assets visually separate from this stylized collection to avoid an inconsistent art style.

## Scope and limitations

The manifest is an index, not 1,522 binaries committed to Git. The binaries are obtained by the workflow or local script and packaged as an artifact. This keeps the source repository lightweight and avoids storing a second copy of an upstream asset library. The selected models are CC0 assets from Kenney's library; the mirror and exact source commit are recorded in the manifest. No asset is claimed to have been imported into the UE project until that editor step is completed.
