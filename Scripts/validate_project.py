#!/usr/bin/env python3
"""Fast repository checks; this is not a substitute for an Unreal Engine 5.9 build."""
from __future__ import annotations
import json
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
ERRORS: list[str] = []
PROJECT = ROOT / "HauntedKingdom.uproject"
BUILD = ROOT / "Source/HauntedKingdom/HauntedKingdom.Build.cs"
PUBLIC = ROOT / "Source/HauntedKingdom/Public"
PRIVATE = ROOT / "Source/HauntedKingdom/Private"

if not PROJECT.is_file():
    ERRORS.append("HauntedKingdom.uproject is missing.")
else:
    try:
        project = json.loads(PROJECT.read_text(encoding="utf-8"))
        if project.get("EngineAssociation") != "5.9":
            ERRORS.append("EngineAssociation must be 5.9.")
        enabled = {entry.get("Name") for entry in project.get("Plugins", [])}
        for plugin in {"PCG", "Niagara", "GeometryCollectionPlugin", "GeometryScripting"}:
            if plugin not in enabled:
                ERRORS.append(f"Required plugin entry missing: {plugin}")
    except (OSError, json.JSONDecodeError) as exc:
        ERRORS.append(f"Cannot parse .uproject: {exc}")

if not BUILD.is_file():
    ERRORS.append("Module Build.cs is missing.")
    BUILD_TEXT = ""
else:
    BUILD_TEXT = BUILD.read_text(encoding="utf-8")
    for module in ('"Core"', '"CoreUObject"', '"Engine"', '"InputCore"', '"AIModule"', '"NavigationSystem"', '"GameplayTasks"'):
        if module not in BUILD_TEXT:
            ERRORS.append(f"Required Unreal module dependency missing: {module}")

REQUIRED = [
    "HKCharacter", "HKPlayerStealthComponent", "HKNoiseEmitterComponent", "HKNoiseSubsystem",
    "HKEnemyAIController", "HKEnemySquadSubsystem", "HKBreakableEnvironmentActor",
    "HKSequencePuzzleActor", "HKSequencePuzzleSwitch", "HKCheckpointActor", "HKInteractionComponent", "HKObjectiveSubsystem",
    "HKQuestSubsystem", "HKSaveSubsystem", "HKDungeonLayoutGenerator",
    "HKProceduralForest", "HKBatCreature", "HKPCGWorldActor",
    "HKWorldSimulationSubsystem", "HKEncounterDirectorSubsystem",
]
for name in REQUIRED:
    for folder, extension in ((PUBLIC, ".h"), (PRIVATE, ".cpp")):
        path = folder / f"{name}{extension}"
        if not path.is_file():
            ERRORS.append(f"Required gameplay source missing: {path.relative_to(ROOT)}")

for header in PUBLIC.glob("*.h"):
    source = header.read_text(encoding="utf-8")
    generated = re.search(r'#include\s+"([^"]+\.generated\.h)"', source)
    includes = re.findall(r'^#include\s+"[^"]+"', source, flags=re.MULTILINE)
    reflected = re.search(r'\b(UCLASS|USTRUCT|UENUM|UINTERFACE)\s*\(', source)
    if reflected and not generated:
        ERRORS.append(f"{header.relative_to(ROOT)} declares reflected types but has no generated.h include.")
    elif generated and (not includes or includes[-1] != generated.group(0)):
        ERRORS.append(f"{header.relative_to(ROOT)} must include its generated.h last.")
    if "\\\\n" in source:
        ERRORS.append(f"{header.relative_to(ROOT)} contains a literal backslash-n sequence.")

for source_path in PRIVATE.glob("*.cpp"):
    source = source_path.read_text(encoding="utf-8")
    if "\\x00" in source:
        ERRORS.append(f"{source_path.relative_to(ROOT)} contains a NUL byte.")
    if "\\\\n" in source:
        ERRORS.append(f"{source_path.relative_to(ROOT)} contains a literal backslash-n sequence.")

if ERRORS:
    print("Project validation FAILED:")
    for error in ERRORS:
        print(f" - {error}")
    sys.exit(1)
print("Project metadata and source-layout checks passed.")
print(f"Validated {len(list(PUBLIC.glob('*.h')))} headers and {len(list(PRIVATE.glob('*.cpp')))} implementation files.")
print("UnrealHeaderTool, C++ compilation, editor validation and packaging still require UE 5.9.")
