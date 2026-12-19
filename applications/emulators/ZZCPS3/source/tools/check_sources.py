#!/usr/bin/env python3
"""
check_sources.py - pre-build checks of the ZZCPS3 sources (run by tools/build.py).

  - our own sources are pure ASCII and have balanced braces / parentheses
  - every file the build needs is present (the build is offline: nothing can be fetched)
  - the FBNeo files of arm/fbneo are the upstream ones (SHA256SUMS.txt)
  - arm/zzc_catalog.c and arm/zz3_drivers.h are what tools/cps3_catalog_gen.py generates
  - arm/zz3_sh2.cpp and arm/zz3_cps3run.cpp are what tools/sh2_fast_gen.py generates from the
    FBNeo files
The FBNeo files are not subject to the ASCII and brace rules: they are byte-identical to their
upstream. ASCII only.
"""
import hashlib
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OWN = ["arm/*.c", "arm/*.h", "arm/*.S", "arm/*.cpp", "arm/*.ld",
       "tools/*.py", "tests/*.py", "tests/*.sh", "tests/host/*.c",
       "tests/host/*.cpp", "build_all.sh", "docs/*.txt", "docs/*.md", "licenses/README.md", "arm/fbneo/README.md"]
NEEDED = ["arm/zzcps3.ld", "arm/zzc_catalog.c", "arm/zz3_drivers.h", "arm/zzc_catalog.h", "arm/zz3_sh2.cpp",
          "arm/zz3_cps3run.cpp", "tools/sh2_fast_gen.py", "tests/sh2_compare.sh", "tests/host/sh2_compare.cpp",
          "tests/dma_compare.sh", "tests/host/dma_compare.cpp",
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
        # the two generated files are FBNeo text (comments and #if branches hold unpaired
        # brackets): they are checked against their generator below instead
        if path.suffix in (".c", ".h", ".cpp") and path.name not in ("zz3_sh2.cpp", "zz3_cps3run.cpp"):
            text = data.decode("ascii", "replace")
            for a, b in ("{}", "()"):
                if text.count(a) != text.count(b):
                    errors.append("%s: unbalanced %s%s (%d / %d)" % (path.relative_to(ROOT), a, b, text.count(a), text.count(b)))
for rel in NEEDED:
    if not (ROOT / rel).is_file():
        errors.append("missing file: " + rel)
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
for tool in ("cps3_catalog_gen.py", "sh2_fast_gen.py"):
    gen = subprocess.run([sys.executable, str(ROOT / "tools" / tool), "--check"], capture_output=True, text=True)
    if gen.returncode != 0:
        errors.append((gen.stdout + gen.stderr).strip() or "%s check failed" % tool)
for e in errors:
    print("  CHECK FAILED: " + e)
if errors:
    sys.exit(1)
print("  %d source files checked: ASCII, balanced, complete" % count)
