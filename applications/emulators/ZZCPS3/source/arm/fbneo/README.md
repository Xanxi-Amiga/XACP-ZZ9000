# arm/fbneo - files of FBNeo, unchanged

FBNeo (FinalBurn Neo), commit `b4547931756884aa3d226063915ad9730519d296` (25.11.2026), copied
byte-identical (`SHA256SUMS.txt`, checked by `tools/check_sources.py`). They are compiled with the
defines of FBNeo's own build (`-DLSB_FIRST -D__fastcall= -D__cdecl=`) and its include paths.

| File | What it is | Used for |
|---|---|---|
| `burn/drv/cps3/d_cps3.cpp` | the CPS-3 games: ROM lists, inputs, region switches, driver entries | the catalog (`tools/cps3_catalog_gen.py`) and the blob |
| `burn/drv/cps3/cps3run.cpp` | the CPS-3 board: memory map, decryption, DMA, renderer, frame | the source of `arm/zz3_cps3run.cpp` (see below); compiled as it is by `tests/sh2_compare.sh` only |
| `burn/drv/cps3/cps3snd.cpp` | the CPS-3 sound chip (16 voices) | the blob |
| `burn/drv/cps3/cps3.h` | the driver's interface | |
| `cpu/sh2/sh2.cpp`, `cpu/sh2_intf.h` | the SH-2 interpreter of FBNeo | the source of `arm/zz3_sh2.cpp` (see below); compiled as it is by `tests/sh2_compare.sh` only |
| `burn/devices/joyprocess.cpp`, `.h` | input helpers (opposite directions) | called by the frame |
| `burn/burnint.h`, `burn/burn.h`, `burn/burn_endian.h`, `burn/burn_sound.h`, `burn/burn_artwork.h`, `burn/stdfunc.h`, `burn/state.h`, `burn/cheat.h`, `burn/hiscore.h`, `burner/headless/tchar.h` | framework headers the driver includes | |

The framework functions and variables the driver calls (memory, ROM loading, colours, picture
size, refresh rate) are provided by `arm/zz3_burn.cpp` for the Core1 blob; FBNeo's own
`burn.cpp`, `load.cpp` and `burn_memory.cpp` are not used.

## The two files the blob compiles in a modified form

The files of this directory stay as FBNeo publishes them. The blob compiles two of them in a
modified form, kept OUTSIDE this directory and marked as modified in their header:

| Modified file | From | Change |
|---|---|---|
| `arm/zz3_sh2.cpp` | `cpu/sh2/sh2.cpp` | `sh2_run_fast()` added (the fast path of FBNeo's run loop with its state in local variables and one indirect jump per instruction; the instruction bodies are FBNeo's text), `Sh2SetDirectRead()` added, `Sh2Run` calls the new function. Places marked `ZZCPS3`. |
| `arm/zz3_cps3run.cpp` | `burn/drv/cps3/cps3run.cpp` | two calls added in `cps3Init` declaring that the program ROM and the speed-up read handlers return plain memory outside the cases they name; the two character DMA functions (`cps3_do_char_dma`, `cps3_do_alt_char_dma`) rewritten for speed, FBNeo's kept unchanged in the file as `cps3_do_char_dma_fbneo` and `cps3_do_alt_char_dma_fbneo`; two calls that time the character DMA. All marked `ZZCPS3`. |

Both are written by `tools/sh2_fast_gen.py` from the files here (it stops when their text is
not the one it expects) and `tools/check_sources.py` checks that they are up to date.
`tests/sh2_compare.sh` runs a game with the unchanged and with the modified files and compares
the machine state, the picture and the sound of every frame. `tests/dma_compare.sh` compares the
rewritten character DMA with FBNeo's on random streams, without any ROM.

Licences:
- FBNeo licence (`licenses/FBNeo-License.txt`): non-commercial use, the licence kept with the
  source, changes published. The CPS-3 driver is based on the MAME driver (David Haywood, Andreas
  Naive, ElSemi, Philip Bennett, Tomasz Slanina); FB Alpha port by OopsWare.
  The driver headers also credit MetalliC, CaptainCPS-X and BisonSAS.
- `cpu/sh2/sh2.cpp`: its own notice (Juergen Buchmueller, freeware for non-commercial purposes,
  credits kept, modified files marked: the copy here is unchanged, `arm/zz3_sh2.cpp` carries the
  notice of its changes above the original notice); FB Alpha port by OopsWare.
- `burn/devices/joyprocess.cpp`: dink and iq_132, FBNeo licence.
