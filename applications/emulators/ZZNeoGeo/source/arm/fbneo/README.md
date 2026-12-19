# arm/fbneo - files of FBNeo, unchanged

FBNeo (FinalBurn Neo), commit `b4547931756884aa3d226063915ad9730519d296` (25.11.2026), copied
byte-identical (`SHA256SUMS.txt`, checked by `tools/check_sources.py`). They are compiled with the
defines of FBNeo's own build (`-DLSB_FIRST -D__fastcall= -D__cdecl=`) and its include paths.

| File | What it is | Used for |
|---|---|---|
| `burn/drv/neogeo/d_neogeo.cpp` | the Neo Geo games: ROM lists, inputs, DIP switches, BIOS list, protections, driver entries | the catalog (`tools/neogeo_catalog_gen.py`) and the blob |
| `burn/drv/neogeo/neogeo.cpp`, `neo_run.cpp` | the board: memory map, banking, timers, interrupts, frame, cartridge loading | the blob |
| `burn/drv/neogeo/neo_decrypt.cpp` | NEO-CMC graphics and sound decryption, encrypted Z80 programs | the blob |
| `burn/drv/neogeo/neo_sprite.cpp`, `neo_sprite_render.h` | the sprite renderer | the blob, with `arm/neo_sprite_func.h` (generated, see below) |
| `burn/drv/neogeo/neo_text.cpp`, `neo_text_render.h` | the text (fix) layer | the blob |
| `burn/drv/neogeo/neo_palette.cpp` | the palette | the source of `arm/zzn_neo_palette.cpp` (see below) |
| `burn/drv/neogeo/neo_upd4990a.cpp` | the uPD4990A calendar clock | the blob |
| `burn/drv/neogeo/neogeo.h` | the driver's interface | |
| `burn/snd/burn_ym2610.*`, `fm.*`, `ymdeltat.*`, `ay8910.*`, `burn_ost.h` | the YM2610 (FM, ADPCM-A and B, SSG) | the blob |
| `burn/timer.*` | timers of the FM chips | the blob |
| `burn/burn_sound.cpp`, `burn_sound_c.cpp` | sound helpers (clipping, mixing) | the blob |
| `burn/devices/resnet.*` | resistor network weights of the palette | the blob |
| `burn/*.h`, `burn/devices/joyprocess.h`, `burner/headless/tchar.h`, `burner/cdlist.h`, `burner/neocdlist.h`, `intf/cd/cd_interface.h` | framework headers the driver includes | |

The framework functions and variables the driver calls (memory, ROM loading, colours, picture
size, refresh rate, driver selection) are provided by `arm/zzn_burn.cpp`; the 68000 and Z80
interfaces of FBNeo (`SekXxx`, `ZetXxx`) by `arm/zzn_sek.cpp` and `arm/zzn_zet.cpp` over the
Cyclone and CZ80 cores of `third_party/`. FBNeo's own `burn.cpp`, `load.cpp`, `burn_memory.cpp`
and its 68000 / Z80 cores are not used.

## Generated and modified files, outside this directory

The files of this directory stay as FBNeo publishes them. Two files of the blob are written by
`tools/neo_gen.py` from them (it stops when their text is not the one it expects) and
`tools/check_sources.py` checks that they are up to date:

| File | From | What |
|---|---|---|
| `arm/neo_sprite_func.h` | `neo_sprite_render.h` | the sprite renderers, one per zoom width, clipped or not, for 16-bit pixels: what FBNeo's build script `neo_sprite_func.pl` generates, limited to the pixel size the blob uses. Not a modification: the renderer is included as it is. |
| `arm/zzn_neo_palette.cpp` | `neo_palette.cpp` | **modified**: the weight of a colour component was computed in double precision for every colour written; it is computed once at init into two tables of 64 entries (normal and darkened), with FBNeo's own function, and read from them. The colours are the same bit for bit. Places marked `ZZNEOGEO`. |

Licences:
- FBNeo licence (`licenses/FBNeo-License.txt`): non-commercial use, the licence kept with the
  source, changes published.
- `burn/snd/fm.c`, `ymdeltat.c`, `ay8910.c` and `burn/devices/resnet.cpp` keep the notices of
  their authors (Jarek Burczynski, Tatsuyuki Satoh, Hiromitsu Shioya; the MAME AY-3-8910 authors;
  Couriersud) and are distributed with FBNeo under the FBNeo licence.

The MAME-based Neo Geo decryption source credits Bryan McPhail, Fuzz, Ernesto Corvi,
Andrew Prime, Zsolt Vasvari and IQ_132; the original notices are preserved.
