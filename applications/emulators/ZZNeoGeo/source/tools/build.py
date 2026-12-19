#!/usr/bin/env python3
"""
Offline build of the ZZNeoGeo ARM Core1 blob.
Run sh build_all.sh (or sh build_all.sh --blob-only).
The output is out/zzneogeo.bin and out/CHECKSUMS.txt.
No downloads and no PATH modifications.
"""
import hashlib
import os
import shutil
import subprocess
import sys
from pathlib import Path

ZZC_ARM_GCC = "C:/ArmGNUToolchain/13.2 Rel1/bin/arm-none-eabi-gcc"
ZZC_ARM_GXX = "C:/ArmGNUToolchain/13.2 Rel1/bin/arm-none-eabi-g++"
ZZC_ARM_OBJCOPY = "C:/ArmGNUToolchain/13.2 Rel1/bin/arm-none-eabi-objcopy"

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "out"
OBJ = OUT / "obj_arm"
BLOB_MAX = 0x1F0000
CPU = ["-mcpu=cortex-a9", "-marm", "-mfpu=vfpv3-d16", "-mfloat-abi=hard"]
# Every compiler is started with the package root as current directory and is given RELATIVE
# paths with forward slashes only: no path has to be translated between MSYS and Windows.
# the FBNeo files are compiled as they are, with the include paths of FBNeo's own build; arm/port
# comes first: its m68000_intf.h and z80_intf.h declare FBNeo's 68000 and Z80 interfaces for the
# Cyclone and CZ80 cores (zzn_sek.cpp, zzn_zet.cpp)
INC = ["-I" + p for p in ("arm/port", "arm", "arm/fbneo/burner/headless", "arm/fbneo/burner", "arm/fbneo/burn",
                          "arm/fbneo/burn/devices", "arm/fbneo/burn/snd", "arm/fbneo/burn/drv/neogeo",
                          "arm/fbneo/intf/cd", "third_party", "third_party/cyclone", "third_party/cz80")]
OBJ_REL = "out/obj_arm"
COMMON = ["-O2"] + CPU + INC + ["-fno-builtin", "-fno-common", "-fomit-frame-pointer",
                                "-fno-stack-protector", "-fno-strict-aliasing"]
# FBNeo's build defines: little-endian host, no calling-convention keyword
FBNEO_DEFS = ["-DLSB_FIRST", "-D__fastcall=", "-D__cdecl="]
# C++: hosted, because the FBNeo files include <math.h>, which the C++ library refuses to give
# in freestanding mode; the blob still links no C++ runtime (no exceptions, RTTI or static guards)
CFLAGS = COMMON + ["-ffreestanding", "-Wall", "-Wno-unused"]
CXXFLAGS = COMMON + FBNEO_DEFS + ["-std=gnu++14", "-fno-exceptions", "-fno-rtti", "-fno-threadsafe-statics",
                                  "-fno-use-cxa-atexit", "-Wall", "-Wno-unused", "-Wno-write-strings"]

# (source, extra flags). zzc_entry.S must stay first: it holds the entry point of the blob.
ARM_C = [
    ("arm/zzc_entry.S", []), ("arm/zzc_vectors.S", []), ("arm/zzc_main.c", []), ("arm/zzc_mmu.c", []),
    ("arm/zzc_platform.c", ["-fno-tree-loop-distribute-patterns"]),   # memset must not call memset
    ("arm/zzc_rom.c", []), ("arm/zzc_video.c", []), ("arm/zzc_audio.c", []), ("arm/zzn_sound.c", []),
    ("arm/zzc_catalog.c", []),
    # the FBNeo C files (YM2610: FM part, ADPCM, SSG) as they are, with FBNeo's defines
    ("arm/fbneo/burn/snd/fm.c", ["-w"] + FBNEO_DEFS), ("arm/fbneo/burn/snd/ymdeltat.c", ["-w"] + FBNEO_DEFS),
    ("arm/fbneo/burn/snd/ay8910.c", ["-w"] + FBNEO_DEFS),
    # the 68000 and Z80 cores (third_party/, see licenses/README.md)
    ("third_party/cz80/cz80.c", ["-w"]), ("third_party/cyclone/generated/Cyclone.s", []),
]
# (source, extra flags): our files; the FBNeo palette file with its marked change, written by
# tools/neo_gen.py (FBNeo's own neo_palette.cpp stays in arm/fbneo and is not compiled); then the
# FBNeo files compiled as they are (neo_sprite.cpp includes arm/neo_sprite_func.h, also written by
# tools/neo_gen.py)
ARM_CXX = [("arm/zzn_burn.cpp", ["-Wno-attributes"]), ("arm/zzn_machine.cpp", ["-Wno-attributes"]),
           ("arm/zzn_sek.cpp", ["-Wno-attributes"]), ("arm/zzn_zet.cpp", ["-Wno-attributes"]),
           ("arm/zzn_neo_palette.cpp", ["-w"])] + \
          [("arm/fbneo/%s.cpp" % n, ["-w"]) for n in (
              "burn/drv/neogeo/d_neogeo", "burn/drv/neogeo/neo_run", "burn/drv/neogeo/neo_decrypt",
              "burn/drv/neogeo/neo_sprite", "burn/drv/neogeo/neo_text", "burn/drv/neogeo/neo_upd4990a",
              "burn/drv/neogeo/neogeo", "burn/snd/burn_ym2610", "burn/timer", "burn/burn_sound",
              "burn/burn_sound_c", "burn/devices/resnet")]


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
    run([gcc] + CPU + ["-nostdlib", "-T", "arm/zzneogeo.ld"] + objs +
        ["-lm", "-lc", "-lgcc", "-Wl,-Map," + OBJ_REL + "/zzneogeo.map",
         "-o", OBJ_REL + "/zzneogeo.elf"])
    blob = OUT / "zzneogeo.bin"
    run([objcopy, "-O", "binary", OBJ_REL + "/zzneogeo.elf", "out/zzneogeo.bin"])
    size = blob.stat().st_size
    if size > BLOB_MAX or size % 2:
        sys.exit("ERROR: blob size %d is not acceptable (max %d, even)" % (size, BLOB_MAX))
    return blob


def main():
    if any(arg != "--blob-only" for arg in sys.argv[1:]):
        sys.exit("Usage: sh build_all.sh [--blob-only]")
    OUT.mkdir(exist_ok=True)
    print("[1/3] source checks")
    run([sys.executable, "tools/check_sources.py"])
    print("[2/3] Core1 blob")
    blob = build_blob()
    print("[3/3] checksums")
    size, md5, sha = digest(blob)
    line = "%-18s %8d bytes  MD5 %s  SHA256 %s" % (blob.name, size, md5, sha)
    (OUT / "CHECKSUMS.txt").write_text(line + "\n", encoding="ascii")
    print(line)
    print("BUILD OK")


if __name__ == "__main__":
    main()
