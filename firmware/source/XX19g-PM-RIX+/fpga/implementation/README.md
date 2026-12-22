# FPGA implementation recipe

The published BOOT uses the reviewed XX19g-PM-RIX+ FPGA implementation on XC7Z020, Vivado 2025.2, with RIX at 100 MHz and one TMU.

The source project comprises the verified XX19f-era nine-port GP1 design, the nine updated RasterIX RTL overlay files (already applied in the supplied RTL tree), four PM modules in this directory, and the Tcl scripts for integrating and implementing them. The original source and RTL inputs were compared with the development manifests before cleaning. Stale comment text and the project path metadata have been updated; production HDL logic is unchanged.

**Do not open the pre-integration block design and export a bitstream as-is.** The PM interface and dedicated gated clock are added by the supplied implementation scripts. The verified design used these steps:

1. Generate the tenth GP1 AXI-Lite slave for XACP system control at 0x83C80000 and connect the PM signals. Validate the existing address and interface topology, synthesize and run opt_design (`pm_synth.tcl`).
2. Split the always-on system and RasterIX clocks using the reviewed native BUFGCTRL clock-only ECO. The selected place/route directives were ExtraNetDelay_high / NoTimingRelaxation (`pm_clock_campaign.tcl`).
3. Connect the controller CE output to CE0 and verify the clock topology, then perform the final ECO route (`pm_gate_eco.tcl`).

A new offline staging helper is supplied for convenience (Windows, Vivado 2025.2):

```powershell
python build_fpga.py
```

It creates a separate work copy, regenerates licensed IP products as appropriate, and stops after the final routed checkpoint and reports. The helper is newly prepared and has not been executed with Vivado here. A rebuild may have different timing and binary hashes. Do not flash it without independent verification of clocks, timing, CDC/constraints, DRC, address mapping, routing and BOOT partition contents. Two testbenches model the PM safety and AUTO policy using a mock GPU agent; they do not prove the integrated renderer independently.

## Distributed implementation

| Parameter | Reviewed result |
| --- | ---: |
| Worst setup slack (WNS) | +0.277 ns |
| Worst hold slack (WHS) | +0.024 ns |
| CE setup slack | +5.372 ns |
| CE hold slack | +1.485 ns |

Reviewed routed checkpoint SHA-256:
`1b2eb21afbeb48b0259fc3de522e5d422ab75dc1e23e97ca254a4fa8f0bc17c8`

Original bitstream SHA-256:
`c1bdc1005e6bcb0d5dae6560ea9a4e43b3b25ac3441ebe38bdc14007c4341a08`

No new timing exceptions or overclocking were introduced by the PM ECO sequence. Existing inherited constraint/CDC limitations still need to be considered when building. The distributed BOOT retains the validated bitstream and FSBL; neither was regenerated for packaging.
