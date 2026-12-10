# Production Environment Quality System

This adds a repeatable production-readiness gate to the UE project. Rendering features are only a foundation: quality comes from authored assets, physically plausible materials, lighting, composition, animation, sound and measured performance.

## Rendering foundation
The project already enables Lumen global illumination/reflections, Nanite and Virtual Shadow Maps in Config/DefaultEngine.ini. Hardware ray tracing is not forced on because it is hardware-dependent. The scalability profiles are starting points and must be profiled on target hardware.

## Asset pipeline
1. Import source meshes, textures, skeletal meshes, animation and audio into predictable /Game/HauntedKingdom folders.
2. Keep source files and licence records in Content/ThirdParty/Source and Scripts/asset_register_template.csv. Never infer a licence from an import.
3. Run Scripts/ue_editor/audit_environment_assets.py inside UE 5.9 using Tools > Execute Python Script.
4. Inspect Saved/HauntedKingdom/Reports/environment_asset_audit.csv.
5. Resolve missing collision, material slots, texture metadata and LOD/Nanite suitability. The audit is non-destructive and never silently changes assets.
6. Validate representative assets in a real level under day, night, rain and fog lighting; check scale, texel density, roughness response, silhouette and collision.
7. Profile representative camera views on minimum target hardware before increasing density or shadow cost.

## Acceptance gates
- Architecture: modular dimensions align; bevels and edge wear are authored; collision is simplified and walkable surfaces are tested.
- Environment meshes: correct scale and pivots; Nanite suitability reviewed; conventional LODs retained where Nanite is unsuitable; foliage uses suitable masked materials and shadow settings.
- Materials: physically based albedo, metallic, roughness and normal inputs; no implausible metallic stone or uniformly glossy surfaces; controlled material-instance variation.
- Textures: correct colour space, compression, mip generation and resolution for viewing distance.
- Skeletal assets: skeleton, physics asset, retargeting, animation transitions and root-motion assumptions reviewed.
- Collision: simple collision for gameplay and navigation; complex collision only where justified.
- Provenance: publisher, source URL, exact licence and attribution obligations recorded before shipping.
- Performance: GPU/CPU timings, memory, draw calls, shader compilation and streaming tested in packaged builds.

## World-building architecture
The production world combines authored landmarks with procedural supporting ecology. PCG must consume exclusion volumes and biome masks, respect roads, water, slopes and building footprints, and use deterministic seeds. Landmark architecture is authored/assembled; PCG dresses and extends it rather than inventing critical navigation or story spaces.

Forest generation needs multiple species and age/size distributions, spatial exclusion, ground projection, slope and biome rules, trail clearance and density budgets. HISM/PCG instances are for static dressing; close interactive trees require dedicated actors and physics assets. Avoid expensive per-instance collision across an entire forest.

## Realism systems and limits
- Lumen: dynamic indirect lighting/reflections; tune emissive contribution, exposure and reflection quality per scene.
- Nanite: dense static geometry; not a replacement for good silhouettes, materials, collision or skeletal animation.
- Chaos: rigid bodies, constraints and supported cloth/destruction workflows; not a full fluid solver or botanical biomechanics simulator.
- Niagara: rain, mist, dust, embers and localized effects; budget overdraw and GPU particles.
- Skeletal animation/Control Rig: authored bat wing rigs and animation clips; code alone cannot create high-quality deformation.
- MetaSounds/spatial audio: surface-aware footsteps, occlusion/reverb and reactive ambience; requires authored audio assets.

## Validation
GitHub validation checks script syntax and integration markers. Only UnrealHeaderTool, an Editor build, executing the audit in UE 5.9, lighting review, profiling and packaged runtime tests establish engine-side correctness. Never label an asset or level production-ready from successful import alone.
