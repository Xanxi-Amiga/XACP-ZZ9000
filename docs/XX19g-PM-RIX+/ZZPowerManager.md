# ZZPowerManager 1.0 — ARM and RasterIX power management

For the MNT ZZ9000 with XACP XX19g-PM-RIX+ (XACP v1.8).

ZZPowerManager is a native AmigaOS 3.x commodity. It sets two independent firmware policies: ARM frequency scaling and RasterIX clock gating. Once an automatic profile is active, the firmware itself makes the decisions; the commodity does not continuously poll the card when hidden and idle. There is no overclocking, undervolting or voltage adjustment.

## Quick start

1. Install XX19g-PM-RIX+ and verify normal Workbench operation after a cold start.
2. Copy the executable `ZZPowerManagerGUI` and its matching `.info` to an Amiga drawer. Remove or quit previous power-management tools, helpers and duplicate startup entries.
3. Double-click the icon. The supplied icon starts **hidden**. Open the window with **Shift + Left Amiga + P**, or select **ZZPowerManager** in Exchange and click Show.
4. Close XACP applications and resident services before the initial configuration. Select **ECO+** and let the ARM qualification finish, then select **RIX AUTO**. If the card is busy, the first preparation can take longer. Wait for the profile to be applied before launching applications.
5. For automatic configuration at startup, click **Save startup**, then Quit. Copy the executable and icon into `SYS:WBStartup` and reboot to verify. Do not copy the whole firmware archive to WBStartup.

The recommended everyday combination is **ECO+ + RIX AUTO**. BALANCED is an alternative if more RTG throughput is preferred.

## ARM profiles

| Profile | Idle | Load | Policy |
| --- | ---: | ---: | --- |
| PERFORMANCE | 666 MHz | 666 MHz | Fixed |
| BALANCED | 333 MHz | 666 MHz | Automatic |
| ECO | 222 MHz | 666 MHz | Automatic |
| ECO+ | 166 MHz | 666 MHz | Automatic |
| DEEP ECO | 111 MHz | 111 MHz | Fixed |
| Fixed 333 | 333 MHz | 333 MHz | Fixed |
| Fixed 222 | 222 MHz | 222 MHz | Fixed |
| Fixed 166 | 166 MHz | 166 MHz | Fixed |

BALANCED, ECO and ECO+ restore full performance when supported card activity requires it. Ordinary RTG activity already classified as background does not necessarily trigger full speed. The other modes do not automatically boost under load. Select fixed low frequencies with the workload in mind: they can be useful for native Amiga games (including WHDLoad without RTG), light Workbench use and selected audio workloads. ARM frequency does not alter the Amiga 68k CPU clock.

The first activation qualifies the clock and observes a quiet interval; this normally takes approximately 20–30 seconds on an idle system but can take longer. Once active, the governor can restore 666 MHz on demand, then waits for a confirmed quiet interval before returning to the lower frequency (5 seconds after all holds clear; Core1 observation may require additional time). An active service can keep the card at 666 MHz indefinitely. This is normal protective behaviour, not necessarily a fault. See [RTG performance](RTG_PERFORMANCE.md) for the trade-off at each fixed frequency.

## RasterIX policies

| Mode | Behaviour |
| --- | --- |
| RIX ON | Keep RasterIX clock active. |
| RIX AUTO | Park the accelerator when safely idle and wake it on demand. |
| RIX OFF | Request manual parking, subject to safety interlocks; subsequent rendering may wake it. |

RasterIX remains integrated in the FPGA. Only its clock is gated when parked; its normal active clock is still 100 MHz. AUTO parking usually occurs quickly but allow up to approximately 60 seconds after activity ceases; new work restarts idle detection. ARM and RasterIX policies are independent.

## Controls and status

- **Save startup** stores the completed ARM and RIX policies; **Clear startup** removes the saved settings. The files are `ENV:ZZPowerManagerGUI.prefs` and `ENVARC:ZZPowerManagerGUI.prefs`.
- **Hide** closes the window, leaving the commodity resident. The close gadget also hides it.
- **Quit** exits the commodity while leaving completed firmware settings in effect. An ongoing ARM transition is canceled safely first; a pending RIX request is allowed to complete.
- **Cancel** requests cancellation of an ongoing qualification. If recovery is possible, the previous transaction is returned to PERFORMANCE.
- **Diagnostics** toggles the detailed read-only fields. Block describes workload holds, Fault is a governor fault indication, Measured and OBS indicate qualification, Core1 describes observed execution, Would idle is the quiet-window flag, and PM error = 0 means no reported PM command error. RIX state 5 with clock OFF indicates parking.
- The temperature shown is the Zynq XADC sensor with session min/max, not an external case sensor. Status is refreshed about once a second while visible; temperature is sampled at most every five seconds. Text may briefly flicker during refresh. This is not a display timing change.
- Do not force lower clocks if diagnostics indicate an active service, failed request or locked writes. Close the workload, or return to PERFORMANCE if necessary.

Workbench ToolTypes supplied with the icon:

```text
DONOTWAIT
CX_POPUP=NO
CX_POPKEY=shift lcommand p
```

Set `CX_POPUP=YES` to show the window on first launch. Change `CX_POPKEY` to a free Commodities input expression or `NONE` to disable the shortcut; Exchange remains available. A second double-click does not open the already-running instance in version 1.0. Use the shortcut or Exchange.

CLI alternative (64 KiB stack):

```text
Stack 65536
ZZPowerManagerGUI SHOW
Run >NIL: ZZPowerManagerGUI HIDE
```

Use one instance only. Exchange Disable requests PERFORMANCE; enabling again does not silently select a profile. Saved settings are reapplied when the commodity starts, including qualification if necessary after a reset.

## Compatibility

No application binary changes are required for existing applications whose execution and idle state can be recognised by the firmware. A resident ARM service may remain busy after its GUI closes. For example, stop the ZZSpeech resident service with its documented `ZZSay QUIT` command when you have finished using it. If an old application fails to return to a recognised idle state, the governor may deliberately remain at full speed. Do not use a forced Core1 reset as a workaround.

Audio on the ZZ9000AX can trigger full speed in automatic modes (MHI and AHI observed externally), whereas Paula playback may not. Fixed low-speed audio capability depends on the decoder and workload. Ethernet was not separately qualified in this campaign. Refer to the individual application requirements and [qualification report](QUALIFICATION.md).

Source: GPL-3.0-or-later; see the corresponding source distribution and COPYING.
