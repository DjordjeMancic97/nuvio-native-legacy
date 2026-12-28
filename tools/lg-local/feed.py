#!/usr/bin/env python3
"""Build one version-pinned Homebrew Channel repository from a verified LG IPK."""
import hashlib
import io
import json
from pathlib import Path
import re
import shutil
import subprocess
import tarfile

ROOT = Path(__file__).resolve().parents[2]
REPO = "DjordjeMancic97/nuvio-native-legacy"
APP = "space.nuvio.native.legacy"


def check(condition, message):
    if not condition:
        raise SystemExit(message)


def main():
    version = (ROOT / "tools/lg-local/VERSION").read_text().strip()
    check(re.fullmatch(r"(?:0|[1-9][0-9]*)(?:\.(?:0|[1-9][0-9]*)){2}", version), "Invalid version")
    out = ROOT / "build/lg-local"
    ipk = out / f"{APP}_{version}_arm.ipk"
    digest = hashlib.sha256(ipk.read_bytes()).hexdigest()
    check((out / "SHA256SUMS").read_text().split() == [digest, ipk.name], "Bad IPK checksum")
    payload = subprocess.check_output(["ar", "-p", ipk, "data.tar.gz"])
    with tarfile.open(fileobj=io.BytesIO(payload), mode="r:gz") as archive:
        files = {m.name.removeprefix("./"): m for m in archive if m.isfile()}
        app = f"usr/palm/applications/{APP}/"
        info = json.load(archive.extractfile(files[app + "appinfo.json"]))
        check((info["id"], info["version"]) == (APP, version), "Wrong webOS app or version")
        exe = files[app + "nuvio-proto"]
        check(exe.mode == 0o755, "Missing launch permission")
        binary = archive.extractfile(exe).read()
        check(f"https://api.github.com/repos/{REPO}/releases/latest".encode() in binary,
              "The update checker does not use this fork")
        check(f"https://github.com/{REPO}/releases/download/".encode() in binary,
              "The update downloader does not use this fork")
        check(b"iqui27/nuvio-native-legacy/releases/download/" not in binary,
              "Unexpected upstream release downloads")
    base = f"https://github.com/{REPO}"
    assets = f"{base}/releases/download/v{version}"
    title = "Nuvio Legacy"
    description = "LG webOS fork with classic controls and profile sync fixes"
    shutil.copyfile(ROOT / "deploy/app/icon-large-20.png", out / "icon.png")
    manifest = dict(id=APP, version=version, type="native", title=title,
                    appDescription=description, iconUri=assets + "/icon.png",
                    sourceUrl=f"{base}/tree/v{version}", rootRequired=False,
                    ipkUrl=f"{assets}/{ipk.name}", ipkHash={"sha256": digest},
                    ipkSize=ipk.stat().st_size)
    package = dict(id=APP, title=title, iconUri=manifest["iconUri"],
                   manifestUrl=assets + "/webosbrew.manifest.json",
                   manifest=manifest, pool="main", shortDescription=description)
    feed = dict(paging=dict(page=1, count=1, maxPage=1, itemsTotal=1, prevUrl=None,
                            nextUrl=None), packages=[package])
    for name, data in (("webosbrew.manifest.json", manifest), ("repo.json", feed)):
        (out / name).write_text(json.dumps(data, indent=2) + "\n")
    print(f"Verified {ipk.name} and prepared Homebrew metadata")


if __name__ == "__main__":
    main()
