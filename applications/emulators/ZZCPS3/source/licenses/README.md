# Licences of the code inside the ZZCPS3 Core1 blob

| Component | Where | Origin (commit) | Licence | File here |
|---|---|---|---|---|
| CPS-3 driver: memory map, program and BIOS decryption, DMA, renderer, frame, sound chip, game list | `arm/fbneo/burn/drv/cps3/` (byte-identical copies, see `arm/fbneo/README.md` and `SHA256SUMS.txt`); the blob compiles `cps3run.cpp` as `arm/zz3_cps3run.cpp` (**modified**: two calls added in `cps3Init`, the character DMA rewritten for speed with FBNeo's functions kept in the file, the DMA timed; all marked `ZZCPS3` and listed in the header of the file) | finalburnneo/FBNeo `b4547931756884aa3d226063915ad9730519d296`, `src/burn/drv/cps3/` (based on the MAME driver by David Haywood, Andreas Naive, ElSemi, Philip Bennett and Tomasz Slanina; FB Alpha port by OopsWare; additional driver contributions by MetalliC, CaptainCPS-X and BisonSAS) | FBNeo: non-commercial, source of modifications published, licence text with every distribution, no donation or payment solicited | `FBNeo-License.txt` |
| SH-2 interpreter | `arm/zz3_sh2.cpp` (**modified**: a faster run loop added, see its header and `arm/fbneo/README.md`), written by `tools/sh2_fast_gen.py` from `arm/fbneo/cpu/sh2/sh2.cpp`; that file and `arm/fbneo/cpu/sh2_intf.h` are byte-identical copies | same FBNeo commit (Juergen Buchmueller; FB Alpha port by OopsWare) | the file's own notice: freeware for non-commercial purposes, the author listed in the credits, each modified file marked as changed (done in the header of `arm/zz3_sh2.cpp`, changes marked `ZZCPS3`), the notice kept; distributed with FBNeo under the FBNeo licence | headers of `arm/fbneo/cpu/sh2/sh2.cpp` and `arm/zz3_sh2.cpp`, `FBNeo-License.txt` |
| Input helpers, framework headers | `arm/fbneo/burn/devices/joyprocess.*`, `arm/fbneo/burn/*.h`, `arm/fbneo/burner/headless/tchar.h` (byte-identical copies) | same FBNeo commit (joyprocess: dink and iq_132) | FBNeo licence | `FBNeo-License.txt` |
| FBNeo framework parts written for the blob (memory, ROM loading, colours, picture size), board glue, host test programs | `arm/zz3_burn.cpp`, `arm/zz3_machine.cpp`, `tests/host/` | original code following the FBNeo interfaces | distributed under the FBNeo terms with the driver | `FBNeo-License.txt` |

## Credits

- Xanxi: XACP integration, Core1 adaptation and Amiga applications.
- FBNeo, FinalBurn and MAME contributors: emulation components.
- David Haywood, Andreas Naive, ElSemi, Tomasz Slanina and Philip Bennett: original CPS-3 driver, decryption, SCSI and sound emulation; MetalliC: driver fixes.
- OopsWare: FB Alpha ports; CaptainCPS-X and BisonSAS: CPS-3 driver contributions.
- Juergen Buchmueller: SH-2 interpreter, based on the implementation credited in its original notice; see the full header for acknowledgements.
- dink and iq_132: input processing.
- MNT Research: ZZ9000 hardware; Fitzsteve: testing.

Consequences for distribution:

* ZZCPS3 is **non-commercial**; no donation may be solicited in connection with it.
* The **complete source of the Core1 blob** (`arm/`, `arm/fbneo/` included, and the generator of
  the two modified files, `tools/sh2_fast_gen.py`) must be published with every binary release,
  together with this directory.
* The launcher and the GUI are separate AmigaOS programs that only exchange data with the blob
  through the shared memory protocol (`arm/zzc_shared.h`); they contain none of the code above.
* **No ROM** is part of ZZCPS3. The user supplies the files of the sets of the games.
  The host test uses a synthetic program and synthetic data.
