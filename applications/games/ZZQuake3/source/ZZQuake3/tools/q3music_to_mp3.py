"""ZZQuake3: make the MP3 music files from the WAV tracks of the game.

Quake III Arena has no audio tracks on its CD: the music is in the paks,
as music/*.wav (22 kHz stereo PCM).  This script, run on the PC, takes them
out of baseq3/pak*.pk3 (zip archives) and encodes each one as
baseq3/music/<same name>.mp3, the file the launcher plays.

    python tools/q3music_to_mp3.py D:/Games/Quake3/baseq3

Needs ffmpeg or lame on the PATH (or --encoder).  Nothing is downloaded and
the paks are only read.  Output: the rate of the source, 22.05 kHz stereo,
96 kbit/s constant rate (half the decoding and half the PCM to move of a
44.1 kHz file, for the same sound).  If the decoder of the card refuses
22 kHz files:  --rate 44100 --bitrate 128
ASCII only.
"""
import argparse, shutil, subprocess, sys, tempfile, zipfile
from pathlib import Path


def encoder_command(choice, rate, bitrate):
    """Command template with {src} and {dst}, or None."""
    if choice:
        return choice.split()
    ffmpeg, lame = shutil.which("ffmpeg"), shutil.which("lame")
    if ffmpeg:
        return [ffmpeg, "-y", "-loglevel", "error", "-i", "{src}", "-ar", str(rate), "-ac", "2", "-b:a", "%dk" % bitrate, "{dst}"]
    if lame:
        return [lame, "--quiet", "--resample", "%g" % (rate / 1000.0), "-b", str(bitrate), "{src}", "{dst}"]
    return None


def tracks(baseq3):
    """name -> (pak path, member): later paks override earlier ones, as the game does."""
    found = {}
    for pak in sorted(baseq3.glob("pak*.pk3"), key=lambda p: p.name.lower()):
        with zipfile.ZipFile(pak) as z:
            for member in z.namelist():
                low = member.lower().replace("\\", "/")
                if low.startswith("music/") and low.endswith(".wav") and "/" not in low[6:]:
                    found[low[6:-4]] = (pak, member)
    return found


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("baseq3", type=Path, help="the baseq3 directory holding pak0.pk3")
    ap.add_argument("--out", type=Path, help="output directory (default: <baseq3>/music)")
    ap.add_argument("--encoder", help='custom command with {src} and {dst}, e.g. "lame -b 128 {src} {dst}"')
    ap.add_argument("--rate", type=int, default=22050, choices=(22050, 44100), help="sample rate of the MP3 (default 22050, as the WAV)")
    ap.add_argument("--bitrate", type=int, default=96, help="kbit/s (default 96; MPEG-2 at 22 kHz goes up to 160)")
    ap.add_argument("--force", action="store_true", help="encode again files that already exist")
    args = ap.parse_args()
    if not (args.baseq3 / "pak0.pk3").is_file():
        sys.exit("pak0.pk3 not found in " + str(args.baseq3))
    cmd = encoder_command(args.encoder, args.rate, args.bitrate)
    if not cmd:
        sys.exit("ffmpeg or lame not found on the PATH; install one or pass --encoder")
    out = args.out or args.baseq3 / "music"
    out.mkdir(parents=True, exist_ok=True)
    found = tracks(args.baseq3)
    if not found:
        sys.exit("no music/*.wav in the paks")
    done = skipped = 0
    with tempfile.TemporaryDirectory() as tmp:
        for name in sorted(found):
            pak, member = found[name]
            dst = out / (name + ".mp3")
            if dst.exists() and not args.force:
                print("kept   ", dst.name)
                skipped += 1
                continue
            src = Path(tmp) / (name + ".wav")
            with zipfile.ZipFile(pak) as z:
                src.write_bytes(z.read(member))
            subprocess.run([part.replace("{src}", str(src)).replace("{dst}", str(dst)) for part in cmd], check=True)
            src.unlink()
            if not dst.is_file() or dst.stat().st_size == 0:
                sys.exit("the encoder produced nothing for " + name)
            print("encoded", dst.name, dst.stat().st_size, "bytes  (from", pak.name + ")")
            done += 1
    print(done, "encoded,", skipped, "kept, in", out)


if __name__ == "__main__":
    main()
