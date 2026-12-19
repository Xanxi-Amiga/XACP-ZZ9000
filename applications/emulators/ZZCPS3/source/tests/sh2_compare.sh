#!/bin/sh
# sh2_compare.sh - OPTIONAL check of the modified SH-2 core (arm/zz3_sh2.cpp) against FBNeo's.
# Needs: g++ of the build machine (a Linux host), python3, and YOUR files of a catalog set.
# It is NOT part of build_all.sh and is never needed to build ZZCPS3.
#
#   sh tests/sh2_compare.sh <rom drawer> [set] [frames] [work drawer]
#       <rom drawer>: the files of the set under their MAME names (default set sfiii3,
#       default 3000 frames). The same game is run twice on this machine, once with FBNeo's
#       sh2.cpp and cps3run.cpp as they are, once with the two generated files; after every
#       frame the whole machine state, the picture and the sound are hashed. The two lists
#       must be the same, line for line.
set -e
T=$(cd "$(dirname "$0")" && pwd)
P=$(dirname "$T")
ROMS=$1
SET=${2:-sfiii3}
FRAMES=${3:-3000}
W=${4:-$T/work_sh2}
if [ -z "$ROMS" ]; then echo "usage: sh tests/sh2_compare.sh <rom drawer> [set] [frames] [work drawer]"; exit 2; fi
mkdir -p "$W/common" "$W/ref" "$W/fast"
python3 "$P/tools/sh2_fast_gen.py" --check

INC="-I$P/arm -I$P/arm/fbneo/burner/headless -I$P/arm/fbneo/burn -I$P/arm/fbneo/cpu -I$P/arm/fbneo/burn/devices -I$P/arm/fbneo/burn/drv/cps3"
CXXF="-O2 $INC -fno-strict-aliasing -DLSB_FIRST -D__fastcall= -D__cdecl= -std=gnu++14 -fno-exceptions -fno-rtti -Wno-write-strings -w"
cc() { g++ $CXXF -c "$P/$1" -o "$2"; }
cc tests/host/sh2_compare.cpp               "$W/common/sh2_compare.o"
cc arm/fbneo/burn/drv/cps3/cps3snd.cpp      "$W/common/cps3snd.o"
cc arm/fbneo/burn/drv/cps3/d_cps3.cpp       "$W/common/d_cps3.o"
cc arm/fbneo/burn/devices/joyprocess.cpp    "$W/common/joyprocess.o"
cc arm/fbneo/cpu/sh2/sh2.cpp                "$W/ref/sh2.o"
cc arm/fbneo/burn/drv/cps3/cps3run.cpp      "$W/ref/cps3run.o"
cc arm/zz3_sh2.cpp                          "$W/fast/sh2.o"
cc arm/zz3_cps3run.cpp                      "$W/fast/cps3run.o"
g++ "$W"/common/*.o "$W"/ref/*.o  -lm -o "$W/sh2_ref"
g++ "$W"/common/*.o "$W"/fast/*.o -lm -o "$W/sh2_fast"

"$W/sh2_ref"  "$ROMS" "$SET" "$FRAMES" "$W/ref.txt"
"$W/sh2_fast" "$ROMS" "$SET" "$FRAMES" "$W/fast.txt"
if cmp -s "$W/ref.txt" "$W/fast.txt"; then
  echo "SH2 COMPARE: IDENTICAL ($SET, $FRAMES frames: state, picture and sound of every frame)"
else
  echo "SH2 COMPARE: DIFFERENT, first lines that differ:"
  diff "$W/ref.txt" "$W/fast.txt" | head -4
  exit 1
fi
