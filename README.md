# Haunted Kingdom

**Unreal Engine 5.9 · C++ · Third-person open-world horror adventure**

Explore a cursed kingdom swallowed by ancient forests. Discover a colossal haunted castle, forgotten villages, underground tunnels, trap-filled dungeons and secrets hidden beneath the royal grounds. The world is intended to feel atmospheric and explorable rather than like a sequence of disconnected levels.

## Project status

This repository contains the initial C++ gameplay foundation and Unreal project descriptor. It is a code scaffold, not a complete playable game yet. Art, animation, audio, level geometry and other binary Unreal assets must be created or imported through the Unreal Editor.

## Target experience

- A large, explorable haunted kingdom with a castle at its centre.
- Dense surrounding forests, ruins, graveyards and abandoned settlements.
- Secret passages, underground tunnels and interconnected dungeon spaces.
- Environmental traps and readable world-based puzzles.
- Pumpkin patches, eerie harvest decorations and seasonal visual storytelling.
- Atmospheric lighting, fog, weather, spatial audio and cinematic presentation.
- Exploration-first gameplay with interaction, sprinting and jumping.

## Requirements

- Unreal Engine **5.9**
- Visual Studio 2022 with Desktop development with C++ and Game development with C++ workloads (Windows), or the supported C++ toolchain for your platform.
- Git with Git LFS recommended for large binary assets.

## Open the project

1. Clone this repository.
2. Open `HauntedKingdom.uproject` with Unreal Engine 5.9.
3. Allow Unreal to generate project files and compile the C++ module.
4. Open the project in the editor and create the initial map and input assets.
5. Set the project's default GameMode and PlayerController in Project Settings when the first playable map is ready.

## Source layout

```
HauntedKingdom/
├── Config/
├── Content/                 # Unreal assets (created in the Editor)
├── Source/
│   └── HauntedKingdom/
│       ├── Public/
│       └── Private/
├── HauntedKingdom.uproject
└── README.md
```

## Current C++ foundation

- `AHKGameMode`: default game mode and player pawn selection.
- `AHKCharacter`: third-person movement, camera controls, jump, sprint and interaction tracing.
- `UHKInteractable`: interface for objects the player can interact with.
- `AHKInteractableActor`: reusable base actor implementing the interaction interface.

## Input mappings

The starter character uses `MoveForward`, `MoveRight`, `Turn`, `LookUp`, `Jump`, `Sprint` and `Interact`. These are defined in `Config/DefaultInput.ini`.

## Development principles

- Keep gameplay systems modular and data-driven.
- Prefer Blueprint extension points for designers while keeping core rules in C++.
- Use Unreal's asset system for meshes, materials, sounds, animation and levels.
- Profile large environments early; use World Partition, HLODs, Nanite and foliage instancing where appropriate.
- Do not commit generated build folders or Derived Data Cache.
- Use Git LFS for large binary assets and coordinate asset changes to avoid repository bloat.

## Important

The source code has not yet been compiled against an installed Unreal Engine 5.9 toolchain. Compile and test it in the editor before building further systems.