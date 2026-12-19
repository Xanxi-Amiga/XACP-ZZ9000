#!/usr/bin/env python3
"""
check_sources.py - pre-build checks of the ZZNeoGeo sources (run by tools/build.py).

  - our own sources are pure ASCII and have balanced braces / parentheses
  - every file the build needs is present (the build is offline: nothing can be fetched)
  - the FBNeo files of arm/fbneo are the upstream ones (SHA256SUMS.txt)
  - arm/zzc_catalog.c and arm/zzn_drivers.h are what tools/neogeo_catalog_gen.py generates
  - arm/zzn_neo_palette.cpp and arm/neo_sprite_func.h are what tools/neo_gen.py generates from
    the FBNeo files
  - third_party/cyclone/generated/Cyclone.s is the generated 68000 core (SHA-256 below)
The FBNeo files are not subject to the ASCII and brace rules: they are byte-identical to their
upstream. ASCII only.
"""
import hashlib
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CYCLONE_SHA256 = "3984169530a6c6e4b8cf373de66ed686644b34cf375331be37aef52fe06c1f4e"
OWN = ["arm/*.c", "arm/*.h", "arm/*.S", "arm/*.cpp", "arm/*.ld", "arm/port/*.h",
       "tools/*.py", "tests/*.py", "tests/*.sh", "tests/host/*.c",
       "tests/host/*.cpp", "build_all.sh", "docs/*.txt", "docs/*.md", "licenses/README.md", "arm/fbneo/README.md"]
NEEDED = ["arm/zzneogeo.ld", "arm/zzc_catalog.c", "arm/zzn_drivers.h", "arm/zzc_catalog.h", "arm/zzn_neo_palette.cpp",
          "arm/neo_sprite_func.h", "arm/port/m68000_intf.h", "arm/port/z80_intf.h", "tools/neo_gen.py",
          "tools/neogeo_catalog_gen.py", "tools/neogeo_games_txt.py", "docs/GAMES.txt", "third_party/cyclone/generated/Cyclone.s", "third_party/cz80/cz80.c",
          "arm/fbneo/SHA256SUMS.txt", "arm/fbneo/README.md", "docs/AMIGA_README.txt"]
errors = []
count = 0
for pattern in OWN:
    for path in sorted(ROOT.glob(pattern)):
        if not path.is_file():
            continue
        count += 1
        data = path.read_bytes()
        bad = [i for i, b in enumerate(data) if b > 126 or (b < 32 and b not in (9, 10, 13))]
        if bad:
            errors.append("%s: non-ASCII byte at offset %d" % (path.relative_to(ROOT), bad[0]))
        # the generated palette file is FBNeo text: it is checked against its generator below instead
        if path.suffix in (".c", ".h", ".cpp") and path.name not in ("zzn_neo_palette.cpp",):
            text = data.decode("ascii", "replace")
            for a, b in ("{}", "()"):
                if text.count(a) != text.count(b):
                    errors.append("%s: unbalanced %s%s (%d / %d)" % (path.relative_to(ROOT), a, b, text.count(a), text.count(b)))
for rel in NEEDED:
    if not (ROOT / rel).is_file():
        errors.append("missing file: " + rel)
cyc = ROOT / "third_party/cyclone/generated/Cyclone.s"
if cyc.is_file() and hashlib.sha256(cyc.read_bytes()).hexdigest() != CYCLONE_SHA256:
    errors.append("third_party/cyclone/generated/Cyclone.s is not the generated Cyclone core")
for top, origin in (("arm/fbneo", "FBNeo"),):
    sums = ROOT / top / "SHA256SUMS.txt"
    if not sums.is_file():
        continue
    listed = set()
    for line in sums.read_text(encoding="ascii").splitlines():
        digest_hex, rel = line.split("  ", 1)
        listed.add(rel)
        f = ROOT / top / rel
        if not f.is_file():
            errors.append("missing %s file: %s/%s" % (origin, top, rel))
        elif hashlib.sha256(f.read_bytes()).hexdigest() != digest_hex:
            errors.append("%s/%s differs from the %s file" % (top, rel, origin))
    for f in sorted((ROOT / top).rglob("*")):
        if f.is_file() and f.suffix in (".c", ".cpp", ".h") and f.relative_to(ROOT / top).as_posix() not in listed:
            errors.append("%s/%s is not listed in SHA256SUMS.txt (a file left by an older package? unpack into an empty folder)" % (top, f.relative_to(ROOT / top).as_posix()))
import subprocess
for tool in ("neogeo_catalog_gen.py", "neo_gen.py", "neogeo_games_txt.py"):
    gen = subprocess.run([sys.executable, str(ROOT / "tools" / tool), "--check"], capture_output=True, text=True)
    if gen.returncode != 0:
        errors.append((gen.stdout + gen.stderr).strip() or "%s check failed" % tool)
for e in errors:
    print("  CHECK FAILED: " + e)
if errors:
    sys.exit(1)
print("  %d source files checked: ASCII, balanced, complete" % count)
