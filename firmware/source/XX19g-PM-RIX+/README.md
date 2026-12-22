# XX19g-PM-RIX+ — source distribution

XACP v1.8 for the MNT ZZ9000. The release preserves the optimized XX19f-RIX+
renderer and adds ARM frequency management and automatic RasterIX clock gating,
with no voltage changes or overclocking.

- `arm/ZZ9000_proto.sdk/`: corresponding ARM firmware, BSP sources and FSBL source.
- `arm/sdk/`: public XACP SDK headers and the image-service client.
- `fpga/`: Vivado project, RasterIX RTL and PM integration/implementation scripts.
- `amiga/ZZPowerManager_1.0/`: native commodity source, build and test support.
- `PROVENANCE.json`: hashes of the validated build components and verification scope.
- `ARM_INPUT_SOURCE_SHA256SUMS.txt`: hashes of the exact 481 pre-cleanup ARM inputs.
- `SOURCE_FILE_SHA256SUMS.txt`: checksums of this cleaned distribution.

All 481 ARM input hashes match the final A3c build manifest before cleanup.
The distributed BOOT and ZZPowerManager 1.0 executables are the validated original
binaries, not newly generated binaries. The source cleanup changes comments and
metadata only; no firmware functionality was intentionally changed. Regenerating
licensed/generated dependencies and independently rebuilding has not been performed.

See [build and verification](BUILD_AND_VERIFICATION.md), the
[FPGA recipe](fpga/implementation/README.md), and [license notices](LICENSES.md).
