#!/usr/bin/env python3
"""Validate the public GitHub SHA-256 repository without git checkout."""
from __future__ import annotations

import csv
import json
import re
import sys
import urllib.request

OWNER_REPO = "yuanjing-sudo/Haunted-Kingdom"
API = f"https://api.github.com/repos/{OWNER_REPO}/git/trees/main?recursive=1"
RAW = f"https://raw.githubusercontent.com/{OWNER_REPO}/main/"
HEADERS = {"User-Agent": "HauntedKingdom-Project-Validator/1.0"}

def fetch(url: str) -> bytes:
    request = urllib.request.Request(url, headers=HEADERS)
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
    "HauntedKingdom.uproject",
    "Source/HauntedKingdom/HauntedKingdom.Build.cs",
    "Scripts/asset_register_template.csv",
    "Source/HauntedKingdom/Public/HKPCGExclusionVolume.h",
    "Source/HauntedKingdom/Private/HKPCGExclusionVolume.cpp",
    "Scripts/ue_editor/build_haunted_kingdom_pcg_advanced.py",
    "Docs/ADVANCED_PCG_WORLD_GENERATION.md",
}
for path in sorted(required - files):
    errors.append(f"Required file missing: {path}")

try:
    project = json.loads(fetch(RAW + "HauntedKingdom.uproject").decode("utf-8"))
    if project.get("EngineAssociation") != "5.9":
        errors.append("EngineAssociation must be 5.9.")
    plugins = {entry.get("Name") for entry in project.get("Plugins", [])}
    for name in {"PCG", "Niagara", "GeometryCollectionPlugin"}:
        if name not in plugins:
            errors.append(f"Required plugin entry missing: {name}")
except Exception as exc:
    errors.append(f"Unable to validate .uproject: {exc}")

try:
    build = fetch(RAW + "Source/HauntedKingdom/HauntedKingdom.Build.cs").decode("utf-8")
    for module in ('"Core"', '"CoreUObject"', '"Engine"'):
        if module not in build:
            errors.append(f"Required Unreal module dependency missing: {module}")
except Exception as exc:
    errors.append(f"Unable to validate Build.cs: {exc}")

source_paths = sorted(
    path for path in files
    if (path.startswith("Source/HauntedKingdom/Public/") and path.endswith(".h"))
    or (path.startswith("Source/HauntedKingdom/Private/") and path.endswith(".cpp"))
)
for path in source_paths:
    try:
        source = fetch(RAW + path).decode("utf-8")
    except Exception as exc:
        errors.append(f"Unable to fetch {path}: {exc}")
        continue
    if path.endswith(".h"):
        generated = re.search(r'#include\s+"([^"]+\.generated\.h)"', source)
        includes = re.findall(r'^#include\s+"[^"]+"', source, flags=re.MULTILINE)
        has_reflection = re.search(r'\b(UCLASS|USTRUCT|UENUM|UINTERFACE)\s*\(', source)
        if has_reflection and not generated:
            errors.append(f"{path} declares reflected types but has no generated.h include.")
        elif generated and (not includes or includes[-1] != generated.group(0)):
            errors.append(f"{path} must include its generated.h last.")
    if "\x00" in source:
        errors.append(f"{path} contains a NUL byte.")
    if r"\n" in source:
        errors.append(f"{path} contains a literal backslash-n sequence.")

try:
    raw_csv = fetch(RAW + "Scripts/asset_register_template.csv").decode("utf-8")
    reader = csv.DictReader(raw_csv.splitlines())
    required_columns = {"asset_name", "publisher", "source_url", "license", "download_date", "original_filename", "unreal_content_path", "notes"}
    if not required_columns.issubset(set(reader.fieldnames or [])):
        errors.append("Asset register is missing one or more required columns.")
    rows = list(reader)
    if not rows:
        errors.append("Asset register has no entries.")
    for index, row in enumerate(rows, start=2):
        if not (row.get("asset_name") or "").strip():
            errors.append(f"Asset register line {index}: missing asset_name.")
        if not (row.get("source_url") or "").strip().startswith("https://"):
            errors.append(f"Asset register line {index}: source_url must use HTTPS.")
        if not (row.get("license") or "").strip():
            errors.append(f"Asset register line {index}: licence is missing.")
except Exception as exc:
    errors.append(f"Unable to validate asset register: {exc}")


# Validate the editor-side PCG authoring script syntactically without importing
# Unreal Python modules (which are only available inside the UE Editor).
try:
    import ast
    advanced_pcg = fetch(RAW + "Scripts/ue_editor/build_haunted_kingdom_pcg_advanced.py").decode("utf-8")
    ast.parse(advanced_pcg, filename="build_haunted_kingdom_pcg_advanced.py")
    for required_token in (
        "PCGGetLandscapeSettings",
        "PCGGetPrimitiveSettings",
        "PCGDifferenceSettings",
        "PCGSubgraphSettings",
        "PCGLandscapeLayerSamplerSettings",
        "LANDSCAPE_LAYER_BY_BIOME",
        "CLUSTER_RECIPES",
    ):
        if required_token not in advanced_pcg:
            errors.append(f"Advanced PCG script missing required integration token: {required_token}")
except Exception as exc:
    errors.append(f"Advanced PCG script syntax/integration validation failed: {exc}")


# Validate the vertical-slice editor script syntax without importing Unreal modules.
try:
    import ast
    vertical_slice = fetch(RAW + "Scripts/ue_editor/build_vertical_slice_map.py").decode("utf-8")
    ast.parse(vertical_slice, filename="build_vertical_slice_map.py")
    for required_token in (
        "L_HauntedKingdom_VerticalSlice",
        "HKSequencePuzzleSwitch",
        "HKCheckpointActor",
        "HKPatrolPoint",
        "NavMeshBoundsVolume",
    ):
        if required_token not in vertical_slice:
            errors.append(f"Vertical-slice map script missing required integration token: {required_token}")
except Exception as exc:
    errors.append(f"Vertical-slice map script syntax/integration validation failed: {exc}")

if errors:
    print("Remote repository validation FAILED:")
    for error in errors:
        print(f" - {error}")
    sys.exit(1)

print(f"Remote repository validation passed ({len(source_paths)} source files checked).")
print("UnrealHeaderTool, UE 5.9 compilation, editor validation and packaging still require Unreal Engine.")


# Validate the non-destructive UE asset audit without importing Unreal.
try:
    import ast
    asset_audit = fetch(RAW + "Scripts/ue_editor/audit_environment_assets.py").decode("utf-8")
    ast.parse(asset_audit, filename="audit_environment_assets.py")
    for required_token in ("AssetRegistryHelpers", "nanite_settings", "body_setup", "environment_asset_audit.csv"):
        if required_token not in asset_audit:
            errors.append(f"Environment asset audit missing required integration token: {required_token}")
except Exception as exc:
    errors.append(f"Environment asset audit syntax/integration validation failed: {exc}")

for required_path in ("Docs/PRODUCTION_ENVIRONMENT_QUALITY_SYSTEM.md", "Config/DefaultScalability.ini"):
    if required_path not in files:
        errors.append(f"Required production-quality file missing: {required_path}")
