# arm/cps2 - the CPS-2 engine

Source: **libretro/fbalpha2012_cps2**, commit `e3f3ae46f120228b74d41e2b2862f1fbf1d7eb5b`,
directory `src/burn/drv/capcom/` (FB Alpha licence, see `licenses/`). The upstream files are C;
they are kept under the same names with the `.cpp` extension and compiled by g++ with the shim
headers of `../burn_shim/` (BOOL and `retro_inline.h` added for them).

| File | Status |
|---|---|
| `cps_config.cpp`, `cps_mem.cpp`, `cps_obj.cpp`, `cpsr.cpp`, `cpsrd.cpp`, `cpst.cpp`, `ctv.cpp` | **verbatim** (CR removed) |
| `ctv.h` | verbatim `src/dep/generated/ctv.h` of the same commit |
| `cps.h` | verbatim + one comment line and the two raster-counter declarations (ZZ2-1) |
| `cps_rw.cpp` | **adapted**: ZZ2-1, the CPS-B-21 raster counter registers as in FBNeo / MAME |
| `cps_draw.cpp` | **adapted**: ZZ2-2 (priority latch per frame, repeated layer skipped - FBNeo), ZZ2-3 (black background, MAME), ZZ2-4 (instrumentation) |
| `cps_pal.cpp` | the ZZCPS-1 1.0 file: palette **indices** into the INDEX16 frame, colours in `ZzcPalARGB[]` |

Not taken from FB Alpha, replaced by ZZCPS-2 files one directory up:

| FB Alpha | ZZCPS-2 | Why |
|---|---|---|
| `cps.c` (ROM loading), `d_cps2.c` (drivers) | `zzc_rom.c`, `zzc_cps_load.cpp`, `zzc_catalog.c` | ROMs arrive in chunks from the 68k side and are decoded while streaming; the game is a catalog entry |
| `cps2_crpt.c` | `zzc_cps2crypt.c` | the same algorithm from MAME (BSD-3-Clause), with the `.key` file decoding of current MAME sets |
| `cps_run.c`, `qs*.c` | `zzc_cps_run.cpp`, `zzc_sound.c`, `zzc_qsound.c` | frame model of FBNeo (line by line, raster counters), QSound board on CZ80 |
| `burn/` framework, `m68000_intf`, `z80_intf` | `burn_shim/`, `zzc_burn.cpp` | the 68000 bus on Cyclone, with the decrypted opcodes and PC-relative reads in the fetch map |
