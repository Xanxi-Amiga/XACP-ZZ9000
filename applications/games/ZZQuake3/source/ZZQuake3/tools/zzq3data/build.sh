#!/bin/sh
# ZZQ3Data.exe: cross-compiled on Linux with mingw-w64 against a static LAME 3.100.
#   LAME:  ./configure --host=x86_64-w64-mingw32 --disable-shared --enable-static \
#            --disable-frontend --disable-decoder --prefix=$LAME && make && make install
#   then:  LAME=/path/to/prefix sh build.sh
# Linux test build:  CC=gcc LAME=/path/to/linux/prefix OUT=zzq3data sh build.sh
set -e
CC=${CC:-x86_64-w64-mingw32-gcc}
OUT=${OUT:-ZZQ3Data.exe}
EXTRA=""
case "$CC" in *mingw*) EXTRA="-static -s";; esac
$CC -O2 -Wall -Wno-unused-function -Iminiz -I"$LAME/include" -o "$OUT" zzq3data.c \
    miniz/miniz.c miniz/miniz_tdef.c miniz/miniz_tinfl.c miniz/miniz_zip.c "$LAME/lib/libmp3lame.a" -lm $EXTRA
echo "built $OUT"
