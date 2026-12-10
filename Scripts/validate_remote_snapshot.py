#!/usr/bin/env python3
"""Validate the public SHA-256 Unreal project snapshot without git checkout."""
from __future__ import annotations
import ast
import csv
import json
import os
import re
import sys
import urllib.request

OWNER_REPO = "yuanjing-sudo/Haunted-Kingdom"
REF = os.environ.get("GITHUB_SHA", "main")
API = f"https://api.github.com/repos/{OWNER_REPO}/git/trees/{REF}?recursive=1"
RAW = f"https://raw.githubusercontent.com/{OWNER_REPO}/{REF}/"
HEADERS = {"User-Agent": "HauntedKingdom-Project-Validator/1.2"}
GITHUB_TOKEN = os.environ.get("GITHUB_TOKEN")
if GITHUB_TOKEN:
    HEADERS["Authorization"] = f"Bearer {GITHUB_TOKEN}"

def fetch(url: str) -> bytes:
    request_headers = dict(HEADERS)
    # The token is only needed for the rate-limited GitHub API tree request;
    # never forward it to raw.githubusercontent.com asset downloads.
    if not url.startswith("https://api.github.com/"):
        request_headers.pop("Authorization", None)
    request = urllib.request.Request(url, headers=request_headers)
    with urllib.request.urlopen(request, timeout=30) as response:
        return response.read()

errors: list[str] = []
try:
    tree = json.loads(fetch(API).decode("utf-8"))["tree"]
except Exception as exc:
    print(f"Unable to retrieve repository tree: {exc}")
    sys.exit(2)
files = {entry["path"] for entry in tree if entry.get("type") == "blob"}
required = {
    "HauntedKingdom.uproject", "Source/HauntedKingdom/HauntedKingdom.Build.cs",
    "Scripts/asset_register_template.csv",
    "Source/HauntedKingdom/Public/HKPCGExclusionVolume.h",
    "Source/HauntedKingdom/Private/HKPCGExclusionVolume.cpp",
    "Scripts/ue_editor/build_haunted_kingdom_pcg_advanced.py", "Scripts/ue_editor/audit_pcg_graphs.py",
    "Docs/ADVANCED_PCG_WORLD_GENERATION.md",
    "Source/HauntedKingdom/Public/HKForestSpeciesProfile.h",
    "Source/HauntedKingdom/Private/HKForestSpeciesProfile.cpp",
    "Source/HauntedKingdom/Public/HKForestEcologyRegion.h",
    "Source/HauntedKingdom/Private/HKForestEcologyRegion.cpp",
    "Source/HauntedKingdom/Public/HKForestEcologySubsystem.h",
    "Source/HauntedKingdom/Private/HKForestEcologySubsystem.cpp",
    "Docs/FOREST_ECOLOGY_SIMULATION.md",
    "Source/HauntedKingdom/Public/HKHydrologySubsystem.h",
    "Source/HauntedKingdom/Private/HKHydrologySubsystem.cpp",
    "Source/HauntedKingdom/Public/HKWildlifeHabitatProfile.h",
    "Source/HauntedKingdom/Private/HKWildlifeHabitatProfile.cpp",
    "Source/HauntedKingdom/Public/HKWildlifeHabitatRegion.h",
    "Source/HauntedKingdom/Private/HKWildlifeHabitatRegion.cpp",
    "Source/HauntedKingdom/Public/HKWildlifeHabitatSubsystem.h",
    "Source/HauntedKingdom/Private/HKWildlifeHabitatSubsystem.cpp",
    "Source/HauntedKingdom/Public/HKCastleDrainageOutlet.h",
    "Source/HauntedKingdom/Private/HKCastleDrainageOutlet.cpp",
    "Source/HauntedKingdom/Public/HKBatColonyDirector.h",
    "Source/HauntedKingdom/Private/HKBatColonyDirector.cpp",
    "Source/HauntedKingdom/Public/HKWorldSaveGame.h",
    "Source/HauntedKingdom/Private/HKSaveSubsystem.cpp",
    "Source/HauntedKingdom/Public/HKWildlifeHabitatRegion.h",
    "Source/HauntedKingdom/Private/HKWildlifeHabitatRegion.cpp",
    "Source/HauntedKingdom/Public/HKForestEcologySubsystem.h",
    "Source/HauntedKingdom/Private/HKForestEcologySubsystem.cpp",
    "Source/HauntedKingdom/Public/HKBatCreature.h",
    "Source/HauntedKingdom/Private/HKBatCreature.cpp",
}
for path in sorted(required - files):
    errors.append(f"Required file missing: {path}")

try:
    project = json.loads(fetch(RAW + "HauntedKingdom.uproject").decode("utf-8"))
    if project.get("EngineAssociation") != "5.9": errors.append("EngineAssociation must be 5.9.")
    plugins = {entry.get("Name") for entry in project.get("Plugins", [])}
    for name in {"PCG", "Niagara", "GeometryCollectionPlugin"}:
        if name not in plugins: errors.append(f"Required plugin entry missing: {name}")
except Exception as exc:
    errors.append(f"Unable to validate .uproject: {exc}")

try:
    build = fetch(RAW + "Source/HauntedKingdom/HauntedKingdom.Build.cs").decode("utf-8")
    for module in ('"Core"', '"CoreUObject"', '"Engine"'):
        if module not in build: errors.append(f"Required Unreal module dependency missing: {module}")
except Exception as exc:
    errors.append(f"Unable to validate Build.cs: {exc}")

source_paths = sorted(path for path in files if
    (path.startswith("Source/HauntedKingdom/Public/") and path.endswith(".h")) or
    (path.startswith("Source/HauntedKingdom/Private/") and path.endswith(".cpp")))
for path in source_paths:
    try: source = fetch(RAW + path).decode("utf-8")
    except Exception as exc:
        errors.append(f"Unable to fetch {path}: {exc}")
        continue
    if path.endswith(".h"):
        generated = re.search(r'#include\s+"([^"]+\.generated\.h)"', source)
        includes = re.findall(r'^#include\s+"[^"]+"', source, flags=re.MULTILINE)
        reflected = re.search(r'\b(UCLASS|USTRUCT|UENUM|UINTERFACE)\s*\(', source)
        if reflected and not generated: errors.append(f"{path} declares reflected types but has no generated.h include.")
        elif generated and (not includes or includes[-1] != generated.group(0)):
            errors.append(f"{path} must include its generated.h last.")
    if "\x00" in source: errors.append(f"{path} contains a NUL byte.")
    if r"\n" in source: errors.append(f"{path} contains a literal backslash-n sequence.")

try:
    reader = csv.DictReader(fetch(RAW + "Scripts/asset_register_template.csv").decode("utf-8").splitlines())
    columns = {"asset_name","publisher","source_url","license","download_date","original_filename","unreal_content_path","notes"}
    if not columns.issubset(set(reader.fieldnames or [])): errors.append("Asset register is missing required columns.")
    rows = list(reader)
    if not rows: errors.append("Asset register has no entries.")
    for index,row in enumerate(rows,start=2):
        if not (row.get("asset_name") or "").strip(): errors.append(f"Asset register line {index}: missing asset_name.")
        if not (row.get("source_url") or "").strip().startswith("https://"): errors.append(f"Asset register line {index}: source_url must use HTTPS.")
        if not (row.get("license") or "").strip(): errors.append(f"Asset register line {index}: licence is missing.")
except Exception as exc: errors.append(f"Unable to validate asset register: {exc}")

def validate_editor_script(path: str, tokens: tuple[str, ...]) -> None:
    try:
        source = fetch(RAW + path).decode("utf-8")
        ast.parse(source, filename=path.rsplit("/",1)[-1])
        for token in tokens:
            if token not in source: errors.append(f"{path} missing integration token: {token}")
    except Exception as exc: errors.append(f"{path} syntax/integration validation failed: {exc}")

validate_editor_script("Scripts/ue_editor/build_haunted_kingdom_pcg_advanced.py", (
    "PCGGetLandscapeSettings","PCGGetPrimitiveSettings","PCGDifferenceSettings",
    "PCGSubgraphSettings","PCGLandscapeLayerSamplerSettings","LANDSCAPE_LAYER_BY_BIOME","CLUSTER_RECIPES"))
try:
    biome_actor = fetch(RAW + "Source/HauntedKingdom/Private/HKBiomeRegionActor.cpp").decode("utf-8")
    for token in ("HashCombine(BiomeHash, RegionHash)", "GetActorLocation()", "PointsPerSquaredMeter", "DuplicateObject<UPCGGraph>", "CalculateEcologicalDensityScale", "EcologyRegenerationThreshold", "PCGComponent->Generate(true)"):
        if token not in biome_actor: errors.append(f"Biome PCG deterministic generation integration missing {token}.")
except Exception as exc:
    errors.append(f"Biome PCG deterministic generation validation failed: {exc}")

validate_editor_script("Scripts/ue_editor/build_vertical_slice_map.py", (
    "L_HauntedKingdom_VerticalSlice","HKSequencePuzzleSwitch","HKCheckpointActor","HKCastleDrainageOutlet","HKWildlifeHabitatRegion","HKBatRoostActor","HKBatColonyDirector","bind_imported_bat_appearance","ensure_bat_habitat_profile","DataAssetFactory","HKPatrolPoint","NavMeshBoundsVolume"))
validate_editor_script("Scripts/ue_editor/audit_pcg_graphs.py", ("PCGGraphAudit.csv", "inspect_mesh_references", "EXPECTED_GRAPH_COUNT", "PCGGraph"))
validate_editor_script("Scripts/ue_editor/audit_environment_assets.py", (
    "EditorAssetLibrary","nanite_settings","body_setup","environment_asset_audit.csv"))

for path in ("Docs/PRODUCTION_ENVIRONMENT_QUALITY_SYSTEM.md","Config/DefaultScalability.ini",
             "Docs/FOREST_ECOLOGY_SIMULATION.md", "Docs/LIVING_WORLD_INTERACTION_SYSTEMS.md",
             "Source/HauntedKingdom/Private/Tests/HKForestEcologyTests.cpp",
             "Source/HauntedKingdom/Private/Tests/HKLivingWorldTests.cpp"):
    if path not in files: errors.append(f"Required production document/config missing: {path}")

try:
    profile = fetch(RAW + "Source/HauntedKingdom/Private/HKForestSpeciesProfile.cpp").decode("utf-8")
    ecology = fetch(RAW + "Source/HauntedKingdom/Private/HKForestEcologySubsystem.cpp").decode("utf-8")
    forest = fetch(RAW + "Source/HauntedKingdom/Private/HKProceduralForest.cpp").decode("utf-8")
    forest_header = fetch(RAW + "Source/HauntedKingdom/Public/HKProceduralForest.h").decode("utf-8")
    for token in ("EvaluateClimateSuitability","EvaluateWindStability"):
        if token not in profile: errors.append(f"Species profile implementation missing {token}.")
    for token in ("ApplyDisturbance","MaxCellsPerStep","FindRegion","SimulateCell"):
        if token not in ecology: errors.append(f"Ecology subsystem missing {token}.")
    if "EvaluateSite(Position)" not in forest: errors.append("Procedural forest is not connected to ecology site evaluation.")
    region = fetch(RAW + "Source/HauntedKingdom/Private/HKForestEcologyRegion.cpp").decode("utf-8")
    if "RegisterBiome(BiomeId" not in region: errors.append("Ecology regions are not registered with the world biome simulation.")
    for token in ("bUseEcologySimulation","MinimumEcologySuitability","WindResponse"):
        if token not in forest_header: errors.append(f"Procedural forest header missing integration property: {token}")
    wind_response = fetch(RAW + "Source/HauntedKingdom/Private/HKWindResponseComponent.cpp").decode("utf-8")
    wind_response += fetch(RAW + "Source/HauntedKingdom/Public/HKWindResponseComponent.h").decode("utf-8")
    if "SetTargetComponent" not in wind_response: errors.append("Wind response component cannot be assigned to generated foliage.")
    for token in ("HK_WindDirection","HK_WindStrength","HK_WindGust","HK_WindTurbulence","HK_WindTime"):
        if token not in wind_response: errors.append(f"Wind response parameter missing: {token}")
    hydrology = fetch(RAW + "Source/HauntedKingdom/Private/HKHydrologySubsystem.cpp").decode("utf-8")
    hydrology_header = fetch(RAW + "Source/HauntedKingdom/Public/HKHydrologySubsystem.h").decode("utf-8")
    for token in ("SampleAt","SampleExistingAt","ApplyCompaction","DrainSurfaceWater","SimulateCell","GetWeatherRainRate","PendingRunoff"):
        if token not in hydrology + hydrology_header: errors.append(f"Hydrology subsystem missing {token}.")
    ecology_source = fetch(RAW + "Source/HauntedKingdom/Private/HKForestEcologySubsystem.cpp").decode("utf-8")
    habitat_source = fetch(RAW + "Source/HauntedKingdom/Private/HKWildlifeHabitatSubsystem.cpp").decode("utf-8")
    if "SampleAt(" in ecology_source or "SampleAt(" in habitat_source:
        errors.append("Passive ecology queries are creating hydrology cells instead of using non-allocating samples.")
    bat_header = fetch(RAW + "Source/HauntedKingdom/Public/HKBatCreature.h").decode("utf-8")
    bat_source = fetch(RAW + "Source/HauntedKingdom/Private/HKBatCreature.cpp").decode("utf-8")
    for token in ("MaximumBankAngle","FlightBobAmplitudeCm","IndividualSpeedVariation"):
        if token not in bat_header: errors.append(f"Bat flight tuning property missing: {token}.")
    for token in ("FindDeltaAngleDegrees","SetActorTickEnabled","AnimationRandom.FRandRange"):
        if token not in bat_source: errors.append(f"Bat flight/animation behavior missing: {token}.")
    living_tests = fetch(RAW + "Source/HauntedKingdom/Private/Tests/HKLivingWorldTests.cpp").decode("utf-8")
    for token in ("HabitatInputRobustness","Nocturnal species score improves at night","Extreme environment input remains finite"):
        if token not in living_tests: errors.append(f"Living-world automation test missing: {token}.")
    world_header = fetch(RAW + "Source/HauntedKingdom/Public/HKWorldSimulationSubsystem.h").decode("utf-8")
    world_source = fetch(RAW + "Source/HauntedKingdom/Private/HKWorldSimulationSubsystem.cpp").decode("utf-8")
    for token in ("CaptureBiomeStates","RestoreBiomeStates","SaveGame"):
        if token not in world_header: errors.append(f"World ecology save interface missing {token}.")
    for token in ("CaptureBiomeStates","RestoreBiomeStates","RestoreLimit"):
        if token not in world_source: errors.append(f"World ecology persistence implementation missing {token}.")
    save_header = fetch(RAW + "Source/HauntedKingdom/Public/HKWorldSaveGame.h").decode("utf-8")
    save_source = fetch(RAW + "Source/HauntedKingdom/Private/HKSaveSubsystem.cpp").decode("utf-8")
    if "SaveVersion = 4" not in save_header or "SaveVersion = 4" not in save_source:
        errors.append("World save format was not upgraded to version 3.")
    for token in ("HydrologyCells","BiomeStates","SimulationWorldHours","ForestCells","ForestSimulationYears","HabitatRegions","HabitatDisturbanceStates"):
        if token not in save_header + save_source: errors.append(f"World save payload missing {token}.")
    habitat_region = fetch(RAW + "Source/HauntedKingdom/Private/HKWildlifeHabitatRegion.cpp").decode("utf-8")
    for token in ("GetHumanDisturbance","RestoreHumanDisturbance","GetPersistentRegionId","PersistentRegionId"):
        if token not in habitat_region + fetch(RAW + "Source/HauntedKingdom/Public/HKWildlifeHabitatRegion.h").decode("utf-8"):
            errors.append(f"Habitat disturbance persistence missing {token}.")
    for token in ("CaptureSaveData","RestoreSaveData","CaptureBiomeStates","RestoreBiomeStates","CaptureHabitatDisturbanceStates","RestoreHabitatDisturbanceStates","ForestSimulationYears","HabitatRestoreLimit","HabitatActors.Sort"):
        if token not in save_source: errors.append(f"Checkpoint subsystem is not wired to {token}.")
    if "SaveObject->SaveVersion != 4" not in save_source or "SaveObject->SaveVersion != 3" not in save_source:
        errors.append("Checkpoint loader does not preserve compatibility with version 3 saves.")
    habitat = fetch(RAW + "Source/HauntedKingdom/Private/HKWildlifeHabitatSubsystem.cpp").decode("utf-8")
    for token in ("EvaluateHabitat","UHKHydrologySubsystem","UHKForestEcologySubsystem","AddBiomePressure"):
        if token not in habitat: errors.append(f"Wildlife habitat integration missing {token}.")
    tree = fetch(RAW + "Source/HauntedKingdom/Private/HKInteractiveTree.cpp").decode("utf-8")
    for token in ("UHKWindFieldSubsystem","SampleWindAt","ApplyDisturbance"):
        if token not in tree: errors.append(f"Interactive tree environmental integration missing {token}.")
    if "ApplyCompaction" not in ecology: errors.append("Forest disturbance is not propagated to hydrology compaction.")
    for token in ("FHKHydrologySaveCell","CaptureSaveData","RestoreSaveData"):
        if token not in hydrology_header: errors.append(f"Hydrology save interface missing {token}.")
    for token in ("CaptureSaveData","RestoreSaveData","PendingRunoff","ClosestX","RestoreLimit"):
        if token not in hydrology: errors.append(f"Hydrology persistence/flow implementation missing {token}.")
    forest_header = fetch(RAW + "Source/HauntedKingdom/Public/HKForestEcologySubsystem.h").decode("utf-8")
    forest_source = fetch(RAW + "Source/HauntedKingdom/Private/HKForestEcologySubsystem.cpp").decode("utf-8")
    for token in ("FHKForestCellSaveData","CaptureSaveData","RestoreSaveData"):
        if token not in forest_header: errors.append(f"Forest ecology save interface missing {token}.")
    for token in ("CaptureSaveData","RestoreSaveData","RestoreLimit","SimulationYears"):
        if token not in forest_source: errors.append(f"Forest ecology persistence implementation missing {token}.")
    bats = fetch(RAW + "Source/HauntedKingdom/Private/HKBatColonySubsystem.cpp").decode("utf-8")
    for token in ("EvaluateHabitat","TryAssignRoost","ReportWildlifePopulation","SetHabitatContext"):
        if token not in bats: errors.append(f"Bat colony habitat integration missing {token}.")
    director = fetch(RAW + "Source/HauntedKingdom/Private/HKBatColonyDirector.cpp").decode("utf-8")
    for token in ("ConfigureColonyNow","CreatureClass","SetHabitatContext","SetAppearanceAssets"):
        if token not in director: errors.append(f"Bat colony level director missing {token}.")
    colony_header = fetch(RAW + "Source/HauntedKingdom/Public/HKBatColonySubsystem.h").decode("utf-8")
    colony_source = fetch(RAW + "Source/HauntedKingdom/Private/HKBatColonySubsystem.cpp").decode("utf-8")
    for token in ("SetAppearanceAssets","BatSkeletalMesh","FlightAnimation","ConfigureAppearance"):
        if token not in colony_header + colony_source: errors.append(f"Bat appearance pipeline missing {token}.")
    if "bind_imported_bat_appearance(colony_director)" not in fetch(RAW + "Scripts/ue_editor/build_vertical_slice_map.py").decode("utf-8"):
        errors.append("Vertical-slice map builder does not bind imported bat appearance assets.")
    bat_source = fetch(RAW + "Source/HauntedKingdom/Private/HKBatCreature.cpp").decode("utf-8")
    if "SetSkeletalMesh" not in bat_source: errors.append("Bat creature cannot receive an imported skeletal mesh.")
    castle = fetch(RAW + "Source/HauntedKingdom/Private/HKCastleDrainageOutlet.cpp").decode("utf-8")
    for token in ("DrainSurfaceWater","AddRunoff","PumpStep"):
        if token not in castle: errors.append(f"Castle drainage integration missing {token}.")
    roost = fetch(RAW + "Source/HauntedKingdom/Private/HKBatRoostActor.cpp").decode("utf-8")
    if "IsSlotAvailable" not in roost: errors.append("Bat roost does not expose safe slot availability checks.")
    if "IsSlotAvailable(Slot)" not in bats: errors.append("Bat colony does not skip already reserved roost slots.")
    biome_actor = fetch(RAW + "Source/HauntedKingdom/Private/HKBiomeRegionActor.cpp").decode("utf-8")
    if "RegisterBiome" not in biome_actor: errors.append("PCG biome regions are not connected to world simulation.")
    initializer = ecology[ecology.find("void UHKForestEcologySubsystem::InitializeCell"):ecology.find("FHKForestSiteSample UHKForestEcologySubsystem::BuildSample")]
    if "float EffectiveMoisture" not in initializer or "float EffectiveColdStress" not in initializer:
        errors.append("Forest ecology initialization references climate variables before declaration.")
    tests = fetch(RAW + "Source/HauntedKingdom/Private/Tests/HKForestEcologyTests.cpp").decode("utf-8")
    for token in ("ClimateSuitability","WindStability","PCGDensityRespondsToLivingWorld","EvaluateEcologicalDensityScale","IMPLEMENT_SIMPLE_AUTOMATION_TEST"):
        if token not in tests: errors.append(f"Forest ecology automation test missing: {token}")
    living_tests = fetch(RAW + "Source/HauntedKingdom/Private/Tests/HKLivingWorldTests.cpp").decode("utf-8")
    if "Suitable habitat outranks severely degraded habitat" not in living_tests:
        errors.append("Wildlife habitat quality automation test is missing its degradation comparison.")
except Exception as exc: errors.append(f"Ecology integration validation failed: {exc}")

if errors:
    print("Remote repository validation FAILED:")
    for error in errors: print(f" - {error}")
    sys.exit(1)
print(f"Remote repository validation passed ({len(source_paths)} C++ source/header files checked).")
print("This is a remote source-layout and syntax check, not UnrealHeaderTool, UE 5.9 compilation, PIE or packaging.")
