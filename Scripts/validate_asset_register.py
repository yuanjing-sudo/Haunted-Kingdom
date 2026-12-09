#!/usr/bin/env python3
"""Validate the checked-in third-party asset register without downloading assets."""
from __future__ import annotations

import csv
import pathlib
import sys
from urllib.parse import urlparse

ROOT = pathlib.Path(__file__).resolve().parents[1]
REGISTER = ROOT / "Scripts/asset_register_template.csv"
REQUIRED = {
    "asset_name", "publisher", "source_url", "license", "download_date",
    "original_filename", "unreal_content_path", "notes",
}
errors: list[str] = []

if not REGISTER.is_file():
    errors.append("Scripts/asset_register_template.csv is missing.")
else:
    with REGISTER.open("r", encoding="utf-8", newline="") as handle:
        reader = csv.DictReader(handle)
        fields = set(reader.fieldnames or [])
        missing = REQUIRED - fields
        if missing:
            errors.append("Missing CSV columns: " + ", ".join(sorted(missing)))
        rows = list(reader)
        if not rows:
            errors.append("Asset register has no entries.")
        seen: set[str] = set()
        for line, row in enumerate(rows, start=2):
            name = (row.get("asset_name") or "").strip()
            url = (row.get("source_url") or "").strip()
            licence = (row.get("license") or "").strip()
            if not name:
                errors.append(f"Line {line}: asset_name is blank.")
            key = name.casefold()
            if key in seen:
                errors.append(f"Line {line}: duplicate asset name '{name}'.")
            seen.add(key)
            parsed = urlparse(url)
            if parsed.scheme != "https" or not parsed.netloc:
                errors.append(f"Line {line}: source_url must be a valid HTTPS URL.")
            if not licence:
                errors.append(f"Line {line}: license must be recorded.")

if errors:
    print("Asset register validation FAILED:")
    for error in errors:
        print(f" - {error}")
    sys.exit(1)

print("Asset register validation passed.")
print("This check validates metadata only; it does not download assets or verify third-party licence changes.")
