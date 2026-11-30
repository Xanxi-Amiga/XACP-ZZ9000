#!/bin/sh
# run_host_test.sh - OPTIONAL regression test of the Core1 blob sources on a Linux host.
# Needs: arm-none-eabi-gcc (with newlib + rdimon), qemu-arm (user mode), m68k-linux-gnu-gcc,
# python3. It is NOT part of build_all.sh and is never needed to build ZZCPS-1.
# It uses a synthetic ROM set generated here: no commercial ROM is involved.
set -e
T=$(cd "$(dirname "$0")" && pwd)
P=$(dirname "$T")
W=${1:-$T/work}
mkdir -p "$W/obj" "$W/roms" "$W/out"

m68k-linux-gnu-gcc -m68000 -O1 -ffreestanding -fno-builtin -fno-pic -fno-pie -fomit-frame-pointer \
  -fno-tree-loop-distribute-patterns -nostdlib -static -Wl,-T,"$T/synth/prog.ld" -Wl,--build-id=none \
  -o "$W/prog.elf" "$T/synth/crt0.S" "$T/synth/prog.c" 2>/dev/null
m68k-linux-gnu-objcopy -O binary "$W/prog.elf" "$W/prog.bin"
python3 "$T/make_synth_roms.py" "$W/prog.bin" "$W/roms"

CPU="-mcpu=cortex-a9 -marm -mfpu=vfpv3-d16 -mfloat-abi=hard"
INC="-I$P/arm -I$P/arm/burn_shim -I$P/arm/cps1 -I$P/third_party -I$P/third_party/cyclone -I$P/third_party/cz80 -I$P/third_party/ym2151"
COMMON="-O2 $CPU $INC -fno-common -fomit-frame-pointer -fno-strict-aliasing -DZZC_ROM_CRC_CHECK=0"
CXXF="$COMMON -std=gnu++14 -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-use-cxa-atexit -Wno-write-strings"
OBJS=""
for f in arm/zzc_rom.c arm/zzc_video.c arm/zzc_audio.c arm/zzc_sound.c arm/zzc_msm6295.c arm/zzc_ym_jarek.c arm/zzc_catalog.c arm/zzc_qsound.c arm/zzc_kabuki.c \
         third_party/ym2151/ym2151.c third_party/cz80/cz80.c third_party/cyclone/generated/Cyclone.s tests/host/harness.c; do
  o="$W/obj/$(basename "${f%.*}").o"; arm-none-eabi-gcc $COMMON -w -c "$P/$f" -o "$o"; OBJS="$OBJS $o"
done
for f in arm/zzc_burn.cpp arm/zzc_cps_load.cpp arm/zzc_cps_run.cpp arm/zzc_eeprom.cpp arm/cps1/cps_config.cpp arm/cps1/cps_draw.cpp \
         arm/cps1/cps_mem.cpp arm/cps1/cps_obj.cpp arm/cps1/cps_pal.cpp arm/cps1/cps_rw.cpp arm/cps1/cps_scr.cpp \
         arm/cps1/cpsr.cpp arm/cps1/cpsrd.cpp arm/cps1/cpst.cpp arm/cps1/ctv.cpp; do
  o="$W/obj/$(basename "${f%.*}").o"; arm-none-eabi-g++ $CXXF -w -c "$P/$f" -o "$o"; OBJS="$OBJS $o"
done
arm-none-eabi-gcc $CPU --specs=rdimon.specs $OBJS -lm -o "$W/harness.elf"
qemu-arm "$W/harness.elf" "$W/roms" "$W/out" ${2:-130} > "$W/out/harness.log" || true
tail -n 3 "$W/out/harness.log"
mkdir -p "$W/out_scan"
qemu-arm "$W/harness.elf" "$W/roms" "$W/out_scan" ${2:-130} scan > "$W/out_scan/harness.log" || true
mkdir -p "$W/out_scan448"
qemu-arm "$W/harness.elf" "$W/roms" "$W/out_scan448" ${2:-130} scan448 > "$W/out_scan448/harness.log" || true
mkdir -p "$W/roms_ghouls" "$W/out_ghouls"
python3 "$T/make_synth_ghouls.py" "$W/roms_ghouls"
qemu-arm "$W/harness.elf" "$W/roms_ghouls" "$W/out_ghouls" 1 ghouls > "$W/out_ghouls/harness.log" || true
# A2a: every catalog entry (A2a.1: revisions included) on synthetic files, one process each
SETS=$(sed -n -E 's/^ *0x[0-9A-F]*UL, "([a-z0-9]*)", (0|"[a-z0-9]*"),.*/\1/p' "$P/arm/zzc_catalog.c")
echo "$SETS" > "$W/catalog_sets.txt"
for S in $SETS; do
  mkdir -p "$W/out_cat_$S"
  qemu-arm "$W/harness.elf" "$W/roms" "$W/out_cat_$S" 30 "cat:$S" > "$W/out_cat_$S/harness.log" || true
  tail -n 1 "$W/out_cat_$S/harness.log"
done
# A5: QSound board on a synthetic Kabuki-encrypted Z80 program
mkdir -p "$W/out_qsound"
qemu-arm "$W/harness.elf" "$W/roms" "$W/out_qsound" 60 qsound > "$W/out_qsound/harness.log" || true
tail -n 2 "$W/out_qsound/harness.log"
for R in 90 270; do
  mkdir -p "$W/out_rot$R"
  qemu-arm "$W/harness.elf" "$W/roms" "$W/out_rot$R" ${2:-130} rot$R > "$W/out_rot$R/harness.log" || true
done
python3 "$T/check_host.py" "$W"
