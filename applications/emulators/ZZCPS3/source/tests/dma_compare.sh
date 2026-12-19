#!/bin/sh
# dma_compare.sh - OPTIONAL check of the rewritten character DMA (arm/zz3_cps3run.cpp) against
# FBNeo's functions, which that file keeps unchanged. Needs the g++ of the build machine (a Linux
# host) and python3. No ROM is needed. It is NOT part of build_all.sh and is never needed to
# build ZZCPS3.
#
#   sh tests/dma_compare.sh [random transfers] [seed] [work drawer]
#       default 200000 random transfers after the fixed ones (every length up to 400 bytes at
#       every alignment, the end of the character RAM). Both versions of each DMA are run on
#       the same stream into two copies of the character RAM, which must stay identical.
set -e
T=$(cd "$(dirname "$0")" && pwd)
P=$(dirname "$T")
N=${1:-200000}
SEED=${2:-0x2545F491}
W=${3:-$T/work_dma}
mkdir -p "$W"
python3 "$P/tools/sh2_fast_gen.py" --check

INC="-I$P/arm -I$P/arm/fbneo/burner/headless -I$P/arm/fbneo/burn -I$P/arm/fbneo/cpu -I$P/arm/fbneo/burn/devices -I$P/arm/fbneo/burn/drv/cps3"
CXXF="-O2 $INC -fno-strict-aliasing -DLSB_FIRST -D__fastcall= -D__cdecl= -std=gnu++14 -fno-exceptions -fno-rtti -Wno-write-strings -w"
cc() { g++ $CXXF $3 -c "$P/$1" -o "$2"; }
cc tests/host/dma_compare.cpp               "$W/dma_compare.o"
cc tests/host/sh2_compare.cpp               "$W/framework.o" -Dmain=sh2_compare_main
cc arm/zz3_sh2.cpp                          "$W/sh2.o"
cc arm/fbneo/burn/drv/cps3/cps3snd.cpp      "$W/cps3snd.o"
cc arm/fbneo/burn/drv/cps3/d_cps3.cpp       "$W/d_cps3.o"
cc arm/fbneo/burn/devices/joyprocess.cpp    "$W/joyprocess.o"
g++ "$W"/dma_compare.o "$W"/framework.o "$W"/sh2.o "$W"/cps3snd.o "$W"/d_cps3.o "$W"/joyprocess.o -lm -o "$W/dma_compare"
"$W/dma_compare" "$N" "$SEED"
