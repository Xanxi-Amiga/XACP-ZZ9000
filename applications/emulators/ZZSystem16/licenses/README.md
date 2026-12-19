# Licences of the code inside the ZZSystem16 Core1 blob

| Component | Where | Origin (commit) | Licence | File here |
|---|---|---|---|---|
| Sega System 16A, 16B and 18 drivers, video, MCU simulation, FD1089 / FD1094 / MC8123 decryption, YM2151, YM3438 (`fm.c` of Jarek Burczynski and Tatsuyuki Satoh, with its FB Alpha wrapper), RF5C68, Genesis VDP of the System 18, UPD7759 interface, 8255 PPI, generic tile renderer | `arm/fba/` (byte-identical copies, see `arm/fba/README.md` and `SHA256SUMS.txt`) | libretro/fbalpha2012 `0ce31536bef3162fe7e69ff5f555334ec4913cef`, `svn-current/trunk/src` | FB Alpha: non-commercial, source of modifications must be published, licence text must accompany every distribution, no donation or payment may be solicited (the licence text of that repository is identical to the one here) | `FBAlpha-License.txt` |
| Intel 8039 core (the N7751 of the System 16A sound board) | `arm/fba/cpu/i8039.cpp` (byte-identical copy) | FB Alpha 2012 `cpu/i8039/`, "Copyright Mirko Buffoni, based on the original work Copyright Dan Boris" | the file's own terms: no commercial distribution, the author asks to be told of changes (none are made); distributed with the FB Alpha driver under the same non-commercial terms | header of `arm/fba/cpu/i8039.cpp` |
| DAC of the System 16A sound board | `arm/zzs_dac.cpp` | FB Alpha 2012 `burn/snd/dac.cpp`, with levels centred on code 0x80 (as in MAME), a 10 Hz high-pass for the output coupling of the board, and static mixing buffers sized for the longest frame | FB Alpha licence | `FBAlpha-License.txt` |
| FM chip timers for the Z80 of the System 18 | `arm/zzs_timer.cpp` | FB Alpha 2012 `burn/timer.cpp` with only the Z80 attachment kept | FB Alpha licence | `FBAlpha-License.txt` |
| System 18 frame at 60 or 57.23 frames per second | `arm/zzs_s18_frame.cpp` | FB Alpha 2012 `System18Frame` (`sega/sys16_run.cpp`) with the frame rate as a parameter | FB Alpha licence | `FBAlpha-License.txt` |
| uPD7759 speech chip | `arm/zzs_upd7759.cpp` | FB Alpha 2012 `burn/snd/upd7759.cpp` (from MAME), slave mode modified (clocked on the Z80 time line) | FB Alpha licence | `FBAlpha-License.txt` |
| System 16B, 16A and 18 pictures | `arm/zzs_s16b_video.cpp` | FB Alpha 2012 `burn/drv/sega/sys16_gfx.cpp`: the sprite routines followed step for step (plot inlined), tile and text layers and palette drawn directly from the video RAM with the same rules, the System 18 VDP layer laid over them as `System18Render` does | FB Alpha licence | `FBAlpha-License.txt` |
| FB Alpha framework parts written for the blob (68000 and Z80 interfaces, ROM loading, drawing target, stubs) | `arm/zzc_burn.cpp`, `arm/zzs_zet.cpp`, `arm/zzs_burnlib.cpp`, `arm/zzs_stubs.cpp`, `arm/port/` | original code following the FB Alpha interfaces | distributed under the FB Alpha terms with the driver | `FBAlpha-License.txt` |
| MCS-51 core (the 8751 of Moonwalker) | `arm/fbneo/cpu/i8051/` (byte-identical copies, see `arm/fbneo/README.md` and `SHA256SUMS.txt`) | finalburnneo/FBNeo `b4547931756884aa3d226063915ad9730519d296`, `src/cpu/i8051/` ("Copyright Steve Ellenoff", DS5002FP part by Manuel Abadia, merged by Couriersud) | the files' own notice: freeware for non-commercial use, redistribution allowed with the author listed in the credits, modified files to be marked (none is modified), the notice kept; distributed with FBNeo under the FBNeo licence (non-commercial, source of modifications published, licence text with every distribution) | header of `arm/fbneo/cpu/i8051/mcs51.cpp`, `FBNeo-License.txt` |
| Link of the 8751 to the System 18 board (315-5195 mapper registers, Z80 port C0h, interrupt bursts and their timing) | `arm/zzs_mcu.cpp`, the 8751 part of `arm/zzs_s18_frame.cpp`, `arm/port/zzs_fbneo_compat.h` | written for the blob after MAME `segas18.cpp` / `315_5195.cpp` (reference only) and FBNeo `sega/sys16_run.cpp` (the burst timing, the finer slices after a reset) | FBNeo licence for what follows FBNeo, FB Alpha licence for the rest (the same terms) | `FBNeo-License.txt`, `FBAlpha-License.txt` |
| Cyclone 68000 | `third_party/cyclone/` | notaz/cyclone68000 `3ac7cf1bdeecb60e2414980e8dc72ff092f69769` | dual GPLv2 / MAME licence: **used here under the MAME-licence option** (the GPL option is not compatible with the FB Alpha terms) | `Cyclone-License.txt`, `Cyclone-Credits.txt` |
| CZ80 | `third_party/cz80/` | notaz/picodrive `26ecb2b6358fefba24e3d68b9eb2efba7f10d5ee`; one line changed in `cz80.h` (`CZ80_ENCRYPTED_ROM` 0 -> 1, the author's own option, for the MC8123 boards) | non-commercial, credit required | `CZ80-readme.txt` |
| PicoDrive port headers | `third_party/pico/pico_port.h`, `pico_types.h` | same PicoDrive commit | MAME-like, non-commercial | `PicoDrive-COPYING.txt` |

The ROM lists, sizes and CRC32 of the catalog (`arm/zzc_catalog.c`) are generated from the FB Alpha
driver files and checked against the MAME set lists (mamedev/mame `89185ed286c7830b4e6daa647d843a929077ecd2`, `src/mame/sega/segas16b.cpp`, `segas16a.cpp` and `segas18.cpp`), which serve as a reference only.

Consequences for distribution:

* ZZSystem16 is **non-commercial**; no donation may be solicited in connection with it.
* The **complete source of the Core1 blob** (`arm/`, `arm/fbneo/` included, `third_party/`) must be
  published with every binary release, together with this directory.
* The launcher and the GUI are separate AmigaOS programs that only exchange data with the blob
  through the shared memory protocol (`arm/zzc_shared.h`); they contain none of the code above.
* **No ROM** is part of ZZSystem16. The user supplies the files of the MAME sets of the games.
  The host test uses a synthetic program and synthetic data.
