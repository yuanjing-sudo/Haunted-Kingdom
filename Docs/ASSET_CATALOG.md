# Haunted Kingdom — Curated Free Asset Catalog

**Purpose:** a practical, licence-aware shortlist for building the first visually rich UE 5.9 environment. The selection prioritises realistic nature, gothic stone, ruins, ground surfaces, and atmospheric lighting. All items below were checked against the linked publisher pages during research on 9 December 2026; re-check the source terms when importing and before shipping.

> Important: this is an asset acquisition manifest, not a claim that the binary assets have already been downloaded or imported. The repository stores links and integration guidance, not large third-party asset archives.

## Bulk environment asset library — 1,500 meshes + 22 textures

A second, deliberately stylized environment library is indexed separately in [Scripts/kenney_cc0_asset_manifest.csv](../Scripts/kenney_cc0_asset_manifest.csv). It contains 1,500 individual GLB static meshes and 22 shared PNG textures from 15 Kenney kits, pinned to source commit `3694c6879e487c108f55677be7dd2ca75b07cc3b`. The source mirror describes the library as Kenney CC0. The downloadable bundle is built by [the local downloader](../Scripts/download_kenney_cc0_bundle.py) or the [GitHub Actions workflow](../.github/workflows/build-kenney-asset-bundle.yml). Read [the bulk import guide](BULK_ASSET_IMPORT.md). The collection is stylized low-poly art; keep it visually separate from realistic scanned hero assets.

## Priority 1 — high-value realistic assets

| Priority | Asset | Intended use | Source / licence |
|---|---|---|---|
| P0 | [Fir Tree 01](https://polyhaven.com/a/fir_tree_01) | Hero conifers and forest silhouettes; contains several trees and detailed foliage textures. Very large high-detail source package (roughly 1 GB at full listing resolution); inspect LODs and optimize for real-time use before world-wide PCG placement. | Poly Haven, CC0 |
| P0 | [Pine Tree 01](https://polyhaven.com/a/pine_tree_01) | Secondary conifer variation and forest edges. Very large high-detail source package (roughly 1.3 GB at full listing resolution); inspect LODs and optimize for real-time use before world-wide PCG placement. | Poly Haven, CC0 |
| P0 | [Dead Tree Trunk](https://polyhaven.com/a/dead_tree_trunk) | Fallen logs, forest-floor dressing and deadwood clusters. | Poly Haven, CC0 |
| P0 | [Single Root](https://polyhaven.com/a/single_root) | Exposed roots and forest-floor set dressing. | Poly Haven, CC0 |
| P0 | [Forest Ground 01](https://polyhaven.com/a/forrest_ground_01) | Leaf litter, dry grass, twigs and mossy soil for forest floor blending. | Poly Haven, CC0 |
| P0 | [Forest Ground 03](https://polyhaven.com/a/forrest_ground_03) | Pine needles, compact soil and leaf litter. | Poly Haven, CC0 |
| P0 | [Forest Ground 04](https://polyhaven.com/a/forest_ground_04) | Dry soil, gravel and stones for paths and woodland clearings. | Poly Haven, CC0 |
| P1 | [Leaves Forest Ground](https://polyhaven.com/a/leaves_forest_ground) | Dense leaf-litter material for autumn forest and dead orchard transitions. | Poly Haven, CC0 |
| P0 | [Mossy Stone Wall](https://polyhaven.com/a/mossy_stone_wall) | Castle exterior, graveyard walls, crypts and damp ruins. | Poly Haven, CC0 |
| P0 | [Castle Wall Slates](https://polyhaven.com/a/castle_wall_slates) | Gothic castle masonry material. | Poly Haven, CC0 |
| P0 | [Castle Wall Variation](https://polyhaven.com/a/castle_wall_varriation) | Secondary masonry material to break repetition. | Poly Haven, CC0 |
| P0 | [Medieval Wall 02](https://polyhaven.com/a/medieval_wall_02) | Medieval stone wall surfaces for castle and village structures. | Poly Haven, CC0 |
| P1 | [Bellapais Abbey Ruins HDRI](https://polyhaven.com/a/bellapais_abbey_ruins) | Lighting and mood reference for ruined medieval architecture; HDRI is not a substitute for a level mesh. | Poly Haven, CC0 |
| P1 | [Gothic Statue](https://polyhaven.com/models?q=Gothic%20Statue) | Search result for gothic statue prop; inspect the individual asset page and geometry before use. | Poly Haven model library, CC0 |
| P1 | [Trees collection](https://polyhaven.com/models/nature/trees) | Additional tree silhouettes, saplings and species. | Poly Haven, CC0 |
| P1 | [Rocks & Stone models](https://polyhaven.com/models/nature/rocks) | Rock clusters and cliff dressing; inspect individual LODs and collision. | Poly Haven, CC0 |
| P1 | [Nature models](https://polyhaven.com/models/nature) | Plants, roots, logs and natural props. | Poly Haven, CC0 |
| P1 | [Stone textures](https://polyhaven.com/textures/stone) | Cobblestone, wall, rubble, slate and worn masonry surfaces. | Poly Haven, CC0 |
| P1 | [Forest ground / natural surfaces](https://polyhaven.com/textures/ground) | Forest floor, mud, soil, leaf litter and paths; filter for weathered/mossy assets. | Poly Haven, CC0 |

Poly Haven states that its HDRIs, textures and 3D models are CC0 and may be used commercially, modified and redistributed without attribution. See [official licence](https://polyhaven.com/license). Still retain a local asset register and record the exact source page/version for each imported item.

## Priority 2 — additional material library

| Library | Use | Licence / notes |
|---|---|---|
| [ambientCG Ground 106](https://ambientcg.com/view?id=Ground106) | Photogrammetric forest/riverbed ground with dirt, leaves, mud and uneven soil; useful for swamp and woodland base layers. | CC0 1.0. |
| [ambientCG Ground 094 C](https://ambientcg.com/view?id=Ground094C) | Damp, dark, gritty, wet earth material for swamp paths and muddy clearings. | CC0 1.0. |
| [ambientCG Ground 050](https://ambientcg.com/view?id=Ground050) | Mud and puddle material for wet terrain. | CC0 1.0. |
| [ambientCG](https://ambientcg.com/) | Large PBR material library: mud, bark, leaves, stone, brick, wood, gravel, moss and worn surfaces. | CC0 1.0; raw files may be included in a game. Read [official licence](https://docs.ambientcg.com/license/).
| [Quixel Megascans Starter Content on Fab](https://www.fab.com/sellers/Quixel%20Megascans?ui_filter_price=1&is_free=1) | Photogrammetry rocks, surfaces, decals, foliage and environment assets. Best first stop for production-quality scanned detail. | Free selection; Fab Standard Licence applies. Some tree packs and scenes are Unreal Engine-only. Check each listing and current EULA. |
| [Fab free content](https://www.unrealengine.com/fabfreecontent) | Rotating free asset drops and permanently free community assets. | Terms vary by listing; confirm before adding to the project. |
| [Poly Haven collections](https://polyhaven.com/all) | Curated environments, models, HDRIs and PBR materials. | CC0. |

Epic documents free Fab content and the free Megascans starter selection in its [official UE documentation](https://dev.epicgames.com/documentation/en-us/unreal-engine/free-epic-games-content-for-unreal-engine). Fab's [EULA](https://www.fab.com/eula) governs Fab content. Do not assume all Fab assets are CC0 or permit redistribution of raw files.

## Asset-to-biome assignment

| Biome / location | First assets to import | Additional assets still needed |
|---|---|---|
| Darkwood | Fir Tree 01, Pine Tree 01, Dead Tree Trunk, Single Root, forest-ground PBR | Ferns, shrubs, saplings, leaf litter, mushrooms, varied rocks |
| Dead Orchard | Dead Tree Trunk, weathered bark/wood and dry soil materials | Twisted orchard tree mesh, broken fence kit, dead leaves |
| Swamp | Mud/peat PBR, roots, weathered wood, rocks | Cypress knees, reeds, cattails, shallow-water materials, fog Niagara |
| Pumpkin Fields | Soil, grass, wood and stone surfaces | Pumpkin meshes, crop rows, scarecrow, fences, barn/mill modular kit |
| Graveyard | Mossy Stone Wall, Gothic Statue, cobblestone and slate | Gravestones, mausoleums, wrought-iron fence, candles/lanterns |
| Castle Grounds | Castle Wall Slates, Castle Wall Variation, Medieval Wall 02, Gothic Statue | Modular castle kit, towers, battlements, doors, roof pieces, banners |
| Ruins | Mossy Stone Wall, Medieval Wall 02, Dead Tree Trunk, rubble textures | Broken columns, modular arches, collapsed roof pieces, rubble clusters |

## Import and integration workflow

1. In Epic Games Launcher, install/open the UE 5.9 project and use Fab integration to add assets to the project. For Poly Haven and ambientCG, download the preferred FBX/glTF model or PBR texture set from the publisher and import through the Content Browser.
2. Put third-party content under `Content/ThirdParty/<Publisher>/<AssetName>/`. Do not rename original files until the import is verified.
3. For PBR textures, create material instances with correct channel mapping. Poly Haven commonly offers DirectX and OpenGL normal maps: use the DirectX version for Unreal unless the asset's page says otherwise. Pack ORM only after checking the individual channels. Start with 2K for large terrain surfaces and 1K–2K for distant props; do not blindly import 8K/16K maps everywhere. The detailed Fir Tree 01 and Pine Tree 01 source packages are very large at full listing resolution, so evaluate reduced-resolution exports or the free Unreal-ready tree packs in Fab first.
4. For foliage, validate masked material settings, two-sided foliage shading, wind response, LOD/Nanite suitability and shadow cost. Do not assume a high-poly model is automatically performant.
5. Make PCG static-mesh spawners reference the imported meshes. Build separate species branches and use slope, altitude, moisture, road distance and clearing masks.
6. Create a small 100 m × 100 m test region first. Validate silhouettes, scale, material response, collision and traversal before increasing density.
7. Keep the asset source, licence, download date, original filename, import path and any modifications in the project's asset register.

## What cannot be sourced as a drop-in download

The central haunted castle, bespoke village architecture, graveyard set, unique enemy characters, hero animations, quest props and cinematic audio should be treated as custom production assets. Free libraries can provide excellent scanned surfaces and natural props, but they will not assemble a coherent signature castle or a finished horror game automatically. Build a modular castle kit or choose a suitable Fab pack only after inspecting the exact listing, visual style, UE version and licence.

## Official licence references

- [Poly Haven licence](https://polyhaven.com/license) — CC0.
- [ambientCG licence](https://docs.ambientcg.com/license/) — CC0 1.0 Universal.
- [Fab EULA](https://www.fab.com/eula) — terms for Fab content; check listing-specific details.
- [Epic free content documentation](https://dev.epicgames.com/documentation/en-us/unreal-engine/free-epic-games-content-for-unreal-engine).
