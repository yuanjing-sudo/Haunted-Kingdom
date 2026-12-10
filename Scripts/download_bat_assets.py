#!/usr/bin/env python3
"""Download verified, publicly accessible bat model files into a staging folder.

GreyFrogGames is intentionally not scraped: itch.io presents its downloadable ZIP
through its own download flow. Place that ZIP in the staging folder after obtaining
it through the publisher page; the Unreal importer will process it too.
"""
from pathlib import Path
from urllib.request import Request, urlopen
import hashlib
import json

ROOT = Path(__file__).resolve().parents[1]
DEST = ROOT / "Content/ThirdParty/Bats/Source"
ASSETS = [
    ("Tevy_Bat_v1_LOD0.glb", "https://tevy.dev/models/bat/v1/lod0.glb", "CC0 1.0", "tevy.dev"),
    ("Tevy_Bat_v1_LOD1.glb", "https://tevy.dev/models/bat/v1/lod1.glb", "CC0 1.0", "tevy.dev"),
    ("Tevy_Bat_v1_LOD2.glb", "https://tevy.dev/models/bat/v1/lod2.glb", "CC0 1.0", "tevy.dev"),
    ("Polyfork_Pale_Eyed_Crypt_Bat.glb", "https://polyfork.dev/cdn/bat-base.glb", "CC BY 4.0 for redistributed mesh; publisher also permits use without attribution", "Polyfork"),
]

def download(name: str, url: str, license_name: str, publisher: str) -> dict:
    request = Request(url, headers={"User-Agent": "HauntedKingdom-AssetAcquisition/1.0"})
    with urlopen(request, timeout=90) as response:
        data = response.read()
    if len(data) < 1024 or data[:4] != b"glTF":
        raise RuntimeError(f"{name}: response is not a valid GLB container.")
    path = DEST / name
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(data)
    digest = hashlib.sha256(data).hexdigest()
    print(f"Downloaded {name}: {len(data):,} bytes SHA256={digest}")
    return {"file": name, "url": url, "publisher": publisher, "license": license_name,
            "bytes": len(data), "sha256": digest}

def main() -> None:
    records = [download(*asset) for asset in ASSETS]
    manifest = {
        "notice": "Source asset files; import into Unreal Editor using Scripts/ue_editor/import_bat_assets.py.",
        "assets": records,
        "manual_download": [{
            "publisher": "GreyFrogGames",
            "asset": "Flying Bat Character",
            "url": "https://greyfroggames.itch.io/flying-bat-character",
            "file": "Tier1__FlyingBat.zip",
            "license": "CC BY 4.0",
            "note": "Download through the publisher's itch.io page, then place the ZIP in this Source folder. Automated download is not implemented because the file is served through the publisher's itch.io download flow."
        }]
    }
    (DEST / "asset_manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    print(f"Manifest written: {DEST / 'asset_manifest.json'}")

if __name__ == "__main__":
    main()
