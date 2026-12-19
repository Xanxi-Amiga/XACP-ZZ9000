#!/bin/sh
# run_host_test.sh - OPTIONAL test of the ZZNeoGeo Core1 blob sources on a Linux host (qemu-arm).
# Needs: arm-none-eabi-gcc (with newlib + rdimon), qemu-arm (user mode), python3.
# It is NOT part of build_all.sh and is never needed to build ZZNeoGeo.
#
#   sh tests/run_host_test.sh <work drawer> catalog
#       every entry of the catalog against what the compiled FBNeo driver reports (no ROM needed)
#   sh tests/run_host_test.sh <work drawer> <frames> <game drawer> <BIOS drawer> [set] [every] [bios] [nv in|-] [nv out|-]
#       YOUR files of a catalog set (default mslug) and of the BIOS set "neogeo", CRC32 checked as
#       by the blob; writes the pictures every [every] frames (default 100) and the sound to
#       <work drawer>/out. [bios]: index of the 68000 BIOS in FBNeo's list (default: the catalog's)
set -e
T=$(cd "$(dirname "$0")" && pwd)
P=$(dirname "$T")
W=${1:-$T/work}
mkdir -p "$W/obj" "$W/out"

CPU="-mcpu=cortex-a9 -marm -mfpu=vfpv3-d16 -mfloat-abi=hard"
INC="-I$P/arm/port -I$P/arm -I$P/arm/fbneo/burner/headless -I$P/arm/fbneo/burner -I$P/arm/fbneo/burn -I$P/arm/fbneo/burn/devices"
INC="$INC -I$P/arm/fbneo/burn/snd -I$P/arm/fbneo/burn/drv/neogeo -I$P/arm/fbneo/intf/cd -I$P/third_party -I$P/third_party/cyclone -I$P/third_party/cz80"
COMMON="-O2 $CPU $INC -fno-common -fomit-frame-pointer -fno-strict-aliasing"
FBNEO="-DLSB_FIRST -D__fastcall= -D__cdecl="
CXXF="$COMMON $FBNEO -std=gnu++14 -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-use-cxa-atexit -Wno-write-strings"
OBJS=""
cc()  { o="$W/obj/$(basename "${1%.*}").o"; arm-none-eabi-gcc $COMMON $2 -w -c "$P/$1" -o "$o"; OBJS="$OBJS $o"; }
cxx() { o="$W/obj/$(basename "${1%.*}").o"; arm-none-eabi-g++ $CXXF -w -c "$P/$1" -o "$o"; OBJS="$OBJS $o"; }
for f in arm/zzc_rom.c arm/zzc_video.c arm/zzc_audio.c arm/zzn_sound.c arm/zzc_catalog.c third_party/cz80/cz80.c \
         third_party/cyclone/generated/Cyclone.s; do cc $f; done
for f in arm/fbneo/burn/snd/fm.c arm/fbneo/burn/snd/ymdeltat.c arm/fbneo/burn/snd/ay8910.c; do cc $f "$FBNEO"; done
for f in arm/zzn_burn.cpp arm/zzn_machine.cpp arm/zzn_sek.cpp arm/zzn_zet.cpp arm/zzn_neo_palette.cpp \
         arm/fbneo/burn/drv/neogeo/d_neogeo.cpp arm/fbneo/burn/drv/neogeo/neo_run.cpp arm/fbneo/burn/drv/neogeo/neo_decrypt.cpp \
         arm/fbneo/burn/drv/neogeo/neo_sprite.cpp arm/fbneo/burn/drv/neogeo/neo_text.cpp arm/fbneo/burn/drv/neogeo/neo_upd4990a.cpp \
         arm/fbneo/burn/drv/neogeo/neogeo.cpp arm/fbneo/burn/snd/burn_ym2610.cpp arm/fbneo/burn/timer.cpp arm/fbneo/burn/burn_sound.cpp \
         arm/fbneo/burn/burn_sound_c.cpp arm/fbneo/burn/devices/resnet.cpp; do cxx $f; done

if [ "$2" = "catalog" ]; then
  # the driver and the catalog, without the blob's main loop: a stub for what zzn_burn.cpp asks
  printf '%s\n' '#include "zzc.h"' 'const zzc_game_t *g_zzc_game; zzc_u8 *g_zzc_store;' \
    'int zzc_rom_entry_ok(zzc_u32 i) { (void)i; return 0; }' 'zzc_u32 zzc_pmu_cycles(void) { return 0; }' > "$W/obj/cat_stub.c"
  arm-none-eabi-gcc $COMMON -c "$W/obj/cat_stub.c" -o "$W/obj/cat_stub.o"
  arm-none-eabi-g++ $CXXF -w -c "$P/tests/host/catalog_check.cpp" -o "$W/obj/catalog_check.o"
  CAT=$(echo "$OBJS" | tr ' ' '\n' | grep -v "zzc_rom.o\|zzc_video.o\|zzc_audio.o\|zzn_sound.o\|zzn_machine.o" | tr '\n' ' ')
  arm-none-eabi-g++ $CPU --specs=rdimon.specs $CAT "$W/obj/cat_stub.o" "$W/obj/catalog_check.o" -lm -o "$W/catalog_check.elf"
  qemu-arm "$W/catalog_check.elf" > "$W/out/catalog_check.log" 2>&1 || true
  tail -n 3 "$W/out/catalog_check.log"
  grep -q "CATALOG CHECK: PASS" "$W/out/catalog_check.log"
  exit $?
fi

cc tests/host/harnessn.c
arm-none-eabi-gcc $CPU --specs=rdimon.specs $OBJS -lstdc++ -lm -o "$W/harnessn.elf"
FRAMES=${2:-600}
qemu-arm "$W/harnessn.elf" "$3" "$4" "$W/out" "$FRAMES" ${5:-mslug} ${6:-100} ${7:--1} ${8:--} ${9:--} > "$W/out/harnessn.log" 2>&1 || true
cat "$W/out/harnessn.log"
grep -q "HARNESS: OK" "$W/out/harnessn.log"
