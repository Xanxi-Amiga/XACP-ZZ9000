#!/bin/sh
# run_host_test.sh - OPTIONAL regression test of the ZZCPS-2 Core1 blob sources on a Linux host.
# Needs: arm-none-eabi-gcc (with newlib + rdimon), qemu-arm (user mode), m68k-linux-gnu-gcc,
# a host gcc, python3. It is NOT part of build_all.sh and is never needed to build ZZCPS-2.
# It uses a synthetic, synthetically encrypted ROM set generated here: no commercial ROM is involved.
set -e
T=$(cd "$(dirname "$0")" && pwd)
P=$(dirname "$T")
W=${1:-$T/work}
mkdir -p "$W/obj" "$W/roms" "$W/out"

# 1. the synthetic 68000 program and the encryption helper (the MAME network, inverted)
m68k-linux-gnu-gcc -m68000 -O1 -ffreestanding -fno-builtin -fno-pic -fno-pie -fomit-frame-pointer \
  -fno-tree-loop-distribute-patterns -nostdlib -static -Wl,-T,"$T/synth2/prog.ld" -Wl,--build-id=none \
  -o "$W/prog.elf" "$T/synth2/crt0.S" "$T/synth2/prog.c" 2>/dev/null
m68k-linux-gnu-objcopy -O binary "$W/prog.elf" "$W/prog.bin"
TEXT_END=$(m68k-linux-gnu-nm "$W/prog.elf" | awk '/ __text_end$/{print $1}')
echo "$TEXT_END" > "$W/text_end.txt"
gcc -O2 -DZZC_CPS2CRYPT_ENCRYPT -o "$W/cps2_enc" "$T/host/cps2_enc.c" "$P/arm/zzc_cps2crypt.c"
python3 "$T/make_synth_cps2.py" "$W/prog.bin" "$TEXT_END" "$W/cps2_enc" "$W/roms"

# 2. the blob sources, for qemu-arm
CPU="-mcpu=cortex-a9 -marm -mfpu=vfpv3-d16 -mfloat-abi=hard"
INC="-I$P/arm -I$P/arm/burn_shim -I$P/arm/cps2 -I$P/third_party -I$P/third_party/cyclone -I$P/third_party/cz80 -I$P/third_party/ym2151"
COMMON="-O2 $CPU $INC -fno-common -fomit-frame-pointer -fno-strict-aliasing -DZZC_ROM_CRC_CHECK=0"
CXXF="$COMMON -std=gnu++14 -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-use-cxa-atexit -Wno-write-strings"
OBJS=""
for f in arm/zzc_rom.c arm/zzc_video.c arm/zzc_audio.c arm/zzc_sound.c arm/zzc_msm6295.c arm/zzc_ym_jarek.c arm/zzc_catalog.c \
         arm/zzc_qsound.c arm/zzc_cps2crypt.c arm/zzc_limiter.c third_party/ym2151/ym2151.c third_party/cz80/cz80.c \
         third_party/cyclone/generated/Cyclone.s tests/host/harness2.c; do
  o="$W/obj/$(basename "${f%.*}").o"; arm-none-eabi-gcc $COMMON -w -c "$P/$f" -o "$o"; OBJS="$OBJS $o"
done
for f in arm/zzc_burn.cpp arm/zzc_cps_load.cpp arm/zzc_cps_run.cpp arm/zzc_eeprom.cpp arm/cps2/cps_config.cpp \
         arm/cps2/cps_draw.cpp arm/cps2/cps_mem.cpp arm/cps2/cps_obj.cpp arm/cps2/cps_pal.cpp arm/cps2/cps_rw.cpp \
         arm/cps2/cpsr.cpp arm/cps2/cpsrd.cpp arm/cps2/cpst.cpp arm/cps2/ctv.cpp; do
  o="$W/obj/$(basename "${f%.*}").o"; arm-none-eabi-g++ $CXXF -w -c "$P/$f" -o "$o"; OBJS="$OBJS $o"
done
arm-none-eabi-gcc $CPU --specs=rdimon.specs $OBJS -lm -o "$W/harness2.elf"

# 3. the limiter of the sound output, natively (arm/zzc_limiter.c is plain C)
gcc -O2 -Wall -Wextra -o "$W/limiter_test" "$T/limiter_test.c" "$P/arm/zzc_limiter.c" -lm
"$W/limiter_test"

# 4. run
qemu-arm "$W/harness2.elf" "$W/roms" "$W/out" ${2:-60} > "$W/out/harness2.log" || true
cat "$W/out/harness2.log"
python3 "$T/check_cps2.py" "$W"
