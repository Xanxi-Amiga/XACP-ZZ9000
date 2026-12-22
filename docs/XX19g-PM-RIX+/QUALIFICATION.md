# XX19g-PM-RIX+ — Qualification and compatibility

## Scope

The final BOOT was exercised on an Amiga 4000 / 68060 at 50 MHz / ZZ9000 (Zorro III). Two independent testers also exercised power management on their systems, including ZZ9000AX audio. This is a practical compatibility campaign, not an assertion that every possible title, ROM set, mode, peripheral or simultaneous workload has been exhaustively tested. Individual application CPU and software requirements remain unchanged.

## Tested XACP applications

| Group | Applications exercised during the PM development and qualification campaign |
| --- | --- |
| 3D and games | ZZQuake (software), ZZQuakeGL, ZZQuake2, ZZQuake3, ZZDoom, ZZHalfLife, ZZOpenLara, ZZDarkForcesNEXT, ZZVirtuaRacingRIX |
| Arcade | ZZRastan, ZZStrider, ZZCPS1, ZZCPS2, ZZSystem16, ZZCPS3, ZZNeoGeo |
| Consoles | ZZPicoDriveMD, ZZPicoDrive32X (the latter on an earlier PM candidate) |
| Audio and services | ZZPlayGUI, ZZMIDIPlay, SuperZZMIDIPlay, ZZSIDPlayGUI, ZZVGMPlay, ZZSpeech, ZZMPEG (direct and stream) |
| Graphics and tests | All four ZZScreensavers, ZZMiniGL, ZZBench |
| Other playback | SongPlayer with XACP mpega.library; AmigaAMP with XACP engine |

ZZPSX and ZZTUnit, both under development and not yet released, were also successfully exercised.

## External testing

- Fitzsteve confirmed Workbench at 333 MHz, software Quake boosting to 666 MHz and returning to 333 MHz, RIX AUTO, mixed RTG/XACP applications and games, AHI/MHI activity on ZZ9000AX, and MP3 playback using MHI/AX at fixed 166 MHz. Roughly one hour of mixed testing, no problems reported in that session. Paula AHI did not trigger a boost in the reported test.
- Antony Mo confirmed ECO+ operation in ZZOpenLara and ZZQuake (166 → 666 → 166 MHz), including audio, graphics and return to idle. He reported an MP3 playback interruption whose decoder and exact conditions were not established and which was not reproduced in the other tests. A reported flicker was confirmed to concern the refresh of the commodity text only, not the RTG display itself.

Thanks to both for testing.

## Boundaries

A persistent service or unrecognised Core1 idle loop can hold full speed; this is a conservative safety decision. Some concurrent independent audio applications have existing resource conflicts; this release does not claim to resolve those. Ethernet has not been separately qualified. Fixed 111/166 MHz modes are manual choices: check throughput/compatibility for your workload. For the RTG trade-offs see [RTG performance](RTG_PERFORMANCE.md).

The new ZZPowerManager 1.0 executable was compiled and its operation checked on actual Amiga hardware; its functional logic is unchanged from the tested commodity candidate.

The distributed BOOT is the validated image, not a new build from the cleaned source snapshot. It retains the full-speed CPU and RasterIX clocks. The snapshot has not been independently rebuilt after comment cleanup.
