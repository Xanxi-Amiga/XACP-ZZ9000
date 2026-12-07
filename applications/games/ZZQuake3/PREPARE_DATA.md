# Manual game data preparation

Recommended firmware: XX19f-RIX+ or later XACP-compatible firmware.

You need a legally obtained full Quake III Arena installation with the 1.32 point release.
No commercial game data is distributed with ZZQuake3.

1. From Steam or GOG, locate `baseq3` in your installed game. For an original CD,
   copy `pak0.pk3` and obtain `pak1.pk3` through `pak8.pk3` from the official 1.32
   point release (or the patch data at https://ioquake3.org/ under its licence).
2. Copy the nine files (`pak0.pk3` through `pak8.pk3`) into the Amiga `ZZQuake3/baseq3/` drawer.
3. For music, use the Windows `ZZQ3Data.exe` on the PC (drag the game folder or
   `baseq3` onto it), or `python tools/prepare_q3_data.py "D:/Games/Quake III"` (from `source/ZZQuake3/`)
   with ffmpeg or lame available. Copy the resulting `ZZQuake3_data/baseq3/` to the Amiga.
   The Windows utility includes LAME 3.100 (22,050 Hz stereo, 96 kbit/s); the Python utility also supports GOG installers
   with innoextract. Neither downloads data.
4. Without conversion, use `ZZQuake3 MUSIC=WAV` from Shell for original WAV music
   (slower), or `MUSIC=NONE`. MP3/MHI music uses `baseq3/music/*.mp3`.
5. The Amiga drawer must contain `ZZQuake3`, `ZZQuake3GUI`, `ZZQuake3GUI.info`,
   `zzq3.bin`, `zzq3_800.bin` and `baseq3/`. Start the GUI.

Team Arena and online multiplayer are not supported by version 1.0.
