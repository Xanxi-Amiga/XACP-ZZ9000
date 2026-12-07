"""Offline ARM and Amiga 68k build. Run sh build_all.sh from MSYS."""
from pathlib import Path
import os, subprocess, shutil, hashlib, sys, time

root = Path(__file__).resolve().parent
os.chdir(root)
arm = os.environ.get("ZZQ3_ARM_PREFIX", "C:/ArmGNUToolchain/13.2 Rel1/bin/arm-none-eabi-")
m68k = os.environ.get("ZZQ3_M68K_CC", "C:/amiga-gcc/bin/m68k-amigaos-gcc")
if sys.argv[1:] not in ([], ["O2"], ["O3"], ["OS"], ["LTO"]):
    raise SystemExit("Usage: sh build_all.sh [O2|O3|OS|LTO]")
profile = sys.argv[1] if sys.argv[1:] else "LTO"
speed = profile != "OS"
out = Path("build")
out.mkdir(exist_ok=True)
logpath = root / "build.log"
logpath.write_text("ZZQuake3 1.0 build diagnostic\n", encoding="utf-8")

def run_step(args, label, timeout=180):
    args = [str(x) for x in args]
    print(label, flush=True)
    started = time.monotonic()
    with logpath.open("ab") as log:
        log.write(("\n=== " + label + " ===\n" + repr(args) + "\n").encode("utf-8"))
        log.flush()
        proc = subprocess.Popen(args, stdout=log, stderr=subprocess.STDOUT)
        try:
            rc = proc.wait(timeout=timeout)
        except (subprocess.TimeoutExpired, KeyboardInterrupt) as exc:
            if os.name == "nt":
                # Kill only the compiler process tree started by this build.
                subprocess.run(["taskkill", "/PID", str(proc.pid), "/T", "/F"],
                               stdout=log, stderr=subprocess.STDOUT, check=False)
            if proc.poll() is None:
                proc.kill()
            proc.wait()
            log.write(("\nSTOP: " + type(exc).__name__ + "\n").encode())
            raise SystemExit("BUILD STOPPED: " + label + "; see build.log") from None
        log.write((f"\nExit {rc}, {time.monotonic()-started:.1f} s\n").encode())
    if rc:
        with logpath.open("r", encoding="utf-8", errors="replace") as log:
            from collections import deque
            print("".join(deque(log, maxlen=25)), flush=True)
        raise SystemExit(f"BUILD FAILED ({rc}): {label}; see build.log")

engine = Path("vendor/ioq3/code")
gfx = Path("vendor/graphics")
target = ["-mcpu=cortex-a9","-mfpu=neon","-mfloat-abi=hard","-marm"]
includes = ["include",engine,engine/"qcommon",engine/"thirdparty/SDL-headers",engine/"thirdparty/jpeg-9f",engine/"thirdparty/zlib-1.3.1",gfx/"zzgl",gfx/"librixgpu"]
opts = [*target,"-Os","-std=gnu11","-fno-strict-aliasing","-fno-builtin","-ffunction-sections","-fdata-sections","-fcommon","-fno-short-enums","-DNDEBUG","-DUSE_INTERNAL_JPEG","-DBOTLIB","-DUSE_LOCAL_HEADERS","-include","include/platform.h",*["-I"+str(d) for d in includes]]
sources = sorted(engine.rglob("*.c")) + sorted(gfx.rglob("*.c")) + sorted(Path("core").glob("*.c")) + sorted(Path("core").glob("*.S"))
def compile_one(src, index, total, defines=(), suffix=""):
    obj = out / (str(src).replace(os.sep,"_").replace("/","_")+suffix+".o")
    parts = src.parts
    hot = src.parent in (gfx/"zzgl",gfx/"librixgpu") or any(p.startswith("renderer") for p in parts) or src.parent == Path("core") or "client" in parts or "qcommon" in parts
    # Leave MMU/bootstrap code at the previously used optimization level.
    if src.name in ("zzquake_mmu.c", "zzq2rix_mmu.c", "zzquake_entry.S", "system.c"):
        hot = False
    opt = "-O2" if speed and hot else "-Os"
    if profile == "O3" and (src.name in ("zzgl.c","rixdesc.c","rixclip.c","rixframe.c","glimp.c","vm_interpreted.c","safe_mem.c") or any(p.startswith("renderer") for p in parts)):
        opt = "-O3"
    extra = ["-fno-tree-loop-distribute-patterns", "-fno-tree-vectorize", "-mno-unaligned-access"] if src.name == "safe_mem.c" else []
    if src.name == "vm_threaded.c": extra += ["-fno-crossjumping","-fno-gcse"]
    if profile == "LTO" and src.suffix==".c" and src.name not in ("zzquake_mmu.c","zzq2rix_mmu.c","system.c","safe_mem.c","vm_armv7l.c","vm_threaded.c"):
        extra += ["-flto"]
    # The emitter runs once at VM loading; this does not change the emitted ARM
    # instructions or the optimization level of the game engine.
    if src.name == "vm_armv7l.c":
        opt = "-Os"
        extra += ["-fno-inline-functions"]
    run_step([arm+"gcc",*opts,opt,*extra,*["-D"+d for d in defines],"-c",src,"-o",obj],
             f"[{index}/{total}] {src} ({opt}{' '+' '.join(defines) if defines else ''})")
    return obj
def build():
    print("ZZQuake3: one compiler at a time; full output in build.log", flush=True)
    # Remove stale output from the working directory; no existing release is deleted.
    for name in ("zzq3.elf", "zzq3.bin", "zzq3_800.elf", "zzq3_800.bin", "ZZQuake3", "ZZQuake3GUI"):
        (out/name).unlink(missing_ok=True)
    run_step([arm+"gcc", "--version"], "ARM GCC version", timeout=30)
    run_step([m68k, "--version"], "68k GCC version", timeout=30)
    ordered = sorted(sources, key=lambda p: (p.name != "vm_armv7l.c", p.name != "vm.c", str(p)))
    compiled = {src:compile_one(src, i, len(ordered)) for i,src in enumerate(ordered,1)}
    objects = [compiled[src] for src in sources]
    rsp = out/"objects.rsp"
    rsp.write_text("\n".join(x.as_posix() for x in objects)+"\n")
    elf = out/"zzq3.elf"
    run_step([arm+"gcc",*target,*( ["-O2","-flto"] if profile=="LTO" else [] ),"-nostartfiles","-Tcore/core.ld","-Wl,--gc-sections,-Map,build/zzq3.map","@"+str(rsp),"-Wl,--start-group","-lm","-lc","-lgcc","-Wl,--end-group","-o",elf], "Link ARM", timeout=300)
    run_step([arm+"objcopy","-O","binary",elf,out/"zzq3.bin"], "ARM objcopy", timeout=60)
    heap_budget(elf)
    # B3e: the 800 x 600 blob - core/gpu.c again with ZZQ3_GEO800 (800 x 601 GPU buffers),
    # every other object the same as the 640 x 480 blob
    gpu = Path("core/gpu.c")
    gpu800 = compile_one(gpu, 1, 1, ("ZZQ3_GEO800",), ".800")
    rsp800 = out/"objects_800.rsp"
    rsp800.write_text("\n".join((gpu800 if src == gpu else compiled[src]).as_posix() for src in sources)+"\n")
    elf800 = out/"zzq3_800.elf"
    run_step([arm+"gcc",*target,*( ["-O2","-flto"] if profile=="LTO" else [] ),"-nostartfiles","-Tcore/core.ld","-Wl,--gc-sections,-Map,build/zzq3_800.map","@"+str(rsp800),"-Wl,--start-group","-lm","-lc","-lgcc","-Wl,--end-group","-o",elf800], "Link ARM 800 x 600", timeout=300)
    run_step([arm+"objcopy","-O","binary",elf800,out/"zzq3_800.bin"], "ARM objcopy 800 x 600", timeout=60)
    heap_budget(elf800)
    run_step([m68k,"-m68020","-mcrt=nix20","-O2","-DZZQ3_BUILD_PROFILE=\""+profile+"\"","-Iinclude","host/main.c","host/zzq_mp3.c","host/zzq_mhi.c","-o",out/"ZZQuake3"], "Compile/link Amiga 68k")
    # B3e: the window that sets the options and starts the launcher (gui/)
    for src in ("gui/ZZQuake3GUI.c","gui/zzq3gui_logic.c","gui/zzq3gui_logic.h"):
        data=Path(src).read_bytes()
        bad=[i for i,c in enumerate(data) if c>126 or (c<32 and c not in (9,10,13))]
        if bad: raise SystemExit(f"{src}: non-ASCII byte at offset {bad[0]}")
    run_step([m68k,"-O2","-noixemul","-m68020","-Wno-pointer-sign","-Igui","gui/ZZQuake3GUI.c","gui/zzq3gui_logic.c","-lamiga","-o",out/"ZZQuake3GUI"], "Compile/link ZZQuake3GUI 68k")
    for b in ("zzq3.bin", "zzq3_800.bin"):
        if (out/b).stat().st_size>0x180000:
            raise SystemExit("ARM blob exceeds launcher window; try OS (or O2 instead of O3)")
    release=Path("Amiga"); release.mkdir(exist_ok=True)
    for name, dest in (("ZZQuake3", "ZZQuake3"), ("zzq3.bin", "zzq3.bin"), ("zzq3_800.bin", "zzq3_800.bin"), ("ZZQuake3GUI", "ZZQuake3GUI")):
        shutil.copy2(out/name,release/dest)
    (release/"SHA256SUMS.txt").write_text("".join(f"{hashlib.sha256((release/n).read_bytes()).hexdigest()}  {n}\n" for n in ("ZZQuake3","zzq3.bin","zzq3_800.bin","ZZQuake3GUI")))
    (release/"MD5SUMS.txt").write_text("".join(f"{hashlib.md5((release/n).read_bytes()).hexdigest()}  {n}\n" for n in ("ZZQuake3","zzq3.bin","zzq3_800.bin","ZZQuake3GUI")))
    print("BUILD OK:", profile, flush=True)
    for n in ("ZZQuake3","zzq3.bin","zzq3_800.bin","ZZQuake3GUI"):
        print(f"  Amiga/{n}: {(release/n).stat().st_size} bytes  MD5 {hashlib.md5((release/n).read_bytes()).hexdigest()}", flush=True)
def heap_budget(elf):
    """Core1 heap: end of BSS .. 0x3D800000 (RasterIX pool).  Hunk 128 MiB,
    zone 24 MiB, small zone and the 24.1 MiB sound memory must fit with room
    left for JIT code and music.  B1d had 11.6 MiB for the sound memory: its
    malloc returned NULL and the engine linked the chunks through address 0."""
    nm = subprocess.run([arm+"nm", str(elf)], capture_output=True, text=True, check=True).stdout
    bss_end = [int(l.split()[0], 16) for l in nm.splitlines() if l.split()[-1:] == ["_bss_end"]][0]
    heap = 0x3D800000 - ((bss_end + 15) & ~15)
    fixed = 128*1024*1024 + 31 + 24*1024*1024 + 512*1024
    sound = 8*1536*2060 + 8192
    left = heap - fixed - sound
    line = "Heap budget: %.1f MiB heap, %.1f MiB left after hunk, zones and sound memory" % (heap/1048576, left/1048576)
    print(line, flush=True)
    with logpath.open("a", encoding="utf-8") as log:
        log.write("\n" + line + "\n")
    if left < 16*1024*1024:
        raise SystemExit("Core1 heap budget too small (BSS grew?): the sound memory, JIT code and music need 16 MiB more than hunk, zones and sound")

if __name__ == "__main__":
    build()
