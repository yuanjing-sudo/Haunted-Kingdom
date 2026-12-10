# Bat creature and animation pipeline

## Pinned animated source asset

- **Asset:** Bat, v1 LOD0 GLB
- **Publisher:** tevy.dev
- **Pinned URL:** https://tevy.dev/models/bat/v1/lod0.glb
- **Publisher-stated licence:** CC0 1.0 Universal
- **Publisher-stated contents:** 4,384 triangles, three LODs, flying animation (0.3 s), hanging animation (2 s).
- **Staging path:** `Content/ThirdParty/Bats/Source/Bat_CC0_v1.glb`
- **Acquisition:** manually run the GitHub Actions workflow **Acquire bat creature assets**. The binary is not in the repository until that workflow successfully downloads and commits it.

## Other candidate animation sources

- [Animated Monsters Bat](https://models.codelove.in/models/q-monsters-bat/) — publisher describes a rigged CC0 GLB and a 10-animation pack. Verify the downloaded archive's licence file and animation quality before adoption.
- [Flying Bat Character](https://greyfroggames.itch.io/flying-bat-character) — publisher states CC BY 4.0 and lists fly, sit, wing expansion and hang clips. Retain attribution and licence if imported.
- [Pale-Eyed Crypt Bat](https://polyfork.dev/asset/bat-base) — publisher describes independently articulated wing/limb parts. Verify the exact edition's licence before redistribution.

Only the pinned tevy GLB is included in the automated acquisition workflow. The other entries are candidates, not included assets.

## UE 5.9 import

1. Import the GLB as a Skeletal Mesh using an available glTF/Interchange importer, or open it in Blender and export FBX if the importer is unavailable.
2. Confirm the skeleton, skin weights, embedded materials and both animation clips imported correctly.
3. Create a Blueprint child of `AHKBatCreature`; assign the skeletal mesh and map the hanging, flying, takeoff, landing, perch and grooming clips to its exposed properties.
4. Tune `HangingRotationOffset` for the skeleton's forward/up axes. Call `HangFrom` with a ceiling or branch component; call `PerchAt` for upright resting.
5. Test animation looping, clip transitions, claw attachment and scale in the actual level.
6. For production animation, add alert/head tracking, wing-fold adjustment, drop launch, bank turns, dive/pull-up, braking flare, landing/claw latch, grooming and sleep-twitch clips.
7. Keep full skeletal animation for close bats. Use Niagara/instanced silhouettes or simplified animation for distant swarms.

## Code scope

`AHKBatCreature` provides a stateful actor controller for hanging, perching, takeoff, flight and landing, with exposed animation assets and basic target steering. It does not procedurally generate a rig or fabricate animation clips. The visible wing flap, membrane deformation, toe/claw grasp, ear motion and body breathing come from the imported skeletal mesh and animation data. UE 5.9 import, compilation and in-level animation tests remain to be performed.
