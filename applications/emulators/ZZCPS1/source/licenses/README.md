# ZZCPS-1 component licences and attribution

| Component | Where | Origin (commit) | Licence | File here |
|---|---|---|---|---|
| CPS-1 video / IO engine | `arm/cps1/` | libretro/fbalpha2012_cps1 `5542c1848ef81e92db311193b01dc349bc29d7cc` | FB Alpha: non-commercial, source of modifications must be published, licence text must accompany every distribution, no donation or payment may be solicited | `FBAlpha-License.txt` |
| Corrections taken from FBNeo | `arm/cps1/cps_draw.cpp`, `cps_pal.cpp` | finalburnneo/FBNeo `b4547931756884aa3d226063915ad9730519d296` | FBNeo (same terms) | `FBNeo-License.txt` |
| Hardware reference and catalog data | `arm/zzc_catalog.*`, video and sound adaptations | mamedev/mame `89185ed286c7830b4e6daa647d843a929077ecd2` | BSD-3-Clause (per-file headers) | `MAME-BSD-3-Clause.txt`, `MAME-License.txt` |
| Cyclone 68000 | `third_party/cyclone/` | notaz/cyclone68000 `3ac7cf1bdeecb60e2414980e8dc72ff092f69769` | dual GPLv2 / MAME licence: **used here under the MAME-licence option** (the GPL option is not compatible with the FB Alpha terms) | `Cyclone-License.txt`, `Cyclone-Credits.txt` |
| CZ80 | `third_party/cz80/` | notaz/picodrive `26ecb2b6358fefba24e3d68b9eb2efba7f10d5ee`; `CZ80_ENCRYPTED_ROM` enabled in `cz80.h` for the Kabuki Z80; other CZ80 files match the pinned upstream tree | non-commercial, credit required | `CZ80-readme.txt` |
| PicoDrive port headers | `third_party/pico/pico_port.h`, `pico_types.h`; adapted `memory.h` and local `pico_int.h` shim | same PicoDrive commit | MAME-like, non-commercial | `PicoDrive-COPYING.txt` |
| YM2151 (Jarek Burczynski) | `third_party/ym2151/` | as shipped in ZZRastan 1.0 (from FBNeo) | FBNeo terms | `FBNeo-License.txt` |
| MSM6295 | `arm/zzc_msm6295.c` | written for ZZCPS-1 after MAME `okim6295.cpp` / `okiadpcm.cpp` | BSD-3-Clause | `MAME-BSD-3-Clause.txt` |
| QSound (high-level), Kabuki, 93C46 EEPROM; Pang! 3 program decryption (in `arm/zzc_rom.c`) | `arm/zzc_qsound.c`, `arm/zzc_kabuki.c`, `arm/zzc_eeprom.cpp`, `arm/zzc_rom.c` | ported from the same FB Alpha 2012 commit (`src/burn/drv/capcom/qs_c.cpp`, `kabuki.cpp`, `src/burn/devices/eeprom.cpp` and the CPS-1 driver, derived from MAME) | FB Alpha terms | `FBAlpha-License.txt` |

Consequences for distribution:

* ZZCPS-1 is **non-commercial**; no donation may be solicited in connection with it.
* The **complete source of the Core1 blob** (`arm/`, `third_party/`) must be published with every
  binary release, together with this directory.
* The Amiga launcher and GUI are separate programs that communicate with Core1 through
  `arm/zzc_shared.h`. Both also compile the public catalog (`arm/zzc_catalog.c`), which contains
  data derived from MAME and FB Alpha. That catalog is included in the source distribution
  and retains its upstream attributions. The Amiga-specific integration sources are not
  included. The controller test does not link the CPS-1 emulation engine or catalog.
* **No ROM** is part of ZZCPS-1. The user supplies the files of the MAME sets of the games
  (the 30 parent sets listed in `docs/AMIGA_README.txt`, or the additional revisions listed by the catalog).
* The GitHub release provides both the Amiga distribution and the complete corresponding
  Core1 source archive, each with these licence notices. Redistribution must preserve the
  applicable source and notice obligations.

## Catalog attribution

`arm/zzc_catalog.c` and `arm/zzc_catalog.h` contain ROM metadata, board parameters and
input definitions derived from the FB Alpha 2012 CPS-1 driver (`src/burn/drv/capcom/d_cps1.cpp`),
MAME CPS-1 driver and video configuration (`src/mame/capcom/cps1.cpp`, `cps1_v.cpp`), and
FBNeo where identified in the per-set comments. See the pinned commits in the table above.
MAME CPS-1 copyright holder: Paul Leaman. FB Alpha and FBNeo terms and notices are retained.

Game names and trademarks belong to their respective owners. ZZCPS-1 is an independent
project, not endorsed by Capcom, MAME, FB Alpha, FBNeo, MNT Research or 8BitDo.
