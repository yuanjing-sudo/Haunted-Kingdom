#!/usr/bin/env python3
"""Download the pinned, CC0 Kenney environment subset for Haunted Kingdom.

The source mirror contains Kenney's CC0 art at a pinned commit. This script
downloads only files explicitly present in the checked-in CSV manifest.
It preserves kit-relative texture paths and creates an import-ready ZIP.
"""
from __future__ import annotations

import argparse
import csv
import hashlib
import os
import shutil
import pathlib
import sys
import time
import urllib.error
import urllib.request
import zipfile
from concurrent.futures import ThreadPoolExecutor, as_completed

ROOT = pathlib.Path(__file__).resolve().parents[1]
MANIFEST = ROOT / "Scripts" / "kenney_cc0_asset_manifest.csv"
USER_AGENT = "HauntedKingdom-CC0-Asset-Bundler/1.0"

def fetch(row: dict[str, str], staging: pathlib.Path) -> tuple[str, int, str]:
    relative = pathlib.PurePosixPath(row["source_path"])
    if relative.is_absolute() or ".." in relative.parts or not relative.as_posix().startswith("3d/"):
        raise ValueError(f"Unsafe source path in manifest: {row['source_path']}")
    destination = staging / "Content" / "ThirdParty" / "Kenney" / pathlib.Path(*relative.parts[1:])
    destination.parent.mkdir(parents=True, exist_ok=True)
    expected = int(row["bytes"])
    if destination.exists() and destination.stat().st_size == expected:
        digest = hashlib.sha256(destination.read_bytes()).hexdigest()
        return row["source_path"], expected, digest

    request = urllib.request.Request(row["download_url"], headers={"User-Agent": USER_AGENT})
    last_error: Exception | None = None
    for attempt in range(4):
        try:
            with urllib.request.urlopen(request, timeout=45) as response:
                data = response.read()
            if len(data) != expected:
                raise IOError(f"Size mismatch for {row['source_path']}: expected {expected}, got {len(data)}")
            temporary = destination.with_suffix(destination.suffix + ".part")
            temporary.write_bytes(data)
            temporary.replace(destination)
            return row["source_path"], len(data), hashlib.sha256(data).hexdigest()
        except Exception as exc:
            last_error = exc
            if attempt < 3:
                time.sleep(1.5 * (attempt + 1))
    raise RuntimeError(f"Failed to fetch {row['source_path']}: {last_error}")

def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--output", type=pathlib.Path, default=ROOT / "dist")
    parser.add_argument("--workers", type=int, default=12)
    args = parser.parse_args()
    if not MANIFEST.is_file():
        print(f"Missing manifest: {MANIFEST}", file=sys.stderr)
        return 2

    with MANIFEST.open(newline="", encoding="utf-8") as handle:
        rows = list(csv.DictReader(handle))
    if not rows:
        print("Asset manifest is empty.", file=sys.stderr)
        return 2
    if any(row.get("license") != "CC0-1.0" for row in rows):
        print("Manifest contains an unexpected licence entry.", file=sys.stderr)
        return 2

    args.output.mkdir(parents=True, exist_ok=True)
    staging = args.output / "HauntedKingdom-Kenney-CC0-Assets"
    staging.mkdir(parents=True, exist_ok=True)
    failures: list[str] = []
    completed: list[tuple[str, int, str]] = []
    with ThreadPoolExecutor(max_workers=max(1, min(args.workers, 16))) as pool:
        futures = {pool.submit(fetch, row, staging): row for row in rows}
        for index, future in enumerate(as_completed(futures), start=1):
            try:
                completed.append(future.result())
            except Exception as exc:
                failures.append(str(exc))
            if index % 100 == 0 or index == len(futures):
                print(f"Processed {index}/{len(futures)} files")

    if failures:
        print("Some downloads failed; no final ZIP was produced:", file=sys.stderr)
        for failure in failures[:20]:
            print(f" - {failure}", file=sys.stderr)
        return 1

    report = staging / "asset-sha256-report.csv"
    with report.open("w", newline="", encoding="utf-8") as handle:
        writer = csv.writer(handle)
        writer.writerow(["source_path", "bytes", "sha256"])
        writer.writerows(sorted(completed))

    license_file = ROOT / "Scripts" / "KENNEY_CC0_LICENSE.txt"
    if license_file.is_file():
        shutil.copy2(license_file, staging / "KENNEY_CC0_LICENSE.txt")

    notes = staging / "IMPORT_README.txt"
    notes.write_text(
        "Haunted Kingdom — Kenney CC0 environment bundle\n"
        "Source: https://github.com/shorepine/kenney\n"
        "Pinned source commit: 3694c6879e487c108f55677be7dd2ca75b07cc3b\n"
        "Original creator: Kenney (https://kenney.nl)\n"
        "Licence: CC0 1.0. The original source repository includes LICENSE.txt.\n"
        "This bundle contains static environment models and their shared textures.\n"
        "Import the Content/ThirdParty/Kenney folder into the UE 5.9 project.\n"
        "These are stylized low-poly assets: use as secondary dressing, distant\n"
        "variation and modular kitbash pieces, not as substitutes for hero assets.\n",
        encoding="utf-8",
    )

    archive = args.output / "HauntedKingdom-Kenney-CC0-Assets.zip"
    with zipfile.ZipFile(archive, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=6) as bundle:
        for file in staging.rglob("*"):
            if file.is_file():
                bundle.write(file, file.relative_to(staging.parent))
    print(f"Downloaded {len(completed)} assets; ZIP: {archive}")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
