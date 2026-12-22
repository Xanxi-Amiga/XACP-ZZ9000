#!/usr/bin/env python3
"""Stage and implement the PM FPGA design offline, using Vivado 2025.2.

This is a source rebuild recipe. It does not claim to reproduce the released
bitstream byte-for-byte, export a bitstream, construct a BOOT or flash a card.
"""
from pathlib import Path
import argparse
import shutil
import subprocess
import datetime

HERE = Path(__file__).resolve().parent
SOURCE = HERE.parent
DEFAULT_VIVADO = Path("C:/AMDDesignTools/2025.2/Vivado/bin/vivado.bat")
MODULES = ("xacp_sysctrl.v", "rix_pm_axi_guard.sv", "rix_pm_controller.sv", "rix_pm_gpu_agent.sv")
PROJECT = Path("fpga/XACPGPU_G4C/ZZ9000_proto/ZZ9000_proto.xpr")

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--vivado", type=Path, default=DEFAULT_VIVADO)
    parser.add_argument("--out", type=Path, default=HERE / ("rebuild_" + datetime.datetime.now().strftime("%Y%m%d_%H%M%S")))
    args = parser.parse_args()
    tool = args.vivado.resolve()
    out = args.out.resolve()
    if not tool.is_file():
        raise SystemExit("Vivado 2025.2 not found: " + str(tool))
    if out.exists():
        raise SystemExit("Refusing to overwrite an existing output directory.")
    out.mkdir(parents=True)
    work = out / "work"
    # The source subtree must not be copied recursively into its own output.
    shutil.copytree(SOURCE, work / "fpga", ignore=shutil.ignore_patterns("implementation"))
    for name in MODULES:
        shutil.copyfile(HERE / name, work / name)
    xpr = work / PROJECT
    data = xpr.read_bytes()
    marker = b'Path="ZZ9000_proto.xpr"'
    if data.count(marker) != 1:
        raise SystemExit("Unexpected project path metadata.")
    xpr.write_bytes(data.replace(marker, ('Path="' + xpr.as_posix() + '"').encode("utf-8")))
    synth = out / "synth"
    route = out / "route"
    gate = out / "gate"
    for d in (synth, route, gate):
        d.mkdir()
    def run(script, folder, *params):
        command = [str(tool), "-mode", "batch", "-nojournal", "-notrace",
                   "-log", str(folder / "vivado.log"), "-source", str(HERE / script),
                   "-tclargs", *map(str, params)]
        with (folder / "run.log").open("wb") as log:
            subprocess.run(command, cwd=folder, stdout=log, stderr=subprocess.STDOUT, check=True)
    run("pm_synth.tcl", synth, work, HERE, synth)
    opt = Path((synth / "OPT_PATH.txt").read_text().strip())
    if not opt.is_file() or work not in opt.resolve().parents:
        raise SystemExit("No valid synthesized and optimized checkpoint.")
    # The selected production strategy was trial 03_NetDelayHigh.
    run("pm_clock_campaign.tcl", route, opt, route, "ExtraNetDelay_high", "NoTimingRelaxation")
    routed = route / "A2a_eco_routed.dcp"
    if not routed.is_file():
        raise SystemExit("No routed checkpoint.")
    run("pm_gate_eco.tcl", gate, routed, route, gate)
    if not (gate / "gate_routed.dcp").is_file():
        raise SystemExit("No final gated routed checkpoint.")
    print("Review all timing, clock, CDC, route and DRC reports in", gate)
    print("No bitstream or BOOT exported. Do not flash unverified builds.")

if __name__ == "__main__":
    main()
