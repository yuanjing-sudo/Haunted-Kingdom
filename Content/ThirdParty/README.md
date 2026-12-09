# Third-party Unreal assets

Import downloaded/licensed assets into this folder structure:

- `Content/ThirdParty/PolyHaven/<AssetName>/`
- `Content/ThirdParty/ambientCG/<AssetName>/`
- `Content/ThirdParty/Fab/<Publisher>/<AssetName>/`

Do not commit large binary asset libraries to Git unless the repository owner explicitly chooses Git LFS and verifies the licences permit redistribution. Keep the asset source and licence details in `Docs/ASSET_CATALOG.md`.

No third-party binary assets are currently included in this repository. This folder is an import destination convention only.


## Bulk Kenney CC0 environment set

The pinned source manifest lists 1,500 static GLB meshes and 22 shared PNG textures. Build the binary ZIP using the GitHub Actions workflow or local downloader described in [Docs/BULK_ASSET_IMPORT.md](../../Docs/BULK_ASSET_IMPORT.md). Import the extracted folder into this directory; do not commit the ZIP or duplicate binary archive to Git.
