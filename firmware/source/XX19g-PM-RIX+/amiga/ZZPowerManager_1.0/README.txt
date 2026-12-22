ZZPowerManager 1.0
==================
For the XACP XX19g-PM-RIX+ firmware on the MNT ZZ9000.
AmigaOS 3.x native GadTools interface and Commodities Exchange support.

ZZPowerManager provides a native interface to the firmware's independent
ARM frequency governor and RasterIX clock management. No overclocking,
undervolting or voltage modification is involved. The full-speed ARM
frequency is 666 MHz and the active RasterIX clock remains 100 MHz.

BUILD FROM SOURCE
-----------------
Windows MSYS, Python and the Amiga GCC cross-compiler:
    # Run from the extracted source directory.
    sh build_all.sh
The build uses C:/amiga-gcc/bin/m68k-amigaos-gcc with -mcrt=nix20.
All build inputs are local; no network access is required.
Output: ZZPowerManagerGUI, ZZPowerManagerGUI.info, SHA256SUMS.txt.
BUILD_REVIEW.zip contains the executable, icon, build log and checksums.
This source archive does not include a precompiled executable.

INSTALLATION
------------
Use the XACP XX19g-PM-RIX+ firmware. Install the executable and its
matching icon together in the same drawer. Quit the old manager first
and remove duplicate copies, older startup helpers and conflicting PM
utilities. Do not issue commands with ZZPMCore while using this GUI.
The supplied icon has a 64 KiB stack and starts the commodity hidden.

To show the window, use Shift + Left Amiga + P or open Exchange,
select ZZPowerManager and press Show. A second launch is not a way to
open the existing window: only one instance can run at a time.
To start with the window already visible, set CX_POPUP=YES in the icon.

ARM PROFILES
------------
PERFORMANCE   666 MHz fixed
BALANCED      333 MHz idle / 666 MHz under detected load
ECO           222 MHz idle / 666 MHz under detected load
ECO+          166 MHz idle / 666 MHz under detected load
DEEP ECO      111 MHz fixed
Fixed 333     333 MHz fixed
Fixed 222     222 MHz fixed
Fixed 166     166 MHz fixed

The recommended general-purpose configuration is ECO+ and RIX AUTO.
BALANCED is an alternative for more demanding everyday RTG use.
The three automatic profiles return to full ARM speed when the firmware
detects supported activity requiring it. Fixed frequencies do not boost
under load; choose them with the workload in mind. Close XACP applications
before selecting a lower fixed frequency. Low frequencies can reduce
RTG throughput, especially rectangle fills, scrolling and bitmap blits,
but do not alter the Amiga's own 68k CPU speed.

Select an automatic profile with other XACP applications closed. The
first activation qualifies the clock and observes a quiet interval;
allow approximately 20-30 seconds on a genuinely idle card, sometimes
longer. The firmware observes a ten-second quiet window in qualification
and a five-second quiet window during normal automatic operation. A
Core1 session may require additional idle evidence before the frequency
can decrease. Audio, resident ARM services or other card activity can
hold the ARM at full speed. Such a hold is not itself an error.
Cancel if necessary. The controller restores PERFORMANCE after a
canceled or failed ARM qualification when recovery is possible.

RASTERIX
--------
RIX ON    Keeps the RasterIX clock enabled.
RIX AUTO  Automatically stops the clock when safely idle and wakes it
          when rendering is required.
RIX OFF   Requests manual parking subject to the firmware interlocks.
          A request may be refused or work may require a subsequent wake.

The RasterIX policy is independent of the ARM profile. Automatic parking
can take up to about 60 seconds; subsequent activity restarts the idle
interval. Clock gating does not remove RasterIX from the FPGA.

STATUS AND DIAGNOSTICS
----------------------
The window shows the ARM frequency, selected or requested profile,
governor state, RasterIX policy and actual clock state, power management
status, active workload holds and Zynq temperature. A high ARM frequency
or a running RasterIX clock is not necessarily a fault.

Diagnostics toggles the detailed read-only display:
  Block: current workload-hold bitmask.
  Fault: governor fault indication.
  Measured: qualified frequency measurement bitmask.
  OBS: observed idle qualification bitmask.
  Core1: observed execution/idle class.
  Would idle: firmware quiet-window flag, not a Core1-ready flag.
  PM error: 0 means no reported PM command error.
  RIX state, clock, error and sticky flags: low-level diagnostic values.
If further writes are locked, inspect diagnostics rather than attempting
repeated commands. While the window is open, status is refreshed about
once a second; text may briefly flicker during refresh. XADC temperature
is sampled at most every five seconds while polling. Min/Max are session
extrema. The GUI does not read a separate case temperature sensor.

STARTUP AND COMMODITY
--------------------
Save startup    Saves the completed ARM and RIX policies.
Clear startup   Removes the saved policies.
Hide            Closes the window, keeping the commodity resident.
Quit            Exits the commodity, leaving completed firmware settings
                active. Pending ARM settings are canceled safely first;
                a pending RIX request is allowed to complete.
Cancel          Cancels the current qualification or pending operation.
Exchange Disable cancels a pending activation and requests PERFORMANCE.
Exchange Enable re-enables controls without selecting a profile.

Preferences are stored in ENV:ZZPowerManagerGUI.prefs and
ENVARC:ZZPowerManagerGUI.prefs. Existing preferences remain compatible.
With no saved startup policy, the GUI does not change settings merely
by launching.

To enable automatic startup, first verify the GUI and save the desired
completed settings. Quit the commodity, then place the executable and
matching .info in SYS:WBStartup. Remove any older entries. The supplied
icon contains:
    DONOTWAIT
    CX_POPUP=NO
    CX_POPKEY=shift lcommand p
DONOTWAIT lets the Workbench continue its startup. CX_POPUP=YES opens the
window at launch. CX_POPKEY accepts a Commodities input description;
NONE disables the shortcut. Exchange remains available if a shortcut
cannot be installed.

CLI alternatives (64 KiB stack):
    Stack 65536
    ZZPowerManagerGUI SHOW
    Run >NIL: ZZPowerManagerGUI HIDE
CLI options: SHOW, HIDE, CX_POPUP YES/NO,
CX_POPKEY "shift lcommand p".

Saved profiles are reapplied on launch, including clock qualification
when necessary. Keep other XACP applications closed until this finishes.
Once settings are applied, the firmware manages them autonomously.
There is no timer-driven card polling while the commodity is hidden and
no settings transaction is pending.

SCOPE AND LICENSE
-----------------
This utility uses the firmware power-management command and confirmation
registers only. It does not reset Core1, upload an ARM payload, modify
voltage or flash firmware. Use XX19g-PM-RIX+ for the full feature set.

Source code and test fixtures retain GPL-3.0-or-later licensing.
See COPYING for the full license text.
Optional developer checks: python run_host_tests.py (native GCC with
UBSan); these are host-model tests, not Amiga hardware tests.
