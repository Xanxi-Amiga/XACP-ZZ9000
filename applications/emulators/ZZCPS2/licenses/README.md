# Licences of the code inside the ZZCPS-2 Core1 blob

| Component | Where | Origin (commit) | Licence | File here |
|---|---|---|---|---|
| CPS-2 video / IO engine | `arm/cps2/` | libretro/fbalpha2012_cps2 `e3f3ae46f120228b74d41e2b2862f1fbf1d7eb5b` (files `cps_*.c`, `cpsr*.c`, `cpst.c`, `ctv.c`, `cps.h`, `dep/generated/ctv.h`, compiled as C++) | FB Alpha: non-commercial, source of modifications must be published, licence text must accompany every distribution, consult the full FB Alpha licence | `FBAlpha-License.txt` |
| Palette pipeline | `arm/cps2/cps_pal.cpp` | ZZCPS-1 1.0 adaptation of FB Alpha 2012 `cps_pal.cpp` (`5542c18...`, fbalpha2012_cps1) | FB Alpha terms | `FBAlpha-License.txt` |
| Corrections taken from FBNeo | `arm/cps2/cps_draw.cpp` (ZZ2-2), `cps_rw.cpp` (ZZ2-1), `arm/zzc_cps_run.cpp` (raster counters, frame model) | finalburnneo/FBNeo `b4547931756884aa3d226063915ad9730519d296` | FBNeo licence (see original text) | `FBNeo-License.txt` |
| CPS-2 68000 decryption, key-file decoding | `arm/zzc_cps2crypt.c` | ported to C from mamedev/mame `89185ed286c7830b4e6daa647d843a929077ecd2` `src/mame/capcom/cps2crypt.cpp` and `cps2.cpp` (`init_cps2crypt`), both `license:BSD-3-Clause`, copyright-holders Paul Leaman, Andreas Naive, Nicola Salmoria, Charles MacDonald (kept in the file) | BSD-3-Clause | `MAME-BSD-3-Clause.txt` |
| Hardware reference | behaviour only | mamedev/mame `89185ed286c7830b4e6daa647d843a929077ecd2` | BSD-3-Clause (per-file headers) | `MAME-BSD-3-Clause.txt`, `MAME-License.txt` |
| Cyclone 68000 | `third_party/cyclone/` | notaz/cyclone68000 `3ac7cf1bdeecb60e2414980e8dc72ff092f69769` | dual GPLv2 / MAME licence: **used here under the MAME-licence option** (the GPL option is not compatible with the FB Alpha terms) | `Cyclone-License.txt`, `Cyclone-Credits.txt` |
| CZ80 | `third_party/cz80/` | notaz/picodrive `26ecb2b6358fefba24e3d68b9eb2efba7f10d5ee`; one line changed in `cz80.h` (`CZ80_ENCRYPTED_ROM` 0 -> 1, the author's own option; ZZCPS-2 gives it two identical views, the CPS-2 Z80 is not encrypted) | non-commercial, credit required | `CZ80-readme.txt` |
| PicoDrive port headers and local shims | `third_party/pico/` | same PicoDrive commit | MAME-like, non-commercial | `PicoDrive-COPYING.txt` |
| YM2151 (Jarek Burczynski) | `third_party/ym2151/` | as shipped in ZZRastan 1.0 (from FBNeo); the CPS-1 sound path of `zzc_sound.c` that uses it is kept from ZZCPS-1 but never selected on CPS-2 | FBNeo terms | `FBNeo-License.txt` |
| MSM6295 | `arm/zzc_msm6295.c` | written for ZZCPS-1 after MAME `okim6295.cpp` / `okiadpcm.cpp` (unused on CPS-2, as above) | BSD-3-Clause | `MAME-BSD-3-Clause.txt` |
| QSound (high-level), 93C46 EEPROM, CPS-1 program decoders kept in `arm/zzc_rom.c` | `arm/zzc_qsound.c`, `arm/zzc_eeprom.cpp`, `arm/zzc_rom.c` | ported from FB Alpha 2012 (`qs_c.cpp`, `devices/eeprom.cpp`, `cps.cpp`; CPS-2 tile decoding from the fbalpha2012_cps2 `cps.c`, themselves from MAME) | FB Alpha terms | `FBAlpha-License.txt` |

| Shared game catalog | `arm/zzc_catalog.c`, `arm/zzc_catalog.h`, `tools/cps2_catalog_gen.py` | MAME CPS-2 driver data at the pinned commit above; per-game initialization references from FB Alpha 2012 and FBNeo | MAME BSD-3-Clause for derived MAME material; applicable FB Alpha / FBNeo terms for any derived code | `MAME-BSD-3-Clause.txt`, `FBAlpha-License.txt`, `FBNeo-License.txt` |

Consequences for distribution:

* ZZCPS-2 is **non-commercial**, subject to the applicable component licences.
* The **complete source of the Core1 blob** (`arm/`, `third_party/`) must be published with every
  binary release, together with this directory.
* The launcher and GUI are separate AmigaOS programs using the shared memory protocol
  (`arm/zzc_shared.h`). Both also compile the shared game catalog (`arm/zzc_catalog.c`),
  derived from MAME CPS-2 driver data and FB Alpha/FBNeo initialization references.
  That catalog is published with the Core1 source.
* **No ROM** is part of ZZCPS-2. The user supplies the files of the MAME sets of the games
  (with their `.key` file). The host test uses a synthetic program encrypted with a test key.
