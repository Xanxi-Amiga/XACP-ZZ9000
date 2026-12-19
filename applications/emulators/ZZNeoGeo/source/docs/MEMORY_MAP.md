# ZZNeoGeo - memory plan (firmware XX19d-RIX, XACP v1.8)

ARM addresses. Amiga side: `fb = board + 0x10000`, `ARM = 0x00200000 + (68k address - fb)`.
One source for the constants: `arm/zzc_shared.h` (included by the blob, the launcher and the GUI).
Magic `ZNEO`, contract version `0x004E0100`: a ZZCPS3, ZZCPS-2 or ZZSystem16 launcher refuses the
ZZNeoGeo blob, and the reverse.

## Windows reachable from Zorro (unchanged since ZZCPS-2 1.0)

| Area | ARM | fb offset | Size | Core1 MMU | Role |
|---|---|---|---|---|---|
| Core1 blob | `0x04500000` | `0x04300000` | max `0x1F0000` | WB/WA | code + initialised data |
| Shared slots | `0x04700000` | `0x04500000` | 310 slots (1240 bytes), limit `0xFE0` | NC | mailbox, diagnostics |
| ROM stage | `0x04B00000` | `0x04900000` | 64 KiB | NC | one window reused for every chunk, for the board's backup memory (`NV_PUT` before START, `NV_GET` while running) and for the diagnostic dump |
| PCM ring | `0x05700000` | `0x05500000` | 512 KiB | NC | S16 LE 22050 Hz, stereo L,R frames (one channel with the option `mono`), read by AHI |
| Picasso96 buffers | published by the launcher | - | 3 x 640 x 224 x 4 | WB/WA on demand | conversion targets |

## Core1 private arena (XACP v1.7, kept by v1.8)

`0x30000000`-`0x3F800000` (248 MiB), then a 4 MiB guard and the hardware reserve, never mapped.

| Area | ARM | Size | Role |
|---|---|---|---|
| BSS + private stack | `0x30000000` | 16 MiB | MMU table, the 16-bit picture the driver draws (320 x 224 with guard rows), colour tables, private stack 256 KiB |
| newlib heap | `0x31000000` | 16 MiB | `_sbrk` |
| Incoming file | `0x32000000` | 8 MiB | the ROM file being received, identified when complete (the largest Neo Geo file is 8 MiB) |
| ROM store | `0x32800000` | 96 MiB | the files of the set as received, each at its catalog `base`, and the BIOS files (largest: The King of Fighters 2003, 90.9 MiB) |
| Driver memory | `0x38800000` | 112 MiB | `BurnMalloc` (`arm/zzn_burn.cpp`), first fit with freeing: the driver loads the cartridge, decrypts it and frees its work buffers. The King of Fighters 2003: 107.9 MiB at the peak of its decryption, 91.9 MiB kept; Metal Slug 28.1 MiB |
| Guard + reserve | `0x3F800000` | 8 MiB | **not mapped**: any read or write aborts |

The allocator frees: without it, the decryption of the largest sets would need 124 MiB.

## Loading

The launcher sends each file in chunks of 64 KiB, from the game's drawer and from the BIOS drawer;
Core1 recognises it by its size and CRC32 and keeps it in the store as it is. COMMIT checks that
every file of the set is there, and the BIOS files: `sm1.sm1`, `sfix.sfix`, `000-lo.lo` and the
68000 BIOS named by bits 0-5 of the System switch (`ZZC_SH_DIP_A`); a missing BIOS is reported
with bit 31 of `ZZC_SH_ERROR_AUX`. At START the FBNeo driver (`NeoInit`) loads its ROMs with
`BurnLoadRom(dest, n, gap)`: `arm/zzn_burn.cpp` finds the catalog entry whose `fba_index` is `n`
(BIOS files: `0x80 + n`) and copies it from the store; the driver then decrypts what is
encrypted itself.

## Picture

The driver draws inside its frame function when it is given a target (`pBurnDraw`): the main
loop decides before each frame whether it is shown (`zzc_video_target()`), then converts the
16-bit picture (RGB565, 304 or 320 pixels wide) into the Picasso96 buffer: each pixel doubled,
304 pixels centred in 608 with two black bands of 16 pixels, 224 lines doubled by the card.

## Backup memory and clock

The MVS board keeps its settings, book-keeping and high scores in 64 KiB of battery-backed RAM
(the `ACB_NVRAM` area of the FBNeo driver). The launcher sends the bytes of `<set>.nv` through
the stage window with `ZZC_CMD_NV_PUT` (length in `ZZC_SH_NV_LEN`, CRC32 in `ZZC_SH_NV_CRC`)
before START; the blob gives them to the driver after its init when their length is the one the
driver asks for (`ZZC_SH_NV_STATE`: 1 taken, 2 refused). At the end the launcher asks for them
with `ZZC_CMD_NV_GET` while the game still runs, then stops Core1 and writes the file if they
changed.

Before START the launcher writes the Amiga's date and time in `ZZC_SH_DATE` (year << 16 |
month << 8 | day), `ZZC_SH_TIME` (weekday << 24 | hours << 16 | minutes << 8 | seconds) and
`ZZC_SH_DATE_SET` = 1; the driver reads them through `BurnGetLocalTime` when it sets the uPD4990A.
