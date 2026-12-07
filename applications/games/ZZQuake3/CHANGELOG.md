# ZZQuake3 changelog

## 1.0 (2026-12-07)

Build dated 5 December 2026; first public release on 7 December 2026.
Recommended firmware: XX19f-RIX+ or later XACP-compatible firmware.

- Quake III Arena (ioquake3 1.36) on ZZ9000 Core1 with RasterIX rendering, 640x480, 800x600, 320x240.
- PL330 DMA framebuffer copy enabled by default in all three resolutions for eligible screen modes;
  `NODMA` selects Core1 copy. FAST timedemo: 62.1 / 46.6 / 37.0 FPS at 320 / 640 / 800.
- Graphics profiles FAST, NORMAL, QUALITY.
- Sound through AHI or Paula; MP3 music decoded by Core0 of the ZZ9000, or through an MHI driver.
- Bots enabled by default, optional game code JIT, demo playback, TIMEDEMO with its score shown at the end.
- Settings window ZZQuake3GUI (resolution, profile, start, sound, music, FPS counter, FPS cap).
- FPS cap (`MAXFPS=`, 30 or 20 in the window) for steady motion on a 60 Hz screen.
- Dynamic lights (QUALITY) drawn without the ZZGL additive vertex snap: no diagonal lines on lit walls.
- Core1 shutdown and restart checks.
- `ZZQ3Data.exe` (Windows, nothing to install, LAME built in) and `tools/prepare_q3_data.py` (Python): prepare the
  data on a PC from the Steam or GOG version (paks and MP3 music).
- Local play with bots; no network multiplayer.
