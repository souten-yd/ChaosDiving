"""Tests for aggregate packaging using synthetic binaries, not firmware."""
import base64
import json
from pathlib import Path
import tempfile
import unittest
import zipfile
import zlib
from assemble_eval import assemble, sha, NAMES, DATA

def fixture(root: Path, board: str):
    sd = root / "apps/chaosdiving"
    (sd / "data").mkdir(parents=True)
    binary = b"\xe9CDLAUNCHER-SHIM:1" + bytes([1 if board == "stopwatch" else 2]) * 65536
    (root / NAMES[board]).write_bytes(binary)
    (sd / "app.bin").write_bytes(binary)
    meta = {"name":"ChaosDiving","version":"0.0.28","sha256":sha(binary),"color":"#236CA0",
            "icon":base64.b64encode(bytes(2048)).decode(),"description":"test"}
    (sd / "app.json").write_text(json.dumps(meta))
    entries = []
    for name in sorted(DATA - {"manifest.json"}):
        data = name.encode()
        (sd / "data" / name).write_bytes(data)
        entries.append({"path":name,"size":len(data),"sha256":sha(data),"crc32":zlib.crc32(data)})
    (sd / "data/manifest.json").write_text(json.dumps({"files":entries}))
    (root / "icon.png").write_bytes(b"fixture")

class EvaluationTest(unittest.TestCase):
    def test_package_and_reject_corruption(self):
        with tempfile.TemporaryDirectory() as d:
            root = Path(d)
            sw, s3, out = (root / n for n in ("sw","s3","out"))
            fixture(sw,"stopwatch")
            fixture(s3,"cores3")
            assemble(sw,s3,out,"a"*40)
            manifest = json.loads((out/"manifest.json").read_text())
            for board, name in NAMES.items():
                self.assertEqual(manifest["boards"][board]["file"],name)
                self.assertEqual(manifest["boards"][board]["sha256"],sha((out/name).read_bytes()))
            with zipfile.ZipFile(out/"chaosdiving-data.zip") as z:
                self.assertEqual(set(z.namelist()),DATA)
            with zipfile.ZipFile(out/"chaosdiving-cores3-sd.zip") as z:
                self.assertIn("apps/chaosdiving/app.bin",z.namelist())
            (s3/"apps/chaosdiving/data/art.bin").write_bytes(b"broken")
            with self.assertRaises(ValueError):
                assemble(sw,s3,root/"rejected","a"*40)
            self.assertFalse((root/"rejected").exists())

if __name__ == "__main__":
    unittest.main()
