#!/usr/bin/env python3
"""
build.py - offline build of ZZCPS-1, started by build_all.sh.

  1. source checks (tools/check_sources.py)
  2. Core1 blob        -> out/zzcps1.bin        (arm-none-eabi-gcc / g++)
  3. launcher, GUI, pad test -> out/ZZCPS1, out/ZZCPS1GUI, out/ZZCPS1PadTest (m68k-amigaos-gcc, -mcrt=nix20)
  4. checksums         -> out/CHECKSUMS.txt
  5. Amiga drawer      -> out/ZZCPS1_Amiga/   (no ROM)
  6. release package   -> out/ZZCPS1_<release>.zip  (Amiga drawer + licences + the public
                          source of the blob; no private source, no ROM; checked before zipping)

No download, no change to PATH. The compilers are called through the explicit paths below; each
one can be overridden with an environment variable of the same name (ZZC_ARM_GCC, ...), which is
how the blob part of this script is exercised on a non-Windows machine.
Options: --blob-only  build the Core1 blob only (automatic when amiga_private/ is absent)
ASCII only.
"""
import hashlib
import os
import re
import shutil
import subprocess
import sys
import zipfile
from pathlib import Path

ZZC_ARM_GCC = "C:/ArmGNUToolchain/13.2 Rel1/bin/arm-none-eabi-gcc"
ZZC_ARM_GXX = "C:/ArmGNUToolchain/13.2 Rel1/bin/arm-none-eabi-g++"
ZZC_ARM_OBJCOPY = "C:/ArmGNUToolchain/13.2 Rel1/bin/arm-none-eabi-objcopy"
ZZC_M68K_GCC = "C:/amiga-gcc/bin/m68k-amigaos-gcc"

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "out"
OBJ = OUT / "obj_arm"
BLOB_MAX = 0x1F0000
CPU = ["-mcpu=cortex-a9", "-marm", "-mfpu=vfpv3-d16", "-mfloat-abi=hard"]
# Every compiler is started with the package root as current directory and is given RELATIVE
# paths with forward slashes only: no path has to be translated between MSYS and Windows.
INC = ["-I" + p for p in ("arm", "arm/burn_shim", "arm/cps1", "third_party",
                          "third_party/cyclone", "third_party/cz80", "third_party/ym2151")]
OBJ_REL = "out/obj_arm"
COMMON = ["-O2"] + CPU + INC + ["-ffreestanding", "-fno-builtin", "-fno-common", "-fomit-frame-pointer",
                                "-fno-stack-protector", "-fno-strict-aliasing"]
CFLAGS = COMMON + ["-Wall", "-Wno-unused"]
CXXFLAGS = COMMON + ["-std=gnu++14", "-fno-exceptions", "-fno-rtti", "-fno-threadsafe-statics",
                     "-fno-use-cxa-atexit", "-Wall", "-Wno-unused", "-Wno-write-strings"]

# (source, extra flags). zzc_entry.S must stay first: it holds the entry point of the blob.
ARM_C = [
    ("arm/zzc_entry.S", []), ("arm/zzc_vectors.S", []), ("arm/zzc_main.c", []), ("arm/zzc_mmu.c", []),
    ("arm/zzc_platform.c", ["-fno-tree-loop-distribute-patterns"]),   # memset must not call memset
    ("arm/zzc_rom.c", []), ("arm/zzc_video.c", []), ("arm/zzc_audio.c", []), ("arm/zzc_sound.c", []),
    ("arm/zzc_msm6295.c", []), ("arm/zzc_ym_jarek.c", []), ("arm/zzc_catalog.c", []),
    ("arm/zzc_qsound.c", []), ("arm/zzc_kabuki.c", []),                                   # QSound
    ("third_party/ym2151/ym2151.c", ["-w"]), ("third_party/cz80/cz80.c", ["-w"]),
    ("third_party/cyclone/generated/Cyclone.s", []),
]
ARM_CXX = ["arm/zzc_burn.cpp", "arm/zzc_cps_load.cpp", "arm/zzc_cps_run.cpp", "arm/zzc_eeprom.cpp"] + \
          ["arm/cps1/%s.cpp" % n for n in ("cps_config", "cps_draw", "cps_mem", "cps_obj", "cps_pal", "cps_rw",
                                           "cps_scr", "cpsr", "cpsrd", "cpst", "ctv")]
AMIGA_FLAGS = ["-O2", "-mcrt=nix20", "-m68020", "-Wno-pointer-sign", "-I../arm"]


def tool(name):
    return os.environ.get(name, globals()[name])


def find_tool(name):
    t = tool(name)
    if Path(t).exists() or Path(t + ".exe").exists() or shutil.which(t):
        return t
    sys.exit("ERROR: compiler not found: %s\n       (edit the path at the top of tools/build.py, or set %s)" % (t, name))


def run(cmd, cwd=ROOT):
    print("  " + " ".join(Path(c).name if i == 0 else c for i, c in enumerate(cmd))[:150])
    r = subprocess.run(cmd, cwd=str(cwd))
    if r.returncode != 0:
        sys.exit("ERROR: command failed (%d)" % r.returncode)


def digest(path):
    data = path.read_bytes()
    return len(data), hashlib.md5(data).hexdigest(), hashlib.sha256(data).hexdigest()


def build_blob():
    gcc, gxx, objcopy = find_tool("ZZC_ARM_GCC"), find_tool("ZZC_ARM_GXX"), find_tool("ZZC_ARM_OBJCOPY")
    if OBJ.exists():
        shutil.rmtree(OBJ)
    OBJ.mkdir(parents=True)
    objs = []
    for src, extra in ARM_C:
        o = "%s/%s.o" % (OBJ_REL, Path(src).stem)
        run([gcc] + CFLAGS + extra + ["-c", src, "-o", o])
        objs.append(o)
    for src in ARM_CXX:
        o = "%s/%s.o" % (OBJ_REL, Path(src).stem)
        run([gxx] + CXXFLAGS + ["-c", src, "-o", o])
        objs.append(o)
    run([gcc] + CPU + ["-nostdlib", "-T", "arm/zzcps1.ld"] + objs +
        ["-lm", "-lc", "-lgcc", "-Wl,-Map," + OBJ_REL + "/zzcps1.map", "-o", OBJ_REL + "/zzcps1.elf"])
    blob = OUT / "zzcps1.bin"
    run([objcopy, "-O", "binary", OBJ_REL + "/zzcps1.elf", "out/zzcps1.bin"])
    size = blob.stat().st_size
    if size > BLOB_MAX or size % 2:
        sys.exit("ERROR: blob size %d is not acceptable (max %d, even)" % (size, BLOB_MAX))
    return blob


def build_amiga():
    gcc = find_tool("ZZC_M68K_GCC")
    src = ROOT / "amiga_private"
    # The compiler is started FROM the source directory with plain file names.
    run([gcc] + AMIGA_FLAGS + ["-c", "zzc_ahi.c", "-o", "../out/zzc_ahi.o"], cwd=src)
    # the game catalog: ONE source, compiled into the blob, the launcher and the GUI
    run([gcc] + AMIGA_FLAGS + ["-c", "../arm/zzc_catalog.c", "-o", "../out/zzc_catalog_68k.o"], cwd=src)
    run([gcc] + AMIGA_FLAGS + ["-o", "../out/ZZCPS1", "ZZCPS1.c", "../out/zzc_ahi.o", "../out/zzc_catalog_68k.o",
                               "-lamiga"], cwd=src)
    run([gcc] + AMIGA_FLAGS + ["-o", "../out/ZZCPS1GUI", "ZZCPS1GUI.c", "../out/zzc_catalog_68k.o", "-lamiga"], cwd=src)
    # the controller test (no ZZ9000, no ROM), same input code as the launcher
    run([gcc] + AMIGA_FLAGS + ["-o", "../out/ZZCPS1PadTest", "ZZCPS1PadTest.c", "-lamiga"], cwd=src)
    return [OUT / "ZZCPS1", OUT / "ZZCPS1GUI", OUT / "ZZCPS1PadTest"]


# ---- 6. release package --------------------------------------------------------------------
# What goes public: the binaries, the licences and the COMPLETE source of the Core1 blob (required by
# the FB Alpha terms). What never goes public: amiga_private/ (launcher, GUI, pad test, AHI sources)
# and any ROM. The tree is assembled in out/release/, checked, then zipped.
PUBLIC_SRC = ["arm", "third_party", "licenses", "tests", "tools", "docs", "build_all.sh"]
PRIVATE_NAMES = {"ZZCPS1.c", "ZZCPS1GUI.c", "ZZCPS1PadTest.c", "zzc_ahi.c", "zzc_padmap.h", "zzc_version.h",
                 "README_PRIVATE.txt"}
SKIP = {"__pycache__", "work", ".git",
        "RELEASE_1_0.md", "TESTING_1_0.txt", "RELEASE_1_0_1.md", "ARCHITECTURE_A0.md", "AUDIT.md",
        "A1_GHOULS.md", "A2A_CLASS1.md", "A2B_VERTICAL.md", "A2C_CLASS2.md",
        "A3_SF2.md", "A4_CLASS2.md", "A5_QSOUND.md", "A6_PANG3_WOFCH.md",
        "A7_STEREO.md", "host_test_scene.png"}  # private engineering reports


def release_name():
    text = (ROOT / "amiga_private/zzc_version.h").read_text(encoding="ascii")
    m = re.search(r'#define ZZC_RELEASE\s+"([0-9.]+)"', text)
    d = re.search(r'#define ZZC_RELEASE_DATE\s+"([0-9]{2})\.([0-9]{2})\.([0-9]{4})"', text)
    if not m or not d:
        sys.exit("ERROR: ZZC_RELEASE / ZZC_RELEASE_DATE not found in amiga_private/zzc_version.h")
    return m.group(1), (int(d.group(3)), int(d.group(2)), int(d.group(1)), 12, 0, 0)


def copy_tree(src, dst):
    if src.is_file():
        shutil.copy2(src, dst)
        return
    dst.mkdir(parents=True, exist_ok=True)
    for item in sorted(src.iterdir()):
        if item.name in SKIP or item.suffix == ".pyc":
            continue
        copy_tree(item, dst / item.name)


def check_release(top, drawer, source):
    errors = []
    for path in top.rglob("*"):
        rel = path.relative_to(top).as_posix()
        if "amiga_private" in rel or path.name in PRIVATE_NAMES:
            errors.append("private file in the release: " + rel)
        if path.is_file() and "/roms/" in "/" + rel and path.name != "PUT_THE_ROM_FILES_HERE.txt":
            errors.append("file in a roms drawer: " + rel)
        if path.is_file() and path.suffix.lower() in (".zip", ".7z", ".lha", ".lzx"):
            errors.append("archive inside the release: " + rel)
    for lic in sorted((ROOT / "licenses").iterdir()):
        for where in (drawer, source):
            if not (where / "licenses" / lic.name).is_file():
                errors.append("licence missing: %s/licenses/%s" % (where.name, lic.name))
    for src, _ in ARM_C:
        if not (source / src).is_file():
            errors.append("blob source missing: " + src)
    for src in ARM_CXX + ["arm/zzcps1.ld", "arm/zzc_shared.h", "arm/zzc_catalog.h", "build_all.sh", "tools/build.py"]:
        if not (source / src).is_file():
            errors.append("blob source missing: " + src)
    for name in ("ZZCPS1", "ZZCPS1GUI", "ZZCPS1PadTest", "zzcps1.bin", "README.txt", "CHECKSUMS.txt"):
        if not (drawer / name).is_file():
            errors.append("missing in the Amiga drawer: " + name)
    for e in errors:
        print("  RELEASE CHECK FAILED: " + e)
    if errors:
        sys.exit("ERROR: the release package is not complete or not clean")


def build_release(drawer_src):
    version, stamp = release_name()
    name = "ZZCPS1_" + version
    rel_root = OUT / "release"
    if rel_root.exists():
        shutil.rmtree(rel_root)
    top = rel_root / name
    drawer = top / "ZZCPS1"
    source = top / "ZZCPS1_source"
    copy_tree(drawer_src, drawer)
    copy_tree(ROOT / "licenses", drawer / "licenses")
    source.mkdir(parents=True)
    for item in PUBLIC_SRC:
        copy_tree(ROOT / item, source / item)
    shutil.copy2(ROOT / "docs/PUBLIC_README.md", source / "README.md")
    check_release(top, drawer, source)
    zpath = OUT / (name + ".zip")
    if zpath.exists():
        zpath.unlink()
    files = sorted(p for p in top.rglob("*") if p.is_file())
    with zipfile.ZipFile(str(zpath), "w", zipfile.ZIP_DEFLATED) as z:
        for f in files:
            info = zipfile.ZipInfo((Path(name) / f.relative_to(top)).as_posix(), date_time=stamp)
            info.compress_type = zipfile.ZIP_DEFLATED
            # Unix attributes, also when the zip is made on Windows: an unzip on the Amiga maps "x" to
            # the "e" protection bit, without which the three programs would not start.
            info.create_system = 3
            info.external_attr = (0o100000 | (0o755 if f.parent == drawer and f.name in ("ZZCPS1", "ZZCPS1GUI",
                                                                                       "ZZCPS1PadTest")
                                              else 0o644)) << 16          # regular file + mode
            z.writestr(info, f.read_bytes())
    size, md5, _ = digest(zpath)
    print("  %s  %d files, %d bytes, MD5 %s" % (zpath.name, len(files), size, md5))
    # the test sheet travels NEXT TO the zip, for the testers only
    shutil.copy2(ROOT / "docs/TESTING_1_0.txt", OUT / (name + "_TESTING.txt"))
    print("  %s_TESTING.txt  (for the testers, not in the zip)" % name)
    return zpath


def main():
    blob_only = "--blob-only" in sys.argv or not (ROOT / "amiga_private").is_dir()
    OUT.mkdir(exist_ok=True)
    print("[1/6] source checks")
    run([sys.executable, "tools/check_sources.py"])
    print("[2/6] Core1 blob")
    products = [build_blob()]
    if blob_only:
        print("[3/6] launcher and GUI: skipped (blob only)")
    else:
        print("[3/6] launcher and GUI")
        products += build_amiga()
    print("[4/6] checksums")
    lines = []
    for p in products:
        size, md5, sha = digest(p)
        lines.append("%-14s %8d bytes  MD5 %s  SHA256 %s" % (p.name, size, md5, sha))
        print("  " + lines[-1][:78])
    (OUT / "CHECKSUMS.txt").write_text("\n".join(lines) + "\n", encoding="ascii")
    if blob_only:
        print("[5/6] Amiga drawer: skipped (blob only)")
    else:
        print("[5/6] Amiga drawer")
        drawer = OUT / "ZZCPS1_Amiga"
        if drawer.exists():
            shutil.rmtree(drawer)
        (drawer / "roms").mkdir(parents=True)
        for p in products:
            shutil.copy2(p, drawer / p.name)
        shutil.copy2(ROOT / "docs/AMIGA_README.txt", drawer / "README.txt")
        shutil.copy2(OUT / "CHECKSUMS.txt", drawer / "CHECKSUMS.txt")
        # the games of the catalog (arm/zzc_catalog.c, the single source), one drawer each
        games = re.findall(r'^\s*0x[0-9A-F]+UL, "([a-z0-9]+)", 0,', (ROOT / "arm/zzc_catalog.c").read_text(encoding="ascii"), re.M)
        if len(games) < 2:
            sys.exit("build: no game found in arm/zzc_catalog.c")
        for game in games:
            (drawer / "roms" / game).mkdir()
            (drawer / "roms" / game / "PUT_THE_ROM_FILES_HERE.txt").write_text(
                "Unzip the MAME set \"%s\" (parent set) here. Files are recognised by size and CRC32,\n"
                "not by name. No ROM is shipped with ZZCPS-1.\n" % game, encoding="ascii")
        print("  " + str(drawer))
    if blob_only:
        print("[6/6] release package: skipped (blob only)")
    else:
        print("[6/6] release package")
        build_release(OUT / "ZZCPS1_Amiga")
    print("BUILD OK")


if __name__ == "__main__":
    main()
