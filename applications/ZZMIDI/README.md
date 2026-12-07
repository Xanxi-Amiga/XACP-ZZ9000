# ZZMIDI

**ZZMIDI** is a General MIDI SoundFont synthesizer for Amiga systems equipped with an **MNT ZZ9000** running **XACP-compatible firmware**.

The Amiga sends MIDI data to the ZZ9000, where the ARM Cortex-A9 runs the SoundFont synthesis engine. Audio is returned to the Amiga and played through **AHI**, leaving the 68k CPU almost completely free for the application or game.

ZZMIDI supports standard **CAMD** applications, standalone MIDI file playback, and ZZDoom integration.

---

## ZZMIDIPlay 1.02 - 4 December 2026

A standalone player update for the ZZMIDI 1.01 distribution is available from the [ZZMIDI release page](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZMIDI-v1.0).

- New Settings menu with `Set Default MIDI Drawer...`, `Set Default SF2 Drawer...`, `Clear Default MIDI Drawer` and `Clear Default SF2 Drawer`.
- Separate MIDI and SoundFont default drawers are saved in `ENVARC:` and retained across reboots.
- Temporarily unavailable volumes do not erase saved preferences.
- New Workbench icon and simplified window title.
- No change to the XACP protocol, firmware or audio path. The realtime CAMD components remain unchanged.

Install ZZMIDI 1.01 as before. Extract `ZZMIDIPlay-1.02.lha` and replace `ZZMIDIPlay` and `ZZMIDIPlay.info` together in your existing drawer. No firmware update is required for this player update if the installed firmware is already compatible.

---

## Version 1.01

ZZMIDI 1.01 is a maintenance update for the **XX19c / XACP v1.7** firmware baseline.

Changes from 1.0:

- **XX19c / XACP v1.7** is now the required baseline.
- `ZZMIDIGate` has been removed from the distribution.
- The old special ZZDoom/Core1 launch sequence is no longer required because XX19c fixes the historical Core0/Core1 startup/cache-coherency conflict in firmware.
- Documentation and firmware compatibility information have been updated.

The remaining ZZMIDI application binaries are unchanged from ZZMIDI 1.0. There is no synthesis-engine or audio-path change in this maintenance package.

---

## Features

* General MIDI SoundFont synthesis on the ZZ9000 ARM
* SoundFont 2 (`.sf2`) banks up to **10 MiB**
* 64 voices
* 32 kHz, 16-bit stereo output through AHI
* realtime CAMD service
* GadTools preferences/control panel
* Shell control tools
* standalone MIDI player: **ZZMIDIPlay**
* SoundFont analyser: **ZZSF2Info**
* Core0/Core1 coexistence with **XX19c**
* very low 68k CPU usage

Applications using standard CAMD clusters can use ZZMIDI without being specifically written for it.

Examples include:

* OpenDune
* DarkForces
* DoomAttack (with CAMDDoomSound patch)
* MIDIKeys virtual keyboard
* CAMD MIDI players and sequencers
* ZZDoom

---

## Firmware requirement

ZZMIDI 1.01 and the ZZMIDIPlay 1.02 update require:

* **Firmware XX19c / XACP v1.7**, or
* a later firmware explicitly documented as compatible with the required ZZMIDI/XACP interface.

Current recommended firmware:

**Firmware XX19f-RIX+ / XACP v1.8**

https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/XX19f-RIX%2B

XX19c keeps the XACP v1.7 ABI and fixes the Core0/Core1 startup conflict that could occur when a Core1 application was launched while ZZMIDI realtime was active.

### Important

ZZMIDI 1.01 and ZZMIDIPlay 1.02 are **not compatible with the official MNT ZZ9000 firmware 1.13**.

They are **not compatible with BlitterStudio firmware releases**, unless a future firmware is explicitly documented as XACP-compatible.

Do not assume that a firmware is compatible merely because it runs on a ZZ9000.

---

## Requirements

* AmigaOS 3.1 or later
* 68020 or better
* MNT ZZ9000
* **XX19c / XACP v1.7**, or later explicitly compatible XACP firmware
* AHI
* `camd.library` for realtime CAMD operation

---

## CAMD setup

ZZMIDI realtime MIDI operation requires `camd.library`.

The standard CAMD package is available from Aminet:

https://aminet.net/mus/midi/camd.lha

Installing `camd.library` alone is **not enough**.

Run the **MidiPorts** preferences program included with the CAMD package and associate the standard CAMD clusters:

```text
out.0
in.0
```

with the **Amiga serial port**, then save the configuration.

ZZMIDI listens to `out.0` by default.

---

## AHI configuration for games

If a game uses AHI for sound effects or speech **in addition to ZZMIDI music**, configure:

```text
AHI Unit 0: 2 channels
```

Do **not** use a single channel in this situation.

With only one channel, the game audio and ZZMIDI can compete for the same AHI output and cause audio failures or other problems.

---

## ZZDoom and Core1 applications

Firmware **XX19c** fixes the Core0/Core1 startup/cache-coherency conflict that could occur when a Core1 application was launched while the ZZMIDI realtime engine was active.

With ZZMIDI 1.01 and XX19c, **ZZDoom can be launched normally while ZZMIDI realtime is running**. No pause, gate or special launch sequence is required for the historical startup conflict fixed by XX19c.

When ZZDoom is configured to use CAMD MIDI, it can use ZZMIDI for music while its game engine runs on ZZ9000 Core1.

The same firmware fix applies to other compatible Core1 applications: the old `ZZMIDIGate` step is no longer required for this historical Core0/Core1 startup issue.

`ZZMIDIGate` was a workaround for firmware XX19a and XX19b and is not included with ZZMIDI 1.01.

Users who intentionally remain on XX19a or XX19b should use the older ZZMIDI 1.0 package together with `ZZMIDIGate`.

---

## Included applications

The ZZMIDI 1.01 release includes:

### ZZMIDIDaemon

Resident realtime SoundFont synthesis service.

### ZZMIDICAMDIn

CAMD receiver feeding realtime MIDI events to ZZMIDI.

### ZZMIDIPrefs

Workbench/GadTools control panel for selecting a SoundFont and starting, stopping or restarting the service.

### ZZMIDIctl

Shell control utility.

### ZZMIDIPlay

Standalone GUI MIDI file player using the ZZ9000 SoundFont engine.

ZZMIDIPlay lets you listen to MIDI files **without starting the realtime CAMD synthesizer service**.

It loads and uses a SoundFont directly, independently of ZZMIDIDaemon / ZZMIDICAMDIn.

Typical use:

1. Launch ZZMIDIPlay.
2. Use the **rightmost button** to select and load a SoundFont (`.sf2`).
3. Add one or more MIDI files to the playlist.
4. Play them directly through the ZZ9000 synthesis engine and AHI.

In version 1.02, use the Settings menu to choose the default MIDI and SF2 drawers independently.

This makes ZZMIDIPlay useful both as a simple standalone MIDI player and as a convenient way to audition a SoundFont before using it with the realtime CAMD service.

### ZZSF2Info

SoundFont analysis utility reporting size and synthesis complexity.

---

## SoundFonts

The ZZMIDI realtime service accepts SoundFont 2 banks up to:

```text
10 MiB
10485760 bytes
```

For ZZMIDI 1.01:

* avoid spaces in SoundFont paths
* keep paths below approximately 250 characters
* plain ASCII names are recommended
* on classic FFS partitions, keep individual file names within the filesystem limits

`ZZSF2Info` can be used to inspect a SoundFont before loading it.

---

## Historical versions

### ZZMIDI 1.0

ZZMIDI 1.0 supported the earlier XX19a/XX19b firmware baseline and included `ZZMIDIGate` as a workaround for the historical Core0/Core1 startup conflict.

Users remaining on XX19a/XX19b should keep ZZMIDI 1.0.

### ZZMIDIPlay v0.5

The original public **ZZMIDIPlay v0.5** release targeted:

```text
XACP v1.5
Firmware XX19
```

Its source code and documentation are retained for historical reference under:

```text
archive/ZZMIDIPlay-v0.5/
```

**ZZMIDIPlay v0.5 is not compatible with the current XACP baseline (XX19c and later compatible firmware).**

Use the current ZZMIDIPlay 1.02 update or the player included in ZZMIDI 1.01 instead.

---

## Download

Binary releases are provided through the GitHub **Releases** section.

The ZZMIDI 1.01 distribution is supplied as an Amiga `.lha` archive containing the programs, documentation and applicable third-party license notices.

The separate `ZZMIDIPlay-1.02.lha` player update is available on the [same release page](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZMIDI-v1.0). It does not replace the complete ZZMIDI distribution.

---

## License

### ZZMIDI 1.01 / ZZMIDIPlay 1.02

ZZMIDI 1.01 and ZZMIDIPlay 1.02 are **proprietary freeware**.

Copyright (C) 2026 Xanxi.
All rights reserved.

The current Amiga-side ZZMIDI application source code is **not distributed**.

Third-party applications may freely use ZZMIDI through its documented CAMD and command-line interfaces.

Developers wishing to embed, bundle, integrate or redistribute ZZMIDI itself as part of another software package or distribution are welcome to contact the author for permission.

The historical ZZMIDIPlay v0.5 source remains available in the archive because it was previously published. Its presence does not make the current ZZMIDI programs open source.

### Firmware

The XACP firmware is a separate project and is distributed under its own open-source licensing terms.

### Third-party components

ZZMIDI uses:

* **TinySoundFont** by Bernhard Schelling - MIT License
* **TinyMidiLoader** by Bernhard Schelling - zlib License

Additional data files included in binary distributions retain their respective original licenses.

---

## Author

**Xanxi**

2026

ZZ9000 is a product of MNT Research GmbH.

ZZMIDI is an independent software project and is not an official MNT Research product.
