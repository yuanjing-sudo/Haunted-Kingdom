# Bat creature assets: acquisition and UE import

## Public direct-download assets

The GitHub Actions workflow **Acquire bat creature assets** downloads four files:
- Tevy Bat LOD0, LOD1 and LOD2 GLBs. Publisher states CC0 1.0, 4,384 / 1,640 / 400 triangles, and fly + upside-down hang clips on the model page.
- Polyfork Pale-Eyed Crypt Bat GLB. Publisher describes separately articulated named parts (wings, wing tips, head, ears, legs and feet). The publisher's asset page states use is permitted; redistribution of the mesh is under CC BY 4.0 with attribution.

Files are staged in `Content/ThirdParty/Bats/Source`; the downloader writes `asset_manifest.json` with source URL, licence note, byte size and SHA-256. Source URLs and licence statements are documented at:
- https://tevy.dev/models/bat
- https://polyfork.dev/asset/bat-base

## Publisher-gated asset

GreyFrogGames Flying Bat Character lists four animations (fly, sit, expand wings, hang), five textures and GLB format under CC BY 4.0. Its downloadable Tier 1 ZIP is served through the publisher's itch.io download flow. This repository does not scrape or bypass that flow. Obtain the ZIP from https://greyfroggames.itch.io/flying-bat-character and place it in `Content/ThirdParty/Bats/Source`; the editor import script detects ZIP files as well, but extraction/import may require manually extracting the ZIP first.

## Import into Unreal Engine 5.9

1. Run **Acquire bat creature assets** from the repository's GitHub Actions tab. This commits the publicly accessible GLBs into the source staging folder.
2. Pull the latest repository changes.
3. Open the project in UE 5.9. Enable the glTF/Interchange importer and the Python Editor Script plugin if they are not already enabled.
4. In Unreal Editor, open the Output Log and execute `Scripts/ue_editor/import_bat_assets.py` with the Python console/Execute Python Script workflow.
5. Review `/Game/ThirdParty/Bats/Imported`. The importer reports the assets it created; importer support and asset type depend on the installed glTF pipeline.
6. Check the Tevy skeletal mesh and its fly/hang clips. Check Polyfork's named articulated parts; its GLB may import as a hierarchy of static meshes rather than a skinned skeletal mesh. It is still useful for custom animation/rigging, but is not automatically compatible with `AHKBatCreature`.
7. Re-run `Scripts/ue_editor/build_vertical_slice_map.py`. The builder searches `/Game/ThirdParty/Bats/Imported`, binds a discovered SkeletalMesh and best-effort animation sequences by clip name to the placed `AHKBatColonyDirector`. It falls back to the native `AHKBatCreature` class, so a Blueprint subclass is optional. Review the Output Log and manually assign any clips the importer named differently.
7. Do not treat LOD0/1/2 as automatically wired Unreal LODs. They are separately staged GLBs and must be configured as mesh LODs in the editor if the importer does not do so.

## Limitations and validation

The script imports files through Unreal's installed asset importer; it cannot launch the Unreal Editor from GitHub Actions. A successful GitHub asset download is not proof of a successful UE import. The editor import, skeleton/animation verification, material review and in-game test must be performed in UE 5.9. Preserve the attribution notice for the Polyfork model and the GreyFrogGames pack.
