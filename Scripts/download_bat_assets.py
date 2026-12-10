#!/usr/bin/env python3
"""Download verified public bat models and optionally publish them to this GitHub repo."""
from pathlib import Path
from urllib.request import Request, urlopen
import base64, hashlib, json, os, sys, urllib.error, urllib.parse

ROOT = Path(__file__).resolve().parents[1]
DEST = ROOT / "Content/ThirdParty/Bats/Source"
ASSETS = [
    ("Tevy_Bat_v1_LOD0.glb", "https://tevy.dev/models/bat/v1/lod0.glb", "CC0 1.0", "tevy.dev"),
    ("Tevy_Bat_v1_LOD1.glb", "https://tevy.dev/models/bat/v1/lod1.glb", "CC0 1.0", "tevy.dev"),
    ("Tevy_Bat_v1_LOD2.glb", "https://tevy.dev/models/bat/v1/lod2.glb", "CC0 1.0", "tevy.dev"),
    ("Polyfork_Pale_Eyed_Crypt_Bat.glb", "https://polyfork.dev/cdn/bat-base.glb", "CC BY 4.0 for redistribution; publisher permits use without attribution", "Polyfork"),
]

def download(name, url, license_name, publisher):
    request = Request(url, headers={"User-Agent": "HauntedKingdom-AssetAcquisition/1.0"})
    with urlopen(request, timeout=90) as response:
        data = response.read()
    if len(data) < 1024 or data[:4] != b"glTF":
        raise RuntimeError(f"{name}: response is not a valid GLB container.")
    DEST.mkdir(parents=True, exist_ok=True)
    path = DEST / name
    path.write_bytes(data)
    digest = hashlib.sha256(data).hexdigest()
    print(f"Downloaded {name}: {len(data):,} bytes SHA256={digest}")
    return {"file": name, "url": url, "publisher": publisher, "license": license_name,
            "bytes": len(data), "sha256": digest}

def publish(paths):
    token = os.environ.get("GITHUB_TOKEN")
    repo = os.environ.get("GITHUB_REPOSITORY", "yuanjing-sudo/Haunted-Kingdom")
    if not token:
        raise RuntimeError("GITHUB_TOKEN is required for --publish.")
    headers = {"Authorization": "Bearer " + token, "Accept": "application/vnd.github+json",
               "X-GitHub-Api-Version": "2022-11-28", "User-Agent": "HauntedKingdom-AssetPublisher/1.0"}
    for path in paths:
        rel = path.relative_to(ROOT).as_posix()
        url = "https://api.github.com/repos/" + repo + "/contents/" + urllib.parse.quote(rel, safe="/")
        current_sha = None
        try:
            req = Request(url + "?ref=main", headers=headers)
            with urlopen(req, timeout=30) as response:
                current_sha = json.loads(response.read().decode()).get("sha")
        except urllib.error.HTTPError as error:
            if error.code != 404:
                raise
        payload = {"message": "Add bat asset: " + path.name,
                   "content": base64.b64encode(path.read_bytes()).decode("ascii"), "branch": "main"}
        if current_sha:
            payload["sha"] = current_sha
        req = Request(url, data=json.dumps(payload).encode(),
                      headers={**headers, "Content-Type":"application/json"}, method="PUT")
        with urlopen(req, timeout=120) as response:
            result = json.loads(response.read().decode())
        print("Published " + rel + " commit=" + result.get("commit", {}).get("sha", "unknown"))

def main():
    records = [download(*asset) for asset in ASSETS]
    manifest = {
        "notice": "Source assets; import in UE using Scripts/ue_editor/import_bat_assets.py.",
        "assets": records,
        "manual_download": [{
            "publisher": "GreyFrogGames", "asset": "Flying Bat Character",
            "url": "https://greyfroggames.itch.io/flying-bat-character",
            "file": "Tier1__FlyingBat.zip", "license": "CC BY 4.0",
            "note": "The publisher serves this ZIP through its itch.io download flow. Obtain it from the publisher page and place it in this folder; this workflow does not scrape that flow."
        }]
    }
    manifest_path = DEST / "asset_manifest.json"
    manifest_path.write_text(json.dumps(manifest, indent=2) + "\\n", encoding="utf-8")
    print("Manifest written: " + str(manifest_path))
    if "--publish" in sys.argv:
        publish([DEST / item["file"] for item in records] + [manifest_path])

if __name__ == "__main__":
    main()
