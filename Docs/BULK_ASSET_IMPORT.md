# Bulk Kenney environment asset library

## Library size and source

The pinned manifest contains **4,812 GLB meshes and 89 shared PNG textures (4,901 files total)** from the complete Kenney 3D library, pinned to source commit `3694c6879e487c108f55677be7dd2ca75b07cc3b`. The upstream Kenney source mirror identifies the assets as CC0 1.0; retain the licence note in the downloaded bundle.

The library includes nature, forest, graveyard, castle, fantasy town, modular cave/dungeon, modular buildings, furniture, roads, brick, food, survival, transport, characters, platformer, sci-fi and other 3D kits. Not every kit matches the gothic-horror art direction. Keep packs separated and only use the visually compatible groups in a shipped level.

The complete library is a **source pool**, not a recommendation to place all 4,812 meshes into one scene. PCG should select assets by biome, semantic filename, scale, gameplay role and visual style. Avoid mixing obviously modern or cartoon-styled packs into realistic hero areas.

## Download the binary library

### GitHub Actions

A push that changes the manifest, downloader or this workflow automatically builds the asset bundle. You can also run it manually:

1. Open the repository's **Actions** tab.
2. Select **Build Kenney CC0 asset bundle**.
3. Run the workflow on `main`.
4. Download the `HauntedKingdom-Kenney-CC0-Assets` artifact from the completed run.
5. Extract the ZIP at the Unreal project root. The files will be under `Content/ThirdParty/Kenney/`.

The workflow packages the binaries as a short-lived artifact rather than committing a large duplicate library to Git.

### Local download

From the repository root, run:

```bash
python3 Scripts/download_kenney_cc0_bundle.py --output dist --workers 12
```

The downloader checks expected file sizes, retries transient failures and writes a SHA-256 report. The archive also contains the CC0 licence notice and import instructions.

## Batch-import into Unreal Engine 5.9

1. Extract the asset bundle at the project root.
2. Enable the glTF Interchange importer (or the glTF importer supported by your UE 5.9 installation).
3. In Unreal Editor, choose **Tools → Execute Python Script** and run `Scripts/ue_editor/import_kenney_asset_library.py`.
4. For a smoke test, set `MAX_FILES = 25` in the script first. Confirm imported scale, pivots, materials, texture references and collisions before importing the full collection.
5. Set `MAX_FILES = 0` to import the complete manifest. The script processes batches of 40, skips existing assets, preserves source-pack folders and writes a CSV report to `Saved/HauntedKingdom/Reports/`.

A row marked `NO_OBJECTS_REPORTED` requires manual inspection. Import success does not certify mesh quality, correct materials, collision, Nanite suitability or performance.

## Connect the library to world generation

The advanced PCG authoring script searches `/Game/ThirdParty/Kenney` and uses semantic filename tokens to assemble biome-specific weighted mesh selectors. Run `Scripts/ue_editor/build_haunted_kingdom_pcg_advanced.py` after import. Its per-layer candidate cap is intentional: use curated candidates, not thousands of arbitrary meshes in every selector.

Recommended use:
- **Darkwood / Swamp:** trees, roots, rocks, logs, mushrooms and ground props.
- **Graveyard / Crypt:** grave markers, stonework, candles, statues and rubble.
- **Castle / Village:** modular masonry, furniture, crates, barrels, doors, fences and market props.
- **Caves / Ruins:** rock formations, cave pieces, brick, rubble and structural fragments.
- **Optional distant or special areas:** selected transport, food, character or themed kits only when they fit the setting.

## Performance and production checks

- Do not spawn all meshes densely. Use HISM/PCG instancing, World Partition, hierarchical culling and per-biome density budgets.
- Keep collision simple on small dressing props; reserve complex collision for interactive objects.
- Use LODs or Nanite selectively. Small foliage and tiny props generally need different treatment from large architectural meshes.
- Review material count, texture memory, draw calls, shadow cost and overdraw.
- Audit the imported library with `Scripts/ue_editor/audit_environment_assets.py`.
- Keep hero castle architecture and key creatures as bespoke/high-quality assets; this library is a broad dressing and modular-kit source, not a replacement for hero assets.

## Scope

The manifest is metadata, not 4,901 binaries committed to Git. The GitHub Actions workflow or local downloader creates the import-ready ZIP. The repository change adds the expanded source manifest and import automation; the Unreal Editor import itself must be run on a machine with the project and the required importer plugin enabled.
