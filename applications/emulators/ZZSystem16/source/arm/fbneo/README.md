# arm/fbneo - files of FBNeo, unchanged

FBNeo (FinalBurn Neo), commit `b4547931756884aa3d226063915ad9730519d296` (25.11.2026), copied
byte-identical (`SHA256SUMS.txt`, checked by `tools/check_sources.py`).

| File | What it is | Used for |
|---|---|---|
| `cpu/i8051/mcs51.cpp` | MCS-51 core (8051 / 8751 family) | the 8751 of Moonwalker (`arm/zzs_mcu.cpp`) |
| `cpu/i8051/mcs51ops.c` | its instructions, included by `mcs51.cpp` | |
| `cpu/i8051/mcs51.h` | its interface | |

The core uses a few names of the FBNeo framework that the FB Alpha 2012 headers of this tree do
not have (interrupt line states, `STRUCT_SIZE_HELPER`, the random numbers of its DS5002FP
variant). They come from `arm/port/zzs_fbneo_compat.h`, given to the compiler with `-include`, and
from `arm/zzs_stubs.cpp`; the files themselves are not modified.

Licence: the core's own notice (Steve Ellenoff; Couriersud for the 2008 rewrite in MAME): freeware
for non-commercial use, credits kept, modified files marked (none is); and the FBNeo licence
(`licenses/FBNeo-License.txt`).
