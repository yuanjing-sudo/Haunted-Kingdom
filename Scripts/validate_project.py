#!/usr/bin/env python3
"""Fast repository checks. This does not replace an Unreal Engine 5.9 build."""
from __future__ import annotations

import json
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
errors: list[str] = []

project_path = ROOT / "HauntedKingdom.uproject"
if not project_path.is_file():
    errors.append("HauntedKingdom.uproject is missing.")
else:
    try:
        project = json.loads(project_path.read_text(encoding="utf-8"))
        if project.get("EngineAssociation") != "5.9":
            errors.append("EngineAssociation must be 5.9.")
        plugins = {item.get("Name") for item in project.get("Plugins", [])}
        for required in {"PCG", "Niagara", "GeometryCollectionPlugin", "GeometryScripting"}:
            if required not in plugins:
                errors.append(f"Required plugin entry missing: {required}")
    except (OSError, json.JSONDecodeError) as exc:
        errors.append(f"Cannot parse .uproject: {exc}")

build_file = ROOT / "Source/HauntedKingdom/HauntedKingdom.Build.cs"
if not build_file.is_file():
    errors.append("Module Build.cs is missing.")
else:
    build_text = build_file.read_text(encoding="utf-8")
    for module in ('"Core"', '"CoreUObject"', '"Engine"'):
        if module not in build_text:
            errors.append(f"Required Unreal module dependency missing: {module}")

required_sources = [
    "Source/HauntedKingdom/Public/HKInteractiveTree.h",
    "Source/HauntedKingdom/Private/HKInteractiveTree.cpp",
    "Source/HauntedKingdom/Public/HKDungeonLayoutGenerator.h",
    "Source/HauntedKingdom/Private/HKDungeonLayoutGenerator.cpp",
    "Source/HauntedKingdom/Public/HKBatCreature.h",
    "Source/HauntedKingdom/Private/HKBatCreature.cpp",
    "Source/HauntedKingdom/Public/HKPCGExclusionVolume.h",
    "Source/HauntedKingdom/Private/HKPCGExclusionVolume.cpp",
    "Source/HauntedKingdom/Public/HKEnemyCharacter.h",
    "Source/HauntedKingdom/Private/HKEnemyCharacter.cpp",
    "Source/HauntedKingdom/Public/HKEnemyAIController.h",
    "Source/HauntedKingdom/Private/HKEnemyAIController.cpp",
    "Source/HauntedKingdom/Public/HKWorldSimulationSubsystem.h",
    "Source/HauntedKingdom/Private/HKWorldSimulationSubsystem.cpp",
    "Source/HauntedKingdom/Public/HKEncounterDirectorSubsystem.h",
    "Source/HauntedKingdom/Private/HKEncounterDirectorSubsystem.cpp",\n    "Source/HauntedKingdom/Public/HKPlayerStealthComponent.h",\n    "Source/HauntedKingdom/Private/HKPlayerStealthComponent.cpp",\n    "Source/HauntedKingdom/Public/HKBreakableEnvironmentActor.h",\n    "Source/HauntedKingdom/Private/HKBreakableEnvironmentActor.cpp",\n    "Source/HauntedKingdom/Public/HKSequencePuzzleActor.h",\n    "Source/HauntedKingdom/Private/HKSequencePuzzleActor.cpp",\n    "Source/HauntedKingdom/Public/HKEnemySquadSubsystem.h",\n    "Source/HauntedKingdom/Private/HKEnemySquadSubsystem.cpp",\n    "Source/HauntedKingdom/Public/HKWeatherPresentationComponent.h",\n    "Source/HauntedKingdom/Private/HKWeatherPresentationComponent.cpp",\n    "Source/HauntedKingdom/Public/HKInteractableInterface.h",\n    "Source/HauntedKingdom/Private/HKInteractableInterface.cpp",\n    "Source/HauntedKingdom/Public/HKInteractionComponent.h",\n    "Source/HauntedKingdom/Private/HKInteractionComponent.cpp",\n    "Source/HauntedKingdom/Public/HKObjectiveSubsystem.h",\n    "Source/HauntedKingdom/Private/HKObjectiveSubsystem.cpp",
]
for relative in required_sources:
    if not (ROOT / relative).is_file():
        errors.append(f"Required gameplay source missing: {relative}")

for header in (ROOT / "Source/HauntedKingdom/Public").glob("*.h"):
    source = header.read_text(encoding="utf-8")
    generated = re.search(r'#include\s+"([^"]+\.generated\.h)"', source)
    includes = re.findall(r'^#include\s+"[^"]+"', source, flags=re.MULTILINE)
    if not generated:
        errors.append(f"{header.relative_to(ROOT)} has no generated.h include.")
    elif not includes or includes[-1] != generated.group(0):
        errors.append(f"{header.relative_to(ROOT)} must include its generated.h last.")

build_modules = build_text if build_file.is_file() else ""
for module in ('"AIModule"', '"NavigationSystem"', '"GameplayTasks"'):
    if module not in build_modules:
        errors.append(f"AI/navigation module dependency missing: {module}")

for source_path in (ROOT / "Source/HauntedKingdom/Private").glob("*.cpp"):
    source = source_path.read_text(encoding="utf-8")
    if "\x00" in source:
        errors.append(f"{source_path.relative_to(ROOT)} contains a NUL byte.")
    if r"\n" in source:
        errors.append(f"{source_path.relative_to(ROOT)} contains a literal backslash-n sequence.")

if errors:
    print("Project validation FAILED:")
    for error in errors:
        print(f" - {error}")
    sys.exit(1)

print("Project metadata and source-layout checks passed.")
print("Note: UnrealHeaderTool, C++ compilation, editor validation and packaging require UE 5.9.")
