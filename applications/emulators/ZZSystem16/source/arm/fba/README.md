# arm/fba - FB Alpha 2012 System 16 and 18 drivers, unmodified

Every `.h`, `.c` and `.cpp` file of this directory is a byte-identical copy of the file of the
same name in FB Alpha 2012 as kept by libretro:

- repository: https://github.com/libretro/fbalpha2012
- commit: 0ce31536bef3162fe7e69ff5f555334ec4913cef
- path: `svn-current/trunk/src`

| here | upstream (`svn-current/trunk/src/...`) |
|------|----------------------------------------|
| `burn/` | `burn/` (bitswap.h, burn.h, burn_sound.h, burnint.h, state.h, stdfunc.h, timer.h, tiles_generic.cpp/.h) |
| `hdr/` | `burn/` (burn_gun.h, cheat.h, driver.h, hiscore.h), `burn/devices/` (8255ppi.h, joyprocess.h), `burn/snd/` (dac.h, rf5c68.h, segapcm.h), `cpu/i8039/` (i8039.h) |
| `snd/` | `burn/snd/` (burn_ym2151.cpp/.h, ym2151.c/.h, upd7759.h, burn_ym2612.cpp/.h, fm.c/.h, rf5c68.cpp; ay8910.h and ymdeltat.h, which fm.c includes) |
| `sega/` | `burn/drv/sega/` (d_sys16b.cpp, d_sys16a.cpp, d_sys18.cpp, sys16.h, sys16_run.cpp, sys16_gfx.cpp, sys16_fd1094.cpp, fd1094.cpp/.h, fd1089.cpp, mc8123.cpp/.h, genesis_vid.cpp/.h) |
| `cpu/` | `cpu/i8039/` (i8039.cpp: the N7751 of the System 16A sound board) |
| `dev/` | `burn/devices/` (8255ppi.cpp) |

`SHA256SUMS.txt` lists their SHA-256; `tools/check_sources.py` refuses a build if one of them
differs. The licence is `licenses/FBAlpha-License.txt` (non-commercial use, sources must be
distributed with the binaries).

`burn/snd/upd7759.cpp` is not copied: `arm/zzs_upd7759.cpp` replaces it (same interface, same
state machine, the slave mode of the System 16 boards clocked in time; see its header).
`burn/snd/dac.cpp` is not copied either: `arm/zzs_dac.cpp` replaces it (levels centred on code
0x80, a 10 Hz high-pass for the output coupling of the board, mixing buffers sized for the longest
frame instead of the first one; see its header).

`burn/timer.cpp` is not copied: `arm/zzs_timer.cpp` is that file with only the Z80 attachment
(the other processors' attachments need cores this blob does not have). `snd/fm.c` also holds
the YM2203, YM2608 and YM2610; only its YM2612 / YM3438 is used, and the outside functions the
others call are empty in `arm/zzs_stubs.cpp`. `snd/burn_ym2612.cpp` adds the two YM3438 to the
RF5C68 already in the buffer with a 16-bit `+=`, which wraps above 32767; `arm/zzs_machine.cpp`
(`ym2612_update_timed`, through the `BurnYM2612Update` pointer) lets them add to a silent buffer
and mixes the two parts with saturation instead, the file itself being unchanged.

`System18Frame()` of `sega/sys16_run.cpp` is still compiled but the blob calls
`arm/zzs_s18_frame.cpp`, the same function with the frame rate as a parameter: 60 frames per
second gives exactly FB Alpha's cycles (the host test compares the two frame by frame), 57.23
(option `57hz`) gives the board's. A frame with the reset line set goes through FB Alpha's.

`sega/sys16_gfx.cpp` is copied unchanged, but the System 16B, 16A and 18 boards are drawn by
`arm/zzs_s16b_video.cpp`: the same picture without the 1024 x 512 tile maps that
`System16BRender`, `System16ARender` and `System18Render` rebuild whenever a tile changes (see
its header); the System 18 VDP lines are drawn by `genesis_vid.cpp` itself. The launcher option
`fbavideo` draws with the FB Alpha renderers instead.

The parts of the FB Alpha library these files call but that are not copied here (the 68000 and
Z80 interfaces, ROM loading, drawing target, the unused sound chips and boards) are original
code of this project: `arm/zzc_burn.cpp`, `arm/zzs_zet.cpp`, `arm/zzs_burnlib.cpp`,
`arm/zzs_stubs.cpp` and the headers of `arm/port/`, which come first in the include path.
