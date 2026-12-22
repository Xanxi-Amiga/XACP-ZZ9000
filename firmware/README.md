# XX19g-PM-RIX+ - Automatic Power Management

New on 22 December 2026: the optimized RasterIX implementation from XX19f-RIX+
now has automatic idle clock gating, alongside an independent ARM frequency
governor. **No overclocking, undervolting or voltage modification.** Active
RasterIX remains at 100 MHz and full-speed ARM remains at 666 MHz.

ZZPowerManager 1.0 is a native AmigaOS commodity with fixed frequencies, automatic
profiles, RIX ON/AUTO/OFF, saved startup settings and temperature monitoring.
Recommended: **ECO+ (166-666 MHz) with RIX AUTO**.
Historical measurements in a densely populated Amiga 4000 showed approximately
4 degrees C reduction of the Zynq-to-interior temperature differential with RIX gating
alone and approximately 9 degrees C with both mechanisms combined at 111 MHz. Actual
cooling depends on the system and workload.

The full set of XX19f-RIX+ firmware-package utilities and audio players is retained
and ZZPowerManager 1.0 is included. XACP v1.8 remains compatible with existing
applications. The validated BOOT is unchanged from the tested image.

- [ZZPowerManager 1.0 user guide](../docs/XX19g-PM-RIX+/ZZPowerManager.md)
- [Thermal evaluation and chart](../docs/XX19g-PM-RIX+/THERMAL_REPORT.md)
- [RTG performance and P96Speed data](../docs/XX19g-PM-RIX+/RTG_PERFORMANCE.md)
- [Application qualification](../docs/XX19g-PM-RIX+/QUALIFICATION.md)
- [Corresponding firmware source](source/XX19g-PM-RIX+/README.md)

![Thermal comparison](../docs/XX19g-PM-RIX+/images/thermal_comparison.png)


[Download current firmware and source](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/XX19g-PM-RIX%2B)

## Previous release: XX19f-RIX+ - Major RasterIX performance update

Previous firmware:

```text
Firmware: XX19f-RIX+
Protocol: XACP v1.8
```

Firmware build numbers and XACP protocol versions are separate.
XX19f-RIX+ succeeds XX19d-RIX. XX19e was an intermediate private firmware
build and was never publicly distributed.

## New in XX19f-RIX+

XX19f-RIX+ is a highly optimized version of the original XACP RasterIX
implementation introduced with XX19d-RIX.

The release announces gains of +12% to +41%. The comparable benchmark
results listed below show frame-rate gains of **+12.8% to +40.1%** over XX19d-RIX, depending on the game and test.
All other tested RasterIX games for which precise benchmarking was not
practical showed smoother gameplay. The latter is a qualitative
observation, not a measured FPS gain.

### Technical changes

- Optimized RasterIX edge walking and registered edge look-ahead.
- Burst framebuffer clear and dedicated DDR command-list reader.
- Framebuffer write completion guard and colour/depth read credits.
- RTG PAN reset fix: resolves an occasional duplicated display when
  switching between applications using different screen resolutions.
  This firmware fix was carried over from the unreleased XX19e firmware.
- Image Service API 1.4: cooperative JPEG decoding, bounded tile output and
  stricter PNG and direct-render limits. AmigaOS datatypes are not included.
- XACP v1.8 retained, with a 100 MHz FPGA clock, one TMU and 64-bit HP3.
  No overclocking.

Firmware: `archive/BOOT_XX19f-RIX+.bin`.
The ARM, FSBL, BSP and FPGA source snapshot is under
[`source/XX19f-RIX+/`](source/XX19f-RIX+/).
The original FSBL and ARM ELF loadable segments have been verified against
the BOOT. The cleaned source snapshot has not been rebuilt. See the source
README and provenance record. [FPGA source guide](../docs/FPGA_RASTERIX_SOURCE_XX19f.md).

[Download XX19f-RIX+ firmware and sources](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/XX19f-RIX%2B)

### RasterIX performance comparison

Amiga 4000 / 68060 at 50 MHz / MNT ZZ9000. Results in FPS, without
overclocking or adding a second TMU. N/A means no comparable previous
measurement is available.

| Application | Resolution | XX19d-RIX | XX19f-RIX+ | Gain |
| --- | --- | ---: | ---: | ---: |
| ZZQuakeGL | 320x240 | 106.5 | 120.1 | +12.8% |
| ZZQuakeGL | 640x480 | 48.0 | 59.0 | +22.9% |
| ZZQuakeGL | 800x600 | 35.2 | 42.0 | +19.3% |
| ZZQuakeGL | 1024x768 | 24.1 | 28.1 | +16.6% |
| ZZQuake2 (RasterIX) | 640x480 | 33.4 | 46.8 | +40.1% |
| ZZQuake2 (RasterIX) | 800x600 | N/A | 37.4 | N/A |

ZZOpenLara and ZZHalfLife also benefit from the RasterIX optimizations,
with noticeably smoother gameplay. No precise comparative FPS gains
are reported for these two games.

### ZZMiniGL comparison (GLQuake R200, AHI enabled)

| Resolution | XX19d-RIX | XX19f-RIX+ | Gain |
| --- | ---: | ---: | ---: |
| 320x240 | 25.0 | 24.9 | -0.4% |
| 640x480 | 22.2 | 24.5 | +10.4% |
| 800x600 | 18.6 | 22.4 | +20.4% |

These are separate 68k application measurements. The gain depends on
resolution; the 320x240 result is essentially unchanged.

## Qualified hardware configurations

- Amiga 4000 / CyberStorm MK I / 68060 at 50 MHz / MNT ZZ9000.
- Amiga 4000 / 68030 at 25 MHz / MNT ZZ9000.

Both configurations use Zorro III. Qualification applies to the firmware;
individual applications retain their own CPU and software requirements
(in particular, ZZMiniGL Beta 1 requires a 68060).

## Complete firmware package

`XACP.XX19g-PM-RIX+.firmware.package.zip` includes:

- Complete `BOOT_XX19g-PM-RIX+.bin` firmware image.
- **ZZPowerManager 1.0** - native commodity.
- Required XACP-compatible Picasso96 `zz9000.card`.
- ZZScanlines, ZZScanlinesGUI with Workbench icon, and ZZFwUpdate.
- **ZZPlayGUI 1.1** - MP3/MP2 playback, with Workbench icon.
- **ZZMIDIPlay 1.02** - General MIDI/SoundFont playback, with icon;
  the complete ZZMIDI 1.01 archive is also supplied separately in the MIDI drawer.
- **ZZVGMPlay 1.0** - VGM/VGZ playback, with icon and matching Core1 payload.
- **ZZSIDPlayGUI 1.0** - C64 SID playback, with icon and embedded Core1 engine.
- XACP `mpega.library` and the published AmigaAMP `zz9000.engine`.
- ZZMiniGL Beta 1 (optional, private application drawer only).
- Installation guide, component documentation, credits, licenses and SHA-256 checksums.

The driver and tools are unchanged from the XX19d-RIX package. The four
audio players and MiniGL are optional AmigaOS applications. No games,
AmigaAMP executable or AmigaOS JPEG/PNG datatypes are included.

## XX19d-RIX (previous public release)

XX19d-RIX superseded XX19c as the public firmware baseline. XACP v1.8
retains existing v1.7 allocations and introduces the image-service window.

- RasterIX hardware texturing, Z testing and blending inside the ZZ9000 FPGA.
  The separately released [ZZQuake2 1.0](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZQuake2-1.0)
  uses the FPGA renderer alongside two software rendering modes.
  [ZZScreensavers 1.1](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZScreensavers-1.1)
  adds the FPGA-accelerated Solar Winds screensaver.
  The separately released [ZZMiniGL Beta 1](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZMiniGL-Beta1)
  exposes partial MiniGL 29.1 compatibility to 68060 applications
  through Core1 and RasterIX; it was not bundled with XX19d-RIX.
- JPEG and PNG decoding backends and XACP Image Service API v1.3.
- XACP v1.8: dedicated 1 MiB shared image window. AmigaOS datatypes are
  under development and are not shipped with the firmware.
- Public headers and example client in the repository's `sdk/` directory.

Previous firmware release: [XX19d-RIX](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/XX19d-RIX).
Previous firmware: `archive/BOOT_XX19d-RIX.bin`. Corresponding source and FPGA Vivado project
are supplied as `XACP.XX19d-RIX.sources.zip` on that release page.

Install from a backed-up FAT32 microSD card and cold-start the machine.
Do not assume compatibility with different expansion boards or Zorro II installations.

See `../docs/XACP_V1_8_DEVELOPER_NOTES.md` and the previous XX19c release
for the history of Core0/Core1 corrections.

## XX19c fixes (historical)

### Core0 / Core1 coexistence

XX19c fixes a Core1 launch/cache-coherency problem that could interfere with
persistent firmware services running on Core0.

The Core1 startup path now:

- halts CPU1 before republishing its launch vector and target;
- publishes launch metadata with explicit memory barriers;
- avoids Core1-side operations on the shared PL310 L2 controller;
- performs the relevant Core1 cache maintenance at L1 instead.

This removes the firmware-side conflict that could cause a white screen or
system lock-up when launching ZZDoom or another Core1 application while
ZZMIDI realtime was active.

With XX19c, **ZZMIDIGate is no longer required as a workaround for this
Core0/Core1 startup conflict**. It remains useful only for older XX19a/XX19b
installations that retain the previous launch behaviour.

### Low firmware / framebuffer guard

The low firmware image lives below the ARM framebuffer, which starts at:

```text
0x00200000
```

XX19c adds linker-time checks so future firmware growth cannot silently cross
that boundary.

The linker now enforces:

```text
hard framebuffer limit:     0x00200000
64 KiB safety limit:        0x001F0000
```

The validated XX19c build ends at:

```text
__low_firmware_end = 0x001B9A2E
```

leaving 288,210 bytes before the framebuffer.

This is a build-time safety mechanism and does not change the public XACP
memory map.

## XACP v1.7 high arena

```text
0x30000000 - 0x3F800000   248 MiB Core1 application arena
0x3F800000 - 0x3FC00000     4 MiB guard
0x3FC00000 - 0x40000000     4 MiB firmware/hardware reserved
```

Historical v1.7 header: `../sdk/xacp_memory_map_v1_7.h`.
Current XACP v1.8 header: `../sdk/xacp_memory_map_v1_8.h`.

The high arena is ARM-only. Host-side data must be staged through visible
memory and copied by ARM code.

## Compatibility change inherited from XX19b: SMUSH Codec1/37/47

The legacy SMUSH Codec1/37/47 implementation remains removed because its
fixed scratch buffers occupied the XACP v1.7 Core1 arena. Existing
`ACC_CMPTYPE` values remain reserved and are not renumbered; those legacy
requests are unsupported. IMA ADPCM and unrelated paths are unchanged.

## Source

The current snapshot is under `source/XX19g-PM-RIX+/`.

The XX19f-RIX+ ARM, FSBL, BSP and FPGA snapshot is available under `source/XX19f-RIX+/`.
The XX19d-RIX corresponding sources remain under `source/XX19d-RIX/`,
including the ARM firmware, FSBL, FPGA RTL and Vivado project.
The XX19c sources remain under `source/XX19c/`.

The firmware source is distributed under the repository firmware licensing;
see `COPYING` and the notices in the source tree.

## Installation

Back up the existing microSD card. Use the documented microSD method
to install `BOOT_XX19g-PM-RIX+.bin` as `BOOT.bin`, then perform a complete
power-off before validation. Use the matching XACP `zz9000.card`.
Keep `archive/BOOT_XX19f-RIX+.bin` or earlier firmware for rollback.

Historical firmware remains under `archive/`.

