# ZZCPS3 - memory plan (firmware XX19d-RIX, XACP v1.8)

ARM addresses. Amiga side: `fb = board + 0x10000`, `ARM = 0x00200000 + (68k address - fb)`.
One source for the constants: `arm/zzc_shared.h` (included by the blob, the launcher and the GUI).
Magic `ZCP3`, contract version `0x00C30101`: a ZZCPS-2 or ZZSystem16 launcher refuses the ZZCPS3
blob, and the reverse.

## Windows reachable from Zorro (unchanged since ZZCPS-2 1.0)

| Area | ARM | fb offset | Size | Core1 MMU | Role |
|---|---|---|---|---|---|
| Core1 blob | `0x04500000` | `0x04300000` | max `0x1F0000` | WB/WA | code + initialised data |
| Shared slots | `0x04700000` | `0x04500000` | 310 slots (1240 bytes), limit `0xFE0` | NC | mailbox, diagnostics |
| ROM stage | `0x04B00000` | `0x04900000` | 64 KiB | NC | one window reused for every chunk, for the board's settings memory (`NV_PUT` before START, `NV_GET` while running) and for the diagnostic dump |
| PCM ring | `0x05700000` | `0x05500000` | 512 KiB | NC | S16 LE 22050 Hz, stereo L,R frames (one channel with the option `mono`), read by AHI |
| Picasso96 buffers | published by the launcher | - | 3 x 640 x 224 x 4 | WB/WA on demand | conversion targets |

## Core1 private arena (XACP v1.7, kept by v1.8)

`0x30000000`-`0x3F800000` (248 MiB), then a 4 MiB guard and the hardware reserve, never mapped.

| Area | ARM | Size | Role |
|---|---|---|---|
| BSS + private stack | `0x30000000` | 16 MiB | MMU table, the 16-bit picture (496 x 240 with guard rows), colour tables, private stack 256 KiB |
| newlib heap | `0x31000000` | 16 MiB | `_sbrk` |
| Incoming file | `0x32000000` | 8 MiB | the ROM file being received, identified when complete |
| ROM store | `0x32800000` | 88 MiB | the files of the set as received, each at its catalog `base` (largest: 3rd Strike, 41 files, 80.5 MiB; 2nd Impact and JoJo's Bizarre Adventure 64.5, JoJo's Venture 52.5, New Generation and Red Earth 44.5) |
| Driver memory | `0x38000000` | 120 MiB | `BurnMalloc` (arm/zz3_burn.cpp): 3rd Strike 108.4 MiB - BIOS 0.5, program 16 + its decrypted copy 16, graphics and sound SIMMs 64, character RAM 8, screen 2, RAMs; 92.4 MiB for 2nd Impact and JoJo's Bizarre Adventure, 80.4 MiB for the three other games |
| Guard + reserve | `0x3F800000` | 8 MiB | **not mapped**: any read or write aborts |

## Loading

The launcher sends each file in chunks of 64 KiB; Core1 recognises it by its size and CRC32 and
keeps it in the store as it is. At START the FBNeo driver (`cps3Init`) loads its ROMs with
`BurnLoadRom(dest, n, gap)`: `arm/zz3_burn.cpp` finds the catalog entry whose `fba_index` is `n`
and copies it from the store with the gap asked for (4 for the program SIMMs, 2 for the graphics
and sound SIMMs); the driver then decrypts the program itself.

## Settings memory

The board keeps its settings in a serial EEPROM (512 bytes in the FBNeo driver, its `ACB_NVRAM`
state area). The launcher sends the bytes of `<set>.nv` through the stage window with
`ZZC_CMD_NV_PUT` (length in `ZZC_SH_NV_LEN`, CRC32 in `ZZC_SH_NV_CRC`) before START; the blob
gives them to the driver after its init when their length is the one the driver asks for
(`ZZC_SH_NV_STATE`: 1 taken, 2 refused). At the end the launcher asks for them with
`ZZC_CMD_NV_GET` while the game still runs, then stops Core1 and writes the file if they changed.
