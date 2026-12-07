ZZQ3Data 1.0 - Quake III Arena data for ZZQuake3 (Amiga + ZZ9000)
====================================================================

A Windows program, nothing to install. It prepares, on the PC, the files
ZZQuake3 needs from the Steam or GOG version of Quake III Arena (or any full
installation with the 1.32 point release).

Use
---
- Double-click ZZQ3Data.exe: it looks for the Steam installation (Steam
  libraries included) and the GOG installation of Quake III Arena.
- Or drop the Quake III folder (the one holding baseq3), or the baseq3 folder
  itself, on ZZQ3Data.exe.

It then:
1. checks baseq3\pak0.pk3 to pak8.pk3 (it refuses the demo, and a CD
   installation without the 1.32 point release);
2. copies them to ZZQuake3_data\baseq3\ next to ZZQ3Data.exe;
3. converts the music tracks of the game to MP3 files in
   ZZQuake3_data\baseq3\music\ (22050 Hz stereo, 96 kbit/s).

Copy the ZZQuake3_data\baseq3 folder to the Amiga, into the ZZQuake3 drawer,
next to ZZQuake3 and zzq3.bin (about 505 MB of paks and a few tens of MB of
music). Run it again any time: files already there are kept.

Nothing is downloaded and the files of the game are only read. Team Arena
(missionpack) is not used.

From the original CD (no installation needed): make a folder named baseq3,
copy pak0.pk3 from the baseq3 folder of the CD into it, add pak1.pk3 to
pak8.pk3 of the Quake III Arena 1.32 point release (from the official 1.32
point release installed over a CD installation, or from the "patch data" of
ioquake3.org), then drop that baseq3 folder on ZZQ3Data.exe.

Licences
--------
ZZQ3Data: Copyright (C) 2026 Xanxi, GNU GPL version 2 or later (COPYING.txt).
It contains LAME 3.100 (libmp3lame, GNU LGPL version 2, LAME_COPYING.txt;
its source code: lame-3.100-src.zip) and miniz (MIT, miniz_LICENSE.txt).
Source code of ZZQ3Data: zzq3data.c and build.sh (ZZQuake3 sources, tools/zzq3data).
