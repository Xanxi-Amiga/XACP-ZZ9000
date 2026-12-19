#!/bin/sh
# run_host_test.sh - OPTIONAL regression test of the ZZSystem16 Core1 blob sources on a Linux host.
# Needs: arm-none-eabi-gcc (with newlib + rdimon), qemu-arm (user mode), m68k-linux-gnu-gcc,
# python3. It is NOT part of build_all.sh and is never needed to build ZZSystem16.
# It uses a synthetic ROM set generated here: no commercial ROM is involved.
set -e
T=$(cd "$(dirname "$0")" && pwd)
P=$(dirname "$T")
W=${1:-$T/work}
mkdir -p "$W/obj" "$W/roms" "$W/out"

# 1. the synthetic 68000 program and ROM set
m68k-linux-gnu-gcc -m68000 -O1 -ffreestanding -fno-builtin -fno-pic -fno-pie -fomit-frame-pointer \
  -fno-tree-loop-distribute-patterns -nostdlib -static -Wl,-T,"$T/synth16/prog.ld" -Wl,--build-id=none \
  -o "$W/prog.elf" "$T/synth16/crt0.S" "$T/synth16/prog.c" 2>/dev/null
m68k-linux-gnu-objcopy -O binary "$W/prog.elf" "$W/prog.bin"
m68k-linux-gnu-gcc -m68000 -O1 -ffreestanding -fno-builtin -fno-pic -fno-pie -fomit-frame-pointer \
  -fno-tree-loop-distribute-patterns -nostdlib -static -Wl,-T,"$T/synth16/prog.ld" -Wl,--build-id=none \
  -o "$W/prog16a.elf" "$T/synth16/crt0.S" "$T/synth16/prog16a.c" 2>/dev/null
m68k-linux-gnu-objcopy -O binary "$W/prog16a.elf" "$W/prog16a.bin"
python3 "$T/make_synth_s16.py" "$W/prog.bin" "$W/roms" "$W/prog16a.bin"

# 2. the blob sources, for qemu-arm
CPU="-mcpu=cortex-a9 -marm -mfpu=vfpv3-d16 -mfloat-abi=hard"
INC="-I$P/arm/port -I$P/arm -I$P/arm/fba/burn -I$P/arm/fba/hdr -I$P/arm/fba/snd -I$P/arm/fba/sega -I$P/third_party -I$P/third_party/cyclone -I$P/third_party/cz80"
COMMON="-O2 $CPU $INC -fno-common -fomit-frame-pointer -fno-strict-aliasing -DZZC_ROM_CRC_CHECK=0"
CXXF="$COMMON -std=gnu++14 -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-use-cxa-atexit -Wno-write-strings"
OBJS=""
for f in arm/zzc_rom.c arm/zzc_video.c arm/zzc_audio.c arm/zzs_sound.c arm/zzc_catalog.c arm/fba/snd/ym2151.c arm/fba/snd/fm.c \
         third_party/cz80/cz80.c third_party/cyclone/generated/Cyclone.s tests/host/harness16.c; do
  o="$W/obj/$(basename "${f%.*}").o"; arm-none-eabi-gcc $COMMON -w -c "$P/$f" -o "$o"; OBJS="$OBJS $o"
done
for f in arm/zzc_burn.cpp arm/zzs_zet.cpp arm/zzs_burnlib.cpp arm/zzs_machine.cpp arm/zzs_stubs.cpp arm/zzs_upd7759.cpp arm/zzs_s16b_video.cpp \
         arm/zzs_dac.cpp arm/zzs_timer.cpp arm/zzs_s18_frame.cpp arm/fba/burn/tiles_generic.cpp arm/fba/snd/burn_ym2151.cpp arm/fba/snd/burn_ym2612.cpp \
         arm/fba/snd/rf5c68.cpp arm/fba/sega/d_sys18.cpp arm/fba/sega/genesis_vid.cpp arm/fba/sega/sys16_run.cpp \
         arm/fba/sega/sys16_gfx.cpp arm/fba/sega/sys16_fd1094.cpp arm/fba/sega/fd1094.cpp arm/fba/sega/fd1089.cpp \
         arm/fba/sega/mc8123.cpp arm/fba/sega/d_sys16b.cpp arm/fba/sega/d_sys16a.cpp arm/fba/cpu/i8039.cpp \
         arm/fba/dev/8255ppi.cpp tests/host/video_equiv.cpp tests/host/dac_test.cpp; do
  o="$W/obj/$(basename "${f%.*}").o"; arm-none-eabi-g++ $CXXF -w -c "$P/$f" -o "$o"; OBJS="$OBJS $o"
done
# the 8751 link and FBNeo's MCS-51 core (unchanged: the FBNeo names it needs come from a header)
arm-none-eabi-g++ $CXXF -w -I$P/arm/fbneo/cpu/i8051 -c "$P/arm/zzs_mcu.cpp" -o "$W/obj/zzs_mcu.o"
arm-none-eabi-g++ $CXXF -w -include $P/arm/port/zzs_fbneo_compat.h -I$P/arm/fbneo/cpu/i8051 \
  -c "$P/arm/fbneo/cpu/i8051/mcs51.cpp" -o "$W/obj/mcs51.o"
OBJS="$OBJS $W/obj/zzs_mcu.o $W/obj/mcs51.o"
arm-none-eabi-gcc $CPU --specs=rdimon.specs $OBJS -lm -o "$W/harness16.elf"

# 3. run
qemu-arm "$W/harness16.elf" "$W/roms" "$W/out" ${2:-120} > "$W/out/harness16.log" 2>&1 || true
cat "$W/out/harness16.log"
grep -q "HOST TEST SYSTEM16: PASS" "$W/out/harness16.log"
