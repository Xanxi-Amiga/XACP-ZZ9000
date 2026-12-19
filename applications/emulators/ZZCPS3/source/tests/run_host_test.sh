#!/bin/sh
# run_host_test.sh - OPTIONAL test of the ZZCPS3 Core1 blob sources on a Linux host (qemu-arm).
# Needs: arm-none-eabi-gcc (with newlib + rdimon), qemu-arm (user mode), python3.
# It is NOT part of build_all.sh and is never needed to build ZZCPS3.
#
#   sh tests/run_host_test.sh [work drawer] [frames]
#       synthetic set generated here (tests/make_synth_cps3.py): no Capcom data; the harness
#       checks the picture, the conversion to the screen, the input and the sound
#   sh tests/run_host_test.sh <work drawer> <frames> synth <set | all>
#       the same with the files, the keys and the speed-up addresses of another catalog set,
#       or of every set of the catalog in turn
#   sh tests/run_host_test.sh <work drawer> <frames> <rom drawer> [set] [every] [nv in|-] [nv out|-]
#       YOUR files of a catalog set (default sfiii3), CRC32 checked as by the blob; writes the
#       pictures every [every] frames (default 100) and the sound to <work drawer>/out
set -e
T=$(cd "$(dirname "$0")" && pwd)
P=$(dirname "$T")
W=${1:-$T/work}
FRAMES=${2:-120}
ROMS=$3
mkdir -p "$W/obj" "$W/out"

CPU="-mcpu=cortex-a9 -marm -mfpu=vfpv3-d16 -mfloat-abi=hard"
INC="-I$P/arm -I$P/arm/fbneo/burner/headless -I$P/arm/fbneo/burn -I$P/arm/fbneo/cpu -I$P/arm/fbneo/burn/devices -I$P/arm/fbneo/burn/drv/cps3"
SYNTH=""
if [ -z "$ROMS" ] || [ "$ROMS" = "synth" ]; then
  MODE="-DZZC_ROM_CRC_CHECK=0 -DZZ3_SYNTH"
  SYNTH=${4:-sfiii3}
else
  MODE=""
fi
COMMON="-O2 $CPU $INC -fno-common -fomit-frame-pointer -fno-strict-aliasing $MODE"
CXXF="$COMMON -DLSB_FIRST -D__fastcall= -D__cdecl= -std=gnu++14 -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-use-cxa-atexit -Wno-write-strings"
OBJS=""
for f in arm/zzc_rom.c arm/zzc_video.c arm/zzc_audio.c arm/zz3_sound.c arm/zzc_catalog.c tests/host/harness3.c; do
  o="$W/obj/$(basename "${f%.*}").o"; arm-none-eabi-gcc $COMMON -w -c "$P/$f" -o "$o"; OBJS="$OBJS $o"
done
for f in arm/zz3_burn.cpp arm/zz3_machine.cpp arm/zz3_cps3run.cpp arm/zz3_sh2.cpp arm/fbneo/burn/drv/cps3/cps3snd.cpp \
         arm/fbneo/burn/drv/cps3/d_cps3.cpp arm/fbneo/burn/devices/joyprocess.cpp; do
  o="$W/obj/$(basename "${f%.*}").o"; arm-none-eabi-g++ $CXXF -w -c "$P/$f" -o "$o"; OBJS="$OBJS $o"
done
arm-none-eabi-gcc $CPU --specs=rdimon.specs $OBJS -lm -o "$W/harness3.elf"

if [ -n "$SYNTH" ]; then
  if [ "$SYNTH" = "all" ]; then
    SYNTH=$(sed -n 's/^static const zzc_rom_t \([a-z0-9]*\)_roms\[\].*/\1/p' "$P/arm/zzc_catalog.c")
  fi
  BAD=""
  for S in $SYNTH; do
    rm -rf "$W/roms"
    python3 "$T/make_synth_cps3.py" "$W/roms" "$S"
    qemu-arm "$W/harness3.elf" "$W/roms" "$W/out" "$FRAMES" "$S" 100 > "$W/out/harness3_$S.log" 2>&1 || true
    tail -n 4 "$W/out/harness3_$S.log"
    grep -q "HARNESS: OK" "$W/out/harness3_$S.log" || BAD="$BAD $S"
  done
  rm -rf "$W/roms"
  if [ -n "$BAD" ]; then echo "SYNTHETIC SETS FAILED:$BAD"; exit 1; fi
  echo "SYNTHETIC SETS: all OK"
  exit 0
fi
qemu-arm "$W/harness3.elf" "$ROMS" "$W/out" "$FRAMES" ${4:-sfiii3} ${5:-100} ${6:--} ${7:--} > "$W/out/harness3.log" 2>&1 || true
cat "$W/out/harness3.log"
grep -q "HARNESS: OK" "$W/out/harness3.log"
