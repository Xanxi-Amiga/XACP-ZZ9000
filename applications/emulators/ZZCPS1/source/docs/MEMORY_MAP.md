# ZZCPS1 memory map

ARM addresses. On the 68k side: `fb = board + 0x10000`, `ARM = 0x00200000 + (68k address - fb)`.
Shared constants are defined in `arm/zzc_shared.h`, included by the blob, launcher and GUI.
The map is based on the XACP v1.7 arena retained in v1.8 (XX19d-RIX).

## Zorro-visible windows

| Region | ARM | Offset from fb | Size | Core1 MMU | Purpose |
|---|---|---|---|---|---|
| Core1 blob | `0x04500000` | `0x04300000` | max `0x1F0000` | WB/WA | Code and initialised data |
| Shared slots | `0x04700000` | `0x04500000` | 288 slots (1152 bytes), limit `0xFE0` | NC | Mailbox and diagnostics |
| ROM staging | `0x04B00000` | `0x04900000` | 64 KiB | NC | Reused for each chunk |
| PCM ring | `0x05700000` | `0x05500000` | 512 KiB | NC | S16 LE mono or stereo, 22050 Hz, AHI |
| Picasso96 buffers | Published by launcher | - | 3 x 640x480x4 | Inner WB/WA, outer NC | Conversion targets |

## Private Core1 arena

`0x30000000` to `0x3F800000` (248 MiB), guard `0x3F800000` to `0x3FC00000` (4 MiB),
hardware reserved `0x3FC00000` to `0x40000000` (4 MiB). See `sdk/xacp_memory_map_v1_7.h`
in the XACP repository. The arena is not directly accessible through Zorro.
It replaces the earlier ZZStrider private window `0x22000000` to `0x23000000`,
which was adjacent to the ZZMIDI pool at `0x23000000`.

| Region | ARM | Size | Purpose |
|---|---|---|---|
| BSS and private stack | `0x30000000` | 16 MiB | Includes 16 KiB MMU table, 256 KiB stack |
| newlib heap | `0x31000000` | 16 MiB | `_sbrk` |
| CPS-1 memory | `0x32000000` | 16 MiB | `BurnMalloc`: CPU RAM, video RAM, tables |
| Incoming ROM file | `0x33000000` | 8 MiB | File received before identification |
| Decoded ROM store | `0x34000000` | 32 MiB | See below |
| Free | `0x36000000` | to `0x3F800000` | Unallocated by this map |
| Guard and reserve | `0x3F800000` | 8 MiB | FAULT descriptors, unmapped |

The ROM store is sized for the supported official sets. Tile decoding does not expand the raw tile data.

| Region | Address | Reserved | Largest catalog requirement |
|---|---|---|---|
| Tiles (+ 8 KiB stars) | `0x34000000` | 16 MiB | megaman, sfzch: 8 MiB |
| 68000 program | `0x35000000` | 4 MiB | sfzch: 2 MiB |
| Z80 | `0x35400000` | 1 MiB | QSound: 128 KiB file at +0, Kabuki data +0x20000, opcodes +0x28000, 68000 view (0xF00000) +0x30000 |
| MSM6295 samples | `0x35500000` | 1 MiB | 256 KiB |
| QSound samples | `0x35600000` | 8 MiB | slammast: 4 MiB |

## MMU (`arm/zzc_mmu.c`)

- Sections `0x045-0x046`: blob WB/WA; `0x047`: shared NC; `0x04B`: staging NC; `0x057`: PCM NC.
- `0x300-0x3F7`: private arena WB/WA (248 one-MiB sections).
- `0x3F8-0x3FF`: guard and reserve, FAULT descriptors.
- `0xF80-0xFFF`: Device; other sections Strongly-Ordered unless remapped.
- P96 buffers: inner WB/WA and outer non-cacheable, mapped on demand. Changed page-table descriptors are cleaned through PL310 before TLB invalidation.
- The MMU is disabled at startup. `zero_bss()` and the stack use valid uncached DDR at `0x30000000`; the table is in the arena BSS.

`INIT` probes the ends of the memory regions and reports effective ATS1CPR/PAR attributes (slots 275-281).

## ROM loading protocol

`INIT` -> `GAME_ID` + `GAME_FP` -> `ROM_BEGIN` (select game, check fingerprint, reset store and default DIP settings).
For each candidate file: `FILE_BEGIN {size, hint}`, `FILE_CHUNK {offset, length}` (up to 64 KiB), `FILE_END`
(Core1 calculates CRC32 and fills matching entries; unmatched files are reported). `ROM_COMMIT` checks
required entries and reset vectors, then `START` begins emulation.
