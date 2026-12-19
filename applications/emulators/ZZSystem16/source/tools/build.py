#!/usr/bin/env python3
"""
build.py - offline build of ZZSystem16, started by build_all.sh.

  1. source checks (tools/check_sources.py)
  2. Core1 blob        -> out/zzsys16.bin       (arm-none-eabi-gcc / g++)
  3. launcher, GUI, pad test -> out/ZZSystem16, out/ZZSystem16GUI, out/ZZSystem16PadTest
                          (m68k-amigaos-gcc, -mcrt=nix20)
  4. checksums         -> out/CHECKSUMS.txt
  5. Amiga drawer      -> out/ZZSystem16_Amiga/   (no ROM)
  6. release package   -> out/ZZSystem16_<release>.zip  (Amiga drawer + licences + the public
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
# arm/port first: the headers that replace FB Alpha's for this blob (68000, Z80, unused chips)
INC = ["-I" + p for p in ("arm/port", "arm", "arm/fba/burn", "arm/fba/hdr", "arm/fba/snd", "arm/fba/sega",
                          "third_party", "third_party/cyclone", "third_party/cz80")]
OBJ_REL = "out/obj_arm"
COMMON = ["-O2"] + CPU + INC + ["-fno-builtin", "-fno-common", "-fomit-frame-pointer",
                                "-fno-stack-protector", "-fno-strict-aliasing"]
# C++: hosted, because the FB Alpha files include <math.h>, which the C++ library refuses to give
# in freestanding mode; the blob still links no C++ runtime (no exceptions, RTTI or static guards)
CFLAGS = COMMON + ["-ffreestanding", "-Wall", "-Wno-unused"]
CXXFLAGS = COMMON + ["-std=gnu++14", "-fno-exceptions", "-fno-rtti", "-fno-threadsafe-statics",
                     "-fno-use-cxa-atexit", "-Wall", "-Wno-unused", "-Wno-write-strings"]

# (source, extra flags). zzc_entry.S must stay first: it holds the entry point of the blob.
ARM_C = [
    ("arm/zzc_entry.S", []), ("arm/zzc_vectors.S", []), ("arm/zzc_main.c", []), ("arm/zzc_mmu.c", []),
    ("arm/zzc_platform.c", ["-fno-tree-loop-distribute-patterns"]),   # memset must not call memset
    ("arm/zzc_rom.c", []), ("arm/zzc_video.c", []), ("arm/zzc_audio.c", []), ("arm/zzs_sound.c", []),
    ("arm/zzc_catalog.c", []),
    ("arm/fba/snd/ym2151.c", ["-w"]), ("arm/fba/snd/fm.c", ["-w"]), ("third_party/cz80/cz80.c", ["-w"]),
    ("third_party/cyclone/generated/Cyclone.s", []),
]
# (source, extra flags): our files, then the FB Alpha 2012 files, compiled as they are
ARM_CXX = [("arm/zzc_burn.cpp", []), ("arm/zzs_zet.cpp", []), ("arm/zzs_burnlib.cpp", []),
           ("arm/zzs_machine.cpp", []), ("arm/zzs_stubs.cpp", []), ("arm/zzs_upd7759.cpp", []),
           ("arm/zzs_s16b_video.cpp", []), ("arm/zzs_dac.cpp", []), ("arm/zzs_timer.cpp", []),
           ("arm/zzs_s18_frame.cpp", []), ("arm/zzs_mcu.cpp", ["-Iarm/fbneo/cpu/i8051"]),
           ("arm/fbneo/cpu/i8051/mcs51.cpp", ["-w", "-include", "arm/port/zzs_fbneo_compat.h",
                                              "-Iarm/fbneo/cpu/i8051"])] + \
          [("arm/fba/%s.cpp" % n, ["-w"]) for n in ("burn/tiles_generic", "snd/burn_ym2151",
                                                   "snd/burn_ym2612", "snd/rf5c68",
                                                   "sega/sys16_run", "sega/sys16_gfx", "sega/sys16_fd1094",
                                                   "sega/fd1094", "sega/fd1089", "sega/mc8123", "sega/d_sys16b",
                                                   "sega/d_sys16a", "sega/d_sys18", "sega/genesis_vid",
                                                   "cpu/i8039", "dev/8255ppi")]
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
    for src, extra in ARM_CXX:
        o = "%s/%s.o" % (OBJ_REL, Path(src).stem)
        run([gxx] + CXXFLAGS + extra + ["-c", src, "-o", o])
        objs.append(o)
    run([gcc] + CPU + ["-nostdlib", "-T", "arm/zzsys16.ld"] + objs +
        ["-lm", "-lc", "-lgcc", "-Wl,-Map," + OBJ_REL + "/zzsys16.map",
         "-o", OBJ_REL + "/zzsys16.elf"])
    blob = OUT / "zzsys16.bin"
    run([objcopy, "-O", "binary", OBJ_REL + "/zzsys16.elf", "out/zzsys16.bin"])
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
    run([gcc] + AMIGA_FLAGS + ["-o", "../out/ZZSystem16", "ZZSystem16.c", "../out/zzc_ahi.o",
                               "../out/zzc_catalog_68k.o", "-lamiga"], cwd=src)
    run([gcc] + AMIGA_FLAGS + ["-o", "../out/ZZSystem16GUI", "ZZSystem16GUI.c", "../out/zzc_catalog_68k.o",
                               "-lamiga"], cwd=src)
    # the controller test (no ZZ9000, no ROM), same input code as the launcher
    run([gcc] + AMIGA_FLAGS + ["-o", "../out/ZZSystem16PadTest", "ZZSystem16PadTest.c", "-lamiga"], cwd=src)
    return [OUT / "ZZSystem16", OUT / "ZZSystem16GUI", OUT / "ZZSystem16PadTest"]


# ---- 6. release package (1.0) --------------------------------------------------------------------
# What goes public: the binaries, the licences and the COMPLETE source of the Core1 blob (required by
# the FB Alpha terms). What never goes public: amiga_private/ (launcher, GUI, pad test, AHI sources)
# and any ROM. The tree is assembled in out/release/, checked, then zipped.
PUBLIC_SRC = ["arm", "third_party", "licenses", "tests", "tools", "docs", "build_all.sh"]
PRIVATE_NAMES = {"ZZSystem16.c", "ZZSystem16GUI.c", "ZZSystem16PadTest.c", "zzc_ahi.c", "zzc_padmap.h",
                 "zzc_version.h", "README_PRIVATE.txt"}
SKIP = {"__pycache__", "work", ".git", "TESTING.txt"}        # internal: the test sheet


def release_name():
    text = (ROOT / "amiga_private/zzc_version.h").read_text(encoding="ascii")
    m = re.search(r'#define ZZC_RELEASE\s+"([0-9A-Za-z. ]+)"', text)
    d = re.search(r'#define ZZC_RELEASE_DATE\s+"([0-9]{2})\.([0-9]{2})\.([0-9]{4})"', text)
    if not m or not d:
        sys.exit("ERROR: ZZC_RELEASE / ZZC_RELEASE_DATE not found in amiga_private/zzc_version.h")
    return m.group(1).replace(" ", "_"), (int(d.group(3)), int(d.group(2)), int(d.group(1)), 12, 0, 0)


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
    for src in [c for c, _ in ARM_CXX] + ["arm/zzsys16.ld", "arm/zzc_shared.h", "arm/zzc_catalog.h", "build_all.sh",
                                         "tools/build.py"]:
        if not (source / src).is_file():
            errors.append("blob source missing: " + src)
    for name in ("ZZSystem16", "ZZSystem16GUI", "ZZSystem16PadTest", "zzsys16.bin", "README.txt",
                 "CHECKSUMS.txt"):
        if not (drawer / name).is_file():
            errors.append("missing in the Amiga drawer: " + name)
    for e in errors:
        print("  RELEASE CHECK FAILED: " + e)
    if errors:
        sys.exit("ERROR: the release package is not complete or not clean")


def build_release(drawer_src):
    version, stamp = release_name()
    name = "ZZSystem16_" + version
    rel_root = OUT / "release"
    if rel_root.exists():
        shutil.rmtree(rel_root)
    top = rel_root / name
    drawer = top / "ZZSystem16"
    source = top / "ZZSystem16_source"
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
            info.external_attr = (0o100000 | (0o755 if f.parent == drawer and f.name in (
                "ZZSystem16", "ZZSystem16GUI", "ZZSystem16PadTest") else 0o644)) << 16   # regular file + mode
            z.writestr(info, f.read_bytes())
    size, md5, _ = digest(zpath)
    print("  %s  %d files, %d bytes, MD5 %s" % (zpath.name, len(files), size, md5))
    # the test sheet, if any, travels NEXT TO the zip, for the testers only
    sheet = ROOT / "docs/TESTING.txt"
    if sheet.is_file():
        shutil.copy2(sheet, OUT / (name + "_TESTING.txt"))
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
        lines.append("%-18s %8d bytes  MD5 %s  SHA256 %s" % (p.name, size, md5, sha))
        print("  " + lines[-1][:78])
    (OUT / "CHECKSUMS.txt").write_text("\n".join(lines) + "\n", encoding="ascii")
    if blob_only:
        print("[5/6] Amiga drawer: skipped (blob only)")
    else:
        print("[5/6] Amiga drawer")
        drawer = OUT / "ZZSystem16_Amiga"
        if drawer.exists():
            shutil.rmtree(drawer)
        (drawer / "roms").mkdir(parents=True)
        for p in products:
            shutil.copy2(p, drawer / p.name)
        shutil.copy2(ROOT / "docs/AMIGA_README.txt", drawer / "README.txt")
        shutil.copy2(OUT / "CHECKSUMS.txt", drawer / "CHECKSUMS.txt")
        # files that go into the Amiga drawer as they are: the Workbench icon of the front end
        extras = ROOT / "amiga_drawer"
        if extras.is_dir():
            for p in sorted(extras.iterdir()):
                if p.is_file():
                    shutil.copy2(p, drawer / p.name)
        # the games of the catalog (arm/zzc_catalog.c, the single source), one drawer each
        games = []
        for m in re.finditer(r'^\s*0x[0-9A-F]+UL, "([a-z0-9]+)", (?:0|"([a-z0-9]+)"),',
                             (ROOT / "arm/zzc_catalog.c").read_text(encoding="ascii"), re.M):
            game = m.group(2) or m.group(1)            # the MAME parent: the sets of a game share a drawer
            if game not in games:
                games.append(game)
        if len(games) < 1:
            sys.exit("build: no game found in arm/zzc_catalog.c")
        for game in games:
            (drawer / "roms" / game).mkdir()
            (drawer / "roms" / game / "PUT_THE_ROM_FILES_HERE.txt").write_text(
                "Unzip the MAME set \"%s\" here (a merged set holds every version of the game).\n"
                "The drawers directly inside this one are read too (one drawer per version).\n"
                "Files are recognised by size and CRC32, not by name: the version found complete\n"
                "is the one that runs. No ROM is shipped with ZZSystem16.\n" % game, encoding="ascii")
        print("  " + str(drawer))
    if blob_only:
        print("[6/6] release package: skipped (blob only)")
    else:
        print("[6/6] release package")
        build_release(OUT / "ZZSystem16_Amiga")
    print("BUILD OK")


if __name__ == "__main__":
    main()
