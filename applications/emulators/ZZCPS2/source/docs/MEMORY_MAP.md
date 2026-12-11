# ZZCPS2 Core1 memory map

The shared interface is defined in `arm/zzc_shared.h`; linker bounds are in `arm/zzcps2.ld`.
The map uses the XACP high Core1 arena introduced with v1.7 and retained in XX19d-RIX.
Magic: ZCP2. Interface version: 0x00C20000. The CPS-1 and CPS-2 launchers and blobs are not interchangeable.

| Region | ARM address | Size |
| --- | --- | --- |
| Core1 blob | 0x04500000 | at most 0x1F0000 |
| Shared mailbox | 0x04700000 | 302 slots (1208 bytes) |
| ROM staging | 0x04B00000 | 64 KiB |
| PCM ring | 0x05700000 | 512 KiB, signed 16-bit LE, 22050 Hz, stereo for QSound |
| BSS and stack | 0x30000000 | 16 MiB |
| newlib heap | 0x31000000 | 16 MiB |
| BurnMalloc arena | 0x32000000 | 16 MiB |
| Incoming ROM | 0x33000000 | 8 MiB |
| Decoded ROM store | 0x34000000 | 50 MiB |
| Arena guard/reserved | 0x3F800000 | 8 MiB, unmapped |

ROM store: tiles at 0x34000000 (32 MiB), program data at 0x36000000 (4 MiB), Z80 at 0x36400000 (1 MiB), reserved OKI at 0x36500000 (1 MiB), QSound at 0x36600000 (8 MiB), decrypted 68000 opcodes at 0x36E00000 (4 MiB).

Core1 maps the private arena WB/WA; the shared mailbox, staging window and PCM ring are non-cacheable. Framebuffer mappings are established on demand by the MMU code. The loader identifies files by size and CRC32 and decrypts the program once at ROM_COMMIT. Data reads use the original program, while instruction fetches and PC-relative program-space reads use the decrypted copy.
