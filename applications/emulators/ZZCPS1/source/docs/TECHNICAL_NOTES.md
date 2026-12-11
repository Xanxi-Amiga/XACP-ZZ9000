# Technical notes

ZZCPS-1 is derived from ZZStrider and ZZRastan. The CPS-1 driver is based on FB Alpha 2012 with FBNeo and MAME references; see the component origins in `../licenses/README.md` and `../arm/cps1/README.md`.

## Video and memory

The ARM compositor produces a 384 x 224 indexed image. The presentation code converts it to Picasso96 buffers, with a 640 x 448 scanline path for horizontal games and rotation for vertical games. The frame scheduler follows the original board timings. The MMU maps the P96 buffers as inner WB/WA and outer non-cacheable on demand and cleans the changed page-table descriptors through PL310 before invalidating the TLB. The private Core1 arena uses the XACP v1.8 memory contract.

## Catalog and ROMs

The catalog is built into the blob, launcher and GUI. Its revision and per-game fingerprint are checked at launch. ROM descriptors record the required sizes, CRC32 values, decoding roles, clocks, input layout and board configuration. The optional generator reads the pinned MAME and FB Alpha sources; it is not invoked during the offline build. Bootlegs are not part of the supported catalog. The catalog contains 30 parent entries and 112 additional revisions.

## Sound

Classic CPS-1 sound uses CZ80, Jarek Burczynski's YM2151 implementation and the MSM6295 implementation based on MAME. QSound uses the FB Alpha high-level model with linear interpolation and without its key-on ramp, rather than a DSP-level reproduction. QSound output is stereo by default; mono output is available. The Kabuki Z80 uses separate decoded data and opcode views; banked data is unchanged. The QSound Z80 continues to execute when audio output is disabled. The QSound and Pang! 3 EEPROMs are reset at each launch.

## Tests

The `tests/` tree generates synthetic test ROMs; no commercial ROM contents are included. Hardware validation and host regression tests are separate from the build. Historical milestone reports and individual tester logs are not part of the distribution.
