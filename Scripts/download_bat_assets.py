#!/usr/bin/env python3
"""Download the pinned CC0 animated bat GLB into the project staging directory."""
from pathlib import Path
from urllib.request import Request, urlopen
import hashlib

ROOT = Path(__file__).resolve().parents[1]
DEST = ROOT / "Content/ThirdParty/Bats/Source/Bat_CC0_v1.glb"
URL = "https://tevy.dev/models/bat/v1/lod0.glb"

def main() -> None:
    request = Request(URL, headers={"User-Agent": "HauntedKingdom-AssetAcquisition/1.0"})
    with urlopen(request, timeout=60) as response:
        data = response.read()
    if len(data) < 1024 or data[:4] != b"glTF":
        raise RuntimeError("Publisher response was not a valid GLB file.")
    DEST.parent.mkdir(parents=True, exist_ok=True)
    DEST.write_bytes(data)
    print(f"Saved {DEST.relative_to(ROOT)} ({len(data):,} bytes)")
    print(f"SHA-256: {hashlib.sha256(data).hexdigest()}")

if __name__ == "__main__":
    main()
