#!/usr/bin/env python3
"""Put the installer page and the firmware together in ../docs.

  python3 build.py            use the firmware already built
  python3 build.py --compile  run PlatformIO first
"""
import gzip, hashlib, json, pathlib, shutil, subprocess, sys
import tryit
HERE = pathlib.Path(__file__).resolve().parent; ROOT = HERE.parent; DOCS = ROOT / "docs"
BOOT_APP0 = pathlib.Path.home() / ".platformio/packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin"
# Builds that were released before this one: [size, md5]. The page offers to update boards that have them.
OLDER = [[383280, "2cd89e1beca12a60093e770022a1c970"],   # first release, before he could feel the desk
         [408080, "9a8117afd52606e795ae32110e135817"],   # his own servo could wake him
         [408144, "b33fb21aa88cd9b7844c50da012adc56"]]   # before his thoughts and rare moments

if "--compile" in sys.argv: subprocess.run(["pio", "run"], cwd=ROOT, check=True)
b = ROOT / ".pio/build" / tryit.ENV; app = (b / "firmware.bin").read_bytes(); built = (b / "firmware.bin").stat().st_mtime
newer = [f.name for f in [*(ROOT / "src").rglob("*"), ROOT / "platformio.ini"] if f.is_file() and f.stat().st_mtime > built]
if newer and "--compile" not in sys.argv: sys.exit(f"{', '.join(newer)} changed after the firmware was built. Run with --compile.")
assert app[0] == 0xE9 and app[12] == 9, "not an ESP32-S3 app"
app += b"\xff" * (-len(app) % 4)
parts = [(0x0, (b / "bootloader.bin").read_bytes()), (0x8000, (b / "partitions.bin").read_bytes()), (0xE000, BOOT_APP0.read_bytes()), (0x10000, app)]
# The screen choice and other projects' settings are saved at 0x9000-0xDFFF. Nothing may be written there.
assert all(a + len(d) <= 0x9000 or a >= 0xE000 for a, d in parts) and len(app) <= tryit.APP_ROOM

shutil.rmtree(DOCS, ignore_errors=True); DOCS.mkdir()
# One download: the four parts end to end, compressed
blob = b"".join(d for _, d in parts); (DOCS / "firmware.bin.gz").write_bytes(gzip.compress(blob, 9, mtime=0))
data = {"parts": [[a, len(d)] for a, d in parts], "blob": hashlib.sha256(blob).hexdigest(), "size": len(app), "md5": hashlib.md5(app).hexdigest(), "older": OLDER, **(tryit.make(ROOT, DOCS) or {})}
for d in ("clips", "pics"):
    if (HERE / d).is_dir(): shutil.copytree(HERE / d, DOCS / d, ignore=shutil.ignore_patterns(".*"))
shutil.copy(ROOT / "images/servo-wiring.svg", DOCS / "pics"); (DOCS / "print").mkdir()
for f in ("yeti-buddy.3mf", "feet.stl", "chassis.stl", "yeti.stl", "yeti-buddy-build-guide.pdf"): shutil.copy(ROOT / "print" / f, DOCS / "print")
src = lambda n: (HERE / "src" / n).read_text()
html = src("page.html").replace("Wi-Fi", "Wi\u2011Fi")   # never split over two lines
for tag, text in {"/*CSS*/": src("board.css") + src("page.css"), "/*ESPTOOL*/": (HERE / "vendor/esptool-s3.js").read_text(), "/*DATA*/": "const DATA=" + json.dumps(data) + ";",
                  "/*APP*/": src("board.js") + src("page.js") + src("install.js").replace('"use strict";\n', "", 1)}.items():
    assert html.count(tag) == 1, tag; html = html.replace(tag, text)
(DOCS / "index.html").write_text(html); shutil.copy(HERE / "vendor/licenses.txt", DOCS / "licenses.txt"); (DOCS / ".nojekyll").touch()
print(f"app {len(app)} bytes  md5 {data['md5']}  download {(DOCS / 'firmware.bin.gz').stat().st_size / 1e6:.2f} MB  page {len(html) / 1e6:.2f} MB")
