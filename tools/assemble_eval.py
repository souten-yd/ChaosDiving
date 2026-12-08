"""Assemble a release-shaped QA artifact, never publish or install it."""
from __future__ import annotations
import base64
import hashlib
import json
from pathlib import Path
import re
import shutil
import sys
import zipfile
import zlib

NAMES = {"stopwatch": "chaosdiving-launcher.bin", "cores3": "chaosdiving-cores3-launcher.bin"}
DATA = {"palette.bin", "art.bin", "audio.bin", "manifest.json"}

def require(ok: bool, message: str) -> None:
    if not ok:
        raise ValueError(message)

def sha(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()

def inspect(folder: Path, board: str) -> tuple[dict, bytes, dict[str, bytes]]:
    sd = folder / "apps/chaosdiving"
    meta = json.loads((sd / "app.json").read_text())
    binary = (folder / NAMES[board]).read_bytes()
    require(binary == (sd / "app.bin").read_bytes(), "SD/bin mismatch")
    require(65536 <= len(binary) <= 4 * 1024 * 1024 and binary[0] == 0xe9 and b"CDLAUNCHER-SHIM:1" in binary, "not a launcher image")
    require(meta["sha256"] == sha(binary) and meta["name"] == "ChaosDiving", "app metadata mismatch")
    require(re.fullmatch(r"\d{1,3}\.\d{1,3}\.\d{1,3}", meta["version"]) is not None, "version")
    require(re.fullmatch(r"#[0-9a-fA-F]{6}", meta["color"]) is not None and len(base64.b64decode(meta["icon"], validate=True)) == 2048, "icon or color")
    require({p.name for p in (sd / "data").iterdir()} == DATA, "asset inventory")
    assets = {n: (sd / "data" / n).read_bytes() for n in DATA}
    manifest = json.loads(assets["manifest.json"])
    names = [i["path"] for i in manifest["files"]]
    require(len(names) == len(set(names)) and set(names) == DATA - {"manifest.json"}, "manifest inventory")
    for i in manifest["files"]:
        d = assets[i["path"]]
        require(i["size"] == len(d) and i["sha256"] == sha(d) and i["crc32"] == zlib.crc32(d), "asset digest mismatch")
    return meta, binary, assets

def assemble(sw: Path, s3: Path, out: Path, commit: str) -> None:
    require(re.fullmatch(r"[0-9a-f]{40}", commit) is not None, "commit SHA")
    require(not out.exists(), "use a new output directory")
    results = {b: inspect(p, b) for b, p in (("stopwatch", sw), ("cores3", s3))}
    a, b = results["stopwatch"], results["cores3"]
    require(all(a[0][k] == b[0][k] for k in ("version", "icon", "color", "description")), "board metadata mismatch")
    require(a[2] == b[2], "board assets differ")
    require(a[1] != b[1], "board binaries must differ")
    out.mkdir(parents=True)
    boards = {}
    for board, (meta, binary, _) in results.items():
        name = NAMES[board]
        (out / name).write_bytes(binary)
        boards[board] = {"file": name, "sha256": sha(binary), "size": len(binary)}
    manifest = {"id": "chaosdiving", "version": a[0]["version"], **boards["stopwatch"], "boards": boards,
                "icon": a[0]["icon"], "color": a[0]["color"], "description": a[0]["description"]}
    (out / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n")
    with zipfile.ZipFile(out / "chaosdiving-data.zip", "w", compression=zipfile.ZIP_DEFLATED) as z:
        for name in sorted(a[2]):
            z.writestr(name, a[2][name])
    shutil.copyfile(sw / "icon.png", out / "icon.png")
    with zipfile.ZipFile(out / "chaosdiving-cores3-sd.zip", "w", compression=zipfile.ZIP_DEFLATED) as z:
        root = s3 / "apps/chaosdiving"
        for p in sorted(root.rglob("*")):
            if p.is_file():
                z.write(p, p.relative_to(s3).as_posix())
    (out / "QA_ONLY.txt").write_text("Evaluation artifact only; no release or installation.\nCommit: " + commit + "\n")
    (out / "SHA256SUMS").write_text("".join(f"{sha(p.read_bytes())}  {p.name}\n" for p in sorted(out.iterdir())))
    print("Validated evaluation package:", manifest["version"], commit)

if __name__ == "__main__":
    if len(sys.argv) != 5:
        raise SystemExit("usage: assemble_eval.py STOPWATCH_DIR CORES3_DIR OUT_DIR COMMIT_SHA")
    assemble(Path(sys.argv[1]), Path(sys.argv[2]), Path(sys.argv[3]), sys.argv[4])
