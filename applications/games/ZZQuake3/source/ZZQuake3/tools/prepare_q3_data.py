"""ZZQuake3: prepare the Quake III Arena data on a PC, from the Steam or GOG
version (or any full installation with the 1.32 point release).

    python tools/prepare_q3_data.py                      (looks for Steam and GOG)
    python tools/prepare_q3_data.py "D:/Games/Quake III"  (an installation)
    python tools/prepare_q3_data.py setup_quake3_gold.exe (a GOG installer, needs innoextract)

It finds baseq3/pak0.pk3 to pak8.pk3, checks them, copies them to
ZZQuake3_data/baseq3/ and makes the MP3 music (baseq3/music/*.mp3) from the
WAV tracks of the paks (needs ffmpeg or lame; --no-music to skip). Copy the
baseq3 drawer it writes next to ZZQuake3 on the Amiga.

Nothing is downloaded and the source files are only read. Team Arena
(missionpack) is not used. Python 3.6 or later, Windows, Linux or macOS.
ASCII only.
"""
import argparse, os, shutil, subprocess, sys, tempfile, zipfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import q3music_to_mp3  # noqa: E402  (same drawer)

PAKS = ["pak%d.pk3" % i for i in range(9)]
RETAIL_PAK0_SIZE = 479493658      # pak0.pk3 of the full game (CD, Steam, GOG)
DEMO_PAK0_MAX = 100 * 1000 * 1000  # the demo pak0 is about 46 MB
# number of files in each pak of the 1.32 point release (a warning only if different)
PAK_FILES = [3539, 26, 148, 4, 272, 7, 64, 4, 9]


def steam_libraries():
    """Steam library folders: the default places, plus those listed in libraryfolders.vdf."""
    roots = [Path("C:/Program Files (x86)/Steam"), Path("C:/Program Files/Steam"),
             Path.home() / ".steam/steam", Path.home() / ".local/share/Steam",
             Path.home() / "Library/Application Support/Steam"]
    libs = []
    for r in roots:
        if r.is_dir():
            libs.append(r)
            vdf = r / "steamapps/libraryfolders.vdf"
            if vdf.is_file():
                for line in vdf.read_text(errors="replace").splitlines():
                    parts = line.strip().split('"')
                    if len(parts) >= 4 and parts[1] == "path":
                        libs.append(Path(parts[3].replace("\\\\", "\\")))
    for letter in "CDEFGH":
        libs.append(Path("%s:/SteamLibrary" % letter))
    return libs


def candidates():
    """Places where Steam and GOG usually install the game."""
    out = [lib / "steamapps/common/Quake 3 Arena" for lib in steam_libraries()]
    for letter in "CDEFGH":
        out += [Path("%s:/GOG Games/Quake III" % letter), Path("%s:/GOG Games/Quake III Arena" % letter),
                Path("%s:/Program Files (x86)/GOG Galaxy/Games/Quake III" % letter),
                Path("%s:/Program Files (x86)/GOG.com/Quake III" % letter)]
    out += [Path.home() / "GOG Games/Quake III", Path.home() / "GOG Games/Quake III Arena"]
    return out


def child(d, name):
    """d/name in any case (installers do not agree on the case of baseq3 and the paks)."""
    p = d / name
    if p.exists():
        return p
    if d.is_dir():
        for e in d.iterdir():
            if e.name.lower() == name.lower():
                return e
    return None


def find_baseq3(root):
    """The baseq3 drawer holding pak0.pk3: root itself, root/baseq3, or deeper (an extracted installer)."""
    if child(root, "pak0.pk3"):
        return root
    b = child(root, "baseq3")
    if b and child(b, "pak0.pk3"):
        return b
    for dp, dn, fn in os.walk(str(root)):
        if os.path.basename(dp).lower() == "baseq3" and any(f.lower() == "pak0.pk3" for f in fn):
            return Path(dp)
    return None


def extract_installer(exe, tmp):
    inno = shutil.which("innoextract")
    if not inno:
        sys.exit("A GOG installer needs innoextract (https://constexpr.org/innoextract/) on the PATH,\n"
                 "or install the game with the installer and give its folder instead.")
    print("Extracting", exe.name, "with innoextract ...")
    subprocess.run([inno, "--gog", "-e", "-s", "-d", str(tmp), str(exe)], check=True)
    return Path(tmp)


def check_paks(baseq3):
    """Paths of pak0..pak8, or exit with what is missing. Warnings are printed."""
    paths = []
    missing = []
    for name in PAKS:
        p = child(baseq3, name)
        if p is None or not p.is_file():
            missing.append(name)
        paths.append(p)
    if missing == PAKS[1:]:
        sys.exit("Only pak0.pk3 found in %s: this is a CD installation without the 1.32 point release.\n"
                 "Install the Quake III Arena 1.32 point release (pak1.pk3 to pak8.pk3, free from id Software,\n"
                 "also offered by ioquake3.org as \"patch data\"), then run this again." % baseq3)
    if missing:
        sys.exit("Missing in %s: %s" % (baseq3, ", ".join(missing)))
    size0 = paths[0].stat().st_size
    if size0 < DEMO_PAK0_MAX:
        sys.exit("pak0.pk3 is %d bytes: this is the demo, or a damaged file. ZZQuake3 needs the full game." % size0)
    if size0 != RETAIL_PAK0_SIZE:
        print("Warning: pak0.pk3 is %d bytes, the full game has %d." % (size0, RETAIL_PAK0_SIZE))
    for i, p in enumerate(paths):
        try:
            with zipfile.ZipFile(str(p)) as z:
                n = len(z.namelist())
        except zipfile.BadZipFile:
            sys.exit("%s is not a valid pk3 (zip) file." % p)
        if n != PAK_FILES[i]:
            print("Warning: %s holds %d files, the 1.32 release has %d." % (p.name, n, PAK_FILES[i]))
    return paths


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("source", nargs="?", type=Path,
                    help="Quake III folder, its baseq3 folder, or a GOG installer (.exe); default: look for Steam and GOG")
    ap.add_argument("--out", type=Path, default=Path("ZZQuake3_data"), help="output folder (default ZZQuake3_data)")
    ap.add_argument("--no-music", action="store_true", help="do not make the MP3 music")
    ap.add_argument("--encoder", help='custom MP3 encoder command with {src} and {dst}')
    ap.add_argument("--rate", type=int, default=22050, choices=(22050, 44100))
    ap.add_argument("--bitrate", type=int, default=96)
    args = ap.parse_args()

    with tempfile.TemporaryDirectory() as tmp:
        if args.source is None:
            found = [c for c in candidates() if c.is_dir() and find_baseq3(c)]
            if not found:
                sys.exit("No Steam or GOG installation of Quake III Arena found.\n"
                         "Give its folder: python tools/prepare_q3_data.py \"D:/Games/Quake III\"")
            root = found[0]
            print("Found", root)
        elif args.source.is_file() and args.source.suffix.lower() == ".exe":
            root = extract_installer(args.source, tmp)
        elif args.source.is_dir():
            root = args.source
        else:
            sys.exit("Not found: %s" % args.source)
        baseq3 = find_baseq3(root)
        if baseq3 is None:
            sys.exit("No baseq3/pak0.pk3 under %s" % root)
        paths = check_paks(baseq3)

        out = args.out / "baseq3"
        out.mkdir(parents=True, exist_ok=True)
        total = 0
        for name, src in zip(PAKS, paths):
            dst = out / name
            if dst.is_file() and dst.stat().st_size == src.stat().st_size:
                print("kept   ", name)
            else:
                print("copying", name, src.stat().st_size, "bytes")
                shutil.copyfile(str(src), str(dst))
            total += src.stat().st_size

    music = 0
    if not args.no_music:
        cmd = q3music_to_mp3.encoder_command(args.encoder, args.rate, args.bitrate)
        if not cmd:
            print("Warning: ffmpeg or lame not found, no MP3 music made (the game runs without it;\n"
                  "         run again once one is installed, or use --no-music).")
        else:
            sys.argv = [sys.argv[0], str(out), "--rate", str(args.rate), "--bitrate", str(args.bitrate)] + \
                       (["--encoder", args.encoder] if args.encoder else [])
            q3music_to_mp3.main()
            music = sum(f.stat().st_size for f in (out / "music").glob("*.mp3"))

    print()
    print("Done: %s" % out.resolve())
    print("  pak0.pk3 to pak8.pk3: %.1f MB" % (total / 1e6))
    if music:
        print("  music/*.mp3:          %.1f MB" % (music / 1e6))
    print("Copy the baseq3 drawer to the Amiga, next to ZZQuake3 and zzq3.bin.")


if __name__ == "__main__":
    main()
